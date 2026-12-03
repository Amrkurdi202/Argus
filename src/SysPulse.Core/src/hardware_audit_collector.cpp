#include "syspulse/hardware_audit_collector.hpp"
#include "syspulse/startup_power_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <SetupAPI.h>
#include <cfgmgr32.h>
#include <devguid.h>
#include <powrprof.h>
#include <winnetwk.h>
#include <winioctl.h>
#include <intrin.h>
#include <taskschd.h>
#include <comdef.h>
#include <wrl/client.h>

#include <algorithm>
#include <cstring>
#include <cwctype>
#include <format>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace syspulse {

namespace {

// PCIe Link DEVPROPKEYs ({3AB22E31-8264-4b4e-9AF5-A8D2D8E33E62})
constexpr GUID kPciDevicePropGuid = { 0x3ab22e31, 0x8264, 0x4b4e, { 0x9a, 0xf5, 0xa8, 0xd2, 0xd8, 0xe3, 0x3e, 0x62 } };
constexpr DEVPROPKEY kPropCurrentLinkSpeed = { kPciDevicePropGuid, 9 };
constexpr DEVPROPKEY kPropCurrentLinkWidth = { kPciDevicePropGuid, 10 };
constexpr DEVPROPKEY kPropMaxLinkSpeed     = { kPciDevicePropGuid, 11 };
constexpr DEVPROPKEY kPropMaxLinkWidth     = { kPciDevicePropGuid, 12 };
constexpr DEVPROPKEY kPropFriendlyName     = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };
constexpr DEVPROPKEY kPropDeviceDesc       = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 2 };

constexpr GUID kProcSubgroupGuid  = { 0x54533251, 0x82be, 0x4824, { 0x96, 0xc1, 0x47, 0xb6, 0x0b, 0x74, 0x0d, 0x00 } };
constexpr GUID kProcThrottleMax   = { 0xbc5038f7, 0x23e0, 0x4960, { 0x96, 0xda, 0x33, 0xab, 0xaf, 0x59, 0x35, 0xec } };
constexpr GUID kPerfBoostMode     = { 0xbe337238, 0x0d82, 0x4146, { 0x96, 0x0a, 0x4f, 0x37, 0x49, 0xd4, 0x70, 0xc7 } };

#pragma pack(push, 1)
struct RawSmbios {
    BYTE Used20;
    BYTE Major;
    BYTE Minor;
    BYTE DmiRev;
    DWORD Length;
    BYTE Data[1];
};
struct SmbHdr {
    BYTE Type;
    BYTE Length;
    WORD Handle;
};
#pragma pack(pop)

std::string GetSmbiosString(const uint8_t* strBase, const uint8_t* end, uint8_t idx) {
    if (idx == 0) return {};
    const uint8_t* p = strBase;
    uint8_t cur = 1;
    while (p < end && *p != 0) {
        const char* s = reinterpret_cast<const char*>(p);
        const size_t len = std::strlen(s);
        if (cur == idx) return std::string(s, len);
        p += len + 1;
        cur++;
    }
    return {};
}

void AuditSmbiosRam(SystemSnapshot::HardwareAuditSnapshot& out) {
    const UINT sz = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
    if (sz <= sizeof(RawSmbios)) return;
    std::vector<uint8_t> buf(sz);
    if (GetSystemFirmwareTable('RSMB', 0, buf.data(), sz) != sz) return;

    const auto* raw = reinterpret_cast<const RawSmbios*>(buf.data());
    const uint8_t* ptr = raw->Data;
    const uint8_t* end = ptr + raw->Length;

    uint32_t populated = 0;
    std::set<std::string> banks;
    while (ptr + sizeof(SmbHdr) <= end) {
        const auto* hdr = reinterpret_cast<const SmbHdr*>(ptr);
        if (hdr->Length < sizeof(SmbHdr) || ptr + hdr->Length > end) break;
        const uint8_t* strBase = ptr + hdr->Length;

        if (hdr->Type == 17 && hdr->Length >= 0x17) {
            const uint16_t sizeField = *reinterpret_cast<const uint16_t*>(ptr + 0x0C);
            if (sizeField != 0 && sizeField != 0xFFFF) {
                populated++;
                const uint16_t rated = *reinterpret_cast<const uint16_t*>(ptr + 0x15);
                const uint16_t conf  = (hdr->Length >= 0x22) ? *reinterpret_cast<const uint16_t*>(ptr + 0x20) : rated;
                if (rated > out.ramRatedSpeedMTs && rated < 20000) out.ramRatedSpeedMTs = rated;
                if (conf > out.ramRunningSpeedMTs && conf < 20000) out.ramRunningSpeedMTs = conf;

                std::string bank = GetSmbiosString(strBase, end, ptr[0x11]);
                if (!bank.empty()) banks.insert(bank);
            }
        }

        const uint8_t* next = strBase;
        while (next + 1 < end && !(next[0] == 0 && next[1] == 0)) next++;
        ptr = next + 2;
    }

    if (out.ramRatedSpeedMTs > 0 && out.ramRunningSpeedMTs > 0 &&
        out.ramRunningSpeedMTs + 100 < out.ramRatedSpeedMTs) {
        out.xmpLikelyDisabled = true;
    }
    // Single-channel heuristic: 2 DIMMs installed in the same BankLocator
    if (populated == 2 && banks.size() == 1) {
        out.singleChannelWarning = true;
    }
}

