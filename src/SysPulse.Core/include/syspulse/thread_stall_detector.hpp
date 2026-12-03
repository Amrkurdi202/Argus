#pragma once

#include "types.hpp"
#include <unordered_map>
#include <vector>

namespace syspulse {

struct RawThreadWaitCandidate {
    uint32_t pid = 0;
    uint32_t tid = 0;
    uint32_t waitReason = 0;
    std::wstring processName;
};

/// Focused, zero-noise Freeze, Deadlock & Kernel-Stall detector combining:
/// 1. IsHungAppWindow (visible UI windows frozen >5s)
/// 2. Zero-syscall SYSTEM_THREAD_INFORMATION abnormal kernel/IO wait filter (>5s)
/// 3. Windows Wait Chain Traversal (WCT) for deadlock cycles & cross-process blockers
/// 4. NtQueryInformationThread + EnumProcessModulesEx for owning DLL attribution
class ThreadStallDetector {
public:
    ThreadStallDetector();
    ~ThreadStallDetector();

    ThreadStallDetector(const ThreadStallDetector&) = delete;
    ThreadStallDetector& operator=(const ThreadStallDetector&) = delete;

    std::vector<SystemSnapshot::HungOrStalledThreadInfo> Detect(
        const std::vector<RawThreadWaitCandidate>& kernelWaitCandidates,
        const std::unordered_map<uint32_t, std::wstring>& pidToName);

private:
    static std::wstring ResolveThreadOwningModule(uint32_t pid, uint32_t tid);
    static std::wstring WaitReasonToString(uint32_t reason);

    void* m_wctSession = nullptr;
    std::unordered_map<uint64_t, uint64_t> m_stallFirstSeenMs; // (pid<<32|tid) -> GetTickCount64()
};

} // namespace syspulse
