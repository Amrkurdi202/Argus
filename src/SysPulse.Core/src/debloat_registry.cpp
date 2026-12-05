#include "syspulse/debloat_engine.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>

#pragma comment(lib, "shell32.lib")

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace syspulse {

namespace {

HKEY ToHKey(RegHive hive) {
    switch (hive) {
        case RegHive::HKCU: return HKEY_CURRENT_USER;
        case RegHive::HKLM: return HKEY_LOCAL_MACHINE;
        case RegHive::HKCR: return HKEY_CLASSES_ROOT;
        case RegHive::HKU:  return HKEY_USERS;
    }
    return HKEY_CURRENT_USER;
}

std::wstring HiveToString(RegHive hive) {
    switch (hive) {
        case RegHive::HKCU: return L"HKCU";
        case RegHive::HKLM: return L"HKLM";
        case RegHive::HKCR: return L"HKCR";
        case RegHive::HKU:  return L"HKU";
    }
    return L"HKCU";
}

RegHive StringToHive(const std::wstring& s) {
    if (s == L"HKLM") return RegHive::HKLM;
    if (s == L"HKCR") return RegHive::HKCR;
    if (s == L"HKU")  return RegHive::HKU;
    return RegHive::HKCU;
}

std::wstring BytesToHex(const std::vector<uint8_t>& bytes) {
    static constexpr wchar_t kHex[] = L"0123456789ABCDEF";
    std::wstring out;
    out.reserve(bytes.size() * 2);
    for (uint8_t b : bytes) {
        out.push_back(kHex[(b >> 4) & 0xF]);
        out.push_back(kHex[b & 0xF]);
    }
    return out;
}

std::vector<uint8_t> HexToBytes(const std::wstring& hex) {
    std::vector<uint8_t> out;
    if (hex.size() < 2) return out;
    out.reserve(hex.size() / 2);
    auto nib = [](wchar_t c) -> int {
        if (c >= L'0' && c <= L'9') return c - L'0';
        if (c >= L'A' && c <= L'F') return 10 + (c - L'A');
        if (c >= L'a' && c <= L'f') return 10 + (c - L'a');
        return 0;
    };
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        out.push_back(static_cast<uint8_t>((nib(hex[i]) << 4) | nib(hex[i + 1])));
    }
    return out;
}

std::wstring EscapeField(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s) {
        if (c == L'\t') out += L"\\t";
        else if (c == L'\n') out += L"\\n";
        else if (c == L'\r') continue;
        else if (c == L'\\') out += L"\\\\";
        else out.push_back(c);
    }
    return out;
}

std::wstring UnescapeField(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\\' && i + 1 < s.size()) {
            wchar_t n = s[++i];
            if (n == L't') out.push_back(L'\t');
            else if (n == L'n') out.push_back(L'\n');
            else out.push_back(n);
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::vector<std::wstring> SplitTabs(const std::wstring& line) {
    std::vector<std::wstring> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find(L'\t', start);
        if (pos == std::wstring::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len, nullptr, nullptr);
    return out;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) return {};
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

} // namespace

std::wstring DebloatEngine::GetSnapshotsDir() {
    PWSTR localAppData = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)) && localAppData) {
        dir = std::wstring(localAppData) + L"\\SysPulse\\debloat_snapshots";
        CoTaskMemFree(localAppData);
    } else {
        dir = L".\\debloat_snapshots";
    }
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

