#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

namespace syspulse {

/// Manages temporary outbound network blocks per executable path using the
/// native Windows Filtering Platform (WFP, fwpuclnt.dll) with a dynamic session
/// (FWPM_SESSION_FLAG_DYNAMIC) so rules auto-clean if SysPulse exits.
class WfpNetworkBlocker {
public:
    WfpNetworkBlocker() = default;
    ~WfpNetworkBlocker();

    WfpNetworkBlocker(const WfpNetworkBlocker&) = delete;
    WfpNetworkBlocker& operator=(const WfpNetworkBlocker&) = delete;

    /// Blocks outbound IPv4 + IPv6 connections for the given executable path.
    bool BlockExecutable(const std::wstring& exePath, std::wstring& outMessage);

    /// Removes all active temporary WFP block rules created by this session.
    uint32_t UnblockAll();

    uint32_t ActiveBlockCount() const;

private:
    bool EnsureSession(std::wstring& outError);

    mutable std::mutex m_mutex;
    void* m_engineHandle = nullptr;
    std::unordered_map<std::wstring, std::pair<uint64_t, uint64_t>> m_filterIds; // exePath -> (v4FilterId, v6FilterId)
};

} // namespace syspulse
