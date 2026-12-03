#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace syspulse {

enum class RiskTier : uint8_t {
    Safe = 0,      // Reversible, no data loss (EcoQoS, Trim, Lower Priority, Pin E-Cores)
    Caution = 1,   // May lose unsaved work (Kill, Suspend, Purge Standby)
    Advanced = 2   // System/Registry/Driver level
};

enum class FixActionType : uint8_t {
    KillProcess,
    TrimWorkingSet,
    EnableEcoQoS,
    DisableEcoQoS,
    LowerPriority,
    RestoreNormalPriority,
    PinToEfficiencyCores,
    ClearCpuAffinity,
    SuspendProcess,
    ResumeProcess,
    PurgeStandbyList,
    // Phase 2 remediations
    ThrottleIoPriorityOnly,
    PauseBackgroundService,
    ResumeBackgroundService,
    FlushDnsCache,
    SetDefenderCpuCap,
    FixDisplayRefreshRate,
    // Phase 3 remediations
    BlockProcessNetworkWfp,
    UnblockAllNetworkWfp,
    DisableStartupItem,
    EnableStartupItem,
    SetServiceManualStart,
    SetServiceAutoStart,
    SetPowerPlanBalanced,
    SetPowerPlanHighPerf,
    SetPowerPlanPowerSaver,
    CreateRestorePoint,
    // Phase 5: General High-Churn File-Storm, Boot & Cleanup remediations
    AddDefenderFolderExclusion,
    RemoveDefenderFolderExclusion,
    CleanJunkLocation,
    // Deep Diagnostics & Hardware Integrity remediations
    KillBlockerProcess,
    RestartExplorer,
    RestoreCpuBoostAndMaxState,
    DisableNtfs8dot3,
    EnableNtfs8dot3,
    DisconnectNetworkDrive,
    DisableScheduledTask,
    EnableScheduledTask,
    RunOnlineChkdskScan,
    LaunchWindowsMemoryDiagnostic,
    // v2 Refinements
    DisableMemoryCompression,
    EnableMemoryCompression
};

struct CpuTopologyInfo {
    std::string vendor;
    std::string brand;
    uint32_t physicalCores = 0;
    uint32_t logicalCores = 0;
    uint32_t pCoreCount = 0;
    uint32_t eCoreCount = 0;
    uint32_t l1CacheKB = 0;
    uint32_t l2CacheKB = 0;
    uint32_t l3CacheKB = 0;
    bool hasAvx2 = false;
    bool hasAvx512 = false;
    bool hasBmi2 = false;
    bool hasInvariantTsc = false;
    bool isHybrid = false;
    bool isHypervisor = false;
    std::vector<uint32_t> eCoreCpuSetIds;
    std::vector<uint32_t> pCoreCpuSetIds;
};

struct RamHardwareInfo {
    uint64_t totalPhysicalBytes = 0;
    uint64_t commitLimitBytes = 0;
    uint32_t configuredSpeedMTs = 0;
    uint32_t populatedSlots = 0;
    uint32_t totalSlots = 0;
    std::string memoryType;
};

struct ProcessSnapshot {
    uint32_t pid = 0;
    uint32_t parentPid = 0;
    std::wstring name;
    std::wstring imagePath;
    double cpuPercent = 0.0;
    uint64_t workingSetBytes = 0;
    uint64_t privateBytes = 0;
    uint64_t pagefileBytes = 0;
    double leakRateMBPerMin = 0.0;
    // Phase 2: Per-process Disk I/O, GPU VRAM, and Network Sockets
    double diskReadMBps = 0.0;
    double diskWriteMBps = 0.0;
    double diskIops = 0.0;
    uint64_t gpuDedicatedVramBytes = 0;
    double gpuPercent = 0.0;
    uint32_t tcpConnectionCount = 0;
    uint32_t udpEndpointCount = 0;

    uint32_t threadCount = 0;
    uint32_t handleCount = 0;
    uint32_t gdiObjectCount = 0;
    uint32_t userObjectCount = 0;
    uint32_t basePriority = 0;
    bool isCritical = false;
    bool isProtected = false;
    bool isSuspended = false;
};

struct PoolTagEntry {
    char tag[5] = {};
    uint64_t pagedUsedBytes = 0;
    uint64_t nonPagedUsedBytes = 0;
    uint64_t pagedAllocs = 0;
    uint64_t nonPagedAllocs = 0;
};

