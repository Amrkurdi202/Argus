#include "syspulse/startup_power_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <powrprof.h>
#include <winevt.h>
#pragma comment(lib, "version.lib")

#include <algorithm>
#include <cwctype>
#include <format>
#include <unordered_set>
#include <vector>

namespace syspulse {

namespace {

// Standard Windows Power Scheme GUIDs
// Balanced: 381b4222-f694-41f0-9685-ff5bb260df2e
constexpr GUID kBalancedGuid = { 0x381b4222, 0xf694, 0x41f0, { 0x96, 0x85, 0xff, 0x5b, 0xb2, 0x60, 0xdf, 0x2e } };
// High Performance: 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c
constexpr GUID kHighPerfGuid = { 0x8c5e7fda, 0xe8bf, 0x4a96, { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };
// Power Saver: a1841308-3541-4fab-bc81-f71556f20b4a
constexpr GUID kPowerSaverGuid = { 0xa1841308, 0x3541, 0x4fab, { 0xbc, 0x81, 0xf7, 0x15, 0x56, 0xf2, 0x0b, 0x4a } };

constexpr wchar_t kRunSubKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kDisabledSubKey[] = L"Software\\SysPulse\\DisabledStartup";

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

std::wstring ExtractExePath(const std::wstring& raw) {
    if (raw.empty()) return {};
    std::wstring s = raw;
    // Trim leading spaces
    while (!s.empty() && std::iswspace(s.front())) s.erase(s.begin());
    if (s.empty()) return {};

    std::wstring path;
    if (s.front() == L'"') {
        const auto endQ = s.find(L'"', 1);
        path = (endQ != std::wstring::npos) ? s.substr(1, endQ - 1) : s.substr(1);
    } else {
        const std::wstring low = ToLower(s);
        const auto exePos = low.find(L".exe");
        if (exePos != std::wstring::npos) {
            path = s.substr(0, exePos + 4);
        } else {
            const auto sp = s.find(L' ');
            path = (sp != std::wstring::npos) ? s.substr(0, sp) : s;
        }
    }

    if (path.find(L'%') != std::wstring::npos) {
        wchar_t expanded[1024] = {};
        if (ExpandEnvironmentStringsW(path.c_str(), expanded, 1024) > 0) {
            path = expanded;
        }
    }
    return path;
}

void QueryExeVersionStrings(const std::wstring& exePath, std::wstring& outCompany, std::wstring& outDesc) {
    if (exePath.empty()) return;
    DWORD dummy = 0;
    const DWORD sz = GetFileVersionInfoSizeW(exePath.c_str(), &dummy);
    if (sz == 0 || sz > 2 * 1024 * 1024) return;

    std::vector<uint8_t> buf(sz);
    if (!GetFileVersionInfoW(exePath.c_str(), 0, sz, buf.data())) return;

    struct LangCodePage { WORD lang; WORD codePage; };
    LangCodePage* trans = nullptr;
    UINT transLen = 0;
    WORD lang = 0x0409, cp = 0x04B0;
    if (VerQueryValueW(buf.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<LPVOID*>(&trans), &transLen) &&
        trans && transLen >= sizeof(LangCodePage)) {
        lang = trans[0].lang;
        cp = trans[0].codePage;
    }

    auto readStr = [&](const wchar_t* field) -> std::wstring {
        const std::wstring sub = std::format(L"\\StringFileInfo\\{:04x}{:04x}\\{}", lang, cp, field);
        wchar_t* val = nullptr;
        UINT len = 0;
        if (VerQueryValueW(buf.data(), sub.c_str(), reinterpret_cast<LPVOID*>(&val), &len) && val && len > 0) {
            std::wstring res(val);
            while (!res.empty() && std::iswspace(res.back())) res.pop_back();
            return res;
        }
        return {};
    };

    if (outCompany.empty()) outCompany = readStr(L"CompanyName");
    if (outDesc.empty()) outDesc = readStr(L"FileDescription");
}

uint32_t QueryLastBootDurationMs() {
    EVT_HANDLE hQuery = EvtQuery(
        nullptr,
        L"Microsoft-Windows-Diagnostics-Performance/Operational",
        L"*[System[(EventID=100)]]",
        EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!hQuery) return 0;

    uint32_t bootMs = 0;
    EVT_HANDLE ev = nullptr;
    DWORD returned = 0;
    if (EvtNext(hQuery, 1, &ev, 1000, 0, &returned) && returned == 1) {
        DWORD bufUsed = 0, propCount = 0;
        EvtRender(nullptr, ev, EvtRenderEventXml, 0, nullptr, &bufUsed, &propCount);
        if (bufUsed > 0 && bufUsed < 32768) {
            std::wstring xml(bufUsed / sizeof(wchar_t), L'\0');
            if (EvtRender(nullptr, ev, EvtRenderEventXml, bufUsed, xml.data(), &bufUsed, &propCount)) {
                const auto pos = xml.find(L"Name='BootTime'>");
                if (pos != std::wstring::npos) {
                    bootMs = static_cast<uint32_t>(std::wcstoul(xml.c_str() + pos + 16, nullptr, 10));
                }
            }
        }
        EvtClose(ev);
    }
    EvtClose(hQuery);
    return bootMs;
}

void QueryBootSlowdownCulprits(std::vector<SystemSnapshot::BootCulpritInfo>& out) {
    out.clear();
    // Event IDs 101-109 report specific apps, drivers, services, or boot phases that delayed boot
    EVT_HANDLE hQuery = EvtQuery(
        nullptr,
        L"Microsoft-Windows-Diagnostics-Performance/Operational",
        L"*[System[(EventID>=101 and EventID<=109)]]",
        EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!hQuery) return;

    auto extractData = [](const std::wstring& xml, const std::wstring& attrName) -> std::wstring {
        const std::wstring needle = L"Name='" + attrName + L"'>";
        const auto p1 = xml.find(needle);
        if (p1 == std::wstring::npos) return {};
        const auto start = p1 + needle.size();
        const auto p2 = xml.find(L"</Data>", start);
        if (p2 == std::wstring::npos) return {};
        return xml.substr(start, p2 - start);
    };

    EVT_HANDLE events[20] = {};
    DWORD returned = 0;
    if (EvtNext(hQuery, 20, events, 1500, 0, &returned)) {
        for (DWORD i = 0; i < returned; ++i) {
            DWORD bufUsed = 0, propCount = 0;
            EvtRender(nullptr, events[i], EvtRenderEventXml, 0, nullptr, &bufUsed, &propCount);
            if (bufUsed > 0 && bufUsed < 32768) {
                std::wstring xml(bufUsed / sizeof(wchar_t), L'\0');
                if (EvtRender(nullptr, events[i], EvtRenderEventXml, bufUsed, xml.data(), &bufUsed, &propCount)) {
                    uint32_t eid = 0;
                    if (auto p = xml.find(L"<EventID"); p != std::wstring::npos) {
                        if (auto gt = xml.find(L'>', p); gt != std::wstring::npos) {
                            eid = static_cast<uint32_t>(std::wcstoul(xml.c_str() + gt + 1, nullptr, 10));
                        }
                    }
                    std::wstring name = extractData(xml, L"FriendlyName");
                    if (name.empty()) name = extractData(xml, L"Name");
                    if (name.empty()) name = extractData(xml, L"FileName");
                    if (name.empty()) name = L"Windows Component";

                    std::wstring delayStr = extractData(xml, L"DegradationTime");
                    if (delayStr.empty()) delayStr = extractData(xml, L"TotalTime");
                    const uint32_t delayMs = delayStr.empty() ? 0 : static_cast<uint32_t>(std::wcstoul(delayStr.c_str(), nullptr, 10));

                    std::wstring cat = L"Boot Item";
                    if (eid == 101) cat = L"Startup App";
                    else if (eid == 102) cat = L"Driver";
                    else if (eid == 103) cat = L"Service";
                    else if (eid == 106) cat = L"Background Init";
                    else if (eid == 109) cat = L"Device Driver";

                    out.push_back({ eid, cat, name, delayMs });
                }
            }
            EvtClose(events[i]);
        }
    }
    EvtClose(hQuery);
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.delayMs > b.delayMs; });
    if (out.size() > 15) out.resize(15);
}

void EnumStartupKey(HKEY root, const wchar_t* subKey, const wchar_t* scope, bool enabled,
                    std::vector<SystemSnapshot::StartupItemInfo>& out) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(root, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) return;

