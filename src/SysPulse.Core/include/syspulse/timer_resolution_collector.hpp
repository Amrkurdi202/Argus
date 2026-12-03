#pragma once

#include "types.hpp"
#include <atomic>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace syspulse {

/// Subscribes to Microsoft-Windows-Kernel-Power ETW with CaptureState rundown
/// to identify the exact processes currently requesting high-frequency Windows
/// timer resolutions (e.g. 1.0 ms or 0.5 ms via timeBeginPeriod / NtSetTimerResolution).
class TimerResolutionCollector {
public:
    TimerResolutionCollector();
    ~TimerResolutionCollector();

    TimerResolutionCollector(const TimerResolutionCollector&) = delete;
    TimerResolutionCollector& operator=(const TimerResolutionCollector&) = delete;

    std::vector<TimerResolutionOffender> Capture(
        const std::unordered_map<uint32_t, std::wstring>& pidToName,
        const std::unordered_set<uint32_t>& alivePids);

    bool IsActive() const noexcept { return m_active.load(std::memory_order_acquire); }

private:
    void StartSession();
    void StopSession();

    std::atomic<bool> m_active{ false };
    uint64_t m_sessionHandle = 0;
    uint64_t m_traceHandle = 0;
    std::thread m_thread;

    std::mutex m_mutex;
    std::unordered_map<uint32_t, double> m_pidRequestedMs; // pid -> requested resolution in ms
};

} // namespace syspulse