struct CoreUtilization {
    uint32_t coreIndex = 0;
    double totalPercent = 0.0;
    double kernelPercent = 0.0;
    double userPercent = 0.0;
    double dpcPercent = 0.0;
    double interruptPercent = 0.0;
    bool isEfficiencyCore = false;
};

// ==================== PHASE 2 SUBSYSTEM TYPES ====================

struct DriveHealthInfo {
    uint32_t driveIndex = 0;
    std::wstring model;
    std::wstring busType; // NVMe, SATA, USB, etc.
    bool isSsd = false;
    bool hasSmartData = false;
    int32_t temperatureC = -1;
    uint32_t wearPercentUsed = 0;      // NVMe PercentageUsed (0 = new, 100 = end of rated life)
    uint32_t availableSparePct = 100;  // NVMe AvailableSpare
    uint64_t unsafeShutdowns = 0;
    uint64_t mediaErrors = 0;
    double estimatedMaxMBps = 550.0;   // Bus-class ceiling (HDD ~150, SATA SSD ~550, NVMe ~3500)
    uint32_t estimatedMaxIops = 80000; // Bus-class IOPS ceiling (HDD ~150, SATA SSD ~80k, NVMe ~300k)
};

struct VolumeSpaceInfo {
    std::wstring rootPath; // e.g. "C:\\"
    std::wstring label;
    uint64_t totalBytes = 0;
    uint64_t freeBytes = 0;
    double usedPercent = 0.0;
    bool lowFreeSpaceWarning = false; // <15% free (SSD write-amplification cliff)
};

struct StorageSnapshot {
    struct JunkLocationInfo {
        std::wstring id;          // "UserTemp", "WinTemp", "WuCache", "CrashDumps", "DxShaderCache"
        std::wstring displayName;
        std::wstring path;
        uint64_t totalBytes = 0;
        uint32_t fileCount = 0;
    };

    std::vector<DriveHealthInfo> drives;
    std::vector<VolumeSpaceInfo> volumes;
    std::vector<JunkLocationInfo> junkLocations;
    double totalReadMBps = 0.0;
    double totalWriteMBps = 0.0;
};

struct GpuAdapterInfo {
    std::wstring name;
    uint64_t dedicatedVramLimitBytes = 0;
    uint64_t dedicatedVramUsedBytes = 0;
    uint64_t sharedMemoryLimitBytes = 0;
    uint64_t sharedMemoryUsedBytes = 0;
    double vramUsagePercent = 0.0;
};

struct DisplayModeInfo {
    std::wstring deviceName;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t currentHz = 0;
    uint32_t maxSupportedHz = 0;
    bool refreshRateSuboptimal = false; // e.g. 60Hz on a 144Hz+ panel
};

struct GpuSnapshot {
    std::vector<GpuAdapterInfo> adapters;
    std::vector<DisplayModeInfo> displays;
};

struct NicInfo {
    std::wstring name;
    uint64_t linkSpeedMbps = 0;
    double rxMBps = 0.0;
    double txMBps = 0.0;
    uint64_t inErrors = 0;
    uint64_t outErrors = 0;
    bool degradedLinkWarning = false; // e.g. 100 Mbps link on Gigabit NIC
};

struct NetworkSnapshot {
    std::vector<NicInfo> nics;
    uint32_t totalTcpConnections = 0;
    uint32_t totalUdpEndpoints = 0;
    uint32_t ephemeralPortLimit = 16384;
    double totalRxMBps = 0.0;
    double totalTxMBps = 0.0;
};

struct EventLogSummaryItem {
    std::wstring logName;     // System / Application
    std::wstring provider;    // e.g. WHEA-Logger, disk, Display, Service Control Manager
    uint32_t eventId = 0;
    uint32_t count24h = 0;
    std::wstring level;       // Critical / Error / Warning
    std::wstring sampleText;
};

struct MinifilterInfo {
    std::wstring name;
    std::wstring altitude;
    uint32_t frameId = 0;
};

struct HotFolderEntry {
    std::wstring folderPath;
    uint64_t fileOpsPerSec = 0;
    uint32_t topTriggerPid = 0;
    std::wstring topTriggerName;
    bool triggeredByAvSelf = false;
};

struct TimerResolutionOffender {
    uint32_t pid = 0;
    std::wstring processName;
    double requestedMs = 1.0;
};

struct DetectedAvProcess {
    uint32_t pid = 0;
    std::wstring processName;
    std::wstring vendorLabel; // e.g. "Windows Defender", "CrowdStrike Falcon", "FortiClient", etc.
    double cpuPercent = 0.0;
    uint64_t ramBytes = 0;
    double diskMBps = 0.0;
};

