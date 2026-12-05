#include "debloat_internal.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.applicationmodel.h>
#include <windows.foundation.collections.h>
#include <windows.management.deployment.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>

#pragma comment(lib, "runtimeobject.lib")

namespace syspulse::detail {

namespace {

using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Wrappers::HString;
using Microsoft::WRL::Wrappers::HStringReference;

namespace WMD = ABI::Windows::Management::Deployment;
namespace WAM = ABI::Windows::ApplicationModel;
namespace WF  = ABI::Windows::Foundation;
namespace WFC = ABI::Windows::Foundation::Collections;

std::wstring ToLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

bool ContainsInsensitive(const std::wstring& haystack, const std::wstring& needle) {
    if (needle.empty()) return false;
    return ToLower(haystack).find(ToLower(needle)) != std::wstring::npos;
}

struct ScopedRoInit {
    bool initialized = false;
    ScopedRoInit() {
        HRESULT hr = RoInitialize(RO_INIT_MULTITHREADED);
        initialized = SUCCEEDED(hr);
    }
    ~ScopedRoInit() {
        if (initialized) RoUninitialize();
    }
};

std::wstring HStringToWString(HSTRING hs) {
    if (!hs) return {};
    UINT32 len = 0;
    const wchar_t* raw = WindowsGetStringRawBuffer(hs, &len);
    return raw ? std::wstring(raw, len) : std::wstring{};
}

HRESULT WaitForDeploymentOp(
    WF::IAsyncOperationWithProgress<WMD::DeploymentResult*, WMD::DeploymentProgress>* op,
    DWORD timeoutMs,
    std::wstring& outErrorText)
{
    if (!op) return E_POINTER;
    ComPtr<IAsyncInfo> info;
    HRESULT hr = op->QueryInterface(IID_PPV_ARGS(&info));
    if (FAILED(hr)) return hr;

    const DWORD start = GetTickCount();
    AsyncStatus status = AsyncStatus::Started;
    while (true) {
        hr = info->get_Status(&status);
        if (FAILED(hr)) return hr;
        if (status != AsyncStatus::Started) break;
        if (GetTickCount() - start > timeoutMs) {
            info->Cancel();
            outErrorText = L"Timed out waiting for Windows PackageManager.";
            return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        }
        Sleep(40);
    }

    ComPtr<WMD::IDeploymentResult> result;
    hr = op->GetResults(&result);
    if (SUCCEEDED(hr) && result) {
        HString errText;
        if (SUCCEEDED(result->get_ErrorText(errText.GetAddressOf()))) {
            outErrorText = HStringToWString(errText.Get());
        }
        HRESULT extErr = S_OK;
        if (SUCCEEDED(result->get_ExtendedErrorCode(&extErr)) && FAILED(extErr)) {
            return extErr;
        }
    }

    if (status == AsyncStatus::Error) {
        HRESULT errCode = E_FAIL;
        info->get_ErrorCode(&errCode);
        return FAILED(errCode) ? errCode : E_FAIL;
    }
    return hr;
}

std::wstring ExpandEnv(const std::wstring& in) {
    DWORD needed = ExpandEnvironmentStringsW(in.c_str(), nullptr, 0);
    if (needed == 0) return in;
    std::wstring out(needed, L'\0');
    ExpandEnvironmentStringsW(in.c_str(), out.data(), needed);
    while (!out.empty() && out.back() == L'\0') out.pop_back();
    return out;
}

bool RunProcessHiddenAndWait(std::wstring commandLine, DWORD timeoutMs, DWORD& outExitCode) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        outExitCode = GetLastError();
        return false;
    }

    DWORD waitRes = WaitForSingleObject(pi.hProcess, timeoutMs);
    if (waitRes == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        outExitCode = WAIT_TIMEOUT;
        return false;
    }

