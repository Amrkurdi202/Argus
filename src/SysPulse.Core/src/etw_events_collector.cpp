#include "syspulse/etw_events_collector.hpp"
#include "syspulse/remediation.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <evntrace.h>
#include <evntcons.h>
#include <winevt.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <map>
#include <vector>

namespace syspulse {

namespace {

// Kernel ETW Provider GUIDs
// PerfInfo (DPC / ISR): {CE1DBFB4-137E-4DA6-87B0-3F59AA102CBC}
constexpr GUID kPerfInfoGuid = { 0xce1dbfb4, 0x137e, 0x4da6, { 0x87, 0xb0, 0x3f, 0x59, 0xaa, 0x10, 0x2c, 0xbc } };
// DiskIo: {3D6FA8D4-FE05-11D0-9DDA-00C04FD7BA7C}
constexpr GUID kDiskIoGuid   = { 0x3d6fa8d4, 0xfe05, 0x11d0, { 0x9d, 0xda, 0x00, 0xc0, 0x4f, 0xd7, 0xba, 0x7c } };
// TcpIp: {9A280AC0-C8E0-11D1-84E2-00C04FB998A2}
constexpr GUID kTcpIpGuid    = { 0x9a280ac0, 0xc8e0, 0x11d1, { 0x84, 0xe2, 0x00, 0xc0, 0x4f, 0xb9, 0x98, 0xa2 } };
// FileIo: {90CBDC39-4A3E-11D1-84F4-0000F80464E3}
constexpr GUID kFileIoGuid   = { 0x90cbdc39, 0x4a3e, 0x11d1, { 0x84, 0xf4, 0x00, 0x00, 0xf8, 0x04, 0x64, 0xe3 } };

std::vector<std::pair<std::wstring, std::wstring>> BuildDosDeviceMap() {
    std::vector<std::pair<std::wstring, std::wstring>> map;
    const DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if ((mask & (1u << i)) == 0) continue;
        wchar_t drive[3] = { static_cast<wchar_t>(L'A' + i), L':', L'\0' };
        wchar_t target[MAX_PATH] = {};
        if (QueryDosDeviceW(drive, target, MAX_PATH) > 0) {
            map.emplace_back(target, drive);
        }
    }
    return map;
}

std::wstring NormalizeToTopFolder(
    const wchar_t* ntPath,
    size_t maxChars,
    const std::vector<std::pair<std::wstring, std::wstring>>& dosMap) {
    if (!ntPath || maxChars < 4) return {};
    size_t len = 0;
    while (len < maxChars && ntPath[len] != L'\0') ++len;
    if (len < 4) return {};

    std::wstring path(ntPath, len);
    // Translate \Device\HarddiskVolumeX\... -> C:\...
    for (const auto& [dev, letter] : dosMap) {
        if (path.size() > dev.size() &&
            _wcsnicmp(path.c_str(), dev.c_str(), dev.size()) == 0 &&
            path[dev.size()] == L'\\') {
            path = letter + path.substr(dev.size());
            break;
        }
    }
    // Strip filename -> keep up to 3 folder levels (e.g. C:\workspace\Performance)
    const auto lastSlash = path.find_last_of(L'\\');
    if (lastSlash == std::wstring::npos || lastSlash < 3) return {};
    path.resize(lastSlash);

    // Trim to at most 3 path segments after drive root so build subdirs roll up cleanly
    size_t slashes = 0;
    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == L'\\') {
            slashes++;
            if (slashes == 4) {
                path.resize(i);
                break;
            }
        }
    }
    return path;
}

constexpr wchar_t kEtwSessionName[] = L"SysPulseKernelTrace";

// Minimal fltlib.dll dynamic types (avoids requiring WDK fltUser.h)
struct FltFilterFullInfoHeader {
    ULONG NextEntryOffset;
    ULONG FrameID;
    ULONG NumberOfInstances;
    USHORT FilterNameLength;
    wchar_t FilterNameBuffer[1];
};

using FnFilterFindFirst = HRESULT(WINAPI*)(ULONG, LPVOID, DWORD, LPDWORD, LPHANDLE);
using FnFilterFindNext = HRESULT(WINAPI*)(HANDLE, ULONG, LPVOID, DWORD, LPDWORD);
using FnFilterFindClose = HRESULT(WINAPI*)(HANDLE);