void AuditPcieLinks(SystemSnapshot::HardwareAuditSnapshot& out) {
    auto scanClass = [&](const GUID& cls, const wchar_t* label) {
        HDEVINFO devs = SetupDiGetClassDevsW(&cls, nullptr, nullptr, DIGCF_PRESENT);
        if (devs == INVALID_HANDLE_VALUE) return;

        SP_DEVINFO_DATA did{};
        did.cbSize = sizeof(did);
        for (DWORD idx = 0; SetupDiEnumDeviceInfo(devs, idx, &did); ++idx) {
            auto readU32 = [&](const DEVPROPKEY& key) -> uint32_t {
                DEVPROPTYPE pt = 0;
                uint32_t val = 0;
                if (SetupDiGetDevicePropertyW(devs, &did, &key, &pt, reinterpret_cast<PBYTE>(&val), sizeof(val), nullptr, 0)) {
                    return val;
                }
                return 0;
            };

            const uint32_t curW = readU32(kPropCurrentLinkWidth);
            const uint32_t maxW = readU32(kPropMaxLinkWidth);
            const uint32_t curS = readU32(kPropCurrentLinkSpeed);
            const uint32_t maxS = readU32(kPropMaxLinkSpeed);
            if (curW == 0 && maxW == 0) continue;

            wchar_t nameBuf[256] = {};
            DEVPROPTYPE pt = 0;
            if (!SetupDiGetDevicePropertyW(devs, &did, &kPropFriendlyName, &pt, reinterpret_cast<PBYTE>(nameBuf), sizeof(nameBuf), nullptr, 0)) {
                SetupDiGetDevicePropertyW(devs, &did, &kPropDeviceDesc, &pt, reinterpret_cast<PBYTE>(nameBuf), sizeof(nameBuf), nullptr, 0);
            }

            SystemSnapshot::PcieLinkAudit pa{};
            pa.deviceName = nameBuf[0] ? nameBuf : label;
            pa.deviceClass = label;
            pa.currentWidth = curW;
            pa.maxWidth = maxW;
            pa.currentGen = curS;
            pa.maxGen = maxS;
            pa.degraded = (curW > 0 && maxW > 0 && curW < maxW);
            out.pcieLinks.push_back(std::move(pa));
        }
        SetupDiDestroyDeviceInfoList(devs);
    };

    scanClass(GUID_DEVCLASS_DISPLAY, L"GPU");
    scanClass(GUID_DEVCLASS_SCSIADAPTER, L"NVMe/Storage");
}

void AuditPowerAndCpuCaps(SystemSnapshot::HardwareAuditSnapshot& out) {
    GUID* active = nullptr;
    if (PowerGetActiveScheme(nullptr, &active) == ERROR_SUCCESS && active) {
        DWORD val = 100;
        if (PowerReadACValueIndex(nullptr, active, &kProcSubgroupGuid, &kProcThrottleMax, &val) == ERROR_SUCCESS) {
            out.cpuMaxStatePct = val;
        }
        DWORD boost = 2;
        if (PowerReadACValueIndex(nullptr, active, &kProcSubgroupGuid, &kPerfBoostMode, &boost) == ERROR_SUCCESS) {
            out.turboBoostDisabled = (boost == 0);
        }
        LocalFree(active);
    }
}

