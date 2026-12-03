#include "syspulse/sensors_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Pdh.h>
#include <PdhMsg.h>

#include <cmath>
#include <filesystem>
#include <vector>

namespace syspulse {

namespace {

// Minimal NVIDIA NVML ABI declarations (loaded dynamically from nvml.dll)
using NvmlReturn = int;
using NvmlDevice = void*;
constexpr NvmlReturn kNvmlSuccess = 0;
constexpr unsigned int kNvmlTempGpu = 0;
constexpr unsigned int kNvmlClockGraphics = 0;
constexpr unsigned int kNvmlClockMem = 2;
constexpr unsigned long long kNvmlThrottleSwPowerCap = 0x0000000000000004ULL;
constexpr unsigned long long kNvmlThrottleHwThermal  = 0x0000000000000040ULL;
constexpr unsigned long long kNvmlThrottleSwThermal  = 0x0000000000000020ULL;

using FnNvmlInit = NvmlReturn(*)();
using FnNvmlShutdown = NvmlReturn(*)();
using FnNvmlDeviceGetHandleByIndex = NvmlReturn(*)(unsigned int, NvmlDevice*);
using FnNvmlDeviceGetName = NvmlReturn(*)(NvmlDevice, char*, unsigned int);
using FnNvmlDeviceGetTemperature = NvmlReturn(*)(NvmlDevice, unsigned int, unsigned int*);
using FnNvmlDeviceGetFanSpeed = NvmlReturn(*)(NvmlDevice, unsigned int*);
using FnNvmlDeviceGetPowerUsage = NvmlReturn(*)(NvmlDevice, unsigned int*);
using FnNvmlDeviceGetEnforcedPowerLimit = NvmlReturn(*)(NvmlDevice, unsigned int*);
using FnNvmlDeviceGetClockInfo = NvmlReturn(*)(NvmlDevice, unsigned int, unsigned int*);
using FnNvmlDeviceGetCurrentClocksThrottleReasons = NvmlReturn(*)(NvmlDevice, unsigned long long*);

struct NvmlFuncs {
    FnNvmlInit Init = nullptr;
    FnNvmlShutdown Shutdown = nullptr;
    FnNvmlDeviceGetHandleByIndex GetHandle = nullptr;
    FnNvmlDeviceGetName GetName = nullptr;
    FnNvmlDeviceGetTemperature GetTemp = nullptr;
    FnNvmlDeviceGetFanSpeed GetFan = nullptr;
    FnNvmlDeviceGetPowerUsage GetPower = nullptr;
    FnNvmlDeviceGetEnforcedPowerLimit GetPowerLimit = nullptr;
    FnNvmlDeviceGetClockInfo GetClock = nullptr;
    FnNvmlDeviceGetCurrentClocksThrottleReasons GetThrottle = nullptr;
};

NvmlFuncs& GetNvmlFuncs() {
    static NvmlFuncs f{};
    return f;
}

} // namespace

SensorsCollector::SensorsCollector() {
    InitNvml();

    // ACPI Thermal Zones via PDH (Kelvin -> Celsius)
    PDH_HQUERY q = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &q) == ERROR_SUCCESS) {
        PDH_HCOUNTER tc = nullptr;
        if (PdhAddEnglishCounterW(q, L"\\Thermal Zone Information(*)\\Temperature", 0, &tc) == ERROR_SUCCESS) {
            PdhCollectQueryData(q);
            m_pdhQuery = q;
            m_thermalCounter = tc;
            m_pdhReady = true;
        } else {
            PdhCloseQuery(q);
        }
    }
}

SensorsCollector::~SensorsCollector() {
    ShutdownNvml();
    if (m_pdhQuery) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(m_pdhQuery));
        m_pdhQuery = nullptr;
    }
}

void SensorsCollector::InitNvml() {
    HMODULE mod = LoadLibraryW(L"nvml.dll");
    if (!mod) {
        // Fallback standard NVIDIA System32 path
        mod = LoadLibraryW(L"C:\\Windows\\System32\\nvml.dll");
    }
    if (!mod) return;

    auto& f = GetNvmlFuncs();
    f.Init          = reinterpret_cast<FnNvmlInit>(GetProcAddress(mod, "nvmlInit_v2"));
    if (!f.Init) f.Init = reinterpret_cast<FnNvmlInit>(GetProcAddress(mod, "nvmlInit"));
    f.Shutdown      = reinterpret_cast<FnNvmlShutdown>(GetProcAddress(mod, "nvmlShutdown"));
    f.GetHandle     = reinterpret_cast<FnNvmlDeviceGetHandleByIndex>(GetProcAddress(mod, "nvmlDeviceGetHandleByIndex_v2"));
    if (!f.GetHandle) f.GetHandle = reinterpret_cast<FnNvmlDeviceGetHandleByIndex>(GetProcAddress(mod, "nvmlDeviceGetHandleByIndex"));
    f.GetName       = reinterpret_cast<FnNvmlDeviceGetName>(GetProcAddress(mod, "nvmlDeviceGetName"));
    f.GetTemp       = reinterpret_cast<FnNvmlDeviceGetTemperature>(GetProcAddress(mod, "nvmlDeviceGetTemperature"));
    f.GetFan        = reinterpret_cast<FnNvmlDeviceGetFanSpeed>(GetProcAddress(mod, "nvmlDeviceGetFanSpeed"));
    f.GetPower      = reinterpret_cast<FnNvmlDeviceGetPowerUsage>(GetProcAddress(mod, "nvmlDeviceGetPowerUsage"));
    f.GetPowerLimit = reinterpret_cast<FnNvmlDeviceGetEnforcedPowerLimit>(GetProcAddress(mod, "nvmlDeviceGetEnforcedPowerLimit"));
    f.GetClock      = reinterpret_cast<FnNvmlDeviceGetClockInfo>(GetProcAddress(mod, "nvmlDeviceGetClockInfo"));
    f.GetThrottle   = reinterpret_cast<FnNvmlDeviceGetCurrentClocksThrottleReasons>(GetProcAddress(mod, "nvmlDeviceGetCurrentClocksThrottleReasons"));

    if (!f.Init || !f.GetHandle || f.Init() != kNvmlSuccess) {
        FreeLibrary(mod);
        return;
    }

    NvmlDevice dev = nullptr;
    if (f.GetHandle(0, &dev) != kNvmlSuccess || !dev) {
        if (f.Shutdown) f.Shutdown();
        FreeLibrary(mod);
        return;
    }

    m_nvmlModule = mod;
    m_nvmlDevice0 = dev;
    m_nvmlReady = true;
}