std::wstring ExtractXmlTag(const std::wstring& xml, const std::wstring& openTag, const std::wstring& closeTag) {
    const auto p1 = xml.find(openTag);
    if (p1 == std::wstring::npos) return {};
    const auto start = p1 + openTag.size();
    const auto p2 = xml.find(closeTag, start);
    if (p2 == std::wstring::npos) return {};
    return xml.substr(start, p2 - start);
}

std::wstring ExtractProviderName(const std::wstring& xml) {
    const auto p = xml.find(L"<Provider Name='");
    if (p == std::wstring::npos) return L"Unknown";
    const auto start = p + 16;
    const auto end = xml.find(L'\'', start);
    if (end == std::wstring::npos) return L"Unknown";
    return xml.substr(start, end - start);
}

} // namespace

EtwAndSecurityCollector::EtwAndSecurityCollector() {
    m_dosDeviceMap = BuildDosDeviceMap();
    if (RemediationEngine::IsRunningAsAdmin()) {
        StartKernelEtw();
    }
}

EtwAndSecurityCollector::~EtwAndSecurityCollector() {
    StopKernelEtw();
}

void EtwAndSecurityCollector::StartKernelEtw() {
    const size_t propsSize = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(kEtwSessionName) + 64;
    std::vector<uint8_t> buf(propsSize, 0);
    auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
    props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->Wnode.ClientContext = 1; // QPC clock
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE | EVENT_TRACE_SYSTEM_LOGGER_MODE;
    props->EnableFlags = EVENT_TRACE_FLAG_DISK_IO | EVENT_TRACE_FLAG_NETWORK_TCPIP |
                         EVENT_TRACE_FLAG_DPC | EVENT_TRACE_FLAG_INTERRUPT |
                         EVENT_TRACE_FLAG_FILE_IO_INIT;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

    // Stop any leftover session with the same name first
    ControlTraceW(0, kEtwSessionName, props, EVENT_TRACE_CONTROL_STOP);

    std::memset(buf.data(), 0, propsSize);
    props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->Wnode.ClientContext = 1;
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE | EVENT_TRACE_SYSTEM_LOGGER_MODE;
    props->EnableFlags = EVENT_TRACE_FLAG_DISK_IO | EVENT_TRACE_FLAG_NETWORK_TCPIP |
                         EVENT_TRACE_FLAG_DPC | EVENT_TRACE_FLAG_INTERRUPT |
                         EVENT_TRACE_FLAG_FILE_IO_INIT;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

    TRACEHANDLE hSession = 0;
    const ULONG st = StartTraceW(&hSession, kEtwSessionName, props);
    if (st != ERROR_SUCCESS) {
        return;
    }
    m_sessionHandle = hSession;

    EVENT_TRACE_LOGFILEW logFile{};
    logFile.LoggerName = const_cast<LPWSTR>(kEtwSessionName);
    logFile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logFile.Context = this;
    logFile.EventRecordCallback = [](PEVENT_RECORD rec) {
        auto* self = static_cast<EtwAndSecurityCollector*>(rec->UserContext);
        if (!self) return;

        const GUID& g = rec->EventHeader.ProviderId;
        if (IsEqualGUID(g, kPerfInfoGuid)) {
            const UCHAR op = rec->EventHeader.EventDescriptor.Opcode;
            // DPC opcodes: 66 (ThreadedDPC), 68 (DPC), 69 (TimerDPC); ISR opcode: 67
            if (op == 67) {
                self->m_isrCount.fetch_add(1, std::memory_order_relaxed);
            } else if (op == 66 || op == 68 || op == 69) {
                self->m_dpcCount.fetch_add(1, std::memory_order_relaxed);
                // Payload starts with InitialTime (8 bytes, QPC) on x64 PerfInfo DPC events
                if (rec->UserDataLength >= 8) {
                    uint64_t initialTime = 0;
                    std::memcpy(&initialTime, rec->UserData, 8);
                    const uint64_t endTime = static_cast<uint64_t>(rec->EventHeader.TimeStamp.QuadPart);
                    if (endTime > initialTime) {
                        // Roughly convert 100ns / QPC delta (bounded sanity check < 500ms)
                        static LARGE_INTEGER s_freq = [] {
                            LARGE_INTEGER f{};
                            QueryPerformanceFrequency(&f);
                            return f;
                        }();
                        if (s_freq.QuadPart > 0) {
                            const uint64_t us10 = ((endTime - initialTime) * 10'000'000ULL) / static_cast<uint64_t>(s_freq.QuadPart);
                            if (us10 < 5'000'000ULL) {
                                uint64_t cur = self->m_maxDpcUsBits.load(std::memory_order_relaxed);
                                while (us10 > cur && !self->m_maxDpcUsBits.compare_exchange_weak(cur, us10, std::memory_order_relaxed)) {}
                            }
                        }
                    }
                }
            }
        } else if (IsEqualGUID(g, kDiskIoGuid)) {
            self->m_diskCount.fetch_add(1, std::memory_order_relaxed);
        } else if (IsEqualGUID(g, kTcpIpGuid)) {
            self->m_netCount.fetch_add(1, std::memory_order_relaxed);
        } else if (IsEqualGUID(g, kFileIoGuid)) {
            self->m_fileIoCount.fetch_add(1, std::memory_order_relaxed);
            // Opcode 64 = FileIo_Create (synchronous file-open intercepted by AV minifilters)
            if (rec->EventHeader.EventDescriptor.Opcode == 64 && rec->UserDataLength > 34) {
                const auto* raw = static_cast<const uint8_t*>(rec->UserData);
                uint32_t ttid = 0;
                std::memcpy(&ttid, raw + 16, sizeof(uint32_t));
                uint32_t pid = rec->EventHeader.ProcessId;
                if ((pid == 0 || pid == 0xFFFFFFFFU) && ttid != 0) {
                    std::lock_guard tlk(self->m_tidMapMutex);
                    if (auto it = self->m_tidToPid.find(ttid); it != self->m_tidToPid.end()) {
                        pid = it->second;
                    } else {
                        pid = 0;
                    }
                }

                const auto* pathPtr = reinterpret_cast<const wchar_t*>(raw + 32);
                const size_t maxWchars = (rec->UserDataLength - 32) / sizeof(wchar_t);
                std::wstring folder = NormalizeToTopFolder(pathPtr, maxWchars, self->m_dosDeviceMap);
                if (!folder.empty() && folder.size() >= 3 && folder[1] == L':') {
                    std::lock_guard lk(self->m_hotFolderMutex);
                    if (self->m_folderOpCounts.size() < 512 || self->m_folderOpCounts.contains(folder)) {
                        auto& bucket = self->m_folderOpCounts[folder];
                        bucket.totalOps++;
                        if (pid != 0 && pid != 0xFFFFFFFFU) {
                            bucket.opsByPid[pid]++;
                        }
                    }
                }
            }
        }
    };

    const TRACEHANDLE hTrace = OpenTraceW(&logFile);
    if (hTrace == INVALID_PROCESSTRACE_HANDLE) {
        StopKernelEtw();
        return;
    }

    m_traceHandle = hTrace;
    m_etwActive.store(true, std::memory_order_release);
    m_etwThread = std::thread([hTrace]() {
        TRACEHANDLE handles[1] = { hTrace };
        ProcessTrace(handles, 1, nullptr, nullptr);
    });
}

