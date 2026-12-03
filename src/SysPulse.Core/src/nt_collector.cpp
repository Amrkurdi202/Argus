#include "syspulse/nt_collector.hpp"
#include "syspulse/cpu_topology.hpp"
#include "syspulse/remediation.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Psapi.h>
#include <winternl.h>

#include <algorithm>
#include <cstring>
#include <unordered_set>

namespace syspulse {

namespace {

constexpr LONG kStatusInfoLengthMismatch = static_cast<LONG>(0xC0000004L);

// Undocumented / semi-documented SYSTEM_INFORMATION_CLASS values on x64 Windows
constexpr SYSTEM_INFORMATION_CLASS kSysProcessInfo = static_cast<SYSTEM_INFORMATION_CLASS>(5);
constexpr SYSTEM_INFORMATION_CLASS kSysProcessorPerfInfo = static_cast<SYSTEM_INFORMATION_CLASS>(8);
constexpr SYSTEM_INFORMATION_CLASS kSysPoolTagInfo = static_cast<SYSTEM_INFORMATION_CLASS>(22);
constexpr SYSTEM_INFORMATION_CLASS kSysMemoryListInfo = static_cast<SYSTEM_INFORMATION_CLASS>(80);

struct NtProcessorPerformanceInfo {
    LARGE_INTEGER IdleTime;
    LARGE_INTEGER KernelTime; // Includes IdleTime!
    LARGE_INTEGER UserTime;
    LARGE_INTEGER DpcTime;
    LARGE_INTEGER InterruptTime;
    ULONG InterruptCount;
};

struct NtPoolTagEntry {
    union {
        UCHAR Tag[4];
        ULONG TagUlong;
    };
    ULONG PagedAllocs;
    ULONG PagedFrees;
    SIZE_T PagedUsed;
    ULONG NonPagedAllocs;
    ULONG NonPagedFrees;
    SIZE_T NonPagedUsed;
};

struct NtPoolTagInformation {
    ULONG Count;
    NtPoolTagEntry TagInfo[1];
};

struct NtMemoryListInformation {
    ULONG_PTR ZeroPageCount;
    ULONG_PTR FreePageCount;
    ULONG_PTR ModifiedPageCount;
    ULONG_PTR ModifiedNoWritePageCount;
    ULONG_PTR BadPageCount;
    ULONG_PTR PageCountByPriority[8];
    ULONG_PTR RepurposedPagesByPriority[8];
    ULONG_PTR ModifiedPageCountPageFile;
};

// Full x64 layout of SYSTEM_PROCESS_INFORMATION
struct NtSystemProcessInfo {
    ULONG NextEntryOffset;
    ULONG NumberOfThreads;
    LARGE_INTEGER WorkingSetPrivateSize;
    ULONG HardFaultCount;
    ULONG NumberOfThreadsHighWatermark;
    ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime;
    LARGE_INTEGER UserTime;
    LARGE_INTEGER KernelTime;
    UNICODE_STRING ImageName;
    LONG BasePriority;
    HANDLE UniqueProcessId;
    HANDLE InheritedFromUniqueProcessId;
    ULONG HandleCount;
    ULONG SessionId;
    ULONG_PTR UniqueProcessKey;
    SIZE_T PeakVirtualSize;
    SIZE_T VirtualSize;
    ULONG PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
    SIZE_T PrivatePageCount;
    LARGE_INTEGER ReadOperationCount;
    LARGE_INTEGER WriteOperationCount;
    LARGE_INTEGER OtherOperationCount;
    LARGE_INTEGER ReadTransferCount;
    LARGE_INTEGER WriteTransferCount;
    LARGE_INTEGER OtherTransferCount;
};

// x64 SYSTEM_THREAD_INFORMATION (80 bytes, contiguous right after NtSystemProcessInfo)
struct NtSystemThreadInfo {
    LARGE_INTEGER KernelTime;
    LARGE_INTEGER UserTime;
    LARGE_INTEGER CreateTime;
    ULONG WaitTime;
    PVOID StartAddress;
    CLIENT_ID ClientId;
    LONG Priority;
    LONG BasePriority;
    ULONG ContextSwitches;
    ULONG ThreadState;
    ULONG WaitReason;
};

using FnNtQuerySystemInformation = NTSTATUS(NTAPI*)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG, PULONG);
using FnNtQueryTimerResolution = NTSTATUS(NTAPI*)(PULONG, PULONG, PULONG);

struct NtApiTable {
    FnNtQuerySystemInformation QuerySystemInfo = nullptr;
    FnNtQueryTimerResolution QueryTimerRes = nullptr;