void SensorsCollector::ShutdownNvml() {
    if (m_nvmlReady) {
        if (auto fn = GetNvmlFuncs().Shutdown) fn();
        m_nvmlReady = false;
    }
    if (m_nvmlModule) {
        FreeLibrary(static_cast<HMODULE>(m_nvmlModule));
        m_nvmlModule = nullptr;
    }
    m_nvmlDevice0 = nullptr;
}

SystemSnapshot::SensorsSnapshot SensorsCollector::Capture() {
    SystemSnapshot::SensorsSnapshot snap{};

    // 1. NVIDIA NVML Live GPU Telemetry
    if (m_nvmlReady && m_nvmlDevice0) {
        const auto& f = GetNvmlFuncs();
        auto& g = snap.nvidiaGpu;
        g.available = true;

        char nameBuf[128] = {};
        if (f.GetName && f.GetName(m_nvmlDevice0, nameBuf, sizeof(nameBuf)) == kNvmlSuccess) {
            std::string s(nameBuf);
            g.name.assign(s.begin(), s.end());
        }

        unsigned int val = 0;
        if (f.GetTemp && f.GetTemp(m_nvmlDevice0, kNvmlTempGpu, &val) == kNvmlSuccess) {
            g.temperatureC = val;
        }
        if (f.GetFan && f.GetFan(m_nvmlDevice0, &val) == kNvmlSuccess) {
            g.fanPercent = val;
        }
        if (f.GetPower && f.GetPower(m_nvmlDevice0, &val) == kNvmlSuccess) {
            g.powerWatts = static_cast<double>(val) / 1000.0;
        }
        if (f.GetPowerLimit && f.GetPowerLimit(m_nvmlDevice0, &val) == kNvmlSuccess) {
            g.powerLimitWatts = static_cast<double>(val) / 1000.0;
        }
        if (f.GetClock && f.GetClock(m_nvmlDevice0, kNvmlClockGraphics, &val) == kNvmlSuccess) {
            g.graphicsClockMHz = val;
        }
        if (f.GetClock && f.GetClock(m_nvmlDevice0, kNvmlClockMem, &val) == kNvmlSuccess) {
            g.memoryClockMHz = val;
        }
        unsigned long long throttleMask = 0;
        if (f.GetThrottle && f.GetThrottle(m_nvmlDevice0, &throttleMask) == kNvmlSuccess) {
            g.thermalThrottling = (throttleMask & (kNvmlThrottleHwThermal | kNvmlThrottleSwThermal)) != 0;
            g.powerThrottling   = (throttleMask & kNvmlThrottleSwPowerCap) != 0;
        }
    }

    // 2. ACPI Thermal Zones via PDH
    if (m_pdhReady && m_pdhQuery && m_thermalCounter &&
        PdhCollectQueryData(static_cast<PDH_HQUERY>(m_pdhQuery)) == ERROR_SUCCESS) {
        DWORD bufSize = 0, itemCount = 0;
        PDH_STATUS st = PdhGetFormattedCounterArrayW(
            static_cast<PDH_HCOUNTER>(m_thermalCounter), PDH_FMT_DOUBLE, &bufSize, &itemCount, nullptr);
        if (st == static_cast<PDH_STATUS>(PDH_MORE_DATA) && bufSize > 0) {
            std::vector<uint8_t> raw(bufSize);
            auto* items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(raw.data());
            if (PdhGetFormattedCounterArrayW(
                    static_cast<PDH_HCOUNTER>(m_thermalCounter), PDH_FMT_DOUBLE, &bufSize, &itemCount, items) == ERROR_SUCCESS) {
                for (DWORD i = 0; i < itemCount; ++i) {
                    if (items[i].FmtValue.CStatus != PDH_CSTATUS_VALID_DATA &&
                        items[i].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA) continue;
                    const double kelvin = items[i].FmtValue.doubleValue;
                    if (kelvin > 200.0 && kelvin < 450.0) {
                        SystemSnapshot::ThermalSensorEntry z{};
                        z.name = items[i].szName ? items[i].szName : L"ACPI Zone";
                        z.temperatureC = kelvin - 273.15;
                        snap.acpiZones.push_back(std::move(z));
                    }
                }
            }
        }
    }

    return snap;
}

} // namespace syspulse
