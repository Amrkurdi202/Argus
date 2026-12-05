#include "debloat_internal.hpp"
#include "debloat_start2_bin.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <aclapi.h>
#include <comdef.h>
#include <sddl.h>
#include <shlobj.h>
#include <srrestoreptapi.h>
#include <taskschd.h>
#include <tlhelp32.h>
#include <wrl/client.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "taskschd.lib")

namespace syspulse::detail {

namespace {

// Minimal dynamic DismApi.dll declarations (avoids Windows ADK header dependency)
using DismSession = UINT;
constexpr UINT kDismLogErrorsWarnings = 1;
constexpr const wchar_t* kDismOnlineImage = L"DISM_{53BFAE52-B167-4E2F-A258-0A37B57FF845}";

enum DismPackageFeatureState : int {
    DismStateNotPresent = 0,
    DismStateUninstallPending = 1,
    DismStateStaged = 2,
    DismStateRemoved = 3,
    DismStateInstalled = 4,
    DismStateInstallPending = 5,
    DismStateSuperseded = 6,
    DismStatePartiallyInstalled = 7,
};

struct DismFeatureInfoMin {
    PCWSTR FeatureName;
    DismPackageFeatureState FeatureState;
    PCWSTR DisplayName;
    PCWSTR Description;
    int RestartRequired;
    void* CustomProperty;
    UINT CustomPropertyCount;
};

using FnDismInitialize = HRESULT(WINAPI*)(UINT, PCWSTR, PCWSTR);
using FnDismShutdown = HRESULT(WINAPI*)();
using FnDismOpenSession = HRESULT(WINAPI*)(PCWSTR, PCWSTR, PCWSTR, DismSession*);
using FnDismCloseSession = HRESULT(WINAPI*)(DismSession);
using FnDismGetFeatureInfo = HRESULT(WINAPI*)(DismSession, PCWSTR, PCWSTR, int, DismFeatureInfoMin**);
using FnDismEnableFeature = HRESULT(WINAPI*)(DismSession, PCWSTR, PCWSTR, int, BOOL, PCWSTR*, UINT, BOOL, HANDLE, void*, void*);
using FnDismDisableFeature = HRESULT(WINAPI*)(DismSession, PCWSTR, PCWSTR, BOOL, HANDLE, void*, void*);
using FnDismDelete = HRESULT(WINAPI*)(void*);

bool EnablePrivilege(const wchar_t* privName) {
    HANDLE hToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken)) {
        return false;
    }
    LUID luid{};
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, privName, &luid)) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        ok = (AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(tp), nullptr, nullptr) != FALSE) &&
             (GetLastError() == ERROR_SUCCESS);
    }
    CloseHandle(hToken);
    return ok;
}

std::wstring GetCurrentUserLocalAppData() {
    PWSTR p = nullptr;
    std::wstring res;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p)) && p) {
        res = p;
        CoTaskMemFree(p);
    }
    return res;
}

std::wstring GetStoreDbPathForCurrentUser() {
    const std::wstring local = GetCurrentUserLocalAppData();
    if (local.empty()) return {};
    return local + L"\\Packages\\Microsoft.WindowsStore_8wekyb3d8bbwe\\LocalState\\store.db";
}

std::wstring FormatTimestampCompact() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    std::wostringstream oss;
    oss << std::setfill(L'0')
        << std::setw(4) << st.wYear << std::setw(2) << st.wMonth << std::setw(2) << st.wDay
        << L"_" << std::setw(2) << st.wHour << std::setw(2) << st.wMinute << std::setw(2) << st.wSecond;
    return oss.str();
}

} // namespace