    NtApiTable() {
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        if (ntdll) {
            QuerySystemInfo = reinterpret_cast<FnNtQuerySystemInformation>(
                GetProcAddress(ntdll, "NtQuerySystemInformation"));
            QueryTimerRes = reinterpret_cast<FnNtQueryTimerResolution>(
                GetProcAddress(ntdll, "NtQueryTimerResolution"));
        }
    }
};

const NtApiTable& NtApi() {
    static NtApiTable api;
    return api;
}

bool QuerySystemInfoDynamic(SYSTEM_INFORMATION_CLASS cls, std::vector<uint8_t>& buf, ULONG& outLen) {
    const auto fn = NtApi().QuerySystemInfo;
    if (!fn) return false;

    if (buf.empty()) buf.resize(256 * 1024);

    for (int attempt = 0; attempt < 6; ++attempt) {
        ULONG retLen = 0;
        const NTSTATUS st = fn(cls, buf.data(), static_cast<ULONG>(buf.size()), &retLen);
        if (st >= 0) {
            outLen = retLen > 0 ? retLen : static_cast<ULONG>(buf.size());
            return true;
        }
        if (st == kStatusInfoLengthMismatch) {
            const size_t newSize = std::max<size_t>(retLen + 65536, buf.size() * 2);
            buf.resize(newSize);
            continue;
        }
        return false;
    }
    return false;
}

} // namespace

NtTelemetryCollector::NtTelemetryCollector() {
    RemediationEngine::EnableDiagnosticPrivileges();
    m_topology = QueryCpuTopology();
    m_ramHw = QueryRamHardwareInfo();

    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    m_qpcFreq = freq.QuadPart > 0 ? static_cast<uint64_t>(freq.QuadPart) : 1;

    // Pre-size reusable arenas to avoid steady-state allocations
    m_processBuffer.resize(1024 * 1024);
    m_poolBuffer.resize(256 * 1024);
    m_corePerfBuffer.resize(std::max<uint32_t>(m_topology.logicalCores, 1) * sizeof(NtProcessorPerformanceInfo));
}

NtTelemetryCollector::~NtTelemetryCollector() = default;

