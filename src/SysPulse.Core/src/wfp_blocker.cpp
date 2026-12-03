#include "syspulse/wfp_blocker.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <Windows.h>
#include <fwpmu.h>

#include <format>

namespace syspulse {

WfpNetworkBlocker::~WfpNetworkBlocker() {
    UnblockAll();
    std::lock_guard lock(m_mutex);
    if (m_engineHandle) {
        FwpmEngineClose0(m_engineHandle);
        m_engineHandle = nullptr;
    }
}

bool WfpNetworkBlocker::EnsureSession(std::wstring& outError) {
    if (m_engineHandle) return true;

    FWPM_SESSION0 session{};
    session.flags = FWPM_SESSION_FLAG_DYNAMIC; // Auto-cleanup all filters on app exit
    session.displayData.name = const_cast<wchar_t*>(L"Argus Temporary Blocker");

    HANDLE hEngine = nullptr;
    const DWORD res = FwpmEngineOpen0(nullptr, RPC_C_AUTHN_WINNT, nullptr, &session, &hEngine);
    if (res != ERROR_SUCCESS || !hEngine) {
        outError = L"Failed to open Windows Filtering Platform (requires Administrator privileges).";
        return false;
    }
    m_engineHandle = hEngine;
    return true;
}

bool WfpNetworkBlocker::BlockExecutable(const std::wstring& exePath, std::wstring& outMessage) {
    if (exePath.empty()) {
        outMessage = L"Could not resolve executable path for this process (try running as Admin).";
        return false;
    }

    std::lock_guard lock(m_mutex);
    if (m_filterIds.contains(exePath)) {
        outMessage = L"Executable is already temporarily blocked by Argus.";
        return true;
    }

    if (!EnsureSession(outMessage)) {
        return false;
    }

    FWP_BYTE_BLOB* appId = nullptr;
    DWORD res = FwpmGetAppIdFromFileName0(exePath.c_str(), &appId);
    if (res != ERROR_SUCCESS || !appId) {
        outMessage = L"FwpmGetAppIdFromFileName0 failed for target executable.";
        return false;
    }

    auto addBlockFilter = [&](const GUID& layerKey, uint64_t& outFilterId) -> DWORD {
        FWPM_FILTER_CONDITION0 cond{};
        cond.fieldKey = FWPM_CONDITION_ALE_APP_ID;
        cond.matchType = FWP_MATCH_EQUAL;
        cond.conditionValue.type = FWP_BYTE_BLOB_TYPE;
        cond.conditionValue.byteBlob = appId;

        FWPM_FILTER0 filter{};
        filter.displayData.name = const_cast<wchar_t*>(L"Argus Temporary Outbound Block");
        filter.layerKey = layerKey;
        filter.action.type = FWP_ACTION_BLOCK;
        filter.weight.type = FWP_EMPTY;
        filter.numFilterConditions = 1;
        filter.filterCondition = &cond;

        return FwpmFilterAdd0(m_engineHandle, &filter, nullptr, &outFilterId);
    };

    uint64_t id4 = 0, id6 = 0;
    const DWORD r4 = addBlockFilter(FWPM_LAYER_ALE_AUTH_CONNECT_V4, id4);
    const DWORD r6 = addBlockFilter(FWPM_LAYER_ALE_AUTH_CONNECT_V6, id6);
    FwpmFreeMemory0(reinterpret_cast<void**>(&appId));

    if (r4 != ERROR_SUCCESS && r6 != ERROR_SUCCESS) {
        outMessage = L"Failed to install WFP outbound block filter (requires Administrator).";
        return false;
    }

    m_filterIds[exePath] = { id4, id6 };
    outMessage = L"Temporarily blocked outbound internet access via Windows Filtering Platform (auto-clears on exit or Unblock).";
    return true;
}

uint32_t WfpNetworkBlocker::UnblockAll() {
    std::lock_guard lock(m_mutex);
    uint32_t removed = 0;
    if (m_engineHandle) {
        for (const auto& [path, ids] : m_filterIds) {
            if (ids.first != 0) FwpmFilterDeleteById0(m_engineHandle, ids.first);
            if (ids.second != 0) FwpmFilterDeleteById0(m_engineHandle, ids.second);
            removed++;
        }
    }
    m_filterIds.clear();
    return removed;
}

uint32_t WfpNetworkBlocker::ActiveBlockCount() const {
    std::lock_guard lock(m_mutex);
    return static_cast<uint32_t>(m_filterIds.size());
}

} // namespace syspulse