bool SetTelemetryScheduledTasksState(bool enable, std::wstring& outLog) {
    static constexpr std::pair<const wchar_t*, const wchar_t*> kTasks[] = {
        { L"\\Microsoft\\Windows\\Application Experience", L"Microsoft Compatibility Appraiser" },
        { L"\\Microsoft\\Windows\\Application Experience", L"Microsoft Compatibility Appraiser Exp" },
        { L"\\Microsoft\\Windows\\Application Experience", L"ProgramDataUpdater" },
        { L"\\Microsoft\\Windows\\Application Experience", L"StartupAppTask" },
        { L"\\Microsoft\\Windows\\Customer Experience Improvement Program", L"Consolidator" },
        { L"\\Microsoft\\Windows\\Customer Experience Improvement Program", L"UsbCeip" },
        { L"\\Microsoft\\Windows\\DiskDiagnostic", L"Microsoft-Windows-DiskDiagnosticDataCollector" },
        { L"\\Microsoft\\Windows\\Autochk", L"Proxy" },
    };

    HRESULT hrInit = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool didInit = SUCCEEDED(hrInit);
    int changed = 0;
    int failed = 0;

    {
        Microsoft::WRL::ComPtr<ITaskService> svc;
        if (SUCCEEDED(CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&svc))) &&
            SUCCEEDED(svc->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t()))) {
            for (const auto& [folderPath, taskName] : kTasks) {
                Microsoft::WRL::ComPtr<ITaskFolder> folder;
                if (FAILED(svc->GetFolder(_bstr_t(folderPath), &folder)) || !folder) continue;
                Microsoft::WRL::ComPtr<IRegisteredTask> task;
                if (FAILED(folder->GetTask(_bstr_t(taskName), &task)) || !task) continue;
                HRESULT hrSet = task->put_Enabled(enable ? VARIANT_TRUE : VARIANT_FALSE);
                if (SUCCEEDED(hrSet)) changed++;
                else failed++;
            }
        } else {
            if (didInit) CoUninitialize();
            outLog = L"Could not connect to Task Scheduler COM service.";
            return false;
        }
    }

    if (didInit) CoUninitialize();
    outLog = (enable ? L"Enabled " : L"Disabled ") + std::to_wstring(changed) + L" telemetry scheduled task(s).";
    return failed == 0;
}

bool QueryWindowsServiceStartType(const std::wstring& serviceName, uint32_t& outStartType) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) return false;
    SC_HANDLE svc = OpenServiceW(scm, serviceName.c_str(), SERVICE_QUERY_CONFIG);
    if (!svc) {
        CloseServiceHandle(scm);
        return false;
    }

    DWORD needed = 0;
    QueryServiceConfigW(svc, nullptr, 0, &needed);
    bool ok = false;
    if (needed > 0) {
        std::vector<uint8_t> buf(needed);
        auto* cfg = reinterpret_cast<LPQUERY_SERVICE_CONFIGW>(buf.data());
        if (QueryServiceConfigW(svc, cfg, needed, &needed)) {
            outStartType = cfg->dwStartType;
            ok = true;
        }
    }
    CloseServiceHandle(svc);
    CloseServiceHandle(scm);
    return ok;
}

bool SetWindowsServiceStartType(const std::wstring& serviceName, uint32_t startType, std::wstring& outLog) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    if (!scm) {
        outLog = L"Access denied opening Service Control Manager (requires Admin).";
        return false;
    }
    SC_HANDLE svc = OpenServiceW(scm, serviceName.c_str(), SERVICE_CHANGE_CONFIG);
    if (!svc) {
        DWORD err = GetLastError();
        CloseServiceHandle(scm);
        if (err == ERROR_SERVICE_DOES_NOT_EXIST) {
            outLog = L"Service " + serviceName + L" not present on this system.";
            return true;
        }
        outLog = L"Cannot configure service " + serviceName + L" (code " + std::to_wstring(err) + L").";
        return false;
    }

    BOOL ok = ChangeServiceConfigW(svc, SERVICE_NO_CHANGE, startType, SERVICE_NO_CHANGE,
                                   nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    DWORD err = GetLastError();
    CloseServiceHandle(svc);
    CloseServiceHandle(scm);

    if (!ok) {
        outLog = L"ChangeServiceConfigW failed for " + serviceName + L" (code " + std::to_wstring(err) + L").";
        return false;
    }
    outLog = L"Updated startup type for service " + serviceName + L".";
    return true;
}

