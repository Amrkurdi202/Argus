#pragma once

#include "types.hpp"
#include <unordered_map>

namespace syspulse {

/// Collects DXGI 1.6 GPU adapter limits & live VRAM budgets, display refresh-rate checks,
/// and per-process Dedicated VRAM & GPU Engine utilization via reusable PDH counters.
class GpuCollector {
public:
    GpuCollector();
    ~GpuCollector();

    GpuCollector(const GpuCollector&) = delete;
    GpuCollector& operator=(const GpuCollector&) = delete;

    struct PerProcessGpuUsage {
        uint64_t dedicatedVramBytes = 0;
        double gpuPercent = 0.0;
    };

    GpuSnapshot Capture(std::unordered_map<uint32_t, PerProcessGpuUsage>& outPerProcess);

private:
    void* m_pdhQuery = nullptr;
    void* m_vramCounter = nullptr;
    void* m_engineCounter = nullptr;
    bool m_pdhReady = false;
};

} // namespace syspulse
