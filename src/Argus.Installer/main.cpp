#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <ShlObj.h>
#include <ShObjIdl.h>
#include <commctrl.h>
#include <shellapi.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <string>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "comctl32.lib")

namespace {

constexpr int kResPayloadZip = 201;
constexpr wchar_t kInstallDir[] = L"C:\\Program Files\\Argus";
constexpr wchar_t kAppVersion[] = L"1.0.0";

bool ExtractEmbeddedZip(const std::wstring& destZipPath) {
    HRSRC hRes = FindResourceW(nullptr, MAKEINTRESOURCEW(kResPayloadZip), RT_RCDATA);
    if (!hRes) return false;
    HGLOBAL hMem = LoadResource(nullptr, hRes);
    if (!hMem) return false;
    const DWORD size = SizeofResource(nullptr, hRes);
    const void* data = LockResource(hMem);
    if (!data || size == 0) return false;

    std::ofstream out(destZipPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
    return out.good();
}

bool RunHiddenProcess(std::wstring cmdLine) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmdLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    WaitForSingleObject(pi.hProcess, 120000);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (exitCode == 0);
}

bool CreateShortcut(const std::wstring& lnkPath, const std::wstring& targetPath,
                    const std::wstring& workDir, const std::wstring& iconPath, const std::wstring& desc) {
    IShellLinkW* psl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&psl)))) {
        return false;
    }
    psl->SetPath(targetPath.c_str());
    psl->SetWorkingDirectory(workDir.c_str());
    psl->SetIconLocation(iconPath.c_str(), 0);
    psl->SetDescription(desc.c_str());

    IPersistFile* ppf = nullptr;
    bool ok = false;
    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&ppf)))) {
        ok = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
        ppf->Release();
    }
    psl->Release();
    return ok;
}

void WriteUninstallerScript(const std::wstring& installDir) {
    const std::wstring scriptPath = installDir + L"\\Uninstall-Argus.ps1";
    std::ofstream out(scriptPath, std::ios::trunc);
    if (!out.is_open()) return;
    out << "Stop-Process -Name 'Argus' -Force -ErrorAction SilentlyContinue\n"
        << "Start-Sleep -Milliseconds 500\n"
        << "Remove-Item -LiteralPath 'C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Argus.lnk' -Force -ErrorAction SilentlyContinue\n"
        << "Remove-Item -LiteralPath \"$env:PUBLIC\\Desktop\\Argus.lnk\" -Force -ErrorAction SilentlyContinue\n"
        << "Remove-Item -Path 'HKLM:\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Argus' -Force -ErrorAction SilentlyContinue\n"
        << "Start-Process cmd.exe -WindowStyle Hidden -ArgumentList '/c timeout /t 2 /nobreak >nul & rmdir /s /q \"C:\\Program Files\\Argus\"'\n";
}