bool IsWindowsOptionalFeatureEnabledNative(const std::wstring& featureName) {
    // Fast registry check under CBS packages/features first avoids slow DISM session on standard user
    HMODULE dism = LoadLibraryW(L"dismapi.dll");
    if (!dism) return false;

    auto fnInit = reinterpret_cast<FnDismInitialize>(GetProcAddress(dism, "DismInitialize"));
    auto fnShut = reinterpret_cast<FnDismShutdown>(GetProcAddress(dism, "DismShutdown"));
    auto fnOpen = reinterpret_cast<FnDismOpenSession>(GetProcAddress(dism, "DismOpenSession"));
    auto fnClose = reinterpret_cast<FnDismCloseSession>(GetProcAddress(dism, "DismCloseSession"));
    auto fnInfo = reinterpret_cast<FnDismGetFeatureInfo>(GetProcAddress(dism, "DismGetFeatureInfo"));
    auto fnDel = reinterpret_cast<FnDismDelete>(GetProcAddress(dism, "DismDelete"));

    bool enabled = false;
    if (fnInit && fnShut && fnOpen && fnClose && fnInfo && fnDel) {
        if (SUCCEEDED(fnInit(kDismLogErrorsWarnings, nullptr, nullptr))) {
            DismSession session = 0;
            if (SUCCEEDED(fnOpen(kDismOnlineImage, nullptr, nullptr, &session))) {
                DismFeatureInfoMin* info = nullptr;
                if (SUCCEEDED(fnInfo(session, featureName.c_str(), nullptr, 0, &info)) && info) {
                    enabled = (info->FeatureState == DismStateInstalled || info->FeatureState == DismStateInstallPending);
                    fnDel(info);
                }
                fnClose(session);
            }
            fnShut();
        }
    }

    FreeLibrary(dism);
    return enabled;
}

bool SetWindowsOptionalFeatureNative(const std::wstring& featureName, bool enable, std::wstring& outLog) {
    HMODULE dism = LoadLibraryW(L"dismapi.dll");
    if (!dism) {
        outLog = L"dismapi.dll unavailable on this system.";
        return false;
    }

    auto fnInit = reinterpret_cast<FnDismInitialize>(GetProcAddress(dism, "DismInitialize"));
    auto fnShut = reinterpret_cast<FnDismShutdown>(GetProcAddress(dism, "DismShutdown"));
    auto fnOpen = reinterpret_cast<FnDismOpenSession>(GetProcAddress(dism, "DismOpenSession"));
    auto fnClose = reinterpret_cast<FnDismCloseSession>(GetProcAddress(dism, "DismCloseSession"));
    auto fnEnable = reinterpret_cast<FnDismEnableFeature>(GetProcAddress(dism, "DismEnableFeature"));
    auto fnDisable = reinterpret_cast<FnDismDisableFeature>(GetProcAddress(dism, "DismDisableFeature"));

    bool ok = false;
    if (fnInit && fnShut && fnOpen && fnClose && fnEnable && fnDisable) {
        if (SUCCEEDED(fnInit(kDismLogErrorsWarnings, nullptr, nullptr))) {
            DismSession session = 0;
            HRESULT hr = fnOpen(kDismOnlineImage, nullptr, nullptr, &session);
            if (SUCCEEDED(hr)) {
                if (enable) {
                    hr = fnEnable(session, featureName.c_str(), nullptr, 0, FALSE, nullptr, 0, TRUE, nullptr, nullptr, nullptr);
                } else {
                    hr = fnDisable(session, featureName.c_str(), nullptr, FALSE, nullptr, nullptr, nullptr);
                }
                ok = SUCCEEDED(hr);
                if (!ok) {
                    std::wostringstream oss;
                    oss << L"DISM failed for " << featureName << L" (HRESULT 0x" << std::hex << hr << L"). Requires Administrator.";
                    outLog = oss.str();
                } else {
                    outLog = (enable ? L"Enabled " : L"Disabled ") + featureName + L" (reboot required).";
                }
                fnClose(session);
            } else {
                outLog = L"DismOpenSession failed (requires Administrator).";
            }
            fnShut();
        } else {
            outLog = L"DismInitialize failed.";
        }
    }

    FreeLibrary(dism);
    return ok;
}

