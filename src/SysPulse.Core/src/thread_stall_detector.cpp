#include "syspulse/thread_stall_detector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <Psapi.h>
#include <wct.h>
#include <winternl.h>

#include <algorithm>
#include <unordered_set>

namespace syspulse {

namespace {

using FnNtQueryInformationThread = NTSTATUS(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
constexpr ULONG kThreadQuerySetWin32StartAddress = 9;

struct HungWindowHit {
    uint32_t pid = 0;
    uint32_t tid = 0;
    std::wstring title;
};

BOOL CALLBACK EnumHungWindowsProc(HWND hwnd, LPARAM lParam) {
    if (!IsWindowVisible(hwnd)) return TRUE;
    const int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return TRUE;
    if (!IsHungAppWindow(hwnd)) return TRUE;

    DWORD pid = 0;
    const DWORD tid = GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0 || pid == GetCurrentProcessId()) return TRUE;

    std::wstring title(static_cast<size_t>(len) + 1, L'\0');
    const int copied = GetWindowTextW(hwnd, title.data(), len + 1);
    title.resize(copied > 0 ? static_cast<size_t>(copied) : 0);

    auto* hits = reinterpret_cast<std::vector<HungWindowHit>*>(lParam);
    hits->push_back({ pid, tid, std::move(title) });
    return TRUE;
}

std::wstring WctObjectTypeToString(WCT_OBJECT_TYPE t) {
    switch (t) {
        case WctCriticalSectionType: return L"CriticalSection";
        case WctSendMessageType:     return L"SendMessage";
        case WctMutexType:           return L"Mutex";
        case WctAlpcType:            return L"ALPC/RPC";
        case WctComType:             return L"COM";
        case WctThreadWaitType:      return L"ThreadWait";
        case WctProcessWaitType:     return L"ProcessWait";
        case WctSocketIoType:        return L"SocketIO";
        case WctSmbIoType:           return L"NetworkShare(SMB)";
        default:                     return L"WaitObject";
    }
}

} // namespace

ThreadStallDetector::ThreadStallDetector() {
    m_wctSession = OpenThreadWaitChainSession(0, nullptr);
}

ThreadStallDetector::~ThreadStallDetector() {
    if (m_wctSession) {
        CloseThreadWaitChainSession(static_cast<HWCT>(m_wctSession));
        m_wctSession = nullptr;
    }
}

std::wstring ThreadStallDetector::WaitReasonToString(uint32_t reason) {
    switch (reason) {
        case 1:  return L"FreePage (RAM Exhausted)";
        case 2:  return L"PageIn (Disk Read Stall)";
        case 3:  return L"PoolAllocation (Kernel Pool)";
        case 17: return L"WrFastMutex (Kernel Lock)";
        case 18: return L"WrPageIn (Disk/Pagefile Stall)";
        case 20: return L"WrPushLock (NTFS/Kernel Lock)";
        case 23: return L"WrResource (Filesystem/Driver Lock)";
        default: return L"KernelWait";
    }
}

std::wstring ThreadStallDetector::ResolveThreadOwningModule(uint32_t pid, uint32_t tid) {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    auto fn = ntdll ? reinterpret_cast<FnNtQueryInformationThread>(GetProcAddress(ntdll, "NtQueryInformationThread")) : nullptr;
    if (!fn) return {};

    HANDLE hThread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, tid);
    if (!hThread) return {};

    uintptr_t startAddr = 0;
    const NTSTATUS st = fn(hThread, kThreadQuerySetWin32StartAddress, &startAddr, sizeof(startAddr), nullptr);
    CloseHandle(hThread);
    if (st < 0 || startAddr == 0) return {};

    HANDLE hProc = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hProc) return {};

    std::wstring result;
    HMODULE mods[256];
    DWORD needed = 0;
    if (EnumProcessModulesEx(hProc, mods, sizeof(mods), &needed, LIST_MODULES_ALL)) {
        const size_t count = std::min<size_t>(needed / sizeof(HMODULE), 256);
        for (size_t i = 0; i < count; ++i) {
            MODULEINFO mi{};
            if (GetModuleInformation(hProc, mods[i], &mi, sizeof(mi))) {
                const uintptr_t base = reinterpret_cast<uintptr_t>(mi.lpBaseOfDll);
                if (startAddr >= base && startAddr < base + mi.SizeOfImage) {
                    wchar_t nameBuf[MAX_PATH] = {};
                    if (GetModuleBaseNameW(hProc, mods[i], nameBuf, MAX_PATH) > 0) {
                        result = nameBuf;
                    }
                    break;
                }
            }
        }
    }
    CloseHandle(hProc);
    return result;
}

