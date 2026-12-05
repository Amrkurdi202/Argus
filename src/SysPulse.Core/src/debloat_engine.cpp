#include "syspulse/debloat_engine.hpp"
#include "syspulse/debloat_catalog.hpp"
#include "syspulse/remediation.hpp"
#include "debloat_internal.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <iomanip>
#include <sstream>

namespace syspulse {

namespace {

using FnRtlGetVersion = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

bool ContainsInsensitive(const std::wstring& haystack, const std::wstring& needle) {
    if (needle.empty()) return false;
    return ToLower(haystack).find(ToLower(needle)) != std::wstring::npos;
}

std::wstring MakeSnapshotTimestampId() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    std::wostringstream oss;
    oss << L"snap_" << std::setfill(L'0')
        << std::setw(4) << st.wYear << std::setw(2) << st.wMonth << std::setw(2) << st.wDay
        << L"_" << std::setw(2) << st.wHour << std::setw(2) << st.wMinute << std::setw(2) << st.wSecond;
    return oss.str();
}

bool IsBuildSupported(const TweakSpec& spec, uint32_t build) {
    if (spec.minBuild > 0 && build < spec.minBuild) return false;
    if (spec.maxBuild > 0 && build > spec.maxBuild) return false;
    return true;
}

} // namespace

uint32_t DebloatEngine::GetWindowsBuildNumber() {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll) {
        auto fn = reinterpret_cast<FnRtlGetVersion>(GetProcAddress(ntdll, "RtlGetVersion"));
        if (fn) {
            RTL_OSVERSIONINFOW vi{};
            vi.dwOSVersionInfoSize = sizeof(vi);
            if (fn(&vi) == 0) {
                return vi.dwBuildNumber;
            }
        }
    }
    return 22621; // safe fallback
}

DebloatScanResult DebloatEngine::ScanSystem() {
    DebloatScanResult res;
    res.windowsBuild = GetWindowsBuildNumber();
    res.isWindows11 = (res.windowsBuild >= 22000);
    res.isAdmin = RemediationEngine::IsRunningAsAdmin();
    res.oemManufacturer = detail::QuerySystemManufacturerNative();

    // 1. Enumerate installed Appx packages once (fast WinRT PackageManager call)
    const auto installedAppx = detail::EnumerateInstalledAppxPackages();
    const bool oneDriveInstalled = detail::IsOneDriveInstalled();
    const bool edgeInstalled = detail::IsEdgeInstalled();

    auto findMatchingPackages = [&](const std::vector<std::wstring>& matchIds) {
        std::vector<std::wstring> fullNames;
        for (const auto& pkg : installedAppx) {
            for (const auto& m : matchIds) {
                if (ContainsInsensitive(pkg.name, m) || ContainsInsensitive(pkg.fullName, m)) {
                    fullNames.push_back(pkg.fullName);
                    break;
                }
            }
        }
        return fullNames;
    };

    // 2. Evaluate all 162 apps
    const auto& appCatalog = GetDebloatAppCatalog();
    res.appStates.reserve(appCatalog.size());
    for (const auto& app : appCatalog) {
        AppLiveState st;
        st.primaryId = app.primaryId;
        if (app.method == AppRemovalMethod::OneDrive) {
            st.installed = oneDriveInstalled;
        } else if (app.method == AppRemovalMethod::Edge) {
            st.installed = edgeInstalled;
        } else {
            st.installedFullNames = findMatchingPackages(app.matchIds);
            st.installed = !st.installedFullNames.empty();
        }

        if (st.installed) {
            if (app.category == AppCategory::SafeBloat && app.selectedByDefault) {
                res.installedSafeBloatCount++;
            } else if (app.category == AppCategory::OemSoftware) {
                res.installedOemBloatCount++;
            } else if (app.category == AppCategory::XboxGaming) {
                res.installedGamingBloatCount++;
            }
        }
        res.appStates.push_back(std::move(st));
    }

    // 3. Evaluate all tweaks
    const auto& tweakCatalog = GetDebloatTweakCatalog();
    res.tweakStates.reserve(tweakCatalog.size());
    for (const auto& t : tweakCatalog) {
        TweakLiveState st;
        st.id = t.id;
        st.supportedOnBuild = IsBuildSupported(t, res.windowsBuild);

        if (st.supportedOnBuild) {
            switch (t.kind) {
                case TweakKind::RegistryOnly:
                case TweakKind::RegistryAndAppx:
                case TweakKind::RegistryAndTasks:
                    st.currentlyApplied = TestRegOpsApplied(t.applyOps);
                    break;
                case TweakKind::ServiceManualStart: {
                    uint32_t startType = 0;
                    if (!t.extraTargets.empty() && detail::QueryWindowsServiceStartType(t.extraTargets[0], startType)) {
                        st.currentlyApplied = (startType == SERVICE_DEMAND_START || startType == SERVICE_DISABLED);
                    } else {
                        st.currentlyApplied = TestRegOpsApplied(t.applyOps);
                    }
                    break;
                }
                case TweakKind::WidgetsAppx:
                    st.currentlyApplied = findMatchingPackages(t.extraTargets).empty();
                    break;
                case TweakKind::StoreSearchAcl:
                    st.currentlyApplied = detail::IsStoreSearchSuggestionsDisabledNative();
                    break;
                case TweakKind::ClearStartMenu:
                    st.currentlyApplied = false; // action-oriented tweak
                    break;
                case TweakKind::OptionalFeature:
                    // Only query DISM when elevated to keep non-admin scan instant.
                    // Tweak semantics: "Disable ..." => applied == feature is currently disabled.
                    if (res.isAdmin && !t.extraTargets.empty()) {
                        bool anyEnabled = false;
                        for (const auto& fn : t.extraTargets) {
                            if (detail::IsWindowsOptionalFeatureEnabledNative(fn)) {
                                anyEnabled = true;
                                break;
                            }
                        }
                        st.currentlyApplied = !anyEnabled;
                    }
                    break;
            }
        }

        if (st.supportedOnBuild && !st.currentlyApplied) {
            if (t.inRecommendedPreset) res.activeRecommendedTweaksCount++;
            if (t.inPrivacyAiPreset) res.activePrivacyAiTweaksCount++;
        }

        res.tweakStates.push_back(std::move(st));
    }

    return res;
}