void EtwAndSecurityCollector::StopKernelEtw() {
    m_etwActive.store(false, std::memory_order_release);
    if (m_traceHandle != 0) {
        CloseTrace(static_cast<TRACEHANDLE>(m_traceHandle));
        m_traceHandle = 0;
    }
    if (m_sessionHandle != 0) {
        const size_t propsSize = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(kEtwSessionName) + 64;
        std::vector<uint8_t> buf(propsSize, 0);
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
        props->Wnode.BufferSize = static_cast<ULONG>(propsSize);
        props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
        ControlTraceW(static_cast<TRACEHANDLE>(m_sessionHandle), kEtwSessionName, props, EVENT_TRACE_CONTROL_STOP);
        m_sessionHandle = 0;
    }
    if (m_etwThread.joinable()) {
        m_etwThread.join();
    }
}

void EtwAndSecurityCollector::QueryMinifilters(std::vector<MinifilterInfo>& out) {
    out.clear();
    HMODULE flt = LoadLibraryW(L"fltlib.dll");
    if (!flt) return;

    auto fnFirst = reinterpret_cast<FnFilterFindFirst>(GetProcAddress(flt, "FilterFindFirst"));
    auto fnNext  = reinterpret_cast<FnFilterFindNext>(GetProcAddress(flt, "FilterFindNext"));
    auto fnClose = reinterpret_cast<FnFilterFindClose>(GetProcAddress(flt, "FilterFindClose"));
    if (!fnFirst || !fnNext || !fnClose) {
        FreeLibrary(flt);
        return;
    }

    std::vector<uint8_t> buf(4096);
    DWORD bytesRet = 0;
    HANDLE hFind = INVALID_HANDLE_VALUE;
    // FilterFullInformation = 0
    HRESULT hr = fnFirst(0, buf.data(), static_cast<DWORD>(buf.size()), &bytesRet, &hFind);
    while (SUCCEEDED(hr)) {
        const auto* info = reinterpret_cast<const FltFilterFullInfoHeader*>(buf.data());
        MinifilterInfo m{};
        m.frameId = info->FrameID;
        if (info->FilterNameLength > 0 && info->FilterNameLength < 512) {
            m.name.assign(info->FilterNameBuffer, info->FilterNameLength / sizeof(wchar_t));
        }
        out.push_back(std::move(m));
        hr = fnNext(hFind, 0, buf.data(), static_cast<DWORD>(buf.size()), &bytesRet);
    }
    if (hFind != INVALID_HANDLE_VALUE) {
        fnClose(hFind);
    }
    FreeLibrary(flt);
}