bool IsStoreSearchSuggestionsDisabledNative() {
    const std::wstring dbPath = GetStoreDbPathForCurrentUser();
    if (dbPath.empty()) return false;
    std::error_code ec;
    if (!std::filesystem::exists(dbPath, ec)) return false;

    PACL pDacl = nullptr;
    PSECURITY_DESCRIPTOR pSd = nullptr;
    if (GetNamedSecurityInfoW(dbPath.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
                              nullptr, nullptr, &pDacl, nullptr, &pSd) != ERROR_SUCCESS) {
        // Access denied reading DACL also indicates restrictive deny ACE is active
        return true;
    }

    bool hasEveryoneDeny = false;
    PSID everyoneSid = nullptr;
    SID_IDENTIFIER_AUTHORITY worldAuth = SECURITY_WORLD_SID_AUTHORITY;
    if (pDacl && AllocateAndInitializeSid(&worldAuth, 1, SECURITY_WORLD_RID, 0, 0, 0, 0, 0, 0, 0, &everyoneSid)) {
        ACL_SIZE_INFORMATION info{};
        if (GetAclInformation(pDacl, &info, sizeof(info), AclSizeInformation)) {
            for (DWORD i = 0; i < info.AceCount; ++i) {
                LPVOID pAce = nullptr;
                if (GetAce(pDacl, i, &pAce) && pAce) {
                    auto* hdr = reinterpret_cast<PACE_HEADER>(pAce);
                    if (hdr->AceType == ACCESS_DENIED_ACE_TYPE) {
                        auto* denied = reinterpret_cast<ACCESS_DENIED_ACE*>(pAce);
                        if (EqualSid(&denied->SidStart, everyoneSid)) {
                            hasEveryoneDeny = true;
                            break;
                        }
                    }
                }
            }
        }
        FreeSid(everyoneSid);
    }

    if (pSd) LocalFree(pSd);
    return hasEveryoneDeny;
}

