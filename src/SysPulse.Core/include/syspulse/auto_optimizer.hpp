#pragma once

#include "debloat_types.hpp"
#include "types.hpp"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace syspulse {

class NtTelemetryCollector;
class RemediationEngine;

enum class OptimizeLevel : uint8_t {
    VerySoft       = 1, // Zero-risk instant cleanup (junk, DNS, standby RAM, 60Hz fix, stale drives)
    Soft           = 2, // + Privacy/ads/telemetry/Bing/Widgets, file ext, CPU boost restore, RAM trim
    Balanced       = 3, // + Safe bloat apps, Copilot/Recall/AI svc, Safe startup & tasks, NTFS 8.3, AV storm EcoQoS
    Aggressive     = 4, // + Browser/app AI (never removes Edge/Chrome/Paint/Notepad!), Game Bar/DVR, Update tweaks, OEM bloat, Safe services Manual, High Perf
    VeryAggressive = 5, // + Xbox overlay apps, animations/transparency off, startup delay/Modern Standby/Location, WSearch/SysMain pause, Defender 25% cap
};

enum class OptimizeCategory : uint8_t {
    JunkAndDisk       = 0,
    HardwareAndPower  = 1,
    StartupAndTasks   = 2,
    BloatwareApps     = 3,
    PrivacyAndTweaks  = 4,
    MemoryAndLive     = 5,
};

enum class OptimizeActionKind : uint8_t {
    CleanJunk = 0,
    FlushDns = 1,
    PurgeStandbyRam = 2,
    FixDisplayHz = 3,
    DisconnectStaleDrive = 4,
    RestoreCpuBoost = 5,
    DisableNtfs83 = 6,
    TrimProcessRam = 7,
    EcoQoSProcess = 8,
    DisableStartupApp = 9,
    DisableScheduledTask = 10,
    SetServiceManual = 11,
    PauseService = 12,
    SetPowerHighPerf = 13,
    CapDefenderCpu = 14,
    ApplyDebloatTweak = 15,
    RemoveBloatApp = 16,
};

struct OptimizeItem {
    std::wstring id;
    std::wstring title;
    std::wstring reason;       // plain-English "why this helps"
    std::wstring impactBadge;  // e.g. L"+1.0 GB", L"Faster Boot", L"No Ads", L"144 Hz"
    OptimizeCategory category = OptimizeCategory::JunkAndDisk;
    OptimizeLevel minLevel = OptimizeLevel::Balanced;
    OptimizeActionKind actionKind = OptimizeActionKind::CleanJunk;
    std::wstring targetKey;    // junk id, service name, task path, tweak id, app id, drive letter, display name
    uint32_t targetPid = 0;    // for live process actions (Trim / EcoQoS)
    uint64_t estimatedBytes = 0;
    bool requiresAdmin = false;
    bool requiresReboot = false;
};

struct OptimizeScanResult {
    int healthScore = 100; // 0..100
    uint32_t windowsBuild = 0;
    bool isAdmin = false;
    uint64_t totalJunkBytes = 0;
    uint64_t ramUsedBytes = 0;
    uint64_t ramTotalBytes = 0;
    uint32_t processCount = 0;
    std::vector<OptimizeItem> items;
};

struct OptimizeLevelSummary {
    OptimizeLevel level = OptimizeLevel::Balanced;
    uint32_t totalItems = 0;
    uint64_t estimatedDiskBytes = 0;
    uint32_t bloatAppsCount = 0;
    uint32_t tweaksCount = 0;
    uint32_t startupTasksServicesCount = 0;
    uint32_t hardwareFixesCount = 0;
    bool anyRebootRequired = false;
};

struct OptimizeProgress {
    uint32_t stepIndex = 0;
    uint32_t totalSteps = 0;
    std::wstring currentAction;
};

struct OptimizeRunResult {
    bool cancelled = false;
    int scoreBefore = 0;
    int scoreAfter = 0;
    uint64_t diskFreedBytes = 0;
    int64_t ramFreedBytes = 0;
    uint32_t succeededCount = 0;
    uint32_t failedCount = 0;
    bool restorePointCreated = false;
    bool rebootRequired = false;
    bool explorerRestartRecommended = false;
    std::wstring debloatSnapshotId;
    std::vector<std::wstring> logs;
    std::vector<std::wstring> errors;
};

using OptimizeProgressCallback = std::function<void(const OptimizeProgress&)>;
using OptimizeCancelCheck = std::function<bool()>;

class AutoOptimizerEngine {
public:
    /// Returns true if an app ID is strictly protected and must NEVER be removed by Auto Optimize
    /// (Edge, Chrome, Paint, Notepad, Microsoft Store, Windows Terminal, Calculator, Photos, Camera, Snipping Tool).
    static bool IsProtectedEssentialApp(const std::wstring& appId);

    /// Scans all Argus subsystems (hardware, storage/junk, GPU/Hz, startup/services/tasks,
    /// ETW AV storms, live RAM, and Debloat catalog) and produces a unified list of safe actionable fixes.
    static OptimizeScanResult ScanAll(const SystemSnapshot& sysSnap, const DebloatScanResult& debloatSnap);

    /// Computes live summary statistics for a given intensity level (1..5).
    static OptimizeLevelSummary SummarizeLevel(const OptimizeScanResult& scan, OptimizeLevel level);

    /// Returns human-readable level title and 1-sentence safety description.
    static std::wstring GetLevelTitle(OptimizeLevel level);
    static std::wstring GetLevelDescription(OptimizeLevel level);
    static std::wstring GetCategoryTitle(OptimizeCategory cat);

    /// Executes the selected items cleanly: optional Restore Point -> batched Debloat (with snapshot)
    /// -> RemediationEngine fixes (logged to Audit & Undo Log) -> before/after metrics.
    static OptimizeRunResult ExecuteItems(
        const std::vector<OptimizeItem>& selectedItems,
        const OptimizeScanResult& beforeScan,
        RemediationEngine& remediation,
        bool createRestorePoint,
        OptimizeProgressCallback onProgress = nullptr,
        OptimizeCancelCheck isCancelled = nullptr);
};

} // namespace syspulse