void AuditOsTraps(const CpuTopologyInfo& topo, const StorageSnapshot& storage, SystemSnapshot::HardwareAuditSnapshot& out) {
    // 1. HVCI on pre-MBEC older x86-64 CPUs
    DWORD hvciEnabled = 0;
    DWORD cb = sizeof(hvciEnabled);
    if (RegGetValueW(HKEY_LOCAL_MACHINE,
                     L"SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity",
                     L"Enabled", RRF_RT_REG_DWORD, nullptr, &hvciEnabled, &cb) == ERROR_SUCCESS && hvciEnabled == 1) {
        // Intel Haswell/Broadwell/Skylake (Family 6, Model < 0x8E) lack hardware MBEC
        int regs[4] = {};
        __cpuid(regs, 1);
        const uint32_t family = ((regs[0] >> 8) & 0xF) + ((regs[0] >> 20) & 0xFF);
        const uint32_t model  = ((regs[0] >> 4) & 0xF) | (((regs[0] >> 16) & 0xF) << 4);
        if (topo.vendor == "GenuineIntel" && family == 6 && model < 0x8E) {
            out.hvciEnabledOnPreMbecCpu = true;
        }
    }

    // 2. NTFS 8.3 legacy short names
    DWORD dis83 = 2;
    cb = sizeof(dis83);
    if (RegGetValueW(HKEY_LOCAL_MACHINE,
                     L"SYSTEM\\CurrentControlSet\\Control\\FileSystem",
                     L"NtfsDisable8dot3NameCreation", RRF_RT_REG_DWORD, nullptr, &dis83, &cb) == ERROR_SUCCESS) {
        out.ntfs8dot3Enabled = (dis83 == 0);
    }

    // 3. Pagefile configuration & SSD vs HDD check
    wchar_t pfBuf[1024] = {};
    cb = sizeof(pfBuf);
    if (RegGetValueW(HKEY_LOCAL_MACHINE,
                     L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Memory Management",
                     L"PagingFiles", RRF_RT_REG_MULTI_SZ, nullptr, pfBuf, &cb) == ERROR_SUCCESS) {
        if (pfBuf[0] == L'\0') {
            out.pagefileMissing = true;
            out.pagefileSummary = L"Disabled (Risk of OOM crashes at 100% Commit)";
        } else {
            out.pagefileSummary = pfBuf;
            // Check if pagefile is on a spinning HDD while an SSD exists
            bool hasAnySsd = false;
            std::unordered_map<uint32_t, bool> driveIsSsd;
            for (const auto& d : storage.drives) {
                driveIsSsd[d.driveIndex] = d.isSsd;
                if (d.isSsd) hasAnySsd = true;
            }
            if (hasAnySsd && pfBuf[1] == L':') {
                std::wstring volPath = std::format(L"\\\\.\\{}:", pfBuf[0]);
                HANDLE hv = CreateFileW(volPath.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
                if (hv != INVALID_HANDLE_VALUE) {
                    VOLUME_DISK_EXTENTS ext{};
                    DWORD ret = 0;
                    if (DeviceIoControl(hv, IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS, nullptr, 0, &ext, sizeof(ext), &ret, nullptr) &&
                        ext.NumberOfDiskExtents > 0) {
                        const uint32_t diskNum = ext.Extents[0].DiskNumber;
                        if (driveIsSsd.contains(diskNum) && !driveIsSsd[diskNum]) {
                            out.pagefileOnHdd = true;
                        }
                    }
                    CloseHandle(hv);
                }
            }
        }
    }
}

void AuditProblemDevices(SystemSnapshot::HardwareAuditSnapshot& out) {
    ULONG listLen = 0;
    if (CM_Get_Device_ID_List_SizeW(&listLen, nullptr, CM_GETIDLIST_FILTER_PRESENT) != CR_SUCCESS || listLen == 0) return;
    std::vector<wchar_t> listBuf(listLen, L'\0');
    if (CM_Get_Device_ID_ListW(nullptr, listBuf.data(), listLen, CM_GETIDLIST_FILTER_PRESENT) != CR_SUCCESS) return;

    const wchar_t* p = listBuf.data();
    while (*p != L'\0' && out.problemDevices.size() < 15) {
        DEVINST devInst = 0;
        if (CM_Locate_DevNodeW(&devInst, const_cast<DEVINSTID_W>(p), CM_LOCATE_DEVNODE_NORMAL) == CR_SUCCESS) {
            ULONG status = 0, problem = 0;
            if (CM_Get_DevNode_Status(&status, &problem, devInst, 0) == CR_SUCCESS &&
                (status & DN_HAS_PROBLEM) && problem != CM_PROB_DISABLED) {
                wchar_t desc[256] = {};
                ULONG sz = sizeof(desc);
                if (CM_Get_DevNode_Registry_PropertyW(devInst, CM_DRP_FRIENDLYNAME, nullptr, desc, &sz, 0) != CR_SUCCESS) {
                    sz = sizeof(desc);
                    CM_Get_DevNode_Registry_PropertyW(devInst, CM_DRP_DEVICEDESC, nullptr, desc, &sz, 0);
                }
                wchar_t cls[128] = {};
                sz = sizeof(cls);
                CM_Get_DevNode_Registry_PropertyW(devInst, CM_DRP_CLASS, nullptr, cls, &sz, 0);
                out.problemDevices.push_back({ desc[0] ? desc : p, cls[0] ? cls : L"Device", problem });
            }
        }
        p += std::wcslen(p) + 1;
    }
}

void AuditStaleNetworkDrives(SystemSnapshot::HardwareAuditSnapshot& out) {
    HANDLE hEnum = nullptr;
    if (WNetOpenEnumW(RESOURCE_REMEMBERED, RESOURCETYPE_DISK, 0, nullptr, &hEnum) != NO_ERROR) return;

    std::vector<uint8_t> buf(16384);
    for (;;) {
        DWORD count = 0xFFFFFFFF;
        DWORD bufSize = static_cast<DWORD>(buf.size());
        const DWORD res = WNetEnumResourceW(hEnum, &count, buf.data(), &bufSize);
        if (res != NO_ERROR || count == 0) break;

        const auto* nr = reinterpret_cast<const NETRESOURCEW*>(buf.data());
        for (DWORD i = 0; i < count; ++i) {
            if (!nr[i].lpLocalName || !nr[i].lpRemoteName) continue;
            // Fast non-blocking check via WNetGetConnectionW error code
            wchar_t connBuf[512] = {};
            DWORD connLen = 512;
            const DWORD st = WNetGetConnectionW(nr[i].lpLocalName, connBuf, &connLen);
            const bool offline = (st == ERROR_CONNECTION_UNAVAIL || st == ERROR_NO_NET_OR_BAD_PATH || st == ERROR_NOT_CONNECTED);
            out.staleDrives.push_back({ nr[i].lpLocalName, nr[i].lpRemoteName, offline });
        }
    }
    WNetCloseEnum(hEnum);
}

void AuditScheduledTasks(SystemSnapshot::HardwareAuditSnapshot& out) {
    const HRESULT hrInit = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool didInit = SUCCEEDED(hrInit);

    {
        Microsoft::WRL::ComPtr<ITaskService> svc;
        if (SUCCEEDED(CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&svc))) &&
            SUCCEEDED(svc->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t()))) {

            auto enumFolder = [&](ITaskFolder* folder, const std::wstring& prefix) {
                Microsoft::WRL::ComPtr<IRegisteredTaskCollection> tasks;
                if (FAILED(folder->GetTasks(TASK_ENUM_HIDDEN, &tasks)) || !tasks) return;
                LONG count = 0;
                tasks->get_Count(&count);
                for (LONG i = 1; i <= count && out.scheduledTasks.size() < 35; ++i) {
                    Microsoft::WRL::ComPtr<IRegisteredTask> t;
                    if (FAILED(tasks->get_Item(_variant_t(i), &t)) || !t) continue;
                    BSTR bName = nullptr, bPath = nullptr;
                    VARIANT_BOOL enabled = VARIANT_FALSE;
                    TASK_STATE state = TASK_STATE_UNKNOWN;
                    t->get_Name(&bName);
                    t->get_Path(&bPath);
                    t->get_Enabled(&enabled);
                    t->get_State(&state);

                    SystemSnapshot::ScheduledTaskInfo ti{};
                    ti.name = bName ? bName : L"Task";
                    ti.taskPath = bPath ? bPath : (prefix + ti.name);
                    ti.enabled = (enabled == VARIANT_TRUE);
                    ti.state = (state == TASK_STATE_RUNNING) ? L"Running"
                             : (state == TASK_STATE_READY) ? L"Ready"
                             : (state == TASK_STATE_DISABLED) ? L"Disabled" : L"Queued";
                    if (bName) SysFreeString(bName);
                    if (bPath) SysFreeString(bPath);

                    // Extract Author, Description, and Executable Path from Task Definition
                    Microsoft::WRL::ComPtr<ITaskDefinition> def;
                    if (SUCCEEDED(t->get_Definition(&def)) && def) {
                        Microsoft::WRL::ComPtr<IRegistrationInfo> regInfo;
                        if (SUCCEEDED(def->get_RegistrationInfo(&regInfo)) && regInfo) {
                            BSTR bAuthor = nullptr, bDesc = nullptr;
                            if (SUCCEEDED(regInfo->get_Author(&bAuthor)) && bAuthor) {
                                ti.publisher = bAuthor;
                                SysFreeString(bAuthor);
                            }
                            if (SUCCEEDED(regInfo->get_Description(&bDesc)) && bDesc) {
                                ti.description = bDesc;
                                SysFreeString(bDesc);
                            }
                        }
                        Microsoft::WRL::ComPtr<IActionCollection> actions;
                        if (SUCCEEDED(def->get_Actions(&actions)) && actions) {
                            LONG actCount = 0;
                            actions->get_Count(&actCount);
                            if (actCount >= 1) {
                                Microsoft::WRL::ComPtr<IAction> act;
                                if (SUCCEEDED(actions->get_Item(1, &act)) && act) {
                                    Microsoft::WRL::ComPtr<IExecAction> execAct;
                                    if (SUCCEEDED(act.As(&execAct)) && execAct) {
                                        BSTR bExec = nullptr;
                                        if (SUCCEEDED(execAct->get_Path(&bExec)) && bExec) {
                                            ti.actionPath = bExec;
                                            SysFreeString(bExec);
                                        }
                                    }
                                }
                            }
                        }
                    }

                    StartupAndPowerCollector::ExplainItem(
                        ti.name, ti.taskPath, ti.actionPath, false, true,
                        ti.publisher, ti.description, ti.safetyTag, ti.advice);
                    out.scheduledTasks.push_back(std::move(ti));
                }
            };

            Microsoft::WRL::ComPtr<ITaskFolder> root;
            if (SUCCEEDED(svc->GetFolder(_bstr_t(L"\\"), &root)) && root) {
                enumFolder(root.Get(), L"\\");

                // Enumerate 1 level of non-Microsoft subfolders (Adobe, Google, NVIDIA, etc.)
                Microsoft::WRL::ComPtr<ITaskFolderCollection> subFolders;
                if (SUCCEEDED(root->GetFolders(0, &subFolders)) && subFolders) {
                    LONG fCount = 0;
                    subFolders->get_Count(&fCount);
                    for (LONG i = 1; i <= fCount && out.scheduledTasks.size() < 35; ++i) {
                        Microsoft::WRL::ComPtr<ITaskFolder> sub;
                        if (FAILED(subFolders->get_Item(_variant_t(i), &sub)) || !sub) continue;
                        BSTR bName = nullptr;
                        sub->get_Name(&bName);
                        std::wstring fname = bName ? bName : L"";
                        if (bName) SysFreeString(bName);
                        if (_wcsicmp(fname.c_str(), L"Microsoft") == 0) continue;
                        enumFolder(sub.Get(), L"\\" + fname + L"\\");
                    }
                }
            }
        }
    }

    if (didInit) CoUninitialize();
}

} // namespace

SystemSnapshot::HardwareAuditSnapshot HardwareAuditCollector::Capture(
    const CpuTopologyInfo& topo,
    const StorageSnapshot& storage) {
    SystemSnapshot::HardwareAuditSnapshot snap{};
    AuditSmbiosRam(snap);
    AuditPcieLinks(snap);
    AuditPowerAndCpuCaps(snap);
    AuditOsTraps(topo, storage, snap);
    AuditProblemDevices(snap);
    AuditStaleNetworkDrives(snap);
    AuditScheduledTasks(snap);
    return snap;
}

} // namespace syspulse