    wchar_t nameBuf[256];
    wchar_t valBuf[1024];
    for (DWORD idx = 0; ; ++idx) {
        DWORD nameLen = 256;
        DWORD valSize = sizeof(valBuf);
        DWORD type = 0;
        const LSTATUS st = RegEnumValueW(hKey, idx, nameBuf, &nameLen, nullptr, &type,
                                         reinterpret_cast<LPBYTE>(valBuf), &valSize);
        if (st != ERROR_SUCCESS) break;
        if (type == REG_SZ || type == REG_EXPAND_SZ) {
            SystemSnapshot::StartupItemInfo item{};
            item.name.assign(nameBuf, nameLen);
            item.command = valBuf;
            item.scope = scope;
            item.enabled = enabled;
            StartupAndPowerCollector::ExplainItem(
                item.name, item.name, item.command, false, false,
                item.publisher, item.description, item.safetyTag, item.advice);
            out.push_back(std::move(item));
        }
    }
    RegCloseKey(hKey);
}

bool IsCoreProtectedService(const std::wstring& svcName, const std::wstring& binPath) {
    static const std::unordered_set<std::wstring> kCore = {
        L"rpcss", L"dcomlaunch", L"plugplay", L"power", L"samss", L"lsm", L"eventlog",
        L"windefend", L"mpssvc", L"bfe", L"dhcp", L"dnscache", L"nsi", L"netman",
        L"audiosrv", L"audioendpointbuilder", L"themes", L"uxsms", L"profsvc",
        L"cryptsvc", L"brokerinfrastructure", L"systemeventsbroker", L"schedule",
        L"winmgmt", L"lanmanworkstation", L"lanmanserver", L"wuauserv", L"trustedinstaller"
    };
    if (kCore.contains(ToLower(svcName))) return true;
    const std::wstring lp = ToLower(binPath);
    if (lp.find(L"\\windows\\system32\\svchost.exe") != std::wstring::npos ||
        lp.find(L"\\windows\\system32\\lsass.exe") != std::wstring::npos ||
        lp.find(L"\\windows\\system32\\services.exe") != std::wstring::npos) {
        // Allow only known safe-to-pause background svchost services
        const std::wstring ln = ToLower(svcName);
        if (ln == L"wsearch" || ln == L"sysmain" || ln == L"dosvc" || ln == L"bits" || ln == L"diagtrack") {
            return false;
        }
        return true;
    }
    return false;
}

} // namespace