std::vector<SystemSnapshot::HungOrStalledThreadInfo> ThreadStallDetector::Detect(
    const std::vector<RawThreadWaitCandidate>& kernelWaitCandidates,
    const std::unordered_map<uint32_t, std::wstring>& pidToName) {

    std::vector<SystemSnapshot::HungOrStalledThreadInfo> results;
    std::unordered_set<uint64_t> seenKeys;
    const uint64_t nowMs = GetTickCount64();

    auto runWctAndModule = [&](SystemSnapshot::HungOrStalledThreadInfo& info) {
        info.owningModule = ResolveThreadOwningModule(info.pid, info.tid);
        if (!m_wctSession) return;

        WAITCHAIN_NODE_INFO nodes[WCT_MAX_NODE_COUNT]{};
        DWORD nodeCount = WCT_MAX_NODE_COUNT;
        BOOL isCycle = FALSE;
        if (GetThreadWaitChain(static_cast<HWCT>(m_wctSession), 0, WCTP_GETINFO_ALL_FLAGS,
                               info.tid, &nodeCount, nodes, &isCycle)) {
            info.isDeadlockCycle = (isCycle != FALSE);
            if (info.isDeadlockCycle) {
                info.stallKind = L"Deadlock";
            }
            for (DWORD i = 0; i < nodeCount; ++i) {
                if (nodes[i].ObjectType == WctThreadType) {
                    const uint32_t otherPid = nodes[i].ThreadObject.ProcessId;
                    if (otherPid != 0 && otherPid != info.pid && info.blockerPid == 0) {
                        info.blockerPid = otherPid;
                        if (auto it = pidToName.find(otherPid); it != pidToName.end()) {
                            info.blockerName = it->second;
                        } else {
                            info.blockerName = L"PID " + std::to_wstring(otherPid);
                        }
                        if (!info.isDeadlockCycle) {
                            info.stallKind = L"Blocked by Process";
                        }
                    }
                } else if (info.waitReason.empty() || info.waitReason == L"UI Frozen") {
                    info.waitReason = WctObjectTypeToString(nodes[i].ObjectType);
                }
            }
        }
    };

    // 1. Hung top-level UI windows (guaranteed user-visible freeze >5s)
    std::vector<HungWindowHit> hungWindows;
    EnumWindows(EnumHungWindowsProc, reinterpret_cast<LPARAM>(&hungWindows));
    for (const auto& hw : hungWindows) {
        if (results.size() >= 8) break;
        const uint64_t key = (static_cast<uint64_t>(hw.pid) << 32) | hw.tid;
        if (!seenKeys.insert(key).second) continue;

        SystemSnapshot::HungOrStalledThreadInfo info{};
        info.pid = hw.pid;
        info.tid = hw.tid;
        if (auto it = pidToName.find(hw.pid); it != pidToName.end()) info.processName = it->second;
        else info.processName = L"Unknown";
        info.windowTitle = hw.title;
        info.stallKind = L"Hung UI";
        info.waitReason = L"UI Frozen";
        info.waitSeconds = 5;
        runWctAndModule(info);
        results.push_back(std::move(info));
    }

    // 2. Kernel / Disk I/O Stall candidates persisting >= 5 seconds
    std::unordered_set<uint64_t> activeKernelKeys;
    for (const auto& c : kernelWaitCandidates) {
        if (c.pid <= 4 || c.pid == GetCurrentProcessId()) continue;
        const uint64_t key = (static_cast<uint64_t>(c.pid) << 32) | c.tid;
        activeKernelKeys.insert(key);

        auto [it, inserted] = m_stallFirstSeenMs.emplace(key, nowMs);
        const uint64_t elapsedMs = (nowMs >= it->second) ? (nowMs - it->second) : 0;
        if (elapsedMs >= 5000 && results.size() < 10 && seenKeys.insert(key).second) {
            SystemSnapshot::HungOrStalledThreadInfo info{};
            info.pid = c.pid;
            info.tid = c.tid;
            info.processName = c.processName;
            info.stallKind = L"Kernel/IO Stall";
            info.waitReason = WaitReasonToString(c.waitReason);
            info.waitSeconds = static_cast<uint32_t>(elapsedMs / 1000);
            runWctAndModule(info);
            results.push_back(std::move(info));
        }
    }

    // Prune threads that are no longer stalled
    for (auto it = m_stallFirstSeenMs.begin(); it != m_stallFirstSeenMs.end(); ) {
        if (!activeKernelKeys.contains(it->first)) {
            it = m_stallFirstSeenMs.erase(it);
        } else {
            ++it;
        }
    }

    return results;
}

} // namespace syspulse