struct EtwAndSecuritySnapshot {
    bool etwSessionActive = false;
    uint64_t etwDpcEventsPerSec = 0;
    uint64_t etwIsrEventsPerSec = 0;
    uint64_t etwDiskEventsPerSec = 0;
    uint64_t etwNetEventsPerSec = 0;
    uint64_t etwFileIoEventsPerSec = 0;
    double maxDpcLatencyUs = 0.0;

    // Antivirus / EDR (Defender + 3rd-party)
    uint32_t defenderPid = 0;
    double defenderCpuPercent = 0.0;
    uint64_t defenderRamBytes = 0;
    double defenderDiskMBps = 0.0;
    std::vector<DetectedAvProcess> avProcesses;
    std::vector<HotFolderEntry> hotFolders;
    std::vector<MinifilterInfo> minifilters;
    std::vector<EventLogSummaryItem> recentErrors;
};

struct SystemSnapshot {
    uint64_t timestampRdtsc = 0;
    uint64_t collectorDurationUs = 0;

    // CPU
    double totalCpuPercent = 0.0;
    std::vector<CoreUtilization> cores;
    uint32_t totalThreads = 0;
    uint32_t totalProcesses = 0;
    uint32_t totalHandles = 0;
    double timerResolutionMs = 15.625;
    double minTimerResolutionMs = 0.5;

    // RAM & Virtual Memory
    uint64_t totalPhysicalBytes = 0;
    uint64_t availablePhysicalBytes = 0;
    uint64_t usedPhysicalBytes = 0;
    double ramUsagePercent = 0.0;
    uint64_t commitTotalBytes = 0;
    uint64_t commitLimitBytes = 0;
    double commitPercent = 0.0;
    uint64_t kernelPagedBytes = 0;
    uint64_t kernelNonPagedBytes = 0;
    uint64_t standbyBytes = 0;
    uint64_t modifiedBytes = 0;

    // Culprits
    std::vector<ProcessSnapshot> processes;
    std::vector<PoolTagEntry> topPoolTags;

    // Phase 2 Subsystems
    StorageSnapshot storage;
    GpuSnapshot gpu;
    NetworkSnapshot network;
    EtwAndSecuritySnapshot etwSecurity;

    // Phase 3 Subsystems
    struct StartupItemInfo {
        std::wstring name;
        std::wstring command;
        std::wstring scope; // "HKCU" or "HKLM"
        bool enabled = true;
        std::wstring publisher;
        std::wstring description;
        std::wstring safetyTag; // "Safe", "Caution", "Keep"
        std::wstring advice;
    };

    struct ServiceItemInfo {
        std::wstring serviceName;
        std::wstring displayName;
        std::wstring state;     // "Running" / "Stopped"
        std::wstring startType; // "Auto" / "Manual" / "Disabled"
        bool safeToModify = false;
        std::wstring publisher;
        std::wstring description;
        std::wstring binaryPath;
        std::wstring safetyTag; // "Safe", "Caution", "Keep"
        std::wstring advice;
    };

    struct BootCulpritInfo {
        uint32_t eventId = 0;
        std::wstring category;  // "Startup App", "Driver", "Service", "Boot Phase"
        std::wstring name;
        uint32_t delayMs = 0;
    };

    struct StartupAndPowerSnapshot {
        uint32_t lastBootDurationMs = 0;
        std::wstring activePowerPlan; // "Balanced" / "High Performance" / "Power Saver" / "Custom"
        bool onAcPower = true;
        int32_t batteryPercent = -1; // -1 = desktop / no battery
        std::vector<BootCulpritInfo> bootCulprits;
        std::vector<StartupItemInfo> startupItems;
        std::vector<ServiceItemInfo> services;
        uint32_t activeWfpBlockCount = 0;
    };

    StartupAndPowerSnapshot startupPower;

    // Phase 4: Hardware Sensors & Thermals (Zero-Driver User-Mode: NVML + ACPI Thermal Zones)
    struct ThermalSensorEntry {
        std::wstring name;
        double temperatureC = 0.0;
    };

    struct GpuSensorInfo {
        bool available = false;
        std::wstring name;
        uint32_t temperatureC = 0;
        uint32_t fanPercent = 0;
        double powerWatts = 0.0;
        double powerLimitWatts = 0.0;
        uint32_t graphicsClockMHz = 0;
        uint32_t memoryClockMHz = 0;
        bool thermalThrottling = false;
        bool powerThrottling = false;
    };