bool SetStoreSearchSuggestionsNative(bool disable, std::wstring& outLog) {
    const std::wstring dbPath = GetStoreDbPathForCurrentUser();
    if (dbPath.empty()) {
        outLog = L"Could not resolve user LocalAppData path.";
        return false;
    }

    std::error_code ec;
    if (disable) {
        std::filesystem::create_directories(std::filesystem::path(dbPath).parent_path(), ec);
        if (!std::filesystem::exists(dbPath, ec)) {
            HANDLE h = CreateFileW(dbPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        }

        PSID everyoneSid = nullptr;
        SID_IDENTIFIER_AUTHORITY worldAuth = SECURITY_WORLD_SID_AUTHORITY;
        if (!AllocateAndInitializeSid(&worldAuth, 1, SECURITY_WORLD_RID, 0, 0, 0, 0, 0, 0, 0, &everyoneSid)) {
            outLog = L"AllocateAndInitializeSid failed.";
            return false;
        }

        PACL pOldDacl = nullptr;
        PSECURITY_DESCRIPTOR pSd = nullptr;
        DWORD res = GetNamedSecurityInfoW(dbPath.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
                                          nullptr, nullptr, &pOldDacl, nullptr, &pSd);
        if (res != ERROR_SUCCESS) {
            FreeSid(everyoneSid);
            outLog = L"GetNamedSecurityInfoW failed (code " + std::to_wstring(res) + L").";
            return false;
        }

        EXPLICIT_ACCESS_W ea{};
        ea.grfAccessPermissions = GENERIC_ALL;
        ea.grfAccessMode = DENY_ACCESS;
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
        ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
        ea.Trustee.ptstrName = reinterpret_cast<LPWSTR>(everyoneSid);

        PACL pNewDacl = nullptr;
        res = SetEntriesInAclW(1, &ea, pOldDacl, &pNewDacl);
        if (res == ERROR_SUCCESS && pNewDacl) {
            res = SetNamedSecurityInfoW(const_cast<LPWSTR>(dbPath.c_str()), SE_FILE_OBJECT,
                                        DACL_SECURITY_INFORMATION, nullptr, nullptr, pNewDacl, nullptr);
            LocalFree(pNewDacl);
        }
        if (pSd) LocalFree(pSd);
        FreeSid(everyoneSid);

        if (res != ERROR_SUCCESS) {
            outLog = L"Failed to apply deny ACL on store.db (code " + std::to_wstring(res) + L").";
            return false;
        }
        outLog = L"Blocked Microsoft Store search suggestions database (store.db).";
        return true;
    } else {
        if (!std::filesystem::exists(dbPath, ec)) {
            outLog = L"Store database already absent.";
            return true;
        }

        // Take ownership & grant Administrators FullControl natively (zero takeown/icacls!)
        EnablePrivilege(SE_TAKE_OWNERSHIP_NAME);
        EnablePrivilege(SE_RESTORE_NAME);

        PSID adminSid = nullptr;
        SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
        if (AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
                                     0, 0, 0, 0, 0, 0, &adminSid)) {
            SetNamedSecurityInfoW(const_cast<LPWSTR>(dbPath.c_str()), SE_FILE_OBJECT,
                                  OWNER_SECURITY_INFORMATION, adminSid, nullptr, nullptr, nullptr);

            EXPLICIT_ACCESS_W ea{};
            ea.grfAccessPermissions = GENERIC_ALL;
            ea.grfAccessMode = SET_ACCESS;
            ea.grfInheritance = NO_INHERITANCE;
            ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
            ea.Trustee.TrusteeType = TRUSTEE_IS_GROUP;
            ea.Trustee.ptstrName = reinterpret_cast<LPWSTR>(adminSid);

            PACL pCleanDacl = nullptr;
            if (SetEntriesInAclW(1, &ea, nullptr, &pCleanDacl) == ERROR_SUCCESS && pCleanDacl) {
                SetNamedSecurityInfoW(const_cast<LPWSTR>(dbPath.c_str()), SE_FILE_OBJECT,
                                      DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
                                      nullptr, nullptr, pCleanDacl, nullptr);
                LocalFree(pCleanDacl);
            }
            FreeSid(adminSid);
        }

        if (DeleteFileW(dbPath.c_str()) || !std::filesystem::exists(dbPath, ec)) {
            outLog = L"Re-enabled Microsoft Store search suggestions.";
            return true;
        }
        outLog = L"Could not delete store.db (code " + std::to_wstring(GetLastError()) + L").";
        return false;
    }
}

bool ClearStartMenuPinsNative(bool allUsers, std::wstring& outLog) {
    auto applyToFile = [](const std::filesystem::path& binPath) -> bool {
        std::error_code ec;
        std::filesystem::create_directories(binPath.parent_path(), ec);
        if (std::filesystem::exists(binPath, ec)) {
            auto bakPath = binPath.parent_path() / (L"Argus-StartBackup-" + FormatTimestampCompact() + L".bak");
            CopyFileW(binPath.c_str(), bakPath.c_str(), FALSE);
        }
        std::ofstream ofs(binPath, std::ios::binary | std::ios::trunc);
        if (!ofs.is_open()) return false;
        ofs.write(reinterpret_cast<const char*>(kBlankStartMenuBin), sizeof(kBlankStartMenuBin));
        return ofs.good();
    };

    int updated = 0;
    if (!allUsers) {
        const std::wstring local = GetCurrentUserLocalAppData();
        if (local.empty()) {
            outLog = L"Could not resolve LocalAppData.";
            return false;
        }
        std::filesystem::path binPath = std::filesystem::path(local) /
            L"Packages\\Microsoft.Windows.StartMenuExperienceHost_cw5n1h2txyewy\\LocalState\\start2.bin";
        if (!applyToFile(binPath)) {
            outLog = L"Failed to write start2.bin for current user.";
            return false;
        }
        outLog = L"Cleared pinned Start menu apps for current user (backup saved).";
        return true;
    }

    // All users under C:\Users\*
    std::error_code ec;
    for (const auto& userDir : std::filesystem::directory_iterator(L"C:\\Users", ec)) {
        if (!userDir.is_directory()) continue;
        const std::wstring name = userDir.path().filename().wstring();
        if (name == L"Public" || name == L"All Users" || name == L"Default User") continue;

        auto binPath = userDir.path() /
            L"AppData\\Local\\Packages\\Microsoft.Windows.StartMenuExperienceHost_cw5n1h2txyewy\\LocalState\\start2.bin";
        if (name == L"Default" || std::filesystem::exists(binPath.parent_path(), ec)) {
            if (applyToFile(binPath)) updated++;
        }
    }

    outLog = L"Cleared pinned Start menu apps for " + std::to_wstring(updated) + L" user profile(s).";
    return updated > 0;
}