void EtwAndSecurityCollector::QueryEventLogErrors(std::vector<EventLogSummaryItem>& out) {
    out.clear();

    struct Key {
        std::wstring logName;
        std::wstring provider;
        uint32_t eventId;
        bool operator<(const Key& o) const {
            if (logName != o.logName) return logName < o.logName;
            if (provider != o.provider) return provider < o.provider;
            return eventId < o.eventId;
        }
    };
    std::map<Key, EventLogSummaryItem> grouped;

    // Query Critical (1) and Error (2) events from the last 24 hours (86400000 ms)
    constexpr wchar_t kXPath[] = L"*[System[(Level=1 or Level=2) and TimeCreated[timediff(@SystemTime) <= 86400000]]]";

    for (const wchar_t* channel : { L"System", L"Application" }) {
        EVT_HANDLE hQuery = EvtQuery(nullptr, channel, kXPath, EvtQueryChannelPath | EvtQueryReverseDirection);
        if (!hQuery) continue;

        EVT_HANDLE events[32] = {};
        DWORD returned = 0;
        int scanned = 0;
        while (scanned < 128 && EvtNext(hQuery, 32, events, 2000, 0, &returned)) {
            for (DWORD i = 0; i < returned; ++i) {
                DWORD bufUsed = 0, propCount = 0;
                EvtRender(nullptr, events[i], EvtRenderEventXml, 0, nullptr, &bufUsed, &propCount);
                if (bufUsed > 0 && bufUsed < 32768) {
                    std::wstring xml(bufUsed / sizeof(wchar_t), L'\0');
                    if (EvtRender(nullptr, events[i], EvtRenderEventXml, bufUsed, xml.data(), &bufUsed, &propCount)) {
                        const std::wstring prov = ExtractProviderName(xml);
                        const std::wstring idStr = ExtractXmlTag(xml, L"<EventID", L"</EventID>");
                        uint32_t eid = 0;
                        if (auto gt = idStr.find(L'>'); gt != std::wstring::npos) {
                            eid = static_cast<uint32_t>(std::wcstoul(idStr.c_str() + gt + 1, nullptr, 10));
                        }
                        const std::wstring lvlStr = ExtractXmlTag(xml, L"<Level>", L"</Level>");
                        const std::wstring level = (lvlStr == L"1") ? L"Critical" : L"Error";

                        Key k{ channel, prov, eid };
                        auto& item = grouped[k];
                        if (item.count24h == 0) {
                            item.logName = channel;
                            item.provider = prov;
                            item.eventId = eid;
                            item.level = level;
                        }
                        item.count24h++;
                    }
                }
                EvtClose(events[i]);
                scanned++;
            }
        }
        EvtClose(hQuery);
    }

    for (auto& [k, v] : grouped) {
        out.push_back(std::move(v));
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
        return a.count24h > b.count24h;
    });
    if (out.size() > 25) out.resize(25);
}

void EtwAndSecurityCollector::UpdateThreadMap(
    std::unordered_map<uint32_t, uint32_t> tidToPid,
    std::unordered_map<uint32_t, std::wstring> pidToName) {
    std::lock_guard lk(m_tidMapMutex);
    m_tidToPid = std::move(tidToPid);
    m_pidToName = std::move(pidToName);
}