    struct SensorsSnapshot {
        GpuSensorInfo nvidiaGpu;
        std::vector<ThermalSensorEntry> acpiZones;
    };

    SensorsSnapshot sensors;

    // ==================== DEEP DIAGNOSTICS & HARDWARE INTEGRITY ====================
    struct HungOrStalledThreadInfo {
        uint32_t pid = 0;
        uint32_t tid = 0;
        std::wstring processName;
        std::wstring windowTitle;
        std::wstring stallKind;      // "Hung UI", "Deadlock", "Blocked by Process", "Kernel/IO Stall"
        std::wstring waitReason;     // "WrPageIn", "WrPushLock", "ALPC/COM", "CriticalSection", etc.
        std::wstring owningModule;   // Resolved DLL owning thread start address
        uint32_t blockerPid = 0;
        std::wstring blockerName;
        bool isDeadlockCycle = false;
        uint32_t waitSeconds = 0;
    };

    struct PcieLinkAudit {
        std::wstring deviceName;
        std::wstring deviceClass;    // "GPU" or "NVMe"
        uint32_t currentWidth = 0;
        uint32_t maxWidth = 0;
        uint32_t currentGen = 0;
        uint32_t maxGen = 0;
        bool degraded = false;
    };

    struct ProblemDeviceInfo {
        std::wstring deviceName;
        std::wstring deviceClass;
        uint32_t problemCode = 0;
    };

    struct StaleNetworkDriveInfo {
        std::wstring localDrive;
        std::wstring remotePath;
        bool unreachable = false;
    };

    struct ScheduledTaskInfo {
        std::wstring taskPath;
        std::wstring name;
        std::wstring state;
        bool enabled = true;
        std::wstring publisher;
        std::wstring description;
        std::wstring actionPath;
        std::wstring safetyTag; // "Safe", "Caution", "Keep"
        std::wstring advice;
    };

    struct HardwareAuditSnapshot {
        uint32_t ramRatedSpeedMTs = 0;
        uint32_t ramRunningSpeedMTs = 0;
        bool xmpLikelyDisabled = false;
        bool singleChannelWarning = false;

        uint32_t cpuMaxStatePct = 100;
        bool turboBoostDisabled = false;

        bool hvciEnabledOnPreMbecCpu = false;
        bool ntfs8dot3Enabled = false;
        bool pagefileMissing = false;
        bool pagefileOnHdd = false;
        std::wstring pagefileSummary;

        std::vector<PcieLinkAudit> pcieLinks;
        std::vector<ProblemDeviceInfo> problemDevices;
        std::vector<StaleNetworkDriveInfo> staleDrives;
        std::vector<ScheduledTaskInfo> scheduledTasks;
    };

    struct SataSmartHealth {
        uint32_t driveIndex = 0;
        std::wstring model;
        bool predictFailure = false;
        bool hasSmartAttributes = false;
        int32_t temperatureC = -1;
        uint32_t wearLifeLeftPct = 100;
        uint64_t reallocatedSectors = 0;
        uint64_t pendingSectors = 0;
        uint64_t uncorrectableSectors = 0;
        uint64_t crcCableErrors = 0;
    };

    struct HardwareFaultEvent {
        std::wstring component;      // "CPU Core", "RAM / ECC", "GPU VRAM/TDR", "Disk / NTFS"
        std::wstring summary;
        uint32_t count7Days = 0;
        bool critical = false;
    };

    struct IntegrityTestResult {
        bool ran = false;
        bool passed = false;
        std::wstring testName;
        uint64_t durationMs = 0;
        uint64_t errorsFound = 0;
        std::wstring details;
    };

    struct HardwareIntegritySnapshot {
        uint64_t badMemoryPages = 0;
        uint64_t gpuRetiredVramPages = 0;
        uint64_t gpuEccErrors = 0;
        std::vector<SataSmartHealth> sataSmart;
        std::vector<HardwareFaultEvent> faultEvents;
    };

    std::vector<HungOrStalledThreadInfo> stalledThreads;
    std::vector<TimerResolutionOffender> timerOffenders;
    HardwareAuditSnapshot hardwareAudit;
    HardwareIntegritySnapshot hardwareIntegrity;
};

struct FixResult {
    bool success = false;
    FixActionType action = FixActionType::TrimWorkingSet;
    uint32_t targetPid = 0;
    std::wstring targetName;
    RiskTier risk = RiskTier::Safe;
    std::wstring message;
    bool reversible = false;
    FixActionType undoAction = FixActionType::RestoreNormalPriority;
    uint64_t timestampEpochSec = 0;
};

} // namespace syspulse
