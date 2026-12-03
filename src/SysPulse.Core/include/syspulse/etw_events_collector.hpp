#pragma once

#include "types.hpp"
#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

namespace syspulse {

/// Manages:
/// 1. Real-time Kernel ETW session (DPC, ISR, DiskIO, NetworkTcpIp) when running as Admin
/// 2. Windows Event Log critical/error aggregator (WHEA, Disk, GPU TDR, Service crashes)
/// 3. Filesystem Minifilter Driver enumerator (AV/Security filter stack via fltlib.dll)
class EtwAndSecurityCollector {
public:
    EtwAndSecurityCollector();
    ~EtwAndSecurityCollector();

    EtwAndSecurityCollector(const EtwAndSecurityCollector&) = delete;
    EtwAndSecurityCollector& operator=(const EtwAndSecurityCollector&) = delete;

    EtwAndSecuritySnapshot Capture(double elapsedSeconds, bool refreshSlowSources);

    /// Updates the fast tid -> (pid, name) lookup table from NtTelemetryCollector
    /// so ETW FileIo_Create events can pinpoint the exact app triggering AV scans.
    void UpdateThreadMap(
        std::unordered_map<uint32_t, uint32_t> tidToPid,
        std::unordered_map<uint32_t, std::wstring> pidToName);

private:
    void StartKernelEtw();
    void StopKernelEtw();
    void QueryMinifilters(std::vector<MinifilterInfo>& out);
    void QueryEventLogErrors(std::vector<EventLogSummaryItem>& out);

    std::atomic<bool> m_etwActive{ false };
    std::atomic<uint64_t> m_dpcCount{ 0 };
    std::atomic<uint64_t> m_isrCount{ 0 };
    std::atomic<uint64_t> m_diskCount{ 0 };
    std::atomic<uint64_t> m_netCount{ 0 };
    std::atomic<uint64_t> m_fileIoCount{ 0 };
    std::atomic<uint64_t> m_maxDpcUsBits{ 0 }; // Stored as uint64_t microsecond * 10

    // Hot-folder FileIO Create attribution (detects AV minifilter file-open storms + trigger PID)
    std::vector<std::pair<std::wstring, std::wstring>> m_dosDeviceMap; // \Device\HarddiskVolumeX -> C:
    std::mutex m_hotFolderMutex;
    struct FolderOpBucket {
        uint64_t totalOps = 0;
        std::unordered_map<uint32_t, uint64_t> opsByPid;
    };
    std::unordered_map<std::wstring, FolderOpBucket> m_folderOpCounts;

    std::mutex m_tidMapMutex;
    std::unordered_map<uint32_t, uint32_t> m_tidToPid;
    std::unordered_map<uint32_t, std::wstring> m_pidToName;

    uint64_t m_sessionHandle = 0;
    uint64_t m_traceHandle = 0;
    std::thread m_etwThread;

    // Cached slow-cadence data (refreshed every ~15s)
    std::vector<MinifilterInfo> m_cachedMinifilters;
    std::vector<EventLogSummaryItem> m_cachedErrors;
    bool m_slowInitialized = false;
};

} // namespace syspulse