SystemSnapshot NtTelemetryCollector::CaptureSnapshot() {
    LARGE_INTEGER startQpc{};
    QueryPerformanceCounter(&startQpc);
    const uint64_t nowQpc = static_cast<uint64_t>(startQpc.QuadPart);

    const double elapsedSec = (m_lastQpc > 0 && nowQpc > m_lastQpc)
        ? static_cast<double>(nowQpc - m_lastQpc) / static_cast<double>(m_qpcFreq)
        : 0.0;

    SystemSnapshot snap{};
    snap.timestampRdtsc = ReadTsc();

    CaptureMemoryAndPools(snap);
    CaptureCoreUtilization(snap);
    CaptureTimerResolution(snap);
    CaptureProcesses(snap, nowQpc, elapsedSec);

    // Phase 2 & 3 collectors (slow sources refresh every 10 ticks ~15s or on demand)
    const bool refreshSlow = m_forceSlowRefresh || (m_tickCount == 0) || ((m_tickCount % 10) == 0);
    m_forceSlowRefresh = false;
    m_tickCount++;

    if (refreshSlow) {
        m_cachedStorage = m_storageCollector.Capture();
        m_cachedStartupPower = m_startupPowerCollector.Capture();
        m_cachedHardwareAudit = m_hardwareAuditCollector.Capture(m_topology, m_cachedStorage);
        m_cachedHardwareIntegrity = m_hardwareIntegrityCollector.Capture(m_cachedStorage, m_lastBadMemoryPages);
    }
    snap.storage = m_cachedStorage;
    snap.startupPower = m_cachedStartupPower;
    snap.hardwareAudit = m_cachedHardwareAudit;
    snap.hardwareIntegrity = m_cachedHardwareIntegrity;

    std::unordered_map<uint32_t, GpuCollector::PerProcessGpuUsage> perProcGpu;
    snap.gpu = m_gpuCollector.Capture(perProcGpu);

    std::unordered_map<uint32_t, NetworkCollector::PerProcessNetCounts> perProcNet;
    snap.network = m_networkCollector.Capture(elapsedSec, perProcNet);

    snap.etwSecurity = m_etwCollector.Capture(elapsedSec, refreshSlow);
    snap.sensors = m_sensorsCollector.Capture();

    // Merge per-process GPU, Network, Storage totals, and Defender metrics
    double totalReadMB = 0.0, totalWriteMB = 0.0;
    uint64_t totalPdhVramBytes = 0;
    for (auto& p : snap.processes) {
        totalReadMB += p.diskReadMBps;
        totalWriteMB += p.diskWriteMBps;

        if (auto it = perProcGpu.find(p.pid); it != perProcGpu.end()) {
            p.gpuDedicatedVramBytes = it->second.dedicatedVramBytes;
            p.gpuPercent = it->second.gpuPercent;
            totalPdhVramBytes += it->second.dedicatedVramBytes;
        }
        if (auto it = perProcNet.find(p.pid); it != perProcNet.end()) {
            p.tcpConnectionCount = it->second.tcpCount;
            p.udpEndpointCount = it->second.udpCount;
        }
        if (_wcsicmp(p.name.c_str(), L"MsMpEng.exe") == 0) {
            snap.etwSecurity.defenderPid = p.pid;
            snap.etwSecurity.defenderCpuPercent = p.cpuPercent;
            snap.etwSecurity.defenderRamBytes = p.workingSetBytes;
            snap.etwSecurity.defenderDiskMBps = p.diskReadMBps + p.diskWriteMBps;
            snap.etwSecurity.avProcesses.push_back({ p.pid, p.name, L"Windows Defender", p.cpuPercent, p.workingSetBytes, p.diskReadMBps + p.diskWriteMBps });
        } else {
            static const std::pair<const wchar_t*, const wchar_t*> kAvVendors[] = {
                { L"CSFalconService.exe",  L"CrowdStrike Falcon" },
                { L"SentinelAgent.exe",    L"SentinelOne EDR" },
                { L"FortiESNAC.exe",       L"FortiClient" },
                { L"fcappdb.exe",          L"FortiClient AV" },
                { L"FortiTray.exe",        L"FortiClient" },
                { L"avp.exe",              L"Kaspersky AV" },
                { L"ekrn.exe",             L"ESET Security" },
                { L"bdagent.exe",          L"Bitdefender" },
                { L"vsserv.exe",           L"Bitdefender" },
                { L"McShield.exe",         L"McAfee / Trellix" },
                { L"SophosHealth.exe",     L"Sophos Endpoint" },
                { L"MBAMService.exe",      L"Malwarebytes" },
                { L"CylanceSvc.exe",       L"Cylance EDR" },
                { L"cb.exe",               L"Carbon Black EDR" },
                { L"SepMasterService.exe", L"Symantec Endpoint" },
                { L"AvastSvc.exe",         L"Avast Antivirus" },
                { L"avgsvc.exe",           L"AVG Antivirus" }
            };
            for (const auto& [exe, vendor] : kAvVendors) {
                if (_wcsicmp(p.name.c_str(), exe) == 0) {
                    snap.etwSecurity.avProcesses.push_back({ p.pid, p.name, vendor, p.cpuPercent, p.workingSetBytes, p.diskReadMBps + p.diskWriteMBps });
                    break;
                }
            }
        }
    }
    snap.storage.totalReadMBps = totalReadMB;
    snap.storage.totalWriteMBps = totalWriteMB;
    if (!snap.gpu.adapters.empty() && totalPdhVramBytes > snap.gpu.adapters[0].dedicatedVramUsedBytes) {
        auto& g0 = snap.gpu.adapters[0];
        g0.dedicatedVramUsedBytes = totalPdhVramBytes;
        if (g0.dedicatedVramLimitBytes > 0) {
            g0.vramUsagePercent = std::clamp(
                static_cast<double>(g0.dedicatedVramUsedBytes) * 100.0 /
                static_cast<double>(g0.dedicatedVramLimitBytes), 0.0, 100.0);
        }
    }

    m_lastQpc = nowQpc;

    LARGE_INTEGER endQpc{};
    QueryPerformanceCounter(&endQpc);
    snap.collectorDurationUs = ((static_cast<uint64_t>(endQpc.QuadPart) - nowQpc) * 1'000'000ULL) / m_qpcFreq;
    return snap;
}

