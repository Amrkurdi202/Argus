#include "syspulse/storage_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <winioctl.h>
#include <nvme.h>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

namespace syspulse {

namespace {

std::wstring BusTypeToString(STORAGE_BUS_TYPE bus) {
    switch (bus) {
        case BusTypeNvme:  return L"NVMe";
        case BusTypeSata:  return L"SATA";
        case BusTypeSas:   return L"SAS";
        case BusTypeUsb:   return L"USB";
        case BusTypeScsi:  return L"SCSI";
        case BusTypeRAID:  return L"RAID";
        case BusTypeVirtual:
        case BusTypeFileBackedVirtual: return L"Virtual";
        default:           return L"Other";
    }
}

std::wstring TrimAsciiToWide(const char* src) {
    if (!src) return {};
    std::string s(src);
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = s.find_last_not_of(" \t\r\n");
    s = s.substr(first, last - first + 1);
    return std::wstring(s.begin(), s.end());
}

void QueryNvmeHealthLog(HANDLE hDrive, DriveHealthInfo& info) {
    constexpr DWORD kDataSize = sizeof(NVME_HEALTH_INFO_LOG);
    const DWORD bufSize = FIELD_OFFSET(STORAGE_PROPERTY_QUERY, AdditionalParameters) +
                          sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA) + kDataSize;
    std::vector<uint8_t> buf(bufSize, 0);

    auto* query = reinterpret_cast<STORAGE_PROPERTY_QUERY*>(buf.data());
    query->PropertyId = StorageAdapterProtocolSpecificProperty;
    query->QueryType = PropertyStandardQuery;

    auto* proto = reinterpret_cast<STORAGE_PROTOCOL_SPECIFIC_DATA*>(query->AdditionalParameters);
    proto->ProtocolType = ProtocolTypeNvme;
    proto->DataType = NVMeDataTypeLogPage;
    proto->ProtocolDataRequestValue = NVME_LOG_PAGE_HEALTH_INFO;
    proto->ProtocolDataRequestSubValue = 0;
    proto->ProtocolDataOffset = sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA);
    proto->ProtocolDataLength = kDataSize;

    DWORD returned = 0;
    if (!DeviceIoControl(hDrive, IOCTL_STORAGE_QUERY_PROPERTY,
                         buf.data(), bufSize, buf.data(), bufSize, &returned, nullptr)) {
        // Fallback to StorageDeviceProtocolSpecificProperty
        query->PropertyId = StorageDeviceProtocolSpecificProperty;
        if (!DeviceIoControl(hDrive, IOCTL_STORAGE_QUERY_PROPERTY,
                             buf.data(), bufSize, buf.data(), bufSize, &returned, nullptr)) {
            return;
        }
    }

    const auto* desc = reinterpret_cast<const STORAGE_PROTOCOL_DATA_DESCRIPTOR*>(buf.data());
    if (desc->ProtocolSpecificData.ProtocolDataOffset == 0 ||
        desc->ProtocolSpecificData.ProtocolDataLength < sizeof(NVME_HEALTH_INFO_LOG)) {
        return;
    }

    const uint8_t* logBase = reinterpret_cast<const uint8_t*>(&desc->ProtocolSpecificData) +
                             desc->ProtocolSpecificData.ProtocolDataOffset;
    if (logBase + sizeof(NVME_HEALTH_INFO_LOG) > buf.data() + buf.size()) {
        return;
    }

    const auto* health = reinterpret_cast<const NVME_HEALTH_INFO_LOG*>(logBase);
    const uint16_t tempKelvin = static_cast<uint16_t>(health->Temperature[0]) |
                                (static_cast<uint16_t>(health->Temperature[1]) << 8);
    if (tempKelvin > 200 && tempKelvin < 500) {
        info.temperatureC = static_cast<int32_t>(tempKelvin) - 273;
    }
    info.availableSparePct = health->AvailableSpare;
    info.wearPercentUsed = health->PercentageUsed;

    uint64_t unsafe = 0, mediaErr = 0;
    std::memcpy(&unsafe, health->UnsafeShutdowns, sizeof(uint64_t));
    std::memcpy(&mediaErr, health->MediaErrors, sizeof(uint64_t));
    info.unsafeShutdowns = unsafe;
    info.mediaErrors = mediaErr;
    info.hasSmartData = true;
}

} // namespace