    GetExitCodeProcess(pi.hProcess, &outExitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

} // namespace

std::vector<InstalledAppxPackage> EnumerateInstalledAppxPackages() {
    std::vector<InstalledAppxPackage> result;
    ScopedRoInit ro;

    ComPtr<IInspectable> insp;
    HStringReference className(RuntimeClass_Windows_Management_Deployment_PackageManager);
    if (FAILED(RoActivateInstance(className.Get(), &insp)) || !insp) {
        return result;
    }

    ComPtr<WMD::IPackageManager> pm;
    if (FAILED(insp.As(&pm)) || !pm) return result;

    ComPtr<WFC::IIterable<WAM::Package*>> packages;
    HStringReference emptyUser(L"");
    if (FAILED(pm->FindPackagesByUserSecurityId(emptyUser.Get(), &packages)) || !packages) {
        return result;
    }

    ComPtr<WFC::IIterator<WAM::Package*>> it;
    if (FAILED(packages->First(&it)) || !it) return result;

    boolean hasCurrent = FALSE;
    while (SUCCEEDED(it->get_HasCurrent(&hasCurrent)) && hasCurrent) {
        ComPtr<WAM::IPackage> pkg;
        if (SUCCEEDED(it->get_Current(&pkg)) && pkg) {
            ComPtr<WAM::IPackageId> pkgId;
            if (SUCCEEDED(pkg->get_Id(&pkgId)) && pkgId) {
                HString hName, hFull, hFamily;
                pkgId->get_Name(hName.GetAddressOf());
                pkgId->get_FullName(hFull.GetAddressOf());
                pkgId->get_FamilyName(hFamily.GetAddressOf());

                InstalledAppxPackage item;
                item.name = HStringToWString(hName.Get());
                item.fullName = HStringToWString(hFull.Get());
                item.familyName = HStringToWString(hFamily.Get());
                result.push_back(std::move(item));
            }
        }
        boolean moved = FALSE;
        if (FAILED(it->MoveNext(&moved)) || !moved) break;
    }

    return result;
}

bool IsOneDriveInstalled() {
    const std::wstring sys64 = ExpandEnv(L"%SystemRoot%\\SysWOW64\\OneDriveSetup.exe");
    const std::wstring sys32 = ExpandEnv(L"%SystemRoot%\\System32\\OneDriveSetup.exe");
    const std::wstring localApp = ExpandEnv(L"%LOCALAPPDATA%\\Microsoft\\OneDrive\\OneDrive.exe");

    std::error_code ec;
    if (std::filesystem::exists(localApp, ec)) return true;

    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\OneDrive", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        if (std::filesystem::exists(sys64, ec) || std::filesystem::exists(sys32, ec)) {
            return true;
        }
    }
    return false;
}

bool IsEdgeInstalled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Microsoft Edge",
                      0, KEY_READ | KEY_WOW64_32KEY, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    return false;
}

bool RemoveAppxPackagesMatching(const std::vector<std::wstring>& matchIds, bool deprovisionAllUsers, std::wstring& outLog) {
    ScopedRoInit ro;

    const auto allPackages = EnumerateInstalledAppxPackages();
    std::vector<InstalledAppxPackage> matched;
    for (const auto& pkg : allPackages) {
        for (const auto& pattern : matchIds) {
            if (ContainsInsensitive(pkg.name, pattern) || ContainsInsensitive(pkg.fullName, pattern)) {
                matched.push_back(pkg);
                break;
            }
        }
    }

    if (matched.empty()) {
        outLog = L"Not installed (already clean).";
        return true;
    }

    ComPtr<IInspectable> insp;
    HStringReference className(RuntimeClass_Windows_Management_Deployment_PackageManager);
    if (FAILED(RoActivateInstance(className.Get(), &insp)) || !insp) {
        outLog = L"Failed to activate Windows PackageManager.";
        return false;
    }

    ComPtr<WMD::IPackageManager> pm;
    if (FAILED(insp.As(&pm)) || !pm) {
        outLog = L"IPackageManager unavailable.";
        return false;
    }
    ComPtr<WMD::IPackageManager8> pm8;
    (void)insp.As(&pm8);

    bool allOk = true;
    int removedCount = 0;

    for (const auto& pkg : matched) {
        HString hFull;
        hFull.Set(pkg.fullName.c_str(), static_cast<UINT32>(pkg.fullName.size()));
        ComPtr<WF::IAsyncOperationWithProgress<WMD::DeploymentResult*, WMD::DeploymentProgress>> op;
        HRESULT hr = pm->RemovePackageAsync(hFull.Get(), &op);
        std::wstring errText;
        if (SUCCEEDED(hr) && op) {
            hr = WaitForDeploymentOp(op.Get(), 90000, errText);
        }

        if (FAILED(hr) || !errText.empty()) {
            allOk = false;
            outLog += L"Remove failed for " + pkg.fullName + (errText.empty() ? L"" : L": " + errText) + L" ";
        } else {
            removedCount++;
        }

        if (deprovisionAllUsers && pm8 && !pkg.familyName.empty()) {
            HString hFam;
            hFam.Set(pkg.familyName.c_str(), static_cast<UINT32>(pkg.familyName.size()));
            ComPtr<WF::IAsyncOperationWithProgress<WMD::DeploymentResult*, WMD::DeploymentProgress>> deprovOp;
            if (SUCCEEDED(pm8->DeprovisionPackageForAllUsersAsync(hFam.Get(), &deprovOp)) && deprovOp) {
                std::wstring ignoredErr;
                (void)WaitForDeploymentOp(deprovOp.Get(), 60000, ignoredErr);
            }
        }
    }

    if (allOk && outLog.empty()) {
        outLog = L"Removed " + std::to_wstring(removedCount) + L" package(s).";
    }
    return allOk;
}