SystemSnapshot::StartupAndPowerSnapshot StartupAndPowerCollector::Capture() {
    SystemSnapshot::StartupAndPowerSnapshot snap{};

    // 1. Last Boot Time & Specific Boot Slowdown Culprits (Event IDs 100-109)
    snap.lastBootDurationMs = QueryLastBootDurationMs();
    QueryBootSlowdownCulprits(snap.bootCulprits);

    // 2. Active Power Scheme & Battery
    GUID* activeGuid = nullptr;
    if (PowerGetActiveScheme(nullptr, &activeGuid) == ERROR_SUCCESS && activeGuid) {
        if (IsEqualGUID(*activeGuid, kBalancedGuid)) snap.activePowerPlan = L"Balanced";
        else if (IsEqualGUID(*activeGuid, kHighPerfGuid)) snap.activePowerPlan = L"High Performance";
        else if (IsEqualGUID(*activeGuid, kPowerSaverGuid)) snap.activePowerPlan = L"Power Saver";
        else snap.activePowerPlan = L"Custom / OEM Plan";
        LocalFree(activeGuid);
    } else {
        snap.activePowerPlan = L"Unknown";
    }

    SYSTEM_POWER_STATUS pwr{};
    if (GetSystemPowerStatus(&pwr)) {
        snap.onAcPower = (pwr.ACLineStatus != 0);
        if (pwr.BatteryFlag != 128 && pwr.BatteryLifePercent <= 100) {
            snap.batteryPercent = static_cast<int32_t>(pwr.BatteryLifePercent);
        }
    }

    // 3. Startup Apps (Active + SysPulse Disabled backups)
    EnumStartupKey(HKEY_CURRENT_USER, kRunSubKey, L"HKCU", true, snap.startupItems);
    EnumStartupKey(HKEY_LOCAL_MACHINE, kRunSubKey, L"HKLM", true, snap.startupItems);
    EnumStartupKey(HKEY_CURRENT_USER, kDisabledSubKey, L"HKCU", false, snap.startupItems);
    EnumStartupKey(HKEY_LOCAL_MACHINE, kDisabledSubKey, L"HKLM", false, snap.startupItems);

    // 4. Non-critical / Third-party Auto-start & Running Services
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (scm) {
        DWORD needed = 0, count = 0, resume = 0;
        EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL,
                              nullptr, 0, &needed, &count, &resume, nullptr);
        if (needed > 0) {
            std::vector<uint8_t> buf(needed);
            if (EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL,
                                      buf.data(), needed, &needed, &count, &resume, nullptr)) {
                const auto* entries = reinterpret_cast<const ENUM_SERVICE_STATUS_PROCESSW*>(buf.data());
                std::vector<uint8_t> cfgBuf(4096);
                for (DWORD i = 0; i < count && snap.services.size() < 45; ++i) {
                    const auto& e = entries[i];
                    SC_HANDLE hSvc = OpenServiceW(scm, e.lpServiceName, SERVICE_QUERY_CONFIG);
                    if (!hSvc) continue;
                    DWORD cfgNeeded = 0;
                    if (QueryServiceConfigW(hSvc, reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(cfgBuf.data()),
                                            static_cast<DWORD>(cfgBuf.size()), &cfgNeeded)) {
                        const auto* cfg = reinterpret_cast<const QUERY_SERVICE_CONFIGW*>(cfgBuf.data());
                        const std::wstring binPath = cfg->lpBinaryPathName ? cfg->lpBinaryPathName : L"";
                        const bool isAuto = (cfg->dwStartType == SERVICE_AUTO_START);
                        const bool isProtected = IsCoreProtectedService(e.lpServiceName, binPath);
                        if (!isProtected && (isAuto || e.ServiceStatusProcess.dwCurrentState == SERVICE_RUNNING)) {
                            SystemSnapshot::ServiceItemInfo si{};
                            si.serviceName = e.lpServiceName;
                            si.displayName = e.lpDisplayName ? e.lpDisplayName : e.lpServiceName;
                            si.state = (e.ServiceStatusProcess.dwCurrentState == SERVICE_RUNNING) ? L"Running" : L"Stopped";
                            si.startType = (cfg->dwStartType == SERVICE_AUTO_START) ? L"Auto"
                                         : (cfg->dwStartType == SERVICE_DEMAND_START) ? L"Manual"
                                         : L"Disabled";
                            si.safeToModify = true;
                            si.binaryPath = binPath;

                            // Query official Windows service description
                            DWORD descNeeded = 0;
                            std::vector<uint8_t> descBuf(2048);
                            if (QueryServiceConfig2W(hSvc, SERVICE_CONFIG_DESCRIPTION, descBuf.data(),
                                                     static_cast<DWORD>(descBuf.size()), &descNeeded)) {
                                const auto* sd = reinterpret_cast<const SERVICE_DESCRIPTIONW*>(descBuf.data());
                                if (sd->lpDescription && sd->lpDescription[0] != L'\0') {
                                    si.description = sd->lpDescription;
                                }
                            }

                            StartupAndPowerCollector::ExplainItem(
                                si.serviceName, si.displayName, binPath, true, false,
                                si.publisher, si.description, si.safetyTag, si.advice);
                            snap.services.push_back(std::move(si));
                        }
                    }
                    CloseServiceHandle(hSvc);
                }
            }
        }
        CloseServiceHandle(scm);
    }

    return snap;
}