void NtTelemetryCollector::CaptureTimerResolution(SystemSnapshot& out) {
    const auto fn = NtApi().QueryTimerRes;
    if (!fn) return;
    ULONG maxRes = 0, minRes = 0, curRes = 0;
    if (fn(&maxRes, &minRes, &curRes) >= 0) {
        // Values are in 100-nanosecond units
        out.timerResolutionMs = static_cast<double>(curRes) / 10000.0;
        out.minTimerResolutionMs = static_cast<double>(minRes) / 10000.0;
    }
}

void NtTelemetryCollector::CaptureMemoryAndPools(SystemSnapshot& out) {
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        out.totalPhysicalBytes = mem.ullTotalPhys;
        out.availablePhysicalBytes = mem.ullAvailPhys;
        out.usedPhysicalBytes = mem.ullTotalPhys - mem.ullAvailPhys;
        out.ramUsagePercent = mem.ullTotalPhys > 0
            ? (static_cast<double>(out.usedPhysicalBytes) * 100.0 / static_cast<double>(mem.ullTotalPhys))
            : 0.0;
    }

    PERFORMANCE_INFORMATION pi{};
    pi.cb = sizeof(pi);
    if (GetPerformanceInfo(&pi, sizeof(pi))) {
        const uint64_t pageSize = pi.PageSize;
        out.commitTotalBytes = pi.CommitTotal * pageSize;
        out.commitLimitBytes = pi.CommitLimit * pageSize;
        out.commitPercent = out.commitLimitBytes > 0
            ? (static_cast<double>(out.commitTotalBytes) * 100.0 / static_cast<double>(out.commitLimitBytes))
            : 0.0;
        out.kernelPagedBytes = pi.KernelPaged * pageSize;
        out.kernelNonPagedBytes = pi.KernelNonpaged * pageSize;
        out.totalHandles = pi.HandleCount;
        out.totalProcesses = pi.ProcessCount;
        out.totalThreads = pi.ThreadCount;
    }

    // Standby & Modified lists via SystemMemoryListInformation (requires admin/SeProfileSingleProcessPrivilege)
    if (NtApi().QuerySystemInfo) {
        NtMemoryListInformation mli{};
        ULONG retLen = 0;
        if (NtApi().QuerySystemInfo(kSysMemoryListInfo, &mli, sizeof(mli), &retLen) >= 0) {
            uint64_t standbyPages = 0;
            for (int i = 0; i < 8; ++i) standbyPages += mli.PageCountByPriority[i];
            out.standbyBytes = standbyPages * 4096ULL;
            out.modifiedBytes = (mli.ModifiedPageCount + mli.ModifiedNoWritePageCount) * 4096ULL;
            m_lastBadMemoryPages = static_cast<uint64_t>(mli.BadPageCount);
        }
    }

    // Kernel Pool Tags (top 25 consumers by total paged + non-paged bytes)
    ULONG poolLen = 0;
    if (QuerySystemInfoDynamic(kSysPoolTagInfo, m_poolBuffer, poolLen) && poolLen >= sizeof(ULONG)) {
        const auto* info = reinterpret_cast<const NtPoolTagInformation*>(m_poolBuffer.data());
        const size_t maxEntries = (poolLen - sizeof(ULONG)) / sizeof(NtPoolTagEntry);
        const size_t count = std::min<size_t>(info->Count, maxEntries);

        std::vector<PoolTagEntry> tags;
        tags.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            const auto& src = info->TagInfo[i];
            if (src.PagedUsed == 0 && src.NonPagedUsed == 0) continue;
            PoolTagEntry e{};
            for (int c = 0; c < 4; ++c) {
                const unsigned char ch = src.Tag[c];
                e.tag[c] = (ch >= 32 && ch <= 126) ? static_cast<char>(ch) : '.';
            }
            e.tag[4] = '\0';
            e.pagedUsedBytes = src.PagedUsed;
            e.nonPagedUsedBytes = src.NonPagedUsed;
            e.pagedAllocs = src.PagedAllocs;
            e.nonPagedAllocs = src.NonPagedAllocs;
            tags.push_back(e);
        }

        std::partial_sort(
            tags.begin(),
            tags.begin() + std::min<size_t>(25, tags.size()),
            tags.end(),
            [](const PoolTagEntry& a, const PoolTagEntry& b) {
                return (a.nonPagedUsedBytes + a.pagedUsedBytes) > (b.nonPagedUsedBytes + b.pagedUsedBytes);
            });
        if (tags.size() > 25) tags.resize(25);
        out.topPoolTags = std::move(tags);
    }
}

