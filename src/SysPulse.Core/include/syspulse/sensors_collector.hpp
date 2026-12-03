#pragma once

#include "types.hpp"

namespace syspulse {

/// Safe user-mode hardware sensor collector:
/// 1. Dynamically loads NVIDIA nvml.dll (if present) for live GPU temp, fan %,
///    power draw/limit (Watts), core/mem clocks (MHz), and throttle flags.
/// 2. Queries Windows ACPI Thermal Zones via PDH (\Thermal Zone Information(*)\Temperature).
class SensorsCollector {
public:
    SensorsCollector();
    ~SensorsCollector();

    SensorsCollector(const SensorsCollector&) = delete;
    SensorsCollector& operator=(const SensorsCollector&) = delete;

    SystemSnapshot::SensorsSnapshot Capture();

private:
    void InitNvml();
    void ShutdownNvml();

    void* m_nvmlModule = nullptr;
    void* m_nvmlDevice0 = nullptr;
    bool m_nvmlReady = false;

    void* m_pdhQuery = nullptr;
    void* m_thermalCounter = nullptr;
    bool m_pdhReady = false;
};

} // namespace syspulse