EtwAndSecuritySnapshot EtwAndSecurityCollector::Capture(double elapsedSeconds, bool refreshSlowSources) {
    EtwAndSecuritySnapshot snap{};
    snap.etwSessionActive = m_etwActive.load(std::memory_order_acquire);

    const uint64_t dDpc  = m_dpcCount.exchange(0, std::memory_order_relaxed);
    const uint64_t dIsr  = m_isrCount.exchange(0, std::memory_order_relaxed);
    const uint64_t dDisk = m_diskCount.exchange(0, std::memory_order_relaxed);
    const uint64_t dNet  = m_netCount.exchange(0, std::memory_order_relaxed);
    const uint64_t dFile = m_fileIoCount.exchange(0, std::memory_order_relaxed);
    const uint64_t maxDpc10 = m_maxDpcUsBits.exchange(0, std::memory_order_relaxed);

    if (elapsedSeconds > 0.05) {
        snap.etwDpcEventsPerSec    = static_cast<uint64_t>(static_cast<double>(dDpc) / elapsedSeconds);
        snap.etwIsrEventsPerSec    = static_cast<uint64_t>(static_cast<double>(dIsr) / elapsedSeconds);
        snap.etwDiskEventsPerSec   = static_cast<uint64_t>(static_cast<double>(dDisk) / elapsedSeconds);
        snap.etwNetEventsPerSec    = static_cast<uint64_t>(static_cast<double>(dNet) / elapsedSeconds);
        snap.etwFileIoEventsPerSec = static_cast<uint64_t>(static_cast<double>(dFile) / elapsedSeconds);
    }
    snap.maxDpcLatencyUs = static_cast<double>(maxDpc10) / 10.0;

    // Drain hot-folder counts and rank top 10 highest-churn directories with root-cause trigger PID
    {
        std::unordered_map<std::wstring, FolderOpBucket> localCounts;
        {
            std::lock_guard lk(m_hotFolderMutex);
            localCounts.swap(m_folderOpCounts);
        }
        std::unordered_map<uint32_t, std::wstring> pidNamesCopy;
        {
            std::lock_guard tlk(m_tidMapMutex);
            pidNamesCopy = m_pidToName;
        }
        auto isAvExe = [](const std::wstring& n) {
            return _wcsicmp(n.c_str(), L"MsMpEng.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"CSFalconService.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"SentinelAgent.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"fcappdb.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"avp.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"ekrn.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"bdagent.exe") == 0 ||
                   _wcsicmp(n.c_str(), L"McShield.exe") == 0;
        };
        if (elapsedSeconds > 0.05 && !localCounts.empty()) {
            for (const auto& [folder, bucket] : localCounts) {
                const uint64_t rate = static_cast<uint64_t>(static_cast<double>(bucket.totalOps) / elapsedSeconds);
                if (rate == 0) continue;

                uint32_t bestPid = 0;
                uint64_t bestOps = 0;
                for (const auto& [pid, cnt] : bucket.opsByPid) {
                    if (cnt > bestOps) {
                        bestOps = cnt;
                        bestPid = pid;
                    }
                }
                HotFolderEntry entry{};
                entry.folderPath = folder;
                entry.fileOpsPerSec = rate;
                entry.topTriggerPid = bestPid;
                if (bestPid != 0) {
                    if (auto it = pidNamesCopy.find(bestPid); it != pidNamesCopy.end()) {
                        entry.topTriggerName = it->second;
                    } else {
                        entry.topTriggerName = L"PID " + std::to_wstring(bestPid);
                    }
                    entry.triggeredByAvSelf = isAvExe(entry.topTriggerName);
                }
                snap.hotFolders.push_back(std::move(entry));
            }
            std::sort(snap.hotFolders.begin(), snap.hotFolders.end(), [](const auto& a, const auto& b) {
                return a.fileOpsPerSec > b.fileOpsPerSec;
            });
            if (snap.hotFolders.size() > 10) snap.hotFolders.resize(10);
        }
    }

    if (!m_slowInitialized || refreshSlowSources) {
        QueryMinifilters(m_cachedMinifilters);
        QueryEventLogErrors(m_cachedErrors);
        m_slowInitialized = true;
    }

    snap.minifilters = m_cachedMinifilters;
    snap.recentErrors = m_cachedErrors;
    return snap;
}

} // namespace syspulse
