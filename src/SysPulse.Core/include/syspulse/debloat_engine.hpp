#pragma once

#include "debloat_types.hpp"
#include <string>
#include <vector>

namespace syspulse {

/// Pure C++20 / Win32 / COM / WinRT debloat and Windows tuning engine.
/// Zero PowerShell, zero batch scripts, zero external shell subprocesses.
class DebloatEngine {
public:
    /// Returns the real Windows build number via RtlGetVersion (never version-lied).
    static uint32_t GetWindowsBuildNumber();

    /// Scans the local system for installed bloatware apps and live tweak states.
    /// Fast (<500ms): registry checks are native Win32, Appx uses WinRT PackageManager,
    /// Optional Features use WMI/DISM.
    static DebloatScanResult ScanSystem();

    /// Builds a ready-to-apply DebloatPlan for a high-level preset based on a scan result.
    /// Only includes apps that are actually installed and tweaks not yet applied.
    static DebloatPlan BuildPresetPlan(DebloatPreset preset, const DebloatScanResult& scan, bool createRestorePoint = true);

    /// Executes a DebloatPlan: optional Restore Point -> exact pre-change Registry Snapshot ->
    /// Apply/Undo Tweaks -> Remove Selected Apps -> progress callbacks.
    static DebloatRunResult ExecutePlan(
        const DebloatPlan& plan,
        DebloatProgressCallback onProgress = nullptr,
        DebloatCancelCheck isCancelled = nullptr);

    /// Lists all saved pre-change registry snapshots in %LOCALAPPDATA%\SysPulse\debloat_snapshots.
    static std::vector<DebloatSnapshotInfo> ListSnapshots();

    /// Restores a previously saved registry snapshot by path, reverting exact pre-change values.
    static bool RestoreSnapshot(const std::wstring& snapshotPath, std::wstring& outMessage);

    /// Gracefully restarts Windows Explorer (explorer.exe) so UI/Taskbar/Explorer changes take effect.
    static bool RestartExplorer(std::wstring& outMessage);

    // ---- Low-level native helpers (also unit-tested in SysPulse.Tests) ----
    static bool TestRegOpsApplied(const std::vector<RegOp>& ops);
    static bool CaptureRegBackups(const std::vector<RegOp>& ops, std::vector<RegBackupEntry>& outBackups);
    static bool ApplyRegOps(const std::vector<RegOp>& ops, std::wstring& outError);
    static bool RestoreRegBackups(const std::vector<RegBackupEntry>& backups, std::wstring& outError);
    static bool SaveSnapshotFile(const std::wstring& path, const std::wstring& summary, const std::vector<RegBackupEntry>& backups);
    static bool LoadSnapshotFile(const std::wstring& path, std::wstring& outSummary, std::vector<RegBackupEntry>& outBackups);
    static std::wstring GetSnapshotsDir();
};

} // namespace syspulse