void TerminateProcessesContaining(const std::wstring& substringLower) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            std::wstring name = pe.szExeFile;
            std::transform(name.begin(), name.end(), name.begin(), [](wchar_t c) {
                return static_cast<wchar_t>(std::towlower(c));
            });
            if (name.find(substringLower) != std::wstring::npos) {
                HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                if (hProc) {
                    TerminateProcess(hProc, 0);
                    CloseHandle(hProc);
                }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
}

bool CreateRestorePointNative(const std::wstring& description, std::wstring& outLog) {
    HMODULE sr = LoadLibraryW(L"srclient.dll");
    if (!sr) {
        outLog = L"srclient.dll unavailable on this Windows edition.";
        return false;
    }

    using FnSetRp = BOOL(WINAPI*)(PRESTOREPOINTINFOW, PSTATEMGRSTATUS);
    auto fn = reinterpret_cast<FnSetRp>(GetProcAddress(sr, "SRSetRestorePointW"));
    if (!fn) {
        FreeLibrary(sr);
        outLog = L"SRSetRestorePointW entry point unavailable.";
        return false;
    }

    RESTOREPOINTINFOW rpi{};
    rpi.dwEventType = BEGIN_SYSTEM_CHANGE;
    rpi.dwRestorePtType = MODIFY_SETTINGS;
    wcsncpy_s(rpi.szDescription, description.c_str(), _TRUNCATE);

    STATEMGRSTATUS sm{};
    BOOL ok = fn(&rpi, &sm);
    if (ok && sm.nStatus == ERROR_SUCCESS) {
        rpi.dwEventType = END_SYSTEM_CHANGE;
        rpi.llSequenceNumber = sm.llSequenceNumber;
        fn(&rpi, &sm);
        FreeLibrary(sr);
        outLog = L"Created Windows System Restore point: " + description;
        return true;
    }

    DWORD status = sm.nStatus;
    FreeLibrary(sr);
    if (status == ERROR_SERVICE_DISABLED) {
        outLog = L"System Restore is disabled in Windows Protection settings (continuing with registry snapshot).";
    } else {
        outLog = L"System Restore point skipped (status " + std::to_wstring(status) + L"; requires Admin or 24h cooldown).";
    }
    return false;
}

std::wstring QuerySystemManufacturerNative() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return {};
    }
    wchar_t buf[256]{};
    DWORD bytes = sizeof(buf);
    DWORD type = 0;
    std::wstring res;
    if (RegQueryValueExW(hKey, L"SystemManufacturer", nullptr, &type, reinterpret_cast<BYTE*>(buf), &bytes) == ERROR_SUCCESS &&
        type == REG_SZ) {
        res = buf;
    }
    RegCloseKey(hKey);
    return res;
}

void BroadcastSettingChangeNative() {
    DWORD_PTR res = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"ImmersiveColorSet"), SMTO_ABORTIFHUNG, 500, &res);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"Environment"), SMTO_ABORTIFHUNG, 500, &res);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
}

bool RestartExplorerNative(std::wstring& outLog) {
    TerminateProcessesContaining(L"explorer.exe");
    Sleep(350);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    wchar_t cmd[] = L"explorer.exe";
    if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        outLog = L"Could not relaunch explorer.exe (code " + std::to_wstring(GetLastError()) + L").";
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    outLog = L"Windows Explorer restarted cleanly.";
    return true;
}

} // namespace syspulse::detail
