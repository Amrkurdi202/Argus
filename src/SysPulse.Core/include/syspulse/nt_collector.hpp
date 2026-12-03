#pragma once

#include "types.hpp"
#include "storage_collector.hpp"
#include "gpu_collector.hpp"
#include "network_collector.hpp"
#include "etw_events_collector.hpp"
#include "startup_power_collector.hpp"
#include "sensors_collector.hpp"
#include "thread_stall_detector.hpp"
#include "hardware_audit_collector.hpp"
#include "hardware_integrity.hpp"
#include "timer_resolution_collector.hpp"

#include <deque>
#include <unordered_map>
#include <vector>

namespace syspulse {

/// Low-level x86-64 Windows telemetry collector combining direct ntdll.dll calls,
/// NVMe SMART/Storage, DXGI/PDH GPU, IP Helper Network, Real-Time Kernel ETW,
/// Event Log, and Minifilter diagnostics.
class NtTelemetryCollector {
public:
    NtTelemetryCollector();
    ~NtTelemetryCollector();

    NtTelemetryCollector(const NtTelemetryCollector&) = delete;
    NtTelemetryCollector& operator=(const NtTelemetryCollector&) = delete;

    /// Captures a full system & per-process snapshot.
    /// The first call initializes delta baselines; subsequent calls report accurate rates.
    SystemSnapshot CaptureSnapshot();

    /// Forces slow-cadence collectors (Storage, Startup, Services, Power, Event Log) to refresh on the next tick.
    void ForceRefreshSlowSources() noexcept { m_forceSlowRefresh = true; }

    const CpuTopologyInfo& Topology() const noexcept { return m_topology; }
    const RamHardwareInfo& RamHardware() const noexcept { return m_ramHw; }

private:
    struct PrevProcessStats {
        uint64_t kernelTime = 0;
        uint64_t userTime = 0;
        uint64_t readBytes = 0;
        uint64_t writeBytes = 0;
        uint64_t ioOps = 0;
        uint64_t sampleTimeQpc = 0;
        std::deque<double> privateMBHistory; // Rolling history for leak slope detection
    };

    struct PrevCoreTimes {
        uint64_t idleTime = 0;
        uint64_t kernelTime = 0;
        uint64_t userTime = 0;
        uint64_t dpcTime = 0;
        uint64_t interruptTime = 0;
    };

    void CaptureMemoryAndPools(SystemSnapshot& out);
    void CaptureCoreUtilization(SystemSnapshot& out);
    void CaptureProcesses(SystemSnapshot& out, uint64_t nowQpc, double elapsedSeconds);
    void CaptureTimerResolution(SystemSnapshot& out);

    CpuTopologyInfo m_topology;
    RamHardwareInfo m_ramHw;

    // Phase 2 subsystem collectors
    StorageCollector m_storageCollector;
    GpuCollector m_gpuCollector;
    NetworkCollector m_networkCollector;
    EtwAndSecurityCollector m_etwCollector;
    StartupAndPowerCollector m_startupPowerCollector;
    SensorsCollector m_sensorsCollector;
    ThreadStallDetector m_threadStallDetector;
    HardwareAuditCollector m_hardwareAuditCollector;
    HardwareIntegrityCollector m_hardwareIntegrityCollector;
    TimerResolutionCollector m_timerCollector;

    StorageSnapshot m_cachedStorage;
    SystemSnapshot::StartupAndPowerSnapshot m_cachedStartupPower;
    SystemSnapshot::HardwareAuditSnapshot m_cachedHardwareAudit;
    SystemSnapshot::HardwareIntegritySnapshot m_cachedHardwareIntegrity;
    uint64_t m_lastBadMemoryPages = 0;
    uint64_t m_tickCount = 0;
    bool m_forceSlowRefresh = false;

    // Reusable arena buffers (zero alloc on steady-state ticks)
    std::vector<uint8_t> m_processBuffer;
    std::vector<uint8_t> m_poolBuffer;
    std::vector<uint8_t> m_corePerfBuffer;

    uint64_t m_qpcFreq = 1;
    uint64_t m_lastQpc = 0;
    std::vector<PrevCoreTimes> m_prevCoreTimes;
    std::unordered_map<uint32_t, PrevProcessStats> m_prevProcessStats;
};

} // namespace syspulse
