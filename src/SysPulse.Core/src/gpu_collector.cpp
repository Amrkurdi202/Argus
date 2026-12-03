#include "syspulse/gpu_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <dxgi1_6.h>
#include <Pdh.h>
#include <PdhMsg.h>
#include <wrl/client.h>

#include <algorithm>
#include <cwchar>
#include <vector>

namespace syspulse {

namespace {

uint32_t ParsePidFromPdhInstance(const wchar_t* name) {
    if (!name) return 0;
    const wchar_t* p = std::wcsstr(name, L"pid_");
    if (!p) return 0;
    return static_cast<uint32_t>(std::wcstoul(p + 4, nullptr, 10));
}

} // namespace

GpuCollector::GpuCollector() {
    PDH_HQUERY q = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &q) == ERROR_SUCCESS) {
        PDH_HCOUNTER vramC = nullptr;
        PDH_HCOUNTER engC = nullptr;
        const bool ok1 = (PdhAddEnglishCounterW(q, L"\\GPU Process Memory(*)\\Dedicated Usage", 0, &vramC) == ERROR_SUCCESS);
        const bool ok2 = (PdhAddEnglishCounterW(q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &engC) == ERROR_SUCCESS);
        if (ok1 || ok2) {
            PdhCollectQueryData(q);
            m_pdhQuery = q;
            m_vramCounter = vramC;
            m_engineCounter = engC;
            m_pdhReady = true;
        } else {
            PdhCloseQuery(q);
        }
    }
}

GpuCollector::~GpuCollector() {
    if (m_pdhQuery) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(m_pdhQuery));
        m_pdhQuery = nullptr;
    }
}

GpuSnapshot GpuCollector::Capture(std::unordered_map<uint32_t, PerProcessGpuUsage>& outPerProcess) {
    outPerProcess.clear();
    GpuSnapshot snap{};

    // 1. DXGI 1.6 Hardware Adapters + Live VRAM Usage/Limits
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        for (UINT idx = 0; ; ++idx) {
            Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter1;
            if (FAILED(factory->EnumAdapters1(idx, &adapter1))) break;

            DXGI_ADAPTER_DESC1 desc{};
            if (FAILED(adapter1->GetDesc1(&desc))) continue;
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue; // Skip Microsoft Basic Render Driver

            GpuAdapterInfo info{};
            info.name = desc.Description;
            info.dedicatedVramLimitBytes = desc.DedicatedVideoMemory;
            info.sharedMemoryLimitBytes = desc.SharedSystemMemory;

            Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter3;
            if (SUCCEEDED(adapter1.As(&adapter3))) {
                DXGI_QUERY_VIDEO_MEMORY_INFO localInfo{};
                if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &localInfo))) {
                    info.dedicatedVramUsedBytes = localInfo.CurrentUsage;
                    if (localInfo.Budget > 0 && info.dedicatedVramLimitBytes == 0) {
                        info.dedicatedVramLimitBytes = localInfo.Budget;
                    }
                }
                DXGI_QUERY_VIDEO_MEMORY_INFO nonLocalInfo{};
                if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &nonLocalInfo))) {
                    info.sharedMemoryUsedBytes = nonLocalInfo.CurrentUsage;
                }
            }

            if (info.dedicatedVramLimitBytes > 0) {
                info.vramUsagePercent = std::clamp(
                    static_cast<double>(info.dedicatedVramUsedBytes) * 100.0 /
                    static_cast<double>(info.dedicatedVramLimitBytes), 0.0, 100.0);
            }
            snap.adapters.push_back(std::move(info));
        }
    }

    // 2. Display Refresh Rate Audit (detect 144Hz+ monitors stuck at 60Hz)
    DISPLAY_DEVICEW dd{};
    dd.cb = sizeof(dd);
    for (DWORD devIdx = 0; EnumDisplayDevicesW(nullptr, devIdx, &dd, 0); ++devIdx) {
        if ((dd.StateFlags & DISPLAY_DEVICE_ACTIVE) == 0) continue;

        DEVMODEW cur{};
        cur.dmSize = sizeof(cur);
        if (!EnumDisplaySettingsExW(dd.DeviceName, ENUM_CURRENT_SETTINGS, &cur, 0)) continue;

        DisplayModeInfo dm{};
        dm.deviceName = dd.DeviceName;
        dm.width = cur.dmPelsWidth;
        dm.height = cur.dmPelsHeight;
        dm.currentHz = cur.dmDisplayFrequency;
        dm.maxSupportedHz = cur.dmDisplayFrequency;

        DEVMODEW mode{};
        mode.dmSize = sizeof(mode);
        for (DWORD mIdx = 0; EnumDisplaySettingsExW(dd.DeviceName, mIdx, &mode, 0); ++mIdx) {
            if (mode.dmPelsWidth == cur.dmPelsWidth && mode.dmPelsHeight == cur.dmPelsHeight) {
                if (mode.dmDisplayFrequency > dm.maxSupportedHz) {
                    dm.maxSupportedHz = mode.dmDisplayFrequency;
                }
            }
        }
        dm.refreshRateSuboptimal = (dm.maxSupportedHz >= 100 && dm.currentHz <= 65);
        snap.displays.push_back(std::move(dm));
    }

    // 3. Per-Process Dedicated VRAM & GPU Engine % via reusable PDH counters
    if (m_pdhReady && m_pdhQuery && PdhCollectQueryData(static_cast<PDH_HQUERY>(m_pdhQuery)) == ERROR_SUCCESS) {
        auto collectArray = [&](void* counterPtr, bool isVram) {
            if (!counterPtr) return;
            DWORD bufSize = 0, itemCount = 0;
            const DWORD fmt = isVram ? PDH_FMT_LARGE : PDH_FMT_DOUBLE;
            PDH_STATUS st = PdhGetFormattedCounterArrayW(
                static_cast<PDH_HCOUNTER>(counterPtr), fmt, &bufSize, &itemCount, nullptr);
            if (st != static_cast<PDH_STATUS>(PDH_MORE_DATA) || bufSize == 0) return;

            std::vector<uint8_t> raw(bufSize);
            auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(raw.data());
            if (PdhGetFormattedCounterArrayW(
                    static_cast<PDH_HCOUNTER>(counterPtr), fmt, &bufSize, &itemCount, items) != ERROR_SUCCESS) {
                return;
            }
            for (DWORD i = 0; i < itemCount; ++i) {
                if (items[i].FmtValue.CStatus != PDH_CSTATUS_VALID_DATA &&
                    items[i].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA) continue;
                const uint32_t pid = ParsePidFromPdhInstance(items[i].szName);
                if (pid == 0) continue;
                if (isVram) {
                    if (items[i].FmtValue.largeValue > 0) {
                        outPerProcess[pid].dedicatedVramBytes += static_cast<uint64_t>(items[i].FmtValue.largeValue);
                    }
                } else {
                    if (items[i].FmtValue.doubleValue > 0.0) {
                        outPerProcess[pid].gpuPercent = std::min(100.0, outPerProcess[pid].gpuPercent + items[i].FmtValue.doubleValue);
                    }
                }
            }
        };

        collectArray(m_vramCounter, true);
        collectArray(m_engineCounter, false);
    }

    return snap;
}

} // namespace syspulse