bool DebloatEngine::TestRegOpsApplied(const std::vector<RegOp>& ops) {
    if (ops.empty()) return false;

    for (const auto& op : ops) {
        HKEY root = ToHKey(op.hive);
        HKEY hKey = nullptr;
        LONG openRes = RegOpenKeyExW(root, op.subKey.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &hKey);

        if (op.kind == RegOpKind::DeleteKey) {
            if (openRes == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                return false;
            }
            continue;
        }

        if (op.kind == RegOpKind::CreateKey) {
            if (openRes != ERROR_SUCCESS) return false;
            RegCloseKey(hKey);
            continue;
        }

        if (op.kind == RegOpKind::DeleteValue) {
            if (openRes != ERROR_SUCCESS) continue; // key absent => value absent
            DWORD type = 0;
            LONG qRes = RegQueryValueExW(hKey, op.valueName.c_str(), nullptr, &type, nullptr, nullptr);
            RegCloseKey(hKey);
            if (qRes == ERROR_SUCCESS) return false;
            continue;
        }

        if (openRes != ERROR_SUCCESS) {
            return false;
        }

        DWORD type = 0;
        DWORD size = 0;
        const wchar_t* valNamePtr = op.valueName.empty() ? nullptr : op.valueName.c_str();
        LONG qRes = RegQueryValueExW(hKey, valNamePtr, nullptr, &type, nullptr, &size);
        if (qRes != ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return false;
        }

        std::vector<uint8_t> buf(size);
        if (size > 0) {
            qRes = RegQueryValueExW(hKey, valNamePtr, nullptr, &type, buf.data(), &size);
        }
        RegCloseKey(hKey);
        if (qRes != ERROR_SUCCESS) return false;

        if (op.kind == RegOpKind::SetDword) {
            if (type != REG_DWORD || size < sizeof(uint32_t)) return false;
            uint32_t actual = 0;
            std::memcpy(&actual, buf.data(), sizeof(uint32_t));
            if (actual != op.dwordValue) return false;
        } else if (op.kind == RegOpKind::SetString) {
            if (type != REG_SZ && type != REG_EXPAND_SZ) return false;
            std::wstring actual;
            if (size >= sizeof(wchar_t)) {
                size_t wcharCount = size / sizeof(wchar_t);
                actual.assign(reinterpret_cast<const wchar_t*>(buf.data()), wcharCount);
                while (!actual.empty() && actual.back() == L'\0') actual.pop_back();
            }
            if (actual != op.stringValue) return false;
        } else if (op.kind == RegOpKind::SetBinary) {
            if (type != REG_BINARY || buf.size() != op.binaryValue.size()) return false;
            if (!buf.empty() && std::memcmp(buf.data(), op.binaryValue.data(), buf.size()) != 0) return false;
        }
    }

    return true;
}

bool DebloatEngine::CaptureRegBackups(const std::vector<RegOp>& ops, std::vector<RegBackupEntry>& outBackups) {
    std::set<std::tuple<int, std::wstring, std::wstring>> seen;

    for (const auto& op : ops) {
        auto keyTuple = std::make_tuple(static_cast<int>(op.hive), op.subKey, op.valueName);
        if (!seen.insert(keyTuple).second) continue;

        RegBackupEntry entry;
        entry.hive = op.hive;
        entry.subKey = op.subKey;
        entry.valueName = op.valueName;

        HKEY hKey = nullptr;
        LONG openRes = RegOpenKeyExW(ToHKey(op.hive), op.subKey.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &hKey);
        if (openRes == ERROR_SUCCESS) {
            entry.keyExisted = true;
            if (op.kind != RegOpKind::CreateKey && op.kind != RegOpKind::DeleteKey) {
                DWORD type = 0;
                DWORD size = 0;
                const wchar_t* valNamePtr = op.valueName.empty() ? nullptr : op.valueName.c_str();
                if (RegQueryValueExW(hKey, valNamePtr, nullptr, &type, nullptr, &size) == ERROR_SUCCESS) {
                    entry.valueExisted = true;
                    entry.valueType = type;
                    entry.rawData.resize(size);
                    if (size > 0) {
                        RegQueryValueExW(hKey, valNamePtr, nullptr, &type, entry.rawData.data(), &size);
                    }
                }
            }
            RegCloseKey(hKey);
        }

        outBackups.push_back(std::move(entry));
    }

    return true;
}

