#include "syspulse/timer_resolution_collector.hpp"
#include "syspulse/remediation.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>

#include <algorithm>
#include <cstring>
#include <vector>

namespace syspulse {

namespace {

// Microsoft-Windows-Kernel-Power: {331C3B3A-2005-44C2-AC5E-77220C37D6B4}
constexpr GUID kKernelPowerGuid = { 0x331c3b3a, 0x2005, 0x44c2, { 0xac, 0x5e, 0x77, 0x22, 0x0c, 0x37, 0xd6, 0xb4 } };
constexpr wchar_t kTimerSessionName[] = L"ArgusTimerResolutionTrace";

// Verified via wevtutil gp Microsoft-Windows-Kernel-Power:
// Keyword po:TimerResolution = 0x4000, po:Diagnostic = 0x4
// Event 63 (Task 69) = SystemTimeResolutionChange (live request/release)
// Event 97 (Task 94) = SystemTimeResolutionRequestRundown (CaptureState dump of already-active requests)
constexpr ULONGLONG kTimerKeyword = 0x4004ULL;
constexpr USHORT kEventTimerChange  = 63;
constexpr USHORT kEventTimerRundown = 97;

bool ReadTdhUInt32(PEVENT_RECORD rec, const wchar_t* propName, uint32_t& outVal) {
    PROPERTY_DATA_DESCRIPTOR desc{};
    desc.PropertyName = reinterpret_cast<ULONGLONG>(propName);
    desc.ArrayIndex = ULONG_MAX;
    uint32_t val = 0;
    if (TdhGetProperty(rec, 0, nullptr, 1, &desc, sizeof(val), reinterpret_cast<PBYTE>(&val)) == ERROR_SUCCESS) {
        outVal = val;
        return true;
    }
    return false;
}

} // namespace

TimerResolutionCollector::TimerResolutionCollector() {
    if (RemediationEngine::IsRunningAsAdmin()) {
        StartSession();
    }
}

TimerResolutionCollector::~TimerResolutionCollector() {
    StopSession();
}

void TimerResolutionCollector::StartSession() {
    const size_t propsSize = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(kTimerSessionName) + 64;
    std::vector<uint8_t> buf(propsSize, 0);
    auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
    props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->Wnode.ClientContext = 1;
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

    ControlTraceW(0, kTimerSessionName, props, EVENT_TRACE_CONTROL_STOP);

    std::memset(buf.data(), 0, propsSize);
    props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->Wnode.ClientContext = 1;
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

    TRACEHANDLE hSession = 0;
    if (StartTraceW(&hSession, kTimerSessionName, props) != ERROR_SUCCESS) {
        return;
    }
    m_sessionHandle = hSession;

    // Enable po:TimerResolution (0x4000) and trigger CaptureState rundown for already-active 1ms/0.5ms apps
    EnableTraceEx2(hSession, &kKernelPowerGuid, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
                   TRACE_LEVEL_INFORMATION, kTimerKeyword, 0, 0, nullptr);
    EnableTraceEx2(hSession, &kKernelPowerGuid, EVENT_CONTROL_CODE_CAPTURE_STATE,
                   TRACE_LEVEL_INFORMATION, kTimerKeyword, 0, 0, nullptr);

    EVENT_TRACE_LOGFILEW logFile{};
    logFile.LoggerName = const_cast<LPWSTR>(kTimerSessionName);
    logFile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logFile.Context = this;
    logFile.EventRecordCallback = [](PEVENT_RECORD rec) {
        auto* self = static_cast<TimerResolutionCollector*>(rec->UserContext);
        if (!self || !IsEqualGUID(rec->EventHeader.ProviderId, kKernelPowerGuid)) return;

        const USHORT eid = rec->EventHeader.EventDescriptor.Id;
        if (eid != kEventTimerChange && eid != kEventTimerRundown) return;
        // Event 63 v0 has a different schema (ExecutionState); only v1+ has RequestedResolution + Pid.
        if (eid == kEventTimerChange && rec->EventHeader.EventDescriptor.Version < 1) return;

        // Verified via TdhGetManifestEventInformation on Microsoft-Windows-Kernel-Power:
        // Event 63 v1: [0] RequestedResolution (UINT32), [1] Pid (UINT32), [2] AppNameLength (UINT16), [3] AppName
        // Event 97 v0: [0] RequestedPeriod (UINT32),     [1] Pid (UINT32), [2] AppNameLength (UINT16), [3] AppName
        uint32_t res100ns = 0;
        const wchar_t* resProp = (eid == kEventTimerRundown) ? L"RequestedPeriod" : L"RequestedResolution";
        if (!ReadTdhUInt32(rec, resProp, res100ns)) {
            if (rec->UserDataLength >= 4) {
                std::memcpy(&res100ns, rec->UserData, 4);
            } else {
                return;
            }
        }

        uint32_t pid = 0;
        if (!ReadTdhUInt32(rec, L"Pid", pid)) {
            if (rec->UserDataLength >= 8) {
                std::memcpy(&pid, static_cast<const uint8_t*>(rec->UserData) + 4, 4);
            } else {
                return;
            }
        }
        if (pid <= 4 || pid == 0xFFFFFFFFU) return;

        // Event 63 v1 sets RequestedResolution = 0 when a process releases its timer request (timeEndPeriod).
        const double ms = static_cast<double>(res100ns) / 10000.0;
        std::lock_guard lk(self->m_mutex);
        if (res100ns == 0 || ms >= 10.0) {
            self->m_pidRequestedMs.erase(pid);
        } else if (ms > 0.1 && ms <= 5.0) {
            self->m_pidRequestedMs[pid] = ms;
        }
    };

    const TRACEHANDLE hTrace = OpenTraceW(&logFile);
    if (hTrace == INVALID_PROCESSTRACE_HANDLE) {
        StopSession();
        return;
    }

    m_traceHandle = hTrace;
    m_active.store(true, std::memory_order_release);
    m_thread = std::thread([hTrace]() {
        TRACEHANDLE handles[1] = { hTrace };
        ProcessTrace(handles, 1, nullptr, nullptr);
    });
}

void TimerResolutionCollector::StopSession() {
    m_active.store(false, std::memory_order_release);
    if (m_traceHandle != 0) {
        CloseTrace(static_cast<TRACEHANDLE>(m_traceHandle));
        m_traceHandle = 0;
    }
    if (m_sessionHandle != 0) {
        const size_t propsSize = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(kTimerSessionName) + 64;
        std::vector<uint8_t> buf(propsSize, 0);
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
        props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
        props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
        ControlTraceW(static_cast<TRACEHANDLE>(m_sessionHandle), kTimerSessionName, props, EVENT_TRACE_CONTROL_STOP);
        m_sessionHandle = 0;
    }
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

std::vector<TimerResolutionOffender> TimerResolutionCollector::Capture(
    const std::unordered_map<uint32_t, std::wstring>& pidToName,
    const std::unordered_set<uint32_t>& alivePids) {
    std::vector<TimerResolutionOffender> out;
    std::lock_guard lk(m_mutex);

    for (auto it = m_pidRequestedMs.begin(); it != m_pidRequestedMs.end(); ) {
        if (!alivePids.contains(it->first)) {
            it = m_pidRequestedMs.erase(it);
        } else {
            TimerResolutionOffender o{};
            o.pid = it->first;
            o.requestedMs = it->second;
            if (auto nit = pidToName.find(o.pid); nit != pidToName.end()) {
                o.processName = nit->second;
            } else {
                o.processName = L"PID " + std::to_wstring(o.pid);
            }
            out.push_back(std::move(o));
            ++it;
        }
    }

    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
        return a.requestedMs < b.requestedMs;
    });
    return out;
}

} // namespace syspulse
