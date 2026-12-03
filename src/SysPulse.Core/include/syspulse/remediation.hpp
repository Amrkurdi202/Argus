#pragma once

#include "types.hpp"
#include "wfp_blocker.hpp"
#include <mutex>
#include <string>
#include <vector>

namespace syspulse {

/// Executes safe, guarded system and process remediations and persists an
/// Audit & Undo journal to %LOCALAPPDATA%\SysPulse\audit_log.tsv.
class RemediationEngine {
public:
    explicit RemediationEngine(const CpuTopologyInfo& topology);

    /// Returns true if the process is protected/critical and must never be killed or suspended.
    static bool IsProtectedSystemProcess(uint32_t pid, const std::wstring& name, bool* outIsCritical = nullptr);

    /// Applies a single fix action to a target process or system item.
    FixResult ApplyFix(FixActionType action, uint32_t pid, const std::wstring& processName);

    /// Applies a batch of fixes across multiple checked processes.
    std::vector<FixResult> ApplyBatch(FixActionType action, const std::vector<std::pair<uint32_t, std::wstring>>& targets);

    /// Reverts a previously applied reversible fix from the audit log by index.
    FixResult UndoAuditEntry(size_t auditIndex);

    /// Returns a snapshot of all recorded remediation actions.
    std::vector<FixResult> GetAuditLog() const;

    uint32_t ActiveWfpBlockCount() const { return m_wfpBlocker.ActiveBlockCount(); }

    /// Returns true if the current process is running with elevated Administrator privileges.
    static bool IsRunningAsAdmin();

    /// Attempts to enable SeDebugPrivilege and SeProfileSingleProcessPrivilege for deeper access.
    static void EnableDiagnosticPrivileges();

private:
    void RecordAudit(const FixResult& result);
    void LoadAuditJournal();
    void AppendAuditJournal(const FixResult& result);
    static std::wstring GetJournalPath();

    CpuTopologyInfo m_topology;
    WfpNetworkBlocker m_wfpBlocker;
    mutable std::mutex m_mutex;
    std::vector<FixResult> m_auditLog;
};

} // namespace syspulse