bool DebloatEngine::ApplyRegOps(const std::vector<RegOp>& ops, std::wstring& outError) {
    for (const auto& op : ops) {
        HKEY root = ToHKey(op.hive);

        if (op.kind == RegOpKind::DeleteKey) {
            LONG res = RegDeleteTreeW(root, op.subKey.c_str());
            if (res != ERROR_SUCCESS && res != ERROR_FILE_NOT_FOUND && res != ERROR_PATH_NOT_FOUND) {
                outError = L"RegDeleteTreeW failed on " + HiveToString(op.hive) + L"\\" + op.subKey +
                           L" (code " + std::to_wstring(res) + L")";
                return false;
            }
            continue;
        }

        if (op.kind == RegOpKind::DeleteValue) {
            HKEY hKey = nullptr;
            LONG openRes = RegOpenKeyExW(root, op.subKey.c_str(), 0, KEY_SET_VALUE | KEY_WOW64_64KEY, &hKey);
            if (openRes == ERROR_FILE_NOT_FOUND || openRes == ERROR_PATH_NOT_FOUND) continue;
            if (openRes != ERROR_SUCCESS) {
                outError = L"RegOpenKeyExW failed on " + HiveToString(op.hive) + L"\\" + op.subKey +
                           L" (code " + std::to_wstring(openRes) + L")";
                return false;
            }
            const wchar_t* valNamePtr = op.valueName.empty() ? nullptr : op.valueName.c_str();
            LONG delRes = RegDeleteValueW(hKey, valNamePtr);
            RegCloseKey(hKey);
            if (delRes != ERROR_SUCCESS && delRes != ERROR_FILE_NOT_FOUND) {
                outError = L"RegDeleteValueW failed on " + op.subKey + L"\\" + op.valueName +
                           L" (code " + std::to_wstring(delRes) + L")";
                return false;
            }
            continue;
        }

        HKEY hKey = nullptr;
        LONG createRes = RegCreateKeyExW(root, op.subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                                         KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &hKey, nullptr);
        if (createRes != ERROR_SUCCESS) {
            outError = L"RegCreateKeyExW failed on " + HiveToString(op.hive) + L"\\" + op.subKey +
                       L" (code " + std::to_wstring(createRes) + L")";
            return false;
        }

        LONG setRes = ERROR_SUCCESS;
        const wchar_t* valNamePtr = op.valueName.empty() ? nullptr : op.valueName.c_str();
        if (op.kind == RegOpKind::SetDword) {
            DWORD val = op.dwordValue;
            setRes = RegSetValueExW(hKey, valNamePtr, 0, REG_DWORD,
                                    reinterpret_cast<const BYTE*>(&val), sizeof(val));
        } else if (op.kind == RegOpKind::SetString) {
            DWORD byteLen = static_cast<DWORD>((op.stringValue.size() + 1) * sizeof(wchar_t));
            setRes = RegSetValueExW(hKey, valNamePtr, 0, REG_SZ,
                                    reinterpret_cast<const BYTE*>(op.stringValue.c_str()), byteLen);
        } else if (op.kind == RegOpKind::SetBinary) {
            setRes = RegSetValueExW(hKey, valNamePtr, 0, REG_BINARY,
                                    op.binaryValue.empty() ? nullptr : op.binaryValue.data(),
                                    static_cast<DWORD>(op.binaryValue.size()));
        }

        RegCloseKey(hKey);
        if (setRes != ERROR_SUCCESS) {
            outError = L"RegSetValueExW failed on " + op.subKey + L"\\" + op.valueName +
                       L" (code " + std::to_wstring(setRes) + L")";
            return false;
        }
    }
    return true;
}

bool DebloatEngine::RestoreRegBackups(const std::vector<RegBackupEntry>& backups, std::wstring& outError) {
    bool allOk = true;
    for (auto it = backups.rbegin(); it != backups.rend(); ++it) {
        const auto& b = *it;
        HKEY root = ToHKey(b.hive);

        if (!b.keyExisted) {
            LONG res = RegDeleteTreeW(root, b.subKey.c_str());
            if (res != ERROR_SUCCESS && res != ERROR_FILE_NOT_FOUND && res != ERROR_PATH_NOT_FOUND) {
                allOk = false;
                if (outError.empty()) {
                    outError = L"Failed to remove newly created key " + b.subKey + L" (code " + std::to_wstring(res) + L")";
                }
            }
            continue;
        }

        HKEY hKey = nullptr;
        LONG createRes = RegCreateKeyExW(root, b.subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                                         KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &hKey, nullptr);
        if (createRes != ERROR_SUCCESS) {
            allOk = false;
            if (outError.empty()) {
                outError = L"Failed to open/recreate key " + b.subKey + L" (code " + std::to_wstring(createRes) + L")";
            }
            continue;
        }

        const wchar_t* valNamePtr = b.valueName.empty() ? nullptr : b.valueName.c_str();
        if (!b.valueExisted) {
            RegDeleteValueW(hKey, valNamePtr);
        } else {
            LONG setRes = RegSetValueExW(hKey, valNamePtr, 0, b.valueType,
                                         b.rawData.empty() ? nullptr : b.rawData.data(),
                                         static_cast<DWORD>(b.rawData.size()));
            if (setRes != ERROR_SUCCESS) {
                allOk = false;
                if (outError.empty()) {
                    outError = L"Failed to restore value " + b.subKey + L"\\" + b.valueName;
                }
            }
        }
        RegCloseKey(hKey);
    }
    return allOk;
}

