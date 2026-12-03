#include "syspulse/remediation.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Psapi.h>
#include <powrprof.h>
#include <srrestoreptapi.h>
#include <winnetwk.h>
#include <taskschd.h>
#include <comdef.h>
#include <wrl/client.h>
#include <winternl.h>

#include <algorithm>
#include <chrono>
#include <cwctype>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <unordered_set>

namespace syspulse {

namespace {

using FnNtSuspendProcess = NTSTATUS(NTAPI*)(HANDLE);
using FnNtResumeProcess = NTSTATUS(NTAPI*)(HANDLE);
using FnNtSetSystemInformation = NTSTATUS(NTAPI*)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG);
using FnNtSetInformationProcess = NTSTATUS(NTAPI*)(HANDLE, ULONG, PVOID, ULONG);

constexpr SYSTEM_INFORMATION_CLASS kSysMemoryListInfo = static_cast<SYSTEM_INFORMATION_CLASS>(80);
constexpr ULONG kMemoryPurgeStandbyList = 4;
constexpr ULONG kProcessIoPriority = 33;
constexpr ULONG kIoPriorityVeryLow = 0;
constexpr ULONG kIoPriorityNormal = 2;

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

uint64_t NowEpochSec() {
    using namespace std::chrono;
    return static_cast<uint64_t>(duration_cast<seconds>(system_clock::now().time_since_epoch()).count());
}

bool EnablePrivilege(const wchar_t* privName) {
    HANDLE hToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken)) {
        return false;
    }
    TOKEN_PRIVILEGES tp{};
    LUID luid{};
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, privName, &luid)) {
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        ok = (AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(tp), nullptr, nullptr) != FALSE) &&
             (GetLastError() == ERROR_SUCCESS);
    }
    CloseHandle(hToken);
    return ok;
}

} // namespace

RemediationEngine::RemediationEngine(const CpuTopologyInfo& topology)
    : m_topology(topology) {
    LoadAuditJournal();
}

std::wstring RemediationEngine::GetJournalPath() {
    wchar_t buf[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    std::filesystem::path dir = (n > 0 && n < MAX_PATH) ? std::filesystem::path(buf) : std::filesystem::temp_directory_path();
    dir /= L"SysPulse";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return (dir / L"audit_log.tsv").wstring();
}

void RemediationEngine::LoadAuditJournal() {
    std::wifstream in(GetJournalPath());
    if (!in.is_open()) return;
    std::wstring line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::wstringstream ss(line);
        std::wstring cols[7];
        for (int i = 0; i < 7; ++i) std::getline(ss, cols[i], L'\t');
        FixResult r{};
        r.timestampEpochSec = std::wcstoull(cols[0].c_str(), nullptr, 10);
        r.success = (cols[1] == L"1");
        r.action = static_cast<FixActionType>(std::wcstoul(cols[2].c_str(), nullptr, 10));
        r.targetPid = static_cast<uint32_t>(std::wcstoul(cols[3].c_str(), nullptr, 10));
        r.targetName = cols[4];
        r.reversible = (cols[5] == L"1");
        r.message = cols[6];
        // Map undo action for persisted reversible entries
        switch (r.action) {
            case FixActionType::DisableStartupItem:     r.undoAction = FixActionType::EnableStartupItem; break;
            case FixActionType::EnableStartupItem:      r.undoAction = FixActionType::DisableStartupItem; break;
            case FixActionType::SetServiceManualStart:  r.undoAction = FixActionType::SetServiceAutoStart; break;
            case FixActionType::SetServiceAutoStart:    r.undoAction = FixActionType::SetServiceManualStart; break;
            case FixActionType::PauseBackgroundService: r.undoAction = FixActionType::ResumeBackgroundService; break;
            case FixActionType::ResumeBackgroundService:r.undoAction = FixActionType::PauseBackgroundService; break;
            case FixActionType::EnableEcoQoS:           r.undoAction = FixActionType::DisableEcoQoS; break;
            case FixActionType::LowerPriority:          r.undoAction = FixActionType::RestoreNormalPriority; break;
            case FixActionType::PinToEfficiencyCores:   r.undoAction = FixActionType::ClearCpuAffinity; break;
            case FixActionType::SuspendProcess:         r.undoAction = FixActionType::ResumeProcess; break;
            case FixActionType::SetPowerPlanHighPerf:
            case FixActionType::SetPowerPlanPowerSaver: r.undoAction = FixActionType::SetPowerPlanBalanced; break;
            case FixActionType::AddDefenderFolderExclusion:    r.undoAction = FixActionType::RemoveDefenderFolderExclusion; break;
            case FixActionType::RemoveDefenderFolderExclusion: r.undoAction = FixActionType::AddDefenderFolderExclusion; break;
            case FixActionType::DisableNtfs8dot3:              r.undoAction = FixActionType::EnableNtfs8dot3; break;
            case FixActionType::EnableNtfs8dot3:               r.undoAction = FixActionType::DisableNtfs8dot3; break;
            case FixActionType::DisableScheduledTask:          r.undoAction = FixActionType::EnableScheduledTask; break;
            case FixActionType::EnableScheduledTask:           r.undoAction = FixActionType::DisableScheduledTask; break;
            case FixActionType::DisableMemoryCompression:      r.undoAction = FixActionType::EnableMemoryCompression; break;
            case FixActionType::EnableMemoryCompression:       r.undoAction = FixActionType::DisableMemoryCompression; break;
            default:                                    r.reversible = false; break;
        }
        m_auditLog.push_back(std::move(r));
    }
    if (m_auditLog.size() > 200) {
        m_auditLog.erase(m_auditLog.begin(), m_auditLog.end() - 200);
    }
}