void NtTelemetryCollector::CaptureCoreUtilization(SystemSnapshot& out) {
    const uint32_t coreCount = std::max<uint32_t>(m_topology.logicalCores, 1);
    const ULONG needed = coreCount * sizeof(NtProcessorPerformanceInfo);
    if (m_corePerfBuffer.size() < needed) {
        m_corePerfBuffer.resize(needed);
    }

    ULONG retLen = 0;
    if (!NtApi().QuerySystemInfo ||
        NtApi().QuerySystemInfo(kSysProcessorPerfInfo, m_corePerfBuffer.data(), needed, &retLen) < 0) {
        return;
    }

    const uint32_t actualCores = std::min<uint32_t>(coreCount, retLen / sizeof(NtProcessorPerformanceInfo));
    const auto* perf = reinterpret_cast<const NtProcessorPerformanceInfo*>(m_corePerfBuffer.data());

    const bool hasBaseline = (m_prevCoreTimes.size() == actualCores);
    if (!hasBaseline) {
        m_prevCoreTimes.resize(actualCores);
    }

    out.cores.resize(actualCores);
    double sumTotal = 0.0;

    for (uint32_t i = 0; i < actualCores; ++i) {
        const uint64_t idle = static_cast<uint64_t>(perf[i].IdleTime.QuadPart);
        const uint64_t kernel = static_cast<uint64_t>(perf[i].KernelTime.QuadPart);
        const uint64_t user = static_cast<uint64_t>(perf[i].UserTime.QuadPart);
        const uint64_t dpc = static_cast<uint64_t>(perf[i].DpcTime.QuadPart);
        const uint64_t intr = static_cast<uint64_t>(perf[i].InterruptTime.QuadPart);

        auto& c = out.cores[i];
        c.coreIndex = i;

        if (hasBaseline) {
            const auto& prev = m_prevCoreTimes[i];
            const uint64_t dIdle = idle - prev.idleTime;
            const uint64_t dKernel = kernel - prev.kernelTime;
            const uint64_t dUser = user - prev.userTime;
            const uint64_t dDpc = dpc - prev.dpcTime;
            const uint64_t dIntr = intr - prev.interruptTime;

            const uint64_t dTotal = dKernel + dUser;
            if (dTotal > 0) {
                const uint64_t dBusy = (dTotal > dIdle) ? (dTotal - dIdle) : 0;
                const uint64_t dKernelBusy = (dKernel > dIdle) ? (dKernel - dIdle) : 0;
                c.totalPercent = std::clamp(static_cast<double>(dBusy) * 100.0 / static_cast<double>(dTotal), 0.0, 100.0);
                c.kernelPercent = std::clamp(static_cast<double>(dKernelBusy) * 100.0 / static_cast<double>(dTotal), 0.0, 100.0);
                c.userPercent = std::clamp(static_cast<double>(dUser) * 100.0 / static_cast<double>(dTotal), 0.0, 100.0);
                c.dpcPercent = std::clamp(static_cast<double>(dDpc) * 100.0 / static_cast<double>(dTotal), 0.0, 100.0);
                c.interruptPercent = std::clamp(static_cast<double>(dIntr) * 100.0 / static_cast<double>(dTotal), 0.0, 100.0);
            }
            sumTotal += c.totalPercent;
        }

        m_prevCoreTimes[i] = {idle, kernel, user, dpc, intr};
    }

    if (hasBaseline && actualCores > 0) {
        out.totalCpuPercent = sumTotal / static_cast<double>(actualCores);
    }
}