bool DebloatEngine::SaveSnapshotFile(const std::wstring& path, const std::wstring& summary, const std::vector<RegBackupEntry>& backups) {
    std::ofstream ofs(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;

    std::wostringstream oss;
    oss << L"ARGUS_DEBLOAT_SNAPSHOT_V1\t" << EscapeField(summary) << L"\n";
    for (const auto& b : backups) {
        oss << HiveToString(b.hive) << L"\t"
            << EscapeField(b.subKey) << L"\t"
            << EscapeField(b.valueName) << L"\t"
            << (b.keyExisted ? L"1" : L"0") << L"\t"
            << (b.valueExisted ? L"1" : L"0") << L"\t"
            << b.valueType << L"\t"
            << BytesToHex(b.rawData) << L"\n";
    }

    const std::string utf8 = WideToUtf8(oss.str());
    ofs.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
    return ofs.good();
}

bool DebloatEngine::LoadSnapshotFile(const std::wstring& path, std::wstring& outSummary, std::vector<RegBackupEntry>& outBackups) {
    outBackups.clear();
    outSummary.clear();

    std::ifstream ifs(std::filesystem::path(path), std::ios::binary);
    if (!ifs.is_open()) return false;

    std::string raw((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    std::wstring content = Utf8ToWide(raw);
    std::wistringstream iss(content);
    std::wstring line;
    if (!std::getline(iss, line)) return false;
    if (!line.empty() && line.back() == L'\r') line.pop_back();

    auto header = SplitTabs(line);
    if (header.empty() || header[0] != L"ARGUS_DEBLOAT_SNAPSHOT_V1") return false;
    if (header.size() >= 2) outSummary = UnescapeField(header[1]);

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty()) continue;
        auto cols = SplitTabs(line);
        if (cols.size() < 7) continue;

        RegBackupEntry e;
        e.hive = StringToHive(cols[0]);
        e.subKey = UnescapeField(cols[1]);
        e.valueName = UnescapeField(cols[2]);
        e.keyExisted = (cols[3] == L"1");
        e.valueExisted = (cols[4] == L"1");
        try {
            e.valueType = static_cast<uint32_t>(std::stoul(cols[5]));
        } catch (...) {
            e.valueType = 0;
        }
        e.rawData = HexToBytes(cols[6]);
        outBackups.push_back(std::move(e));
    }

    return true;
}

std::vector<DebloatSnapshotInfo> DebloatEngine::ListSnapshots() {
    std::vector<DebloatSnapshotInfo> list;
    const std::wstring dir = GetSnapshotsDir();
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != L".dat") continue;

        std::wstring summary;
        std::vector<RegBackupEntry> backups;
        if (!LoadSnapshotFile(entry.path().wstring(), summary, backups)) continue;

        DebloatSnapshotInfo info;
        info.id = entry.path().stem().wstring();
        info.path = entry.path().wstring();
        info.summary = summary;
        info.registryEntryCount = static_cast<uint32_t>(backups.size());
        // Extract timestamp from snap_YYYYMMDD_HHMMSS
        if (info.id.rfind(L"snap_", 0) == 0 && info.id.size() >= 20) {
            const std::wstring ts = info.id.substr(5);
            info.timestamp = ts.substr(0, 4) + L"-" + ts.substr(4, 2) + L"-" + ts.substr(6, 2) +
                             L" " + ts.substr(9, 2) + L":" + ts.substr(11, 2) + L":" + ts.substr(13, 2);
        } else {
            info.timestamp = info.id;
        }
        list.push_back(std::move(info));
    }

    std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
        return a.id > b.id; // newest first
    });
    return list;
}

bool DebloatEngine::RestoreSnapshot(const std::wstring& snapshotPath, std::wstring& outMessage) {
    std::wstring summary;
    std::vector<RegBackupEntry> backups;
    if (!LoadSnapshotFile(snapshotPath, summary, backups)) {
        outMessage = L"Could not read snapshot file.";
        return false;
    }

    std::wstring err;
    const bool ok = RestoreRegBackups(backups, err);
    if (ok) {
        outMessage = L"Restored " + std::to_wstring(backups.size()) + L" registry entries from snapshot.";
    } else {
        outMessage = L"Partially restored snapshot with errors: " + err;
    }
    return ok;
}

} // namespace syspulse