void RemediationEngine::AppendAuditJournal(const FixResult& r) {
    std::wofstream out(GetJournalPath(), std::ios::app);
    if (!out.is_open()) return;
    auto sanitize = [](std::wstring s) {
        std::replace(s.begin(), s.end(), L'\t', L' ');
        std::replace(s.begin(), s.end(), L'\n', L' ');
        std::replace(s.begin(), s.end(), L'\r', L' ');
        return s;
    };
    out << r.timestampEpochSec << L'\t'
        << (r.success ? 1 : 0) << L'\t'
        << static_cast<uint32_t>(r.action) << L'\t'
        << r.targetPid << L'\t'
        << sanitize(r.targetName) << L'\t'
        << (r.reversible ? 1 : 0) << L'\t'
        << sanitize(r.message) << L'\n';
}

bool RemediationEngine::IsRunningAsAdmin() {
    BOOL isAdmin = FALSE;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    PSID adminGroup = nullptr;
    if (AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID,
                                 DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin != FALSE;
}

void RemediationEngine::EnableDiagnosticPrivileges() {
    EnablePrivilege(SE_DEBUG_NAME);
    EnablePrivilege(SE_PROF_SINGLE_PROCESS_NAME);
    EnablePrivilege(SE_INC_BASE_PRIORITY_NAME);
}

bool RemediationEngine::IsProtectedSystemProcess(uint32_t pid, const std::wstring& name, bool* outIsCritical) {
    if (outIsCritical) *outIsCritical = false;

    if (pid == 0 || pid == 4 || pid == GetCurrentProcessId()) {
        return true;
    }

    static const std::unordered_set<std::wstring> kProtectedNames = {
        L"system", L"registry", L"memcompression", L"smss.exe", L"csrss.exe",
        L"wininit.exe", L"services.exe", L"lsass.exe", L"winlogon.exe",
        L"dwm.exe", L"fontdrvhost.exe", L"lsaiso.exe", L"secure system"
    };

    if (kProtectedNames.contains(ToLower(name))) {
        return true;
    }

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (hProc) {
        BOOL isCrit = FALSE;
        if (IsProcessCritical(hProc, &isCrit) && isCrit) {
            if (outIsCritical) *outIsCritical = true;
            CloseHandle(hProc);
            return true;
        }
        CloseHandle(hProc);
    }
    return false;
}

FixResult RemediationEngine::ApplyFix(FixActionType action, uint32_t pid, const std::wstring& processName) {
    FixResult res{};
    res.action = action;
    res.targetPid = pid;
    res.targetName = processName;
    res.timestampEpochSec = NowEpochSec();

    if (action == FixActionType::DisableMemoryCompression || action == FixActionType::EnableMemoryCompression) {
        res.risk = RiskTier::Advanced;
        res.targetName = L"Windows Memory Compression";
        const bool dis = (action == FixActionType::DisableMemoryCompression);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi{};
        std::wstring cmd = dis
            ? L"powershell.exe -NoProfile -NonInteractive -Command \"Disable-MMAgent -MemoryCompression\""
            : L"powershell.exe -NoProfile -NonInteractive -Command \"Enable-MMAgent -MemoryCompression\"";
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 8000);
            DWORD ec = 1;
            GetExitCodeProcess(pi.hProcess, &ec);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            if (ec == 0) {
                res.success = true;
                res.reversible = true;
                res.undoAction = dis ? FixActionType::EnableMemoryCompression : FixActionType::DisableMemoryCompression;
                res.message = dis
                    ? L"Disabled Windows Memory Compression (reboot required to take effect; reversible in Audit Log)."
                    : L"Re-enabled Windows Memory Compression (reboot required to take effect).";
            } else {
                res.message = L"MMAgent command failed (requires Administrator privileges).";
            }
        } else {
            res.message = L"Failed to invoke PowerShell for MMAgent.";
        }
        RecordAudit(res);
        return res;
    }

    // ==================== DEEP DIAGNOSTICS & INTEGRITY REMEDIATIONS ====================
    if (action == FixActionType::RestartExplorer) {
        res.risk = RiskTier::Safe;
        res.targetName = L"explorer.exe";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi{};
        std::wstring cmd = L"cmd.exe /c taskkill /f /im explorer.exe & start explorer.exe";
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 5000);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            res.success = true;
            res.message = L"Restarted Windows Explorer (desktop & taskbar refreshed).";
        } else {
            res.message = L"Failed to restart explorer.exe.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::KillBlockerProcess) {
        return ApplyFix(FixActionType::KillProcess, pid, processName);
    }

    if (action == FixActionType::RestoreCpuBoostAndMaxState) {
        res.risk = RiskTier::Safe;
        res.targetName = L"CPU Power & Turbo Boost";
        constexpr GUID kSub = { 0x54533251, 0x82be, 0x4824, { 0x96, 0xc1, 0x47, 0xb6, 0x0b, 0x74, 0x0d, 0x00 } };
        constexpr GUID kMax = { 0xbc5038f7, 0x23e0, 0x4960, { 0x96, 0xda, 0x33, 0xab, 0xaf, 0x59, 0x35, 0xec } };
        constexpr GUID kBst = { 0xbe337238, 0x0d82, 0x4146, { 0x96, 0x0a, 0x4f, 0x37, 0x49, 0xd4, 0x70, 0xc7 } };
        GUID* active = nullptr;
        if (PowerGetActiveScheme(nullptr, &active) == ERROR_SUCCESS && active) {
            PowerWriteACValueIndex(nullptr, active, &kSub, &kMax, 100);
            PowerWriteACValueIndex(nullptr, active, &kSub, &kBst, 2); // Aggressive Turbo Boost
            PowerSetActiveScheme(nullptr, active);
            LocalFree(active);
            res.success = true;
            res.message = L"Restored CPU Maximum Processor State to 100% and enabled Turbo Boost.";
        } else {
            res.message = L"Failed to read/update active Windows Power Scheme.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::DisableNtfs8dot3 || action == FixActionType::EnableNtfs8dot3) {
        res.risk = RiskTier::Advanced;
        res.targetName = L"NTFS 8.3 Short Names";
        const bool dis = (action == FixActionType::DisableNtfs8dot3);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi{};
        std::wstring cmd = dis ? L"fsutil.exe behavior set disable8dot3 1" : L"fsutil.exe behavior set disable8dot3 0";
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 5000);
            DWORD ec = 1;
            GetExitCodeProcess(pi.hProcess, &ec);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            if (ec == 0) {
                res.success = true;
                res.reversible = true;
                res.undoAction = dis ? FixActionType::EnableNtfs8dot3 : FixActionType::DisableNtfs8dot3;
                res.message = dis ? L"Disabled legacy NTFS 8.3 short name creation (faster high-file-count folders)."
                                  : L"Re-enabled legacy NTFS 8.3 short name creation.";
            } else {
                res.message = L"fsutil failed (requires Administrator privileges).";
            }
        } else {
            res.message = L"Failed to invoke fsutil.exe.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::DisconnectNetworkDrive) {
        res.risk = RiskTier::Safe;
        const DWORD st = WNetCancelConnection2W(processName.c_str(), CONNECT_UPDATE_PROFILE, TRUE);
        if (st == NO_ERROR) {
            res.success = true;
            res.message = L"Disconnected stale mapped network drive.";
        } else {
            res.message = L"Failed to disconnect mapped network drive.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::DisableScheduledTask || action == FixActionType::EnableScheduledTask) {
        res.risk = RiskTier::Safe;
        const bool dis = (action == FixActionType::DisableScheduledTask);
        const HRESULT hrInit = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        const bool didInit = SUCCEEDED(hrInit);
        {
            Microsoft::WRL::ComPtr<ITaskService> svc;
            Microsoft::WRL::ComPtr<ITaskFolder> root;
            Microsoft::WRL::ComPtr<IRegisteredTask> task;
            if (SUCCEEDED(CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&svc))) &&
                SUCCEEDED(svc->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t())) &&
                SUCCEEDED(svc->GetFolder(_bstr_t(L"\\"), &root)) &&
                SUCCEEDED(root->GetTask(_bstr_t(processName.c_str()), &task)) && task) {
                if (SUCCEEDED(task->put_Enabled(dis ? VARIANT_FALSE : VARIANT_TRUE))) {
                    res.success = true;
                    res.reversible = true;
                    res.undoAction = dis ? FixActionType::EnableScheduledTask : FixActionType::DisableScheduledTask;
                    res.message = dis ? L"Disabled scheduled task (reversible in Audit Log)."
                                      : L"Re-enabled scheduled task.";
                } else {
                    res.message = L"Access denied modifying scheduled task (requires Administrator).";
                }
            } else {
                res.message = L"Could not locate or open scheduled task.";
            }
        }
        if (didInit) CoUninitialize();
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::RunOnlineChkdskScan) {
        res.risk = RiskTier::Safe;
        const std::wstring drive = processName.empty() ? L"C:" : processName;
        res.targetName = drive;
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        std::wstring cmd = std::format(L"cmd.exe /k chkdsk {} /scan", drive);
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            res.success = true;
            res.message = std::format(L"Launched online non-destructive NTFS scan (chkdsk {} /scan).", drive);
        } else {
            res.message = L"Failed to launch chkdsk /scan.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::LaunchWindowsMemoryDiagnostic) {
        res.risk = RiskTier::Safe;
        res.targetName = L"Windows Memory Diagnostic";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        std::wstring cmd = L"mdsched.exe";
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            res.success = true;
            res.message = L"Launched Windows Memory Diagnostic (mdsched.exe) to schedule a full pre-boot RAM test.";
        } else {
            res.message = L"Failed to launch mdsched.exe (requires Administrator).";
        }
        RecordAudit(res);
        return res;
    }

    // ==================== PHASE 5 REMEDIATIONS ====================
    if (action == FixActionType::AddDefenderFolderExclusion || action == FixActionType::RemoveDefenderFolderExclusion) {
        res.risk = RiskTier::Caution;
        const bool add = (action == FixActionType::AddDefenderFolderExclusion);
        const std::wstring lp = ToLower(processName);
        if (add && (lp.size() <= 3 || lp == L"c:\\windows" || lp.starts_with(L"c:\\windows\\") ||
                    lp.find(L"\\downloads") != std::wstring::npos)) {
            res.message = L"Blocked by Safety Guardrail: Will not exclude drive roots, C:\\Windows, or Downloads from Antivirus.";
            RecordAudit(res);
            return res;
        }
        // Escape single quotes for PowerShell literal string
        std::wstring escaped;
        for (wchar_t ch : processName) {
            if (ch == L'\'') escaped += L"''";
            else if (ch != L'"' && ch != L'`' && ch != L'$') escaped += ch;
        }
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi{};
        std::wstring cmd = std::format(
            L"powershell.exe -NoProfile -NonInteractive -Command \"{}-MpPreference -ExclusionPath '{}'\"",
            add ? L"Add" : L"Remove", escaped);
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 8000);
            DWORD exitCode = 1;
            GetExitCodeProcess(pi.hProcess, &exitCode);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            if (exitCode == 0) {
                res.success = true;
                res.reversible = true;
                res.undoAction = add ? FixActionType::RemoveDefenderFolderExclusion : FixActionType::AddDefenderFolderExclusion;
                res.message = add ? L"Added folder to Windows Defender exclusions (reversible in Audit Log)."
                                  : L"Removed folder from Windows Defender exclusions.";
            } else {
                res.message = L"Defender exclusion command failed (requires Administrator privileges).";
            }
        } else {
            res.message = L"Failed to invoke PowerShell for Defender exclusion.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::CleanJunkLocation) {
        res.risk = RiskTier::Safe;
        auto getEnvPath = [](const wchar_t* name) -> std::wstring {
            wchar_t buf[MAX_PATH] = {};
            const DWORD n = GetEnvironmentVariableW(name, buf, MAX_PATH);
            return (n > 0 && n < MAX_PATH) ? std::wstring(buf, n) : std::wstring{};
        };
        std::wstring targetDir;
        if (processName == L"UserTemp") targetDir = getEnvPath(L"TEMP");
        else if (processName == L"WinTemp") targetDir = L"C:\\Windows\\Temp";
        else if (processName == L"WuCache") targetDir = L"C:\\Windows\\SoftwareDistribution\\Download";
        else if (processName == L"CrashDumps") targetDir = L"C:\\Windows\\Minidump";
        else if (processName == L"DxShaderCache") {
            const std::wstring la = getEnvPath(L"LOCALAPPDATA");
            if (!la.empty()) targetDir = la + L"\\D3DSCache";
        }
        if (targetDir.empty()) {
            res.message = L"Blocked by Safety Guardrail: Unknown cleanup target.";
            RecordAudit(res);
            return res;
        }
        uint64_t freedBytes = 0;
        uint32_t deletedFiles = 0;
        std::error_code ec;
        if (std::filesystem::exists(targetDir, ec)) {
            for (const auto& entry : std::filesystem::directory_iterator(targetDir, std::filesystem::directory_options::skip_permission_denied, ec)) {
                std::error_code itemEc;
                if (entry.is_regular_file(itemEc)) {
                    const uint64_t sz = entry.file_size(itemEc);
                    if (std::filesystem::remove(entry.path(), itemEc)) {
                        freedBytes += sz;
                        deletedFiles++;
                    }
                } else if (entry.is_directory(itemEc)) {
                    const auto removed = std::filesystem::remove_all(entry.path(), itemEc);
                    if (!itemEc && removed > 0) {
                        deletedFiles += static_cast<uint32_t>(removed);
                    }
                }
            }
        }
        res.success = true;
        res.message = std::format(L"Cleaned {} item(s) ({:.1f} MB freed; in-use files skipped safely).",
            deletedFiles, static_cast<double>(freedBytes) / (1024.0 * 1024.0));
        RecordAudit(res);
        return res;
    }

    // ==================== PHASE 3 SYSTEM REMEDIATIONS ====================
    if (action == FixActionType::UnblockAllNetworkWfp) {
        res.risk = RiskTier::Safe;
        res.targetName = L"WFP Network Rules";
        const uint32_t n = m_wfpBlocker.UnblockAll();
        res.success = true;
        res.message = std::format(L"Removed {} temporary WFP outbound block rule(s).", n);
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::BlockProcessNetworkWfp) {
        res.risk = RiskTier::Safe;
        std::wstring exePath;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (h) {
            DWORD len = MAX_PATH;
            wchar_t pathBuf[MAX_PATH] = {};
            if (QueryFullProcessImageNameW(h, 0, pathBuf, &len)) {
                exePath.assign(pathBuf, len);
            }
            CloseHandle(h);
        }
        res.success = m_wfpBlocker.BlockExecutable(exePath, res.message);
        res.reversible = res.success;
        res.undoAction = FixActionType::UnblockAllNetworkWfp;
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::DisableStartupItem || action == FixActionType::EnableStartupItem) {
        res.risk = RiskTier::Safe;
        const bool disable = (action == FixActionType::DisableStartupItem);
        // processName format: "HKCU|AppName" or "HKLM|AppName"
        const auto sep = processName.find(L'|');
        const bool isHklm = (sep != std::wstring::npos && processName.substr(0, sep) == L"HKLM");
        const std::wstring valName = (sep != std::wstring::npos) ? processName.substr(sep + 1) : processName;
        HKEY root = isHklm ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
        const wchar_t* srcSub = disable ? L"Software\\Microsoft\\Windows\\CurrentVersion\\Run" : L"Software\\SysPulse\\DisabledStartup";
        const wchar_t* dstSub = disable ? L"Software\\SysPulse\\DisabledStartup" : L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

        HKEY hSrc = nullptr, hDst = nullptr;
        if (RegOpenKeyExW(root, srcSub, 0, KEY_READ | KEY_WRITE, &hSrc) == ERROR_SUCCESS) {
            wchar_t data[1024] = {};
            DWORD dataSize = sizeof(data);
            DWORD type = 0;
            if (RegQueryValueExW(hSrc, valName.c_str(), nullptr, &type, reinterpret_cast<LPBYTE>(data), &dataSize) == ERROR_SUCCESS) {
                if (RegCreateKeyExW(root, dstSub, 0, nullptr, 0, KEY_WRITE, nullptr, &hDst, nullptr) == ERROR_SUCCESS) {
                    if (RegSetValueExW(hDst, valName.c_str(), 0, type, reinterpret_cast<const BYTE*>(data), dataSize) == ERROR_SUCCESS) {
                        RegDeleteValueW(hSrc, valName.c_str());
                        res.success = true;
                        res.reversible = true;
                        res.undoAction = disable ? FixActionType::EnableStartupItem : FixActionType::DisableStartupItem;
                        res.message = disable ? L"Disabled startup entry (safely backed up for one-click undo)."
                                              : L"Re-enabled startup entry.";
                    } else {
                        res.message = L"Failed to write startup entry to backup/target key.";
                    }
                    RegCloseKey(hDst);
                } else {
                    res.message = L"Access denied opening target registry key (HKLM requires Admin).";
                }
            } else {
                res.message = L"Startup entry no longer exists in source registry key.";
            }
            RegCloseKey(hSrc);
        } else {
            res.message = L"Access denied opening startup registry key (HKLM requires Admin).";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::SetServiceManualStart || action == FixActionType::SetServiceAutoStart) {
        res.risk = RiskTier::Safe;
        const bool toManual = (action == FixActionType::SetServiceManualStart);
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm) {
            res.message = L"Access denied opening Service Control Manager (requires Admin).";
            RecordAudit(res);
            return res;
        }
        SC_HANDLE svc = OpenServiceW(scm, processName.c_str(), SERVICE_CHANGE_CONFIG);
        if (!svc) {
            CloseServiceHandle(scm);
            res.message = L"Access denied opening service for config change (requires Admin).";
            RecordAudit(res);
            return res;
        }
        if (ChangeServiceConfigW(svc, SERVICE_NO_CHANGE,
                                 toManual ? SERVICE_DEMAND_START : SERVICE_AUTO_START,
                                 SERVICE_NO_CHANGE, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr)) {
            res.success = true;
            res.reversible = true;
            res.undoAction = toManual ? FixActionType::SetServiceAutoStart : FixActionType::SetServiceManualStart;
            res.message = toManual ? L"Changed service startup type to Manual (Demand Start)."
                                   : L"Restored service startup type to Automatic.";
        } else {
            res.message = L"ChangeServiceConfigW failed.";
        }
        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::SetPowerPlanBalanced ||
        action == FixActionType::SetPowerPlanHighPerf ||
        action == FixActionType::SetPowerPlanPowerSaver) {
        res.risk = RiskTier::Safe;
        constexpr GUID kBal = { 0x381b4222, 0xf694, 0x41f0, { 0x96, 0x85, 0xff, 0x5b, 0xb2, 0x60, 0xdf, 0x2e } };
        constexpr GUID kHi  = { 0x8c5e7fda, 0xe8bf, 0x4a96, { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };
        constexpr GUID kSav = { 0xa1841308, 0x3541, 0x4fab, { 0xbc, 0x81, 0xf7, 0x15, 0x56, 0xf2, 0x0b, 0x4a } };
        const GUID* target = (action == FixActionType::SetPowerPlanHighPerf) ? &kHi
                           : (action == FixActionType::SetPowerPlanPowerSaver) ? &kSav : &kBal;
        res.targetName = (action == FixActionType::SetPowerPlanHighPerf) ? L"High Performance"
                       : (action == FixActionType::SetPowerPlanPowerSaver) ? L"Power Saver" : L"Balanced";
        if (PowerSetActiveScheme(nullptr, target) == ERROR_SUCCESS) {
            res.success = true;
            res.reversible = (action != FixActionType::SetPowerPlanBalanced);
            res.undoAction = FixActionType::SetPowerPlanBalanced;
            res.message = std::format(L"Switched active Windows Power Plan to {}.", res.targetName);
        } else {
            res.message = L"PowerSetActiveScheme failed (scheme may not exist on Modern Standby PCs).";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::CreateRestorePoint) {
        res.risk = RiskTier::Safe;
        res.targetName = L"Windows System Restore";
        HMODULE sr = LoadLibraryW(L"srclient.dll");
        using FnSetRp = BOOL(WINAPI*)(PRESTOREPOINTINFOW, PSTATEMGRSTATUS);
        auto fn = sr ? reinterpret_cast<FnSetRp>(GetProcAddress(sr, "SRSetRestorePointW")) : nullptr;
        if (!fn) {
            res.message = L"srclient.dll unavailable on this edition of Windows.";
        } else {
            RESTOREPOINTINFOW rpi{};
            rpi.dwEventType = BEGIN_SYSTEM_CHANGE;
            rpi.dwRestorePtType = MODIFY_SETTINGS;
            wcscpy_s(rpi.szDescription, L"Argus Checkpoint");
            STATEMGRSTATUS sm{};
            if (fn(&rpi, &sm) && sm.nStatus == ERROR_SUCCESS) {
                rpi.dwEventType = END_SYSTEM_CHANGE;
                rpi.llSequenceNumber = sm.llSequenceNumber;
                fn(&rpi, &sm);
                res.success = true;
                res.message = L"Created Windows System Restore Point ('Argus Checkpoint').";
            } else {
                res.message = L"Failed to create Restore Point (requires Admin + System Protection enabled on C:).";
            }
        }
        if (sr) FreeLibrary(sr);
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::FlushDnsCache) {
        res.risk = RiskTier::Safe;
        res.targetName = L"DNS Resolver Cache";
        HMODULE dnsapi = LoadLibraryW(L"dnsapi.dll");
        using FnDnsFlush = BOOL(WINAPI*)();
        auto fn = dnsapi ? reinterpret_cast<FnDnsFlush>(GetProcAddress(dnsapi, "DnsFlushResolverCache")) : nullptr;
        if (fn && fn()) {
            res.success = true;
            res.message = L"Flushed Windows DNS resolver cache.";
        } else {
            res.message = L"Failed to flush DNS resolver cache.";
        }
        if (dnsapi) FreeLibrary(dnsapi);
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::PauseBackgroundService || action == FixActionType::ResumeBackgroundService) {
        res.risk = RiskTier::Safe;
        const bool pause = (action == FixActionType::PauseBackgroundService);
        static const std::unordered_set<std::wstring> kAllowedServices = {
            L"wsearch", L"sysmain", L"dosvc", L"bits"
        };
        if (!kAllowedServices.contains(ToLower(processName))) {
            res.message = L"Blocked by Safety Guardrail: Service not in safe background allowlist.";
            RecordAudit(res);
            return res;
        }
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm) {
            res.message = L"Access denied opening Service Control Manager (requires Admin).";
            RecordAudit(res);
            return res;
        }
        SC_HANDLE svc = OpenServiceW(scm, processName.c_str(), SERVICE_STOP | SERVICE_START | SERVICE_QUERY_STATUS);
        if (!svc) {
            CloseServiceHandle(scm);
            res.message = L"Failed to open service (requires Admin).";
            RecordAudit(res);
            return res;
        }
        if (pause) {
            SERVICE_STATUS st{};
            if (ControlService(svc, SERVICE_CONTROL_STOP, &st) || GetLastError() == ERROR_SERVICE_NOT_ACTIVE) {
                res.success = true;
                res.reversible = true;
                res.undoAction = FixActionType::ResumeBackgroundService;
                res.message = L"Stopped background service.";
            } else {
                res.message = L"Failed to stop service.";
            }
        } else {
            if (StartServiceW(svc, 0, nullptr) || GetLastError() == ERROR_SERVICE_ALREADY_RUNNING) {
                res.success = true;
                res.reversible = true;
                res.undoAction = FixActionType::PauseBackgroundService;
                res.message = L"Started background service.";
            } else {
                res.message = L"Failed to start service.";
            }
        }
        CloseServiceHandle(svc);
        CloseServiceHandle(scm);
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::SetDefenderCpuCap) {
        res.risk = RiskTier::Safe;
        res.targetName = L"Windows Defender";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi{};
        std::wstring cmd = L"powershell.exe -NoProfile -NonInteractive -Command \"Set-MpPreference -ScanAvgCPULoadFactor 25\"";
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 8000);
            DWORD exitCode = 1;
            GetExitCodeProcess(pi.hProcess, &exitCode);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            if (exitCode == 0) {
                res.success = true;
                res.message = L"Capped Windows Defender background scan CPU load to 25%.";
            } else {
                res.message = L"Set-MpPreference failed (requires Administrator privileges).";
            }
        } else {
            res.message = L"Failed to invoke PowerShell for Set-MpPreference.";
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::FixDisplayRefreshRate) {
        res.risk = RiskTier::Safe;
        res.targetName = processName.empty() ? L"Display" : processName;
        DEVMODEW cur{};
        cur.dmSize = sizeof(cur);
        if (!EnumDisplaySettingsExW(processName.c_str(), ENUM_CURRENT_SETTINGS, &cur, 0)) {
            res.message = L"Could not query current display mode.";
            RecordAudit(res);
            return res;
        }
        DEVMODEW best = cur;
        DEVMODEW m{};
        m.dmSize = sizeof(m);
        for (DWORD idx = 0; EnumDisplaySettingsExW(processName.c_str(), idx, &m, 0); ++idx) {
            if (m.dmPelsWidth == cur.dmPelsWidth && m.dmPelsHeight == cur.dmPelsHeight &&
                m.dmBitsPerPel == cur.dmBitsPerPel && m.dmDisplayFrequency > best.dmDisplayFrequency) {
                best = m;
            }
        }
        if (best.dmDisplayFrequency == cur.dmDisplayFrequency) {
            res.success = true;
            res.message = L"Display is already running at its maximum supported refresh rate.";
        } else {
            best.dmFields = DM_DISPLAYFREQUENCY;
            if (ChangeDisplaySettingsExW(processName.c_str(), &best, nullptr, CDS_UPDATEREGISTRY, nullptr) == DISP_CHANGE_SUCCESSFUL) {
                res.success = true;
                res.message = L"Updated display to its maximum native refresh rate.";
            } else {
                res.message = L"ChangeDisplaySettingsExW failed to switch refresh rate.";
            }
        }
        RecordAudit(res);
        return res;
    }

    if (action == FixActionType::PurgeStandbyList) {
        res.risk = RiskTier::Caution;
        res.targetName = L"Windows Standby List";
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        auto fn = ntdll ? reinterpret_cast<FnNtSetSystemInformation>(GetProcAddress(ntdll, "NtSetSystemInformation")) : nullptr;
        if (!fn) {
            res.message = L"NtSetSystemInformation unavailable.";
            RecordAudit(res);
            return res;
        }
        ULONG cmd = kMemoryPurgeStandbyList;
        const NTSTATUS st = fn(kSysMemoryListInfo, &cmd, sizeof(cmd));
        if (st >= 0) {
            res.success = true;
            res.message = L"Purged Windows Standby Memory List.";
        } else {
            res.message = L"Failed to purge Standby List (requires Administrator + SeProfileSingleProcessPrivilege).";
        }
        RecordAudit(res);
        return res;
    }

    // Safety guardrail for destructive/halting actions on system processes
    const bool isHalting = (action == FixActionType::KillProcess || action == FixActionType::SuspendProcess);
    if (isHalting && IsProtectedSystemProcess(pid, processName)) {
        res.risk = RiskTier::Caution;
        res.success = false;
        res.message = L"Blocked by Safety Guardrail: Protected/Critical Windows process cannot be terminated or suspended.";
        RecordAudit(res);
        return res;
    }

    switch (action) {
        case FixActionType::KillProcess: {
            res.risk = RiskTier::Caution;
            HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process for termination (try running as Admin).";
                break;
            }
            if (TerminateProcess(h, 1)) {
                res.success = true;
                res.message = L"Process terminated.";
            } else {
                res.message = L"TerminateProcess failed.";
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::TrimWorkingSet: {
            res.risk = RiskTier::Safe;
            HANDLE h = OpenProcess(PROCESS_SET_QUOTA | PROCESS_QUERY_INFORMATION, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process to trim working set.";
                break;
            }
            if (EmptyWorkingSet(h)) {
                res.success = true;
                res.message = L"Trimmed process working set (reclaimed idle RAM).";
            } else {
                res.message = L"EmptyWorkingSet failed.";
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::EnableEcoQoS:
        case FixActionType::DisableEcoQoS: {
            res.risk = RiskTier::Safe;
            const bool enable = (action == FixActionType::EnableEcoQoS);
            HANDLE h = OpenProcess(PROCESS_SET_INFORMATION, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process for EcoQoS.";
                break;
            }
            PROCESS_POWER_THROTTLING_STATE state{};
            state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
            state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
            state.StateMask = enable ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;

            if (SetProcessInformation(h, ProcessPowerThrottling, &state, sizeof(state))) {
                SetPriorityClass(h, enable ? IDLE_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
                res.success = true;
                res.reversible = true;
                res.undoAction = enable ? FixActionType::DisableEcoQoS : FixActionType::EnableEcoQoS;
                res.message = enable ? L"Enabled Efficiency Mode (EcoQoS)." : L"Disabled Efficiency Mode (EcoQoS).";
            } else {
                res.message = L"SetProcessInformation(ProcessPowerThrottling) failed.";
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::LowerPriority:
        case FixActionType::RestoreNormalPriority: {
            res.risk = RiskTier::Safe;
            const bool lower = (action == FixActionType::LowerPriority);
            HANDLE h = OpenProcess(PROCESS_SET_INFORMATION, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process to adjust priority.";
                break;
            }
            if (SetPriorityClass(h, lower ? BELOW_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS)) {
                // Also lower/restore I/O priority via ntdll
                HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
                if (auto fn = ntdll ? reinterpret_cast<FnNtSetInformationProcess>(GetProcAddress(ntdll, "NtSetInformationProcess")) : nullptr) {
                    ULONG ioPrio = lower ? kIoPriorityVeryLow : kIoPriorityNormal;
                    fn(h, kProcessIoPriority, &ioPrio, sizeof(ioPrio));
                }
                res.success = true;
                res.reversible = true;
                res.undoAction = lower ? FixActionType::RestoreNormalPriority : FixActionType::LowerPriority;
                res.message = lower ? L"Lowered CPU & I/O priority." : L"Restored normal CPU & I/O priority.";
            } else {
                res.message = L"SetPriorityClass failed.";
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::PinToEfficiencyCores:
        case FixActionType::ClearCpuAffinity: {
            res.risk = RiskTier::Safe;
            const bool pin = (action == FixActionType::PinToEfficiencyCores);
            HANDLE h = OpenProcess(PROCESS_SET_LIMITED_INFORMATION, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process for CPU Set affinity.";
                break;
            }
            if (pin) {
                if (m_topology.eCoreCpuSetIds.empty()) {
                    res.message = L"No Efficiency Cores (E-Cores) detected on this CPU.";
                } else if (SetProcessDefaultCpuSets(h, reinterpret_cast<const ULONG*>(m_topology.eCoreCpuSetIds.data()),
                                                    static_cast<ULONG>(m_topology.eCoreCpuSetIds.size()))) {
                    res.success = true;
                    res.reversible = true;
                    res.undoAction = FixActionType::ClearCpuAffinity;
                    res.message = L"Pinned process to Efficiency Cores (E-Cores).";
                } else {
                    res.message = L"SetProcessDefaultCpuSets failed.";
                }
            } else {
                if (SetProcessDefaultCpuSets(h, nullptr, 0)) {
                    res.success = true;
                    res.reversible = true;
                    res.undoAction = FixActionType::PinToEfficiencyCores;
                    res.message = L"Cleared CPU Set affinity (all cores allowed).";
                } else {
                    res.message = L"Failed to clear CPU Set affinity.";
                }
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::SuspendProcess:
        case FixActionType::ResumeProcess: {
            res.risk = RiskTier::Caution;
            const bool suspend = (action == FixActionType::SuspendProcess);
            HANDLE h = OpenProcess(PROCESS_SUSPEND_RESUME, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process for suspend/resume.";
                break;
            }
            HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
            if (suspend) {
                auto fn = ntdll ? reinterpret_cast<FnNtSuspendProcess>(GetProcAddress(ntdll, "NtSuspendProcess")) : nullptr;
                if (fn && fn(h) >= 0) {
                    res.success = true;
                    res.reversible = true;
                    res.undoAction = FixActionType::ResumeProcess;
                    res.message = L"Process suspended.";
                } else {
                    res.message = L"NtSuspendProcess failed.";
                }
            } else {
                auto fn = ntdll ? reinterpret_cast<FnNtResumeProcess>(GetProcAddress(ntdll, "NtResumeProcess")) : nullptr;
                if (fn && fn(h) >= 0) {
                    res.success = true;
                    res.reversible = true;
                    res.undoAction = FixActionType::SuspendProcess;
                    res.message = L"Process resumed.";
                } else {
                    res.message = L"NtResumeProcess failed.";
                }
            }
            CloseHandle(h);
            break;
        }

        case FixActionType::ThrottleIoPriorityOnly: {
            res.risk = RiskTier::Safe;
            HANDLE h = OpenProcess(PROCESS_SET_INFORMATION, FALSE, pid);
            if (!h) {
                res.message = L"Access denied opening process for I/O throttling.";
                break;
            }
            HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
            auto fn = ntdll ? reinterpret_cast<FnNtSetInformationProcess>(GetProcAddress(ntdll, "NtSetInformationProcess")) : nullptr;
            ULONG ioPrio = kIoPriorityVeryLow;
            if (fn && fn(h, kProcessIoPriority, &ioPrio, sizeof(ioPrio)) >= 0) {
                res.success = true;
                res.reversible = true;
                res.undoAction = FixActionType::RestoreNormalPriority;
                res.message = L"Throttled process Disk I/O priority to Very Low.";
            } else {
                res.message = L"NtSetInformationProcess(ProcessIoPriority) failed.";
            }
            CloseHandle(h);
            break;
        }

        default:
            res.message = L"Unsupported fix action.";
            break;
    }

    RecordAudit(res);
    return res;
}

std::vector<FixResult> RemediationEngine::ApplyBatch(
    FixActionType action,
    const std::vector<std::pair<uint32_t, std::wstring>>& targets) {
    std::vector<FixResult> results;
    results.reserve(targets.size());
    for (const auto& [pid, name] : targets) {
        results.push_back(ApplyFix(action, pid, name));
    }
    return results;
}

FixResult RemediationEngine::UndoAuditEntry(size_t auditIndex) {
    FixResult orig{};
    {
        std::lock_guard lock(m_mutex);
        if (auditIndex >= m_auditLog.size()) {
            FixResult err{};
            err.message = L"Invalid audit log index.";
            return err;
        }
        orig = m_auditLog[auditIndex];
    }

    if (!orig.reversible) {
        FixResult err{};
        err.message = L"This action cannot be automatically undone.";
        return err;
    }
    return ApplyFix(orig.undoAction, orig.targetPid, orig.targetName);
}

std::vector<FixResult> RemediationEngine::GetAuditLog() const {
    std::lock_guard lock(m_mutex);
    return m_auditLog;
}

void RemediationEngine::RecordAudit(const FixResult& result) {
    {
        std::lock_guard lock(m_mutex);
        m_auditLog.push_back(result);
    }
    AppendAuditJournal(result);
}

} // namespace syspulse