DebloatPlan DebloatEngine::BuildPresetPlan(DebloatPreset preset, const DebloatScanResult& scan, bool createRestorePoint) {
    DebloatPlan plan;
    plan.createRestorePoint = createRestorePoint;

    if (preset == DebloatPreset::Custom) {
        return plan;
    }

    // Apps: include installed SafeBloat apps marked SelectedByDefault
    const auto& appCat = GetDebloatAppCatalog();
    for (size_t i = 0; i < appCat.size() && i < scan.appStates.size(); ++i) {
        const auto& app = appCat[i];
        const auto& st = scan.appStates[i];
        if (!st.installed) continue;

        if (app.category == AppCategory::SafeBloat && app.selectedByDefault) {
            plan.appIdsToRemove.push_back(app.primaryId);
        }
    }

    // Tweaks: include supported & not-yet-applied tweaks belonging to the preset
    const auto& tweakCat = GetDebloatTweakCatalog();
    for (size_t i = 0; i < tweakCat.size() && i < scan.tweakStates.size(); ++i) {
        const auto& t = tweakCat[i];
        const auto& st = scan.tweakStates[i];
        if (!st.supportedOnBuild || st.currentlyApplied) continue;

        bool include = (preset == DebloatPreset::Recommended) ? t.inRecommendedPreset : t.inPrivacyAiPreset;
        if (include) {
            plan.tweakIdsToApply.push_back(t.id);
        }
    }

    return plan;
}