void RegisterUninstallEntry(const std::wstring& installDir, uint32_t estimatedSizeKB) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE,
                        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Argus",
                        0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) {
        return;
    }
    auto setStr = [&](const wchar_t* name, const std::wstring& val) {
        RegSetValueExW(hKey, name, 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(val.c_str()),
                       static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
    };
    auto setDword = [&](const wchar_t* name, DWORD val) {
        RegSetValueExW(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(val));
    };

    const std::wstring exePath = installDir + L"\\Argus.exe";
    const std::wstring uninstallCmd = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + installDir + L"\\Uninstall-Argus.ps1\"";

    setStr(L"DisplayName", L"Argus — System Diagnostics");
    setStr(L"DisplayVersion", kAppVersion);
    setStr(L"Publisher", L"Argus");
    setStr(L"InstallLocation", installDir);
    setStr(L"DisplayIcon", exePath);
    setStr(L"UninstallString", uninstallCmd);
    setDword(L"NoModify", 1);
    setDword(L"NoRepair", 1);
    setDword(L"EstimatedSize", estimatedSizeKB);
    RegCloseKey(hKey);
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmdLine, int) {
    const bool silent = (cmdLine && wcsstr(cmdLine, L"/S") != nullptr);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    InitCommonControls();

    if (!silent) {
        const int choice = MessageBoxW(
            nullptr,
            L"Install Argus (All-Seeing x86-64 System Diagnostics) to:\n\n"
            L"    C:\\Program Files\\Argus\n\n"
            L"This will also create Start Menu and Desktop shortcuts and register Argus in Windows Installed Apps.",
            L"Argus Setup",
            MB_YESNO | MB_ICONQUESTION);
        if (choice != IDYES) {
            CoUninitialize();
            return 0;
        }
    }

    // Stop any running Argus instance before overwriting
    RunHiddenProcess(L"taskkill.exe /f /im Argus.exe");

    std::error_code ec;
    std::filesystem::create_directories(kInstallDir, ec);

    // 1. Extract embedded ZIP to %TEMP%
    wchar_t tempDir[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tempDir);
    const std::wstring tempZip = std::wstring(tempDir) + L"ArgusSetupPayload.zip";
    if (!ExtractEmbeddedZip(tempZip)) {
        if (!silent) MessageBoxW(nullptr, L"Failed to extract embedded installer payload.", L"Argus Setup Error", MB_OK | MB_ICONERROR);
        CoUninitialize();
        return 1;
    }

    // 2. Unpack ZIP cleanly into C:\Program Files\Argus using Windows native tar.exe
    const std::wstring tarCmd = std::format(L"tar.exe -xf \"{}\" -C \"{}\"", tempZip, kInstallDir);
    bool unpacked = RunHiddenProcess(tarCmd);
    if (!unpacked) {
        // Fallback to PowerShell Expand-Archive if tar fails
        const std::wstring psCmd = std::format(
            L"powershell.exe -NoProfile -NonInteractive -Command \"Expand-Archive -Path '{}' -DestinationPath '{}' -Force\"",
            tempZip, kInstallDir);
        unpacked = RunHiddenProcess(psCmd);
    }
    DeleteFileW(tempZip.c_str());

    if (!unpacked) {
        if (!silent) MessageBoxW(nullptr, L"Failed to unpack Argus files to C:\\Program Files\\Argus.", L"Argus Setup Error", MB_OK | MB_ICONERROR);
        CoUninitialize();
        return 2;
    }

    // 3. Create Uninstaller script, Shortcuts & Add/Remove Programs entry
    WriteUninstallerScript(kInstallDir);

    const std::wstring exePath = std::wstring(kInstallDir) + L"\\Argus.exe";
    const std::wstring icoPath = std::wstring(kInstallDir) + L"\\Assets\\Argus.ico";

    CreateShortcut(
        L"C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Argus.lnk",
        exePath, kInstallDir, icoPath, L"Argus — All-Seeing x86-64 System Diagnostics");

    wchar_t publicDesktop[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_COMMON_DESKTOPDIRECTORY, nullptr, 0, publicDesktop))) {
        CreateShortcut(
            std::wstring(publicDesktop) + L"\\Argus.lnk",
            exePath, kInstallDir, icoPath, L"Argus — All-Seeing x86-64 System Diagnostics");
    }

    // Compute approximate installed size in KB
    uint64_t totalBytes = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(kInstallDir, ec)) {
        std::error_code fEc;
        if (entry.is_regular_file(fEc)) totalBytes += entry.file_size(fEc);
    }
    RegisterUninstallEntry(kInstallDir, static_cast<uint32_t>(totalBytes / 1024ULL));

    if (!silent) {
        const int launch = MessageBoxW(
            nullptr,
            L"Argus has been installed to C:\\Program Files\\Argus!\n\n"
            L"Would you like to launch Argus now?",
            L"Argus Setup Complete",
            MB_YESNO | MB_ICONINFORMATION);
        if (launch == IDYES) {
            ShellExecuteW(nullptr, L"open", exePath.c_str(), nullptr, kInstallDir, SW_SHOWNORMAL);
        }
    }

    CoUninitialize();
    return 0;
}