StorageSnapshot StorageCollector::Capture() {
    StorageSnapshot snap{};

    // 1. Enumerate physical drives 0..15
    for (uint32_t idx = 0; idx < 16; ++idx) {
        const std::wstring path = std::format(L"\\\\.\\PhysicalDrive{}", idx);
        HANDLE h = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            // Try with read access if admin (needed for NVMe SMART IOCTL on some controllers)
            h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            nullptr, OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;
        }

        DriveHealthInfo di{};
        di.driveIndex = idx;

        // Device Descriptor (Model + Bus Type)
        STORAGE_PROPERTY_QUERY q{};
        q.PropertyId = StorageDeviceProperty;
        q.QueryType = PropertyStandardQuery;
        std::vector<uint8_t> devBuf(1024, 0);
        DWORD ret = 0;
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                            devBuf.data(), static_cast<DWORD>(devBuf.size()), &ret, nullptr)) {
            const auto* dd = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR*>(devBuf.data());
            di.busType = BusTypeToString(dd->BusType);
            if (dd->ProductIdOffset > 0 && dd->ProductIdOffset < devBuf.size()) {
                di.model = TrimAsciiToWide(reinterpret_cast<const char*>(devBuf.data() + dd->ProductIdOffset));
            }
            if (dd->BusType == BusTypeNvme) {
                di.isSsd = true;
            }
        }
        if (di.model.empty()) {
            di.model = std::format(L"PhysicalDrive{}", idx);
        }

        // Seek Penalty check (SSD vs HDD)
        q.PropertyId = StorageDeviceSeekPenaltyProperty;
        DEVICE_SEEK_PENALTY_DESCRIPTOR seek{};
        if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                            &seek, sizeof(seek), &ret, nullptr)) {
            di.isSsd = (seek.IncursSeekPenalty == FALSE);
        }

        // Estimate realistic bus-class ceiling (MB/s & IOPS) for saturation alerts
        if (!di.isSsd) {
            di.estimatedMaxMBps = 150.0;
            di.estimatedMaxIops = 150;
        } else if (di.busType == L"NVMe") {
            di.estimatedMaxMBps = 3500.0;
            di.estimatedMaxIops = 300000;
        } else if (di.busType == L"SATA") {
            di.estimatedMaxMBps = 550.0;
            di.estimatedMaxIops = 80000;
        } else if (di.busType == L"USB") {
            di.estimatedMaxMBps = 400.0;
            di.estimatedMaxIops = 5000;
        } else {
            di.estimatedMaxMBps = 550.0;
            di.estimatedMaxIops = 50000;
        }

        // NVMe SMART Health Log (works with standard or admin handle depending on driver)
        if (di.busType == L"NVMe") {
            QueryNvmeHealthLog(h, di);
        }

        CloseHandle(h);
        snap.drives.push_back(std::move(di));
    }

    // 2. Enumerate fixed logical volumes (free space & SSD write-amplification warning)
    const DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if ((mask & (1u << i)) == 0) continue;
        wchar_t root[4] = { static_cast<wchar_t>(L'A' + i), L':', L'\\', L'\0' };
        if (GetDriveTypeW(root) != DRIVE_FIXED) continue;

        ULARGE_INTEGER freeAvail{}, totalBytes{}, totalFree{};
        if (!GetDiskFreeSpaceExW(root, &freeAvail, &totalBytes, &totalFree) || totalBytes.QuadPart == 0) {
            continue;
        }

        VolumeSpaceInfo vi{};
        vi.rootPath = root;
        wchar_t volName[MAX_PATH] = {};
        if (GetVolumeInformationW(root, volName, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0)) {
            vi.label = volName;
        }
        vi.totalBytes = totalBytes.QuadPart;
        vi.freeBytes = freeAvail.QuadPart;
        vi.usedPercent = static_cast<double>(vi.totalBytes - vi.freeBytes) * 100.0 / static_cast<double>(vi.totalBytes);
        vi.lowFreeSpaceWarning = (vi.usedPercent >= 85.0);
        snap.volumes.push_back(std::move(vi));
    }

    // 3. Scan common Windows Temp / Cache / Crash-Dump bloat locations (bounded walk)
    auto scanJunk = [&](const wchar_t* id, const wchar_t* displayName, const std::wstring& dirPath) {
        if (dirPath.empty()) return;
        std::error_code ec;
        if (!std::filesystem::exists(dirPath, ec)) return;

        StorageSnapshot::JunkLocationInfo ji{};
        ji.id = id;
        ji.displayName = displayName;
        ji.path = dirPath;

        constexpr uint32_t kMaxWalkFiles = 12000;
        std::filesystem::recursive_directory_iterator it(
            dirPath, std::filesystem::directory_options::skip_permission_denied, ec);
        std::filesystem::recursive_directory_iterator end;
        while (!ec && it != end && ji.fileCount < kMaxWalkFiles) {
            std::error_code fEc;
            if (it->is_regular_file(fEc) && !fEc) {
                const auto sz = it->file_size(fEc);
                if (!fEc) {
                    ji.totalBytes += sz;
                    ji.fileCount++;
                }
            }
            it.increment(ec);
            if (ec) {
                ec.clear(); // Skip unreadable subfolder without aborting walk
                break;
            }
        }
        snap.junkLocations.push_back(std::move(ji));
    };

    auto getEnvPath = [](const wchar_t* name) -> std::wstring {
        wchar_t buf[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableW(name, buf, MAX_PATH);
        return (n > 0 && n < MAX_PATH) ? std::wstring(buf, n) : std::wstring{};
    };

    scanJunk(L"UserTemp", L"User Temp Files (%TEMP%)", getEnvPath(L"TEMP"));
    scanJunk(L"WinTemp", L"Windows Temp (C:\\Windows\\Temp)", L"C:\\Windows\\Temp");
    scanJunk(L"WuCache", L"Windows Update Download Cache", L"C:\\Windows\\SoftwareDistribution\\Download");
    scanJunk(L"CrashDumps", L"Kernel Crash Minidumps", L"C:\\Windows\\Minidump");
    const std::wstring localApp = getEnvPath(L"LOCALAPPDATA");
    if (!localApp.empty()) {
        scanJunk(L"DxShaderCache", L"DirectX Shader Cache", localApp + L"\\D3DSCache");
    }

    return snap;
}

} // namespace syspulse