DebloatRunResult DebloatEngine::ExecutePlan(
    const DebloatPlan& plan,
    DebloatProgressCallback onProgress,
    DebloatCancelCheck isCancelled)
{
    DebloatRunResult result;
    const uint32_t build = GetWindowsBuildNumber();
    const bool isAdmin = RemediationEngine::IsRunningAsAdmin();

    // Gather all registry ops that will be touched so we can save one atomic pre-change snapshot
    std::vector<RegOp> allRegOps;
    for (const auto& tid : plan.tweakIdsToApply) {
        if (const auto* spec = FindDebloatTweak(tid)) {
            if (IsBuildSupported(*spec, build)) {
                allRegOps.insert(allRegOps.end(), spec->applyOps.begin(), spec->applyOps.end());
            }
        }
    }
    for (const auto& tid : plan.tweakIdsToUndo) {
        if (const auto* spec = FindDebloatTweak(tid)) {
            allRegOps.insert(allRegOps.end(), spec->undoOps.begin(), spec->undoOps.end());
        }
    }

    const bool needSnapshot = !allRegOps.empty();
    uint32_t totalSteps = static_cast<uint32_t>(
        (needSnapshot ? 1 : 0) +
        (plan.createRestorePoint ? 1 : 0) +
        plan.tweakIdsToApply.size() +
        plan.tweakIdsToUndo.size() +
        plan.appIdsToRemove.size() +
        (plan.forceRemoveEdge ? 1 : 0));
    if (totalSteps == 0) totalSteps = 1;

    uint32_t step = 0;
    auto report = [&](const std::wstring& action, const std::wstring& detailMsg = L"") {
        step++;
        if (onProgress) {
            onProgress(DebloatProgress{ step, totalSteps, action, detailMsg });
        }
    };

    auto checkCancel = [&]() -> bool {
        if (isCancelled && isCancelled()) {
            result.cancelled = true;
            result.logs.push_back(L"Operation cancelled by user.");
            return true;
        }
        return false;
    };

    // Phase 1: Capture exact pre-change registry snapshot
    if (needSnapshot) {
        if (checkCancel()) return result;
        report(L"Capturing pre-change registry snapshot...");
        std::vector<RegBackupEntry> backups;
        CaptureRegBackups(allRegOps, backups);
        result.snapshotId = MakeSnapshotTimestampId();
        result.snapshotPath = GetSnapshotsDir() + L"\\" + result.snapshotId + L".dat";

        std::wstring summary = std::to_wstring(plan.tweakIdsToApply.size()) + L" tweak(s) applied, " +
                               std::to_wstring(plan.appIdsToRemove.size()) + L" app(s) removed";
        if (SaveSnapshotFile(result.snapshotPath, summary, backups)) {
            result.logs.push_back(L"Saved registry snapshot (" + std::to_wstring(backups.size()) + L" values): " + result.snapshotId);
        } else {
            result.errors.push_back(L"Warning: Could not write registry snapshot file.");
        }
    }

    // Phase 2: Optional System Restore Point
    if (plan.createRestorePoint) {
        if (checkCancel()) return result;
        report(L"Creating Windows System Restore point...");
        std::wstring rpLog;
        result.restorePointCreated = detail::CreateRestorePointNative(L"Argus Clear Bloatware", rpLog);
        result.logs.push_back(rpLog);
    }

    // Phase 3: Apply selected tweaks
    for (const auto& tid : plan.tweakIdsToApply) {
        if (checkCancel()) return result;
        const auto* spec = FindDebloatTweak(tid);
        if (!spec || !IsBuildSupported(*spec, build)) continue;

        report(L"Applying: " + spec->label);
        bool ok = true;
        std::wstring msg;

        if (!spec->applyOps.empty() && spec->kind != TweakKind::ServiceManualStart) {
            ok = ApplyRegOps(spec->applyOps, msg);
        }

        if (ok) {
            switch (spec->kind) {
                case TweakKind::RegistryOnly:
                    break;
                case TweakKind::RegistryAndAppx:
                    ok = detail::RemoveAppxPackagesMatching(spec->extraTargets, isAdmin, msg);
                    break;
                case TweakKind::RegistryAndTasks: {
                    std::wstring svcLog1, svcLog2, taskLog;
                    detail::SetWindowsServiceStartType(L"DiagTrack", SERVICE_DISABLED, svcLog1);
                    detail::SetWindowsServiceStartType(L"WerSvc", SERVICE_DISABLED, svcLog2);
                    ok = detail::SetTelemetryScheduledTasksState(false, taskLog);
                    msg = taskLog;
                    break;
                }
                case TweakKind::ServiceManualStart:
                    if (!spec->extraTargets.empty()) {
                        ok = detail::SetWindowsServiceStartType(spec->extraTargets[0], SERVICE_DEMAND_START, msg);
                    }
                    break;
                case TweakKind::WidgetsAppx:
                    detail::TerminateProcessesContaining(L"widget");
                    ok = detail::RemoveAppxPackagesMatching(spec->extraTargets, isAdmin, msg);
                    break;
                case TweakKind::StoreSearchAcl:
                    ok = detail::SetStoreSearchSuggestionsNative(true, msg);
                    break;
                case TweakKind::ClearStartMenu: {
                    bool allUsers = (!spec->extraTargets.empty() && spec->extraTargets[0] == L"AllUsers");
                    ok = detail::ClearStartMenuPinsNative(allUsers, msg);
                    break;
                }
                case TweakKind::OptionalFeature:
                    for (const auto& fn : spec->extraTargets) {
                        std::wstring fLog;
                        if (!detail::SetWindowsOptionalFeatureNative(fn, false, fLog)) {
                            ok = false;
                            msg = fLog;
                            break;
                        }
                        msg = fLog;
                    }
                    break;
            }
        }

        if (ok) {
            result.tweaksApplied++;
            if (spec->requiresReboot) result.rebootRequired = true;
            if (spec->requiresExplorerRestart) result.explorerRestartRecommended = true;
            result.logs.push_back(L"[OK] " + spec->label + (msg.empty() ? L"" : L" — " + msg));
        } else {
            result.failures++;
            result.errors.push_back(L"[FAIL] " + spec->label + L": " + msg);
        }
    }

    // Phase 4: Undo selected tweaks
    for (const auto& tid : plan.tweakIdsToUndo) {
        if (checkCancel()) return result;
        const auto* spec = FindDebloatTweak(tid);
        if (!spec) continue;

        report(L"Restoring: " + spec->label);
        bool ok = true;
        std::wstring msg;

        if (!spec->undoOps.empty() && spec->kind != TweakKind::ServiceManualStart) {
            ok = ApplyRegOps(spec->undoOps, msg);
        }

        if (ok) {
            if (spec->kind == TweakKind::RegistryAndTasks) {
                std::wstring svcLog;
                detail::SetWindowsServiceStartType(L"DiagTrack", SERVICE_AUTO_START, svcLog);
                detail::SetWindowsServiceStartType(L"WerSvc", SERVICE_DEMAND_START, svcLog);
                ok = detail::SetTelemetryScheduledTasksState(true, msg);
            } else if (spec->kind == TweakKind::ServiceManualStart && !spec->extraTargets.empty()) {
                ok = detail::SetWindowsServiceStartType(spec->extraTargets[0], SERVICE_AUTO_START, msg);
            } else if (spec->kind == TweakKind::StoreSearchAcl) {
                ok = detail::SetStoreSearchSuggestionsNative(false, msg);
            } else if (spec->kind == TweakKind::OptionalFeature) {
                for (const auto& fn : spec->extraTargets) {
                    if (!detail::SetWindowsOptionalFeatureNative(fn, true, msg)) {
                        ok = false;
                        break;
                    }
                }
            }
        }

        if (ok) {
            result.tweaksUndone++;
            if (spec->requiresExplorerRestart) result.explorerRestartRecommended = true;
            result.logs.push_back(L"[UNDO] " + spec->label);
        } else {
            result.failures++;
            result.errors.push_back(L"[UNDO FAIL] " + spec->label + L": " + msg);
        }
    }

    // Phase 5: Remove selected bloatware apps
    for (const auto& appId : plan.appIdsToRemove) {
        if (checkCancel()) return result;
        const auto* app = FindDebloatApp(appId);
        const std::wstring display = app ? app->displayName : appId;

        report(L"Removing app: " + display);
        bool ok = false;
        std::wstring msg;

        if (app && app->method == AppRemovalMethod::OneDrive) {
            ok = detail::UninstallOneDriveNative(msg);
        } else if (app && app->method == AppRemovalMethod::Edge) {
            ok = detail::ForceUninstallEdgeNative(msg);
        } else {
            std::vector<std::wstring> ids = app ? app->matchIds : std::vector<std::wstring>{ appId };
            ok = detail::RemoveAppxPackagesMatching(ids, isAdmin, msg);
        }

        if (ok) {
            result.appsRemoved++;
            result.logs.push_back(L"[REMOVED] " + display + L" — " + msg);
        } else {
            result.failures++;
            result.errors.push_back(L"[APP FAIL] " + display + L": " + msg);
        }
    }

    // Phase 6: Optional Danger-Zone Force Remove Edge
    if (plan.forceRemoveEdge) {
        if (checkCancel()) return result;
        report(L"Forcefully uninstalling Microsoft Edge...");
        std::wstring msg;
        if (detail::ForceUninstallEdgeNative(msg)) {
            result.appsRemoved++;
            result.logs.push_back(L"[REMOVED] Microsoft Edge — " + msg);
        } else {
            result.failures++;
            result.errors.push_back(L"[FAIL] Microsoft Edge: " + msg);
        }
    }

    if (result.tweaksApplied > 0 || result.tweaksUndone > 0) {
        detail::BroadcastSettingChangeNative();
    }

    return result;
}

bool DebloatEngine::RestartExplorer(std::wstring& outMessage) {
    return detail::RestartExplorerNative(outMessage);
}

} // namespace syspulse
