#include "syspulse/auto_optimizer.hpp"
#include "syspulse/debloat_catalog.hpp"
#include "syspulse/debloat_engine.hpp"
#include "syspulse/remediation.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <format>
#include <unordered_map>
#include <unordered_set>

namespace syspulse {

namespace {

std::wstring ToLowerW(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

std::wstring FormatBytesShort(uint64_t bytes) {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0) return std::format(L"+{:.2f} GB", mb / 1024.0);
    if (mb >= 1.0) return std::format(L"+{:.0f} MB", mb);
    return L"Clean";
}

// Maps a Debloat tweak ID to the minimum Auto Optimize intensity level (returns 0 if excluded from auto-optimize)
uint8_t GetTweakOptimizeLevel(const std::wstring& id) {
    // Level 2 — Soft (everyday smoothness, ads/telemetry/widgets, keeps all apps)
    static const std::unordered_set<std::wstring> kLevel2 = {
        L"DisableTelemetry",
        L"DisableSuggestions",
        L"DisableLockscreenTips",
        L"DisableBing",
        L"DisableStoreSearchSuggestions",
        L"DisableWidgets",
        L"HideChat",
        L"ShowKnownFileExt",
        L"Hide3dObjects",
    };
    if (kLevel2.count(id)) return 2;

    // Level 3 — Balanced (AI clutter + safe privacy)
    static const std::unordered_set<std::wstring> kLevel3 = {
        L"DisableCopilot",
        L"DisableRecall",
        L"DisableAISvcAutoStart",
        L"DisableEdgeAds",
        L"DisableSettings365Ads",
    };
    if (kLevel3.count(id)) return 3;

    // Level 4 — Aggressive (browser/app AI policies — NEVER uninstalls Edge/Chrome/Paint/Notepad — plus gaming/update bloat)
    static const std::unordered_set<std::wstring> kLevel4 = {
        L"DisableEdgeAI",
        L"DisableChromeAI",
        L"DisablePaintAI",
        L"DisableNotepadAI",
        L"DisableDVR",
        L"DisableGameBarIntegration",
        L"DisableDeliveryOptimization",
        L"PreventUpdateAutoReboot",
        L"DisableDeviceAutoAppDownload",
        L"DisableBraveBloat",
        L"DisableStartRecommended",
        L"DisableStartPhoneLink",
    };
    if (kLevel4.count(id)) return 4;

    // Level 5 — Very Aggressive (visual effects off, startup delay, modern standby net, location/find-my-device)
    static const std::unordered_set<std::wstring> kLevel5 = {
        L"DisableAnimations",
        L"DisableTransparency",
        L"DisableStartupDelay",
        L"DisableModernStandbyNetworking",
        L"DisableLocationServices",
        L"DisableFindMyDevice",
        L"DisableStartWebView2",
    };
    if (kLevel5.count(id)) return 5;

    return 0;
}

} // namespace

bool AutoOptimizerEngine::IsProtectedEssentialApp(const std::wstring& appId) {
    const std::wstring lower = ToLowerW(appId);
    static const wchar_t* kProtectedSubstrings[] = {
        L"edge",
        L"xpfftq037jwmhs", // Edge Store ID
        L"chrome",
        L"paint",
        L"mspaint",
        L"notepad",
        L"windowsstore",
        L"windowsterminal",
        L"windowscalculator",
        L"windows.photos",
        L"windowscamera",
        L"screensketch", // Snipping Tool
        L"gethelp",
        L"xbox.tcui",
        L"xboxidentityprovider",
        L"xboxspeechtotextoverlay",
    };
    for (const wchar_t* pat : kProtectedSubstrings) {
        if (lower.find(pat) != std::wstring::npos) return true;
    }
    return false;
}

std::wstring AutoOptimizerEngine::GetLevelTitle(OptimizeLevel level) {
    switch (level) {
        case OptimizeLevel::VerySoft:       return L"1 · Very Soft";
        case OptimizeLevel::Soft:           return L"2 · Soft";
        case OptimizeLevel::Balanced:       return L"3 · Balanced (Recommended)";
        case OptimizeLevel::Aggressive:     return L"4 · Aggressive";
        case OptimizeLevel::VeryAggressive: return L"5 · Very Aggressive";
    }
    return L"Balanced";
}

std::wstring AutoOptimizerEngine::GetLevelDescription(OptimizeLevel level) {
    switch (level) {
        case OptimizeLevel::VerySoft:
            return L"Zero-risk instant polish: cleans temp junk, flushes DNS, frees standby RAM, fixes capped 60 Hz monitors, and removes dead network drives. Never touches apps or settings.";
        case OptimizeLevel::Soft:
            return L"Everyday smoothness: adds Windows ad, telemetry, Bing & Widget cleanup, restores capped CPU boost, and trims idle RAM hogs — while keeping every installed app.";
        case OptimizeLevel::Balanced:
            return L"Best for most PCs: removes safe pre-installed bloatware (never Edge, Chrome, Paint, or Notepad), disables Copilot/Recall, turns off safe startup/task junk, and speeds up NTFS.";
        case OptimizeLevel::Aggressive:
            return L"Maximum speed & privacy: disables AI features inside browsers/apps, disables Game Bar & Update P2P, removes OEM bloatware, sets safe services to Manual, and enables High Performance.";
        case OptimizeLevel::VeryAggressive:
            return L"Maximum strip & boost: removes Xbox overlay apps, disables visual animations & transparency, pauses background search/SysMain indexing, and caps Defender background CPU.";
    }
    return L"";
}

std::wstring AutoOptimizerEngine::GetCategoryTitle(OptimizeCategory cat) {
    switch (cat) {
        case OptimizeCategory::JunkAndDisk:      return L"Junk & Disk Space";
        case OptimizeCategory::HardwareAndPower: return L"Hardware, Display & Power Fixes";
        case OptimizeCategory::StartupAndTasks:  return L"Startup Apps, Services & Hidden Tasks";
        case OptimizeCategory::BloatwareApps:    return L"Bloatware & OEM Apps";
        case OptimizeCategory::PrivacyAndTweaks: return L"Privacy, Ads, AI & Windows Tweaks";
        case OptimizeCategory::MemoryAndLive:    return L"Live RAM, Network & Responsiveness";
    }
    return L"Other";
}

OptimizeScanResult AutoOptimizerEngine::ScanAll(const SystemSnapshot& sysSnap, const DebloatScanResult& debloatSnap) {
    OptimizeScanResult out;
    out.windowsBuild = debloatSnap.windowsBuild;
    out.isAdmin = debloatSnap.isAdmin;
    out.ramUsedBytes = sysSnap.usedPhysicalBytes;
    out.ramTotalBytes = sysSnap.totalPhysicalBytes;
    out.processCount = static_cast<uint32_t>(sysSnap.processes.size());

    int penalty = 0;

    // 1. Junk & Disk Space (Level 1 — Very Soft)
    for (const auto& j : sysSnap.storage.junkLocations) {
        if (j.totalBytes < 1024ULL * 1024ULL && j.fileCount < 25) continue; // skip empty/tiny folders
        out.totalJunkBytes += j.totalBytes;

        OptimizeItem item;
        item.id = L"junk:" + j.id;
        item.title = L"Clean " + j.displayName;
        item.reason = std::format(L"Safely removes {} temporary/cached files ({}) that slow down disk access.",
                                  j.fileCount, FormatBytesShort(j.totalBytes));
        item.impactBadge = FormatBytesShort(j.totalBytes);
        item.category = OptimizeCategory::JunkAndDisk;
        item.minLevel = OptimizeLevel::VerySoft;
        item.actionKind = OptimizeActionKind::CleanJunk;
        item.targetKey = j.id;
        item.estimatedBytes = j.totalBytes;
        out.items.push_back(std::move(item));
    }
    if (out.totalJunkBytes > 500ULL * 1024 * 1024) penalty += 6;
    else if (out.totalJunkBytes > 100ULL * 1024 * 1024) penalty += 3;

    // 2. Live Memory & Network Polish
    {
        OptimizeItem dns;
        dns.id = L"live:flush_dns";
        dns.title = L"Flush Windows DNS Resolver Cache";
        dns.reason = L"Clears stale/corrupted domain lookups for snappier web browsing and lower connection hiccups.";
        dns.impactBadge = L"Network";
        dns.category = OptimizeCategory::MemoryAndLive;
        dns.minLevel = OptimizeLevel::VerySoft;
        dns.actionKind = OptimizeActionKind::FlushDns;
        dns.targetKey = L"DNS Resolver Cache";
        out.items.push_back(std::move(dns));
    }

    if (sysSnap.ramUsagePercent >= 65.0 || sysSnap.standbyBytes >= 2ULL * 1024 * 1024 * 1024) {
        OptimizeItem sb;
        sb.id = L"live:purge_standby";
        sb.title = L"Purge Bloated Standby RAM Cache";
        sb.reason = L"Reclaims cached standby memory without closing any of your open apps or losing unsaved work.";
        sb.impactBadge = FormatBytesShort(sysSnap.standbyBytes);
        sb.category = OptimizeCategory::MemoryAndLive;
        sb.minLevel = OptimizeLevel::VerySoft;
        sb.actionKind = OptimizeActionKind::PurgeStandbyRam;
        sb.targetKey = L"Windows Standby List";
        sb.requiresAdmin = true;
        out.items.push_back(std::move(sb));
        penalty += 4;
    }

    // 3. Hardware, Display & Power Traps
    for (const auto& dm : sysSnap.gpu.displays) {
        if (dm.maxSupportedHz >= 100 && dm.currentHz + 5 < dm.maxSupportedHz) {
            OptimizeItem hz;
            hz.id = L"hw:hz:" + dm.deviceName;
            hz.title = std::format(L"Unlock {} Hz on {} (currently {} Hz)", dm.maxSupportedHz, dm.deviceName, dm.currentHz);
            hz.reason = L"Your monitor supports a much smoother refresh rate than Windows is currently using.";
            hz.impactBadge = std::format(L"{} Hz", dm.maxSupportedHz);
            hz.category = OptimizeCategory::HardwareAndPower;
            hz.minLevel = OptimizeLevel::VerySoft;
            hz.actionKind = OptimizeActionKind::FixDisplayHz;
            hz.targetKey = dm.deviceName;
            out.items.push_back(std::move(hz));
            penalty += 8;
        }
    }

    for (const auto& sd : sysSnap.hardwareAudit.staleDrives) {
        OptimizeItem drv;
        drv.id = L"hw:stale_drive:" + sd.localDrive;
        drv.title = L"Disconnect Unreachable Network Drive " + sd.localDrive;
        drv.reason = L"Offline mapped drives cause 20–30 second freezes whenever File Explorer or Save dialogs open.";
        drv.impactBadge = L"No Freezes";
        drv.category = OptimizeCategory::HardwareAndPower;
        drv.minLevel = OptimizeLevel::VerySoft;
        drv.actionKind = OptimizeActionKind::DisconnectStaleDrive;
        drv.targetKey = sd.localDrive;
        out.items.push_back(std::move(drv));
        penalty += 5;
    }

    if (sysSnap.hardwareAudit.cpuMaxStatePct < 100 || sysSnap.hardwareAudit.turboBoostDisabled) {
        OptimizeItem boost;
        boost.id = L"hw:cpu_boost";
        boost.title = L"Restore 100% CPU Max State & Turbo Boost";
        boost.reason = L"Hidden Windows power settings are currently capping your CPU below its full rated speed.";
        boost.impactBadge = L"Full CPU";
        boost.category = OptimizeCategory::HardwareAndPower;
        boost.minLevel = OptimizeLevel::Soft;
        boost.actionKind = OptimizeActionKind::RestoreCpuBoost;
        boost.targetKey = L"CPU Power Boost";
        out.items.push_back(std::move(boost));
        penalty += 10;
    }

    if (sysSnap.hardwareAudit.ntfs8dot3Enabled) {
        OptimizeItem ntfs;
        ntfs.id = L"hw:ntfs83";
        ntfs.title = L"Disable Legacy NTFS 8.3 Short Filenames";
        ntfs.reason = L"Stops Windows from generating legacy DOS names (PROGRA~1), speeding up folders with many files.";
        ntfs.impactBadge = L"Faster SSD";
        ntfs.category = OptimizeCategory::HardwareAndPower;
        ntfs.minLevel = OptimizeLevel::Balanced;
        ntfs.actionKind = OptimizeActionKind::DisableNtfs83;
        ntfs.targetKey = L"NTFS 8.3 Short Names";
        ntfs.requiresAdmin = true;
        out.items.push_back(std::move(ntfs));
        penalty += 3;
    }

    if (ToLowerW(sysSnap.startupPower.activePowerPlan).find(L"high") == std::wstring::npos &&
        ToLowerW(sysSnap.startupPower.activePowerPlan).find(L"ultimate") == std::wstring::npos) {
        OptimizeItem pwr;
        pwr.id = L"hw:power_highperf";
        pwr.title = L"Switch Windows Power Plan to High Performance";
        pwr.reason = L"Keeps CPU responsive without aggressive clock-down delays (currently: " +
                     sysSnap.startupPower.activePowerPlan + L").";
        pwr.impactBadge = L"Max Speed";
        pwr.category = OptimizeCategory::HardwareAndPower;
        pwr.minLevel = OptimizeLevel::Aggressive;
        pwr.actionKind = OptimizeActionKind::SetPowerHighPerf;
        pwr.targetKey = L"High Performance";
        out.items.push_back(std::move(pwr));
    }

    // 4. Startup Apps, Services & Hidden Scheduled Tasks (ONLY Safe-rated items!)
    int safeStartupCount = 0;
    for (const auto& si : sysSnap.startupPower.startupItems) {
        if (!si.enabled || si.safetyTag != L"Safe") continue;
        safeStartupCount++;
        OptimizeItem item;
        item.id = L"startup:" + si.name;
        item.title = L"Disable Startup App: " + si.name;
        item.reason = si.publisher.empty()
            ? L"Non-essential app launching automatically on every Windows login."
            : (L"Publisher: " + si.publisher + L" — safe to launch manually when needed instead of every boot.");
        item.impactBadge = L"Faster Boot";
        item.category = OptimizeCategory::StartupAndTasks;
        item.minLevel = OptimizeLevel::Balanced;
        item.actionKind = OptimizeActionKind::DisableStartupApp;
        item.targetKey = si.scope + L"|" + si.name;
        out.items.push_back(std::move(item));
    }
    penalty += (std::min)(safeStartupCount * 2, 10);

    int safeTaskCount = 0;
    for (const auto& tk : sysSnap.hardwareAudit.scheduledTasks) {
        if (!tk.enabled || tk.safetyTag != L"Safe") continue;
        safeTaskCount++;
        OptimizeItem item;
        item.id = L"task:" + tk.taskPath;
        item.title = L"Disable Background Task: " + tk.name;
        item.reason = tk.publisher.empty()
            ? L"Hidden background updater/telemetry timer that wakes up periodically."
            : (L"Publisher: " + tk.publisher + L" — safe background timer.");
        item.impactBadge = L"Less Wakeups";
        item.category = OptimizeCategory::StartupAndTasks;
        item.minLevel = OptimizeLevel::Balanced;
        item.actionKind = OptimizeActionKind::DisableScheduledTask;
        item.targetKey = tk.taskPath;
        item.requiresAdmin = true;
        out.items.push_back(std::move(item));
    }
    penalty += (std::min)(safeTaskCount * 2, 8);

    for (const auto& sv : sysSnap.startupPower.services) {
        if (sv.safetyTag != L"Safe") continue;
        if (sv.startType != L"Auto" && sv.startType != L"Auto (Delayed)") continue;
        OptimizeItem item;
        item.id = L"svc:" + sv.serviceName;
        item.title = L"Set Service to Manual Start: " + (sv.displayName.empty() ? sv.serviceName : sv.displayName);
        item.reason = L"Runs only when needed instead of consuming RAM and CPU on every Windows boot.";
        item.impactBadge = L"Less RAM";
        item.category = OptimizeCategory::StartupAndTasks;
        item.minLevel = OptimizeLevel::Aggressive;
        item.actionKind = OptimizeActionKind::SetServiceManual;
        item.targetKey = sv.serviceName;
        item.requiresAdmin = true;
        out.items.push_back(std::move(item));
    }

    // Level 5 — Optional deep background indexing & Defender cap
    {
        OptimizeItem ws;
        ws.id = L"svc_pause:WSearch";
        ws.title = L"Pause Windows Search Indexer (WSearch)";
        ws.reason = L"Stops background disk indexing spikes during heavy work or gaming (resumes on reboot).";
        ws.impactBadge = L"Less Disk I/O";
        ws.category = OptimizeCategory::StartupAndTasks;
        ws.minLevel = OptimizeLevel::VeryAggressive;
        ws.actionKind = OptimizeActionKind::PauseService;
        ws.targetKey = L"WSearch";
        ws.requiresAdmin = true;
        out.items.push_back(std::move(ws));

        OptimizeItem sm;
        sm.id = L"svc_pause:SysMain";
        sm.title = L"Pause SysMain / Superfetch Background Preloader";
        sm.reason = L"Reduces background disk reads and RAM preloading overhead (resumes on reboot).";
        sm.impactBadge = L"Less Disk I/O";
        sm.category = OptimizeCategory::StartupAndTasks;
        sm.minLevel = OptimizeLevel::VeryAggressive;
        sm.actionKind = OptimizeActionKind::PauseService;
        sm.targetKey = L"SysMain";
        sm.requiresAdmin = true;
        out.items.push_back(std::move(sm));

        if (sysSnap.etwSecurity.defenderPid != 0) {
            OptimizeItem def;
            def.id = L"live:cap_defender";
            def.title = L"Cap Windows Defender Background Scan CPU to 25%";
            def.reason = L"Keeps real-time antivirus protection active while preventing background scans from lagging your PC.";
            def.impactBadge = L"Smooth CPU";
            def.category = OptimizeCategory::MemoryAndLive;
            def.minLevel = OptimizeLevel::VeryAggressive;
            def.actionKind = OptimizeActionKind::CapDefenderCpu;
            def.targetKey = L"Windows Defender";
            def.requiresAdmin = true;
            out.items.push_back(std::move(def));
        }
    }

    // 5. AV File-Open Storm Trigger Apps (Level 3 — Balanced)
    std::unordered_set<uint32_t> seenTriggerPids;
    for (const auto& hf : sysSnap.etwSecurity.hotFolders) {
        if (hf.topTriggerPid == 0 || hf.fileOpsPerSec < 50) continue;
        if (!seenTriggerPids.insert(hf.topTriggerPid).second) continue;
        if (RemediationEngine::IsProtectedSystemProcess(hf.topTriggerPid, hf.topTriggerName)) continue;

        OptimizeItem item;
        item.id = L"live:av_eco:" + std::to_wstring(hf.topTriggerPid);
        item.title = L"Throttle AV Storm Trigger: " + hf.topTriggerName;
        item.reason = std::format(L"Triggering {} file opens/sec in {} — putting it in Efficiency Mode calms antivirus CPU spikes.",
                                  hf.fileOpsPerSec, hf.folderPath);
        item.impactBadge = L"EcoQoS";
        item.category = OptimizeCategory::MemoryAndLive;
        item.minLevel = OptimizeLevel::Balanced;
        item.actionKind = OptimizeActionKind::EcoQoSProcess;
        item.targetPid = hf.topTriggerPid;
        item.targetKey = hf.topTriggerName;
        out.items.push_back(std::move(item));
        penalty += 4;
    }

    // 6. Bloatware & OEM Apps (strictly enforcing IsProtectedEssentialApp — NEVER Edge/Chrome/Paint/Notepad!)
    const auto& appCat = GetDebloatAppCatalog();
    uint32_t bloatFound = 0;
    for (size_t i = 0; i < appCat.size() && i < debloatSnap.appStates.size(); ++i) {
        const auto& app = appCat[i];
        const auto& st = debloatSnap.appStates[i];
        if (!st.installed) continue;
        if (IsProtectedEssentialApp(app.primaryId)) continue;
        if (app.category == AppCategory::UnsafeSystem || app.category == AppCategory::OptionalWindows) continue;

        OptimizeLevel lvl = OptimizeLevel::Balanced;
        std::wstring badge = L"Safe Bloat";
        if (app.category == AppCategory::SafeBloat && app.selectedByDefault) {
            lvl = OptimizeLevel::Balanced;
            badge = L"Bloat App";
            bloatFound++;
        } else if (app.category == AppCategory::OemSoftware) {
            lvl = OptimizeLevel::Aggressive;
            badge = app.oemVendor.empty() ? L"OEM Bloat" : (app.oemVendor + L" OEM");
            bloatFound++;
        } else if (app.category == AppCategory::XboxGaming) {
            lvl = OptimizeLevel::VeryAggressive;
            badge = L"Gaming Overlay";
        } else {
            continue;
        }

        OptimizeItem item;
        item.id = L"app:" + app.primaryId;
        item.title = L"Remove " + app.displayName;
        item.reason = app.description.empty() ? L"Pre-installed promotional or OEM app." : app.description;
        item.impactBadge = badge;
        item.category = OptimizeCategory::BloatwareApps;
        item.minLevel = lvl;
        item.actionKind = OptimizeActionKind::RemoveBloatApp;
        item.targetKey = app.primaryId;
        out.items.push_back(std::move(item));
    }
    penalty += (std::min)(static_cast<int>(bloatFound) * 2, 16);

    // 7. Privacy, Ads, AI & Windows Tweaks (only supported & not-yet-applied!)
    const auto& tweakCat = GetDebloatTweakCatalog();
    int activePrivacyCount = 0;
    for (size_t i = 0; i < tweakCat.size() && i < debloatSnap.tweakStates.size(); ++i) {
        const auto& t = tweakCat[i];
        const auto& st = debloatSnap.tweakStates[i];
        if (!st.supportedOnBuild || st.currentlyApplied) continue;

        const uint8_t lvlNum = GetTweakOptimizeLevel(t.id);
        if (lvlNum == 0) continue;

        if (lvlNum <= 3) activePrivacyCount++;

        OptimizeItem item;
        item.id = L"tweak:" + t.id;
        item.title = t.label;
        item.reason = t.description;
        item.impactBadge = (t.pillar == DebloatPillar::AiAndCopilot) ? L"No AI Bloat"
                         : (t.pillar == DebloatPillar::PrivacyAndAds) ? L"Privacy"
                         : L"Speed / UI";
        item.category = OptimizeCategory::PrivacyAndTweaks;
        item.minLevel = static_cast<OptimizeLevel>(lvlNum);
        item.actionKind = OptimizeActionKind::ApplyDebloatTweak;
        item.targetKey = t.id;
        item.requiresReboot = t.requiresReboot;
        out.items.push_back(std::move(item));
    }
    penalty += (std::min)(activePrivacyCount * 2, 18);

    out.healthScore = std::clamp(100 - penalty, 18, 100);
    return out;
}

OptimizeLevelSummary AutoOptimizerEngine::SummarizeLevel(const OptimizeScanResult& scan, OptimizeLevel level) {
    OptimizeLevelSummary s;
    s.level = level;
    for (const auto& item : scan.items) {
        if (static_cast<uint8_t>(item.minLevel) > static_cast<uint8_t>(level)) continue;
        s.totalItems++;
        s.estimatedDiskBytes += item.estimatedBytes;
        if (item.requiresReboot) s.anyRebootRequired = true;

        switch (item.category) {
            case OptimizeCategory::BloatwareApps:    s.bloatAppsCount++; break;
            case OptimizeCategory::PrivacyAndTweaks: s.tweaksCount++; break;
            case OptimizeCategory::StartupAndTasks:  s.startupTasksServicesCount++; break;
            case OptimizeCategory::HardwareAndPower: s.hardwareFixesCount++; break;
            default: break;
        }
    }
    return s;
}

OptimizeRunResult AutoOptimizerEngine::ExecuteItems(
    const std::vector<OptimizeItem>& selectedItems,
    const OptimizeScanResult& beforeScan,
    RemediationEngine& remediation,
    bool createRestorePoint,
    OptimizeProgressCallback onProgress,
    OptimizeCancelCheck isCancelled)
{
    OptimizeRunResult res;
    res.scoreBefore = beforeScan.healthScore;

    // Split selected items into Debloat batch (atomic single snapshot!) vs RemediationEngine actions
    DebloatPlan debloatPlan;
    debloatPlan.createRestorePoint = false; // we handle restore point once at the top
    debloatPlan.forceRemoveEdge = false;    // NEVER force-remove Edge in Auto Optimize

    std::vector<OptimizeItem> directItems;
    for (const auto& item : selectedItems) {
        if (item.actionKind == OptimizeActionKind::ApplyDebloatTweak) {
            debloatPlan.tweakIdsToApply.push_back(item.targetKey);
        } else if (item.actionKind == OptimizeActionKind::RemoveBloatApp) {
            if (!IsProtectedEssentialApp(item.targetKey)) {
                debloatPlan.appIdsToRemove.push_back(item.targetKey);
            }
        } else {
            directItems.push_back(item);
        }
    }

    const bool hasDebloat = !debloatPlan.tweakIdsToApply.empty() || !debloatPlan.appIdsToRemove.empty();
    uint32_t totalSteps = static_cast<uint32_t>(
        (createRestorePoint ? 1 : 0) +
        directItems.size() +
        debloatPlan.tweakIdsToApply.size() +
        debloatPlan.appIdsToRemove.size() +
        (hasDebloat ? 1 : 0));
    if (totalSteps == 0) totalSteps = 1;

    uint32_t step = 0;
    auto report = [&](const std::wstring& msg) {
        step++;
        if (onProgress) onProgress(OptimizeProgress{ step, totalSteps, msg });
    };
    auto checkCancel = [&]() -> bool {
        if (isCancelled && isCancelled()) {
            res.cancelled = true;
            res.logs.push_back(L"Optimization cancelled by user.");
            return true;
        }
        return false;
    };

    MEMORYSTATUSEX memBefore{};
    memBefore.dwLength = sizeof(memBefore);
    GlobalMemoryStatusEx(&memBefore);

    // 1. Optional System Restore Point
    if (createRestorePoint) {
        if (checkCancel()) return res;
        report(L"Creating Windows System Restore Point...");
        auto rp = remediation.ApplyFix(FixActionType::CreateRestorePoint, 0, L"Argus Auto Optimize");
        res.restorePointCreated = rp.success;
        res.logs.push_back(L"[SAFETY] " + rp.message);
    }

    // 2. Execute RemediationEngine items (junk, DNS, standby RAM, Hz, drives, CPU boost, NTFS 8.3, startup, tasks, services, power)
    for (const auto& item : directItems) {
        if (checkCancel()) return res;
        report(item.title + L"...");

        FixActionType fat = FixActionType::CleanJunkLocation;
        switch (item.actionKind) {
            case OptimizeActionKind::CleanJunk:            fat = FixActionType::CleanJunkLocation; break;
            case OptimizeActionKind::FlushDns:             fat = FixActionType::FlushDnsCache; break;
            case OptimizeActionKind::PurgeStandbyRam:      fat = FixActionType::PurgeStandbyList; break;
            case OptimizeActionKind::FixDisplayHz:         fat = FixActionType::FixDisplayRefreshRate; break;
            case OptimizeActionKind::DisconnectStaleDrive: fat = FixActionType::DisconnectNetworkDrive; break;
            case OptimizeActionKind::RestoreCpuBoost:      fat = FixActionType::RestoreCpuBoostAndMaxState; break;
            case OptimizeActionKind::DisableNtfs83:        fat = FixActionType::DisableNtfs8dot3; break;
            case OptimizeActionKind::TrimProcessRam:       fat = FixActionType::TrimWorkingSet; break;
            case OptimizeActionKind::EcoQoSProcess:        fat = FixActionType::EnableEcoQoS; break;
            case OptimizeActionKind::DisableStartupApp:    fat = FixActionType::DisableStartupItem; break;
            case OptimizeActionKind::DisableScheduledTask: fat = FixActionType::DisableScheduledTask; break;
            case OptimizeActionKind::SetServiceManual:     fat = FixActionType::SetServiceManualStart; break;
            case OptimizeActionKind::PauseService:         fat = FixActionType::PauseBackgroundService; break;
            case OptimizeActionKind::SetPowerHighPerf:     fat = FixActionType::SetPowerPlanHighPerf; break;
            case OptimizeActionKind::CapDefenderCpu:       fat = FixActionType::SetDefenderCpuCap; break;
            default: continue;
        }

        const auto fix = remediation.ApplyFix(fat, item.targetPid, item.targetKey);
        if (fix.success) {
            res.succeededCount++;
            if (item.actionKind == OptimizeActionKind::CleanJunk) {
                res.diskFreedBytes += item.estimatedBytes;
            }
            res.logs.push_back(L"[OK] " + item.title + L" — " + fix.message);
        } else {
            res.failedCount++;
            res.errors.push_back(L"[SKIP/FAIL] " + item.title + L": " + fix.message);
        }
    }

    // 3. Execute batched Debloat tweaks & bloatware app removals (with atomic pre-change registry snapshot!)
    if (hasDebloat && !checkCancel()) {
        auto dRes = DebloatEngine::ExecutePlan(
            debloatPlan,
            [&](const DebloatProgress& dp) {
                report(dp.currentAction);
            },
            isCancelled);

        res.cancelled = res.cancelled || dRes.cancelled;
        res.debloatSnapshotId = dRes.snapshotId;
        res.succeededCount += (dRes.tweaksApplied + dRes.appsRemoved);
        res.failedCount += dRes.failures;
        res.rebootRequired = res.rebootRequired || dRes.rebootRequired;
        res.explorerRestartRecommended = res.explorerRestartRecommended || dRes.explorerRestartRecommended;
        res.logs.insert(res.logs.end(), dRes.logs.begin(), dRes.logs.end());
        res.errors.insert(res.errors.end(), dRes.errors.begin(), dRes.errors.end());
    }

    MEMORYSTATUSEX memAfter{};
    memAfter.dwLength = sizeof(memAfter);
    GlobalMemoryStatusEx(&memAfter);
    if (memAfter.ullAvailPhys > memBefore.ullAvailPhys) {
        res.ramFreedBytes = static_cast<int64_t>(memAfter.ullAvailPhys - memBefore.ullAvailPhys);
    }

    // Estimate improved score (exact re-scan happens right after on UI)
    const int gain = (std::min)(static_cast<int>(res.succeededCount) * 3, 100 - res.scoreBefore);
    res.scoreAfter = std::clamp(res.scoreBefore + gain, res.scoreBefore, 100);
    return res;
}

} // namespace syspulse