bool UninstallOneDriveNative(std::wstring& outLog) {
    TerminateProcessesContaining(L"onedrive");

    const std::wstring candidates[] = {
        ExpandEnv(L"%SystemRoot%\\SysWOW64\\OneDriveSetup.exe"),
        ExpandEnv(L"%SystemRoot%\\System32\\OneDriveSetup.exe"),
    };

    std::error_code ec;
    for (const auto& exe : candidates) {
        if (!std::filesystem::exists(exe, ec)) continue;
        DWORD exitCode = 0;
        std::wstring cmd = L"\"" + exe + L"\" /uninstall";
        if (RunProcessHiddenAndWait(cmd, 120000, exitCode)) {
            outLog = L"OneDrive uninstaller completed (exit code " + std::to_wstring(exitCode) + L").";
            return true;
        }
    }

    outLog = L"OneDriveSetup.exe not found.";
    return false;
}

bool ForceUninstallEdgeNative(std::wstring& outLog) {
    HKEY hDevKey = nullptr;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\EdgeUpdateDev", 0, nullptr,
                        REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_WOW64_32KEY, nullptr, &hDevKey, nullptr) == ERROR_SUCCESS) {
        const wchar_t empty[] = L"";
        RegSetValueExW(hDevKey, L"AllowUninstall", 0, REG_SZ, reinterpret_cast<const BYTE*>(empty), sizeof(empty));
        RegCloseKey(hDevKey);
    } else {
        outLog = L"Access denied setting EdgeUpdateDev policy (requires Administrator).";
        return false;
    }

    const std::wstring stubDir = ExpandEnv(L"%SystemRoot%\\SystemApps\\Microsoft.MicrosoftEdge_8wekyb3d8bbwe");
    const std::wstring stubExe = stubDir + L"\\MicrosoftEdge.exe";
    std::error_code ec;
    std::filesystem::create_directories(stubDir, ec);
    HANDLE hStub = CreateFileW(stubExe.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hStub != INVALID_HANDLE_VALUE) CloseHandle(hStub);

    HKEY hUninst = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Microsoft Edge",
                      0, KEY_READ | KEY_WOW64_32KEY, &hUninst) != ERROR_SUCCESS) {
        outLog = L"Microsoft Edge uninstaller registry entry not found.";
        return false;
    }

    wchar_t buf[2048]{};
    DWORD bufBytes = sizeof(buf);
    DWORD type = 0;
    LONG qRes = RegQueryValueExW(hUninst, L"UninstallString", nullptr, &type, reinterpret_cast<BYTE*>(buf), &bufBytes);
    RegCloseKey(hUninst);
    if (qRes != ERROR_SUCCESS || buf[0] == L'\0') {
        outLog = L"Microsoft Edge UninstallString is empty.";
        return false;
    }

    std::wstring cmd = std::wstring(buf) + L" --force-uninstall";
    DWORD exitCode = 0;
    if (!RunProcessHiddenAndWait(cmd, 120000, exitCode) || exitCode != 0) {
        outLog = L"Edge uninstaller failed (exit code " + std::to_wstring(exitCode) + L").";
        return false;
    }

    const std::wstring cleanupPaths[] = {
        ExpandEnv(L"%ProgramData%\\Microsoft\\Windows\\Start Menu\\Programs\\Microsoft Edge.lnk"),
        ExpandEnv(L"%APPDATA%\\Microsoft\\Internet Explorer\\Quick Launch\\Microsoft Edge.lnk"),
        ExpandEnv(L"%APPDATA%\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar\\Microsoft Edge.lnk"),
        ExpandEnv(L"%PUBLIC%\\Desktop\\Microsoft Edge.lnk"),
        ExpandEnv(L"%USERPROFILE%\\Desktop\\Microsoft Edge.lnk"),
        stubDir,
    };
    for (const auto& p : cleanupPaths) {
        std::filesystem::remove_all(p, ec);
    }

    const std::pair<const wchar_t*, const wchar_t*> autostartEntries[] = {
        { L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"MicrosoftEdgeAutoLaunch_A9F6DCE4ABADF4F51CF45CD7129E3C6C" },
        { L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Microsoft Edge Update" },
        { L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run", L"MicrosoftEdgeAutoLaunch_A9F6DCE4ABADF4F51CF45CD7129E3C6C" },
        { L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run", L"Microsoft Edge Update" },
    };
    for (const auto& [subKey, valName] : autostartEntries) {
        HKEY hk = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey, 0, KEY_SET_VALUE, &hk) == ERROR_SUCCESS) {
            RegDeleteValueW(hk, valName);
            RegCloseKey(hk);
        }
    }

    outLog = L"Microsoft Edge forcefully uninstalled and shortcuts cleaned.";
    return true;
}

} // namespace syspulse::detail