void NtTelemetryCollector::CaptureProcesses(SystemSnapshot& out, uint64_t nowQpc, double elapsedSeconds) {
    ULONG retLen = 0;
    if (!QuerySystemInfoDynamic(kSysProcessInfo, m_processBuffer, retLen)) {
        return;
    }

    const uint32_t logicalCores = std::max<uint32_t>(m_topology.logicalCores, 1);
    std::unordered_set<uint32_t> alivePids;
    alivePids.reserve(512);
    std::unordered_map<uint32_t, std::wstring> pidToName;
    pidToName.reserve(512);
    std::unordered_map<uint32_t, uint32_t> tidToPid;
    tidToPid.reserve(4096);
    std::vector<RawThreadWaitCandidate> kernelWaitCandidates;
    kernelWaitCandidates.reserve(32);

    size_t offset = 0;
    while (offset < retLen) {
        const auto* spi = reinterpret_cast<const NtSystemProcessInfo*>(m_processBuffer.data() + offset);
        const uint32_t pid = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(spi->UniqueProcessId));

        if (pid != 0) {
            alivePids.insert(pid);

            ProcessSnapshot ps{};
            ps.pid = pid;
            ps.parentPid = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(spi->InheritedFromUniqueProcessId));
            if (spi->ImageName.Buffer && spi->ImageName.Length > 0) {
                ps.name.assign(spi->ImageName.Buffer, spi->ImageName.Length / sizeof(wchar_t));
            } else {
                ps.name = (pid == 4) ? L"System" : L"Unknown";
            }

            ps.workingSetBytes = spi->WorkingSetSize;
            ps.privateBytes = static_cast<uint64_t>(spi->WorkingSetPrivateSize.QuadPart > 0
                ? spi->WorkingSetPrivateSize.QuadPart
                : static_cast<LONGLONG>(spi->PrivatePageCount * 4096ULL));
            ps.pagefileBytes = spi->PagefileUsage;
            ps.threadCount = spi->NumberOfThreads;
            ps.handleCount = spi->HandleCount;
            ps.basePriority = static_cast<uint32_t>(spi->BasePriority);

            // CPU % & Disk I/O deltas
            const uint64_t curKernel = static_cast<uint64_t>(spi->KernelTime.QuadPart);
            const uint64_t curUser = static_cast<uint64_t>(spi->UserTime.QuadPart);
            const uint64_t curRead = static_cast<uint64_t>(spi->ReadTransferCount.QuadPart);
            const uint64_t curWrite = static_cast<uint64_t>(spi->WriteTransferCount.QuadPart);
            const uint64_t curOps = static_cast<uint64_t>(spi->ReadOperationCount.QuadPart + spi->WriteOperationCount.QuadPart);
            auto& prev = m_prevProcessStats[pid];

            if (prev.sampleTimeQpc > 0 && elapsedSeconds > 0.05) {
                const uint64_t dTime100ns = (curKernel - prev.kernelTime) + (curUser - prev.userTime);
                const double cpuSec = static_cast<double>(dTime100ns) / 10'000'000.0;
                ps.cpuPercent = std::clamp((cpuSec / (elapsedSeconds * logicalCores)) * 100.0, 0.0, 100.0);

                const uint64_t dRead = (curRead >= prev.readBytes) ? (curRead - prev.readBytes) : 0;
                const uint64_t dWrite = (curWrite >= prev.writeBytes) ? (curWrite - prev.writeBytes) : 0;
                const uint64_t dOps = (curOps >= prev.ioOps) ? (curOps - prev.ioOps) : 0;
                ps.diskReadMBps = static_cast<double>(dRead) / (1024.0 * 1024.0 * elapsedSeconds);
                ps.diskWriteMBps = static_cast<double>(dWrite) / (1024.0 * 1024.0 * elapsedSeconds);
                ps.diskIops = static_cast<double>(dOps) / elapsedSeconds;
            }
            prev.kernelTime = curKernel;
            prev.userTime = curUser;
            prev.readBytes = curRead;
            prev.writeBytes = curWrite;
            prev.ioOps = curOps;
            prev.sampleTimeQpc = nowQpc;

            // Rolling memory leak slope (MB/min) via AVX2-accelerated linear regression.
            // Require >= 20 samples (~30s) AND sustained growth in the second half so one-time
            // startup/warmup allocations do not trigger false-positive leak alerts.
            const double privMB = static_cast<double>(ps.privateBytes) / (1024.0 * 1024.0);
            prev.privateMBHistory.push_back(privMB);
            if (prev.privateMBHistory.size() > 40) {
                prev.privateMBHistory.pop_front();
            }
            // Exempt Windows MemCompression from leak alerts (it intentionally holds compressed RAM pages)
            const bool isMemCompression = (_wcsicmp(ps.name.c_str(), L"MemCompression") == 0);
            if (!isMemCompression && prev.privateMBHistory.size() >= 20 && elapsedSeconds > 0.1) {
                std::vector<double> series(prev.privateMBHistory.begin(), prev.privateMBHistory.end());
                const auto fullStats = ComputeSeriesStats(series);
                const size_t half = series.size() / 2;
                const auto recentStats = ComputeSeriesStats(std::span<const double>(series.data() + half, series.size() - half));
                if (fullStats.slopePerStep > 0.0 && recentStats.slopePerStep > 0.05) {
                    ps.leakRateMBPerMin = (std::min(fullStats.slopePerStep, recentStats.slopePerStep) / elapsedSeconds) * 60.0;
                }
            }

            // GDI/USER object counts & protection status (best-effort; skipped if access denied)
            HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (hProc) {
                ps.gdiObjectCount = GetGuiResources(hProc, GR_GDIOBJECTS);
                ps.userObjectCount = GetGuiResources(hProc, GR_USEROBJECTS);

                BOOL isCrit = FALSE;
                if (IsProcessCritical(hProc, &isCrit)) {
                    ps.isCritical = (isCrit != FALSE);
                }

                DWORD pathLen = MAX_PATH;
                wchar_t pathBuf[MAX_PATH] = {};
                if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &pathLen)) {
                    ps.imagePath.assign(pathBuf, pathLen);
                }
                CloseHandle(hProc);
            }

            ps.isProtected = ps.isCritical || RemediationEngine::IsProtectedSystemProcess(pid, ps.name);
            pidToName[pid] = ps.name;

            // Walk contiguous SYSTEM_THREAD_INFORMATION array to populate tid->pid for ETW FileIO attribution
            // and check non-protected user processes for universal memory/paging stalls (1, 2, 3)
            const size_t entryEnd = (spi->NextEntryOffset != 0) ? (offset + spi->NextEntryOffset) : retLen;
            const size_t threadsStart = offset + sizeof(NtSystemProcessInfo);
            if (threadsStart + sizeof(NtSystemThreadInfo) <= entryEnd) {
                const size_t maxThreads = (entryEnd - threadsStart) / sizeof(NtSystemThreadInfo);
                const size_t nThreads = std::min<size_t>(spi->NumberOfThreads, maxThreads);
                const auto* threads = reinterpret_cast<const NtSystemThreadInfo*>(m_processBuffer.data() + threadsStart);
                for (size_t t = 0; t < nThreads; ++t) {
                    const uint32_t tid = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(threads[t].ClientId.UniqueThread));
                    if (tid == 0) continue;
                    tidToPid[tid] = pid;
                    if (!ps.isProtected) {
                        const ULONG st = threads[t].ThreadState;
                        const ULONG wr = threads[t].WaitReason;
                        if (st == 5 && (wr == 1 || wr == 2 || wr == 3)) {
                            kernelWaitCandidates.push_back({ pid, tid, wr, ps.name });
                        }
                    }
                }
            }

            out.processes.push_back(std::move(ps));
        }

        if (spi->NextEntryOffset == 0) break;
        offset += spi->NextEntryOffset;
    }

    // Share tid->pid and pid->name maps with ETW FileIO storm collector + capture high-frequency timer offenders
    m_etwCollector.UpdateThreadMap(std::move(tidToPid), pidToName);
    out.timerOffenders = m_timerCollector.Capture(pidToName, alivePids);

    // Run focused Freeze, Deadlock & Kernel-Stall detector (WCT + IsHungAppWindow + DLL resolver)
    out.stalledThreads = m_threadStallDetector.Detect(kernelWaitCandidates, pidToName);

    // Prune exited PIDs from delta map
    for (auto it = m_prevProcessStats.begin(); it != m_prevProcessStats.end(); ) {
        if (!alivePids.contains(it->first)) {
            it = m_prevProcessStats.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace syspulse