void StartupAndPowerCollector::ExplainItem(
    const std::wstring& name,
    const std::wstring& displayName,
    const std::wstring& rawCommandOrPath,
    bool isService,
    bool isTask,
    std::wstring& inOutPublisher,
    std::wstring& inOutDescription,
    std::wstring& outSafetyTag,
    std::wstring& outAdvice) {
    const std::wstring exePath = ExtractExePath(rawCommandOrPath);
    QueryExeVersionStrings(exePath, inOutPublisher, inOutDescription);

    const std::wstring hay = ToLower(name + L" " + displayName + L" " + inOutDescription + L" " + inOutPublisher + L" " + exePath);
    auto has = [&](const wchar_t* kw) { return hay.find(kw) != std::wstring::npos; };

    if (has(L"dosvc") || has(L"delivery optimization")) {
        outSafetyTag = L"Safe";
        outAdvice = L"Shares Windows Update files over your network/internet. Safe to set to Manual — Windows Update still works normally.";
    } else if (has(L"wsearch") || has(L"windows search")) {
        outSafetyTag = L"Safe";
        outAdvice = L"Indexes files in the background for faster search. Safe to set to Manual if it causes heavy disk usage.";
    } else if (has(L"sysmain") || has(L"superfetch")) {
        outSafetyTag = L"Safe";
        outAdvice = L"Preloads frequently used apps into RAM. Safe to set to Manual on SSDs if it causes disk or RAM spikes.";
    } else if (has(L"diagtrack") || has(L"telemetry") || has(L"analytics") || has(L"insights") ||
               has(L"ceip") || has(L"customerexperience") || has(L"platformexperience") ||
               has(L"user_feed_synchronization") || has(L"hpapphelper") || has(L"hpdiags") ||
               has(L"hpsysinfo") || has(L"hpnetworkcap") || has(L"hpprintscandoctor") ||
               has(L"hptouchpoint") || has(L"dell supportassist") || has(L"asus") && has(L"telemetry")) {
        outSafetyTag = L"Safe";
        outAdvice = L"Vendor telemetry, diagnostics, or OEM helper bloat. Safe to disable/set to Manual — won't affect Windows stability or hardware.";
    } else if (has(L"autoupdate") || has(L"updater") || has(L"googleupdate") || has(L"edgeupdate") ||
               has(L"zoomupdate") || has(L"opera") && has(L"update") || has(L"adobe") && has(L"update") ||
               has(L"armsvc") || has(L"update") && isTask) {
        outSafetyTag = L"Safe";
        outAdvice = L"Background auto-updater. Safe to disable — the app still works normally and you can update it manually anytime.";
    } else if (has(L"defender") || has(L"securityhealth") || has(L"antivirus") || has(L"forti") ||
               has(L"crowdstrike") || has(L"sentinel") || has(L"kaspersky") || has(L"bitdefender") ||
               has(L"eset") || has(L"malwarebytes") || has(L"avast") || has(L"vpn") ||
               has(L"wireguard") || has(L"openvpn") || has(L"tailscale") || has(L"nord")) {
        outSafetyTag = L"Keep";
        outAdvice = L"Security, antivirus, or VPN protection component. Recommended to keep enabled unless you intentionally stopped using this product.";
    } else if (has(L"rtkaud") || has(L"realtek") || has(L"nahimic") || has(L"dolby") ||
               has(L"waves") || has(L"conexant") || has(L"audio") && (has(L"service") || has(L"universal"))) {
        outSafetyTag = L"Keep";
        outAdvice = L"Audio driver companion (headphone jack detection, equalizer, mic controls). Recommended to keep enabled unless audio is glitching.";
    } else if (has(L"vmms") || has(L"vmcompute") || has(L"hyper-v") || has(L"docker") ||
               has(L"wsl") || has(L"vmware") || has(L"vbox") || has(L"virtualbox")) {
        outSafetyTag = L"Caution";
        outAdvice = L"Virtualization / container engine (Hyper-V, WSL2, Docker, or VMs). Keep if you run VMs/Docker; safe to set to Manual otherwise.";
    } else if (has(L"cplspcon") || has(L"cphs") || has(L"hdcp") || has(L"heci") ||
               has(L"jhi_service") || has(L"dynamic application loader") || has(L"igcc") ||
               has(L"igfx") || has(L"nvdisplay") || has(L"nvcontainer") || has(L"amd external")) {
        outSafetyTag = L"Caution";
        outAdvice = L"GPU or Intel/AMD chipset helper (display control panel, DRM/HDCP video playback like Netflix 4K). Keep if you use its control panel or DRM streaming.";
    } else if (has(L"print") || has(L"xerox") || has(L"epson") || has(L"canon") || has(L"brother") || has(L"spooler")) {
        outSafetyTag = L"Caution";
        outAdvice = L"Printer helper or configuration utility. Safe to disable if you rarely print or no longer use this printer.";
    } else if (has(L"sql") || has(L"postgres") || has(L"mysql") || has(L"mongodb") || has(L"redis") ||
               has(L"apache") || has(L"nginx") || has(L"sshd")) {
        outSafetyTag = L"Caution";
        outAdvice = L"Developer database or local server service. Safe to set to Manual so it only runs when you need it for coding.";
    } else if (!isService && !isTask) {
        outSafetyTag = L"Safe";
        outAdvice = L"Optional startup app. Safe to disable — your PC will boot faster, and the app still works normally when you open it manually.";
    } else if (isTask) {
        outSafetyTag = L"Safe";
        outAdvice = L"Third-party background scheduled task. Usually safe to disable if you don't need automatic background checks (100% reversible).";
    } else {
        outSafetyTag = L"Caution";
        outAdvice = L"Optional third-party background service. Setting to Manual lets Windows start it on demand when its app needs it (100% reversible).";
    }

    if (inOutDescription.empty()) {
        if (isService) inOutDescription = L"No official Windows description provided by this service.";
        else if (isTask) inOutDescription = L"No official description provided by this scheduled task.";
        else inOutDescription = L"Startup application entry.";
    }
    if (inOutPublisher.empty()) {
        inOutPublisher = L"Unknown / Not signed in version info";
    }
}

} // namespace syspulse
