#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace syspulse {

enum class DebloatPillar : uint8_t {
    BloatApps = 0,
    PrivacyAndAds = 1,
    AiAndCopilot = 2,
    StartAndTaskbar = 3,
    ExplorerAndLook = 4,
    SystemAndUpdates = 5,
};

enum class DebloatSafety : uint8_t {
    Safe = 0,
    Optional = 1,
    Caution = 2,
    Danger = 3,
};

enum class DebloatPreset : uint8_t {
    Recommended = 0,
    PrivacyAndAiFree = 1,
    Custom = 2,
};

enum class RegHive : uint8_t {
    HKCU = 0,
    HKLM = 1,
    HKCR = 2,
    HKU  = 3,
};

enum class RegOpKind : uint8_t {
    CreateKey = 0,
    DeleteKey = 1,
    SetDword = 2,
    SetString = 3,
    SetBinary = 4,
    DeleteValue = 5,
};

struct RegOp {
    RegHive hive = RegHive::HKCU;
    std::wstring subKey;
    std::wstring valueName; // empty means default value (@) or key itself
    RegOpKind kind = RegOpKind::SetDword;
    uint32_t dwordValue = 0;
    std::wstring stringValue;
    std::vector<uint8_t> binaryValue;
};

enum class TweakKind : uint8_t {
    RegistryOnly = 0,
    RegistryAndAppx = 1,       // DisableBing, DisableCopilot
    RegistryAndTasks = 2,      // DisableTelemetry (also disables 8 telemetry scheduled tasks + DiagTrack/WerSvc)
    ServiceManualStart = 3,    // DisableAISvcAutoStart (WSAIFabricSvc)
    WidgetsAppx = 4,           // DisableWidgets
    StoreSearchAcl = 5,        // DisableStoreSearchSuggestions
    ClearStartMenu = 6,        // ClearStart / ClearStartAllUsers
    OptionalFeature = 7,       // EnableWindowsSandbox, EnableWindowsSubsystemForLinux
};

struct TweakSpec {
    std::wstring id;
    std::wstring label;
    std::wstring description;
    DebloatPillar pillar = DebloatPillar::PrivacyAndAds;
    std::wstring groupId; // non-empty for mutually exclusive ComboBox groups
    std::wstring groupLabel;
    DebloatSafety safety = DebloatSafety::Safe;
    uint32_t minBuild = 0;
    uint32_t maxBuild = 0; // 0 = no upper bound
    bool requiresReboot = false;
    bool requiresExplorerRestart = false;
    bool inRecommendedPreset = false;
    bool inPrivacyAiPreset = false;
    bool isAdvanced = false; // placed inside collapsible Expander to avoid clutter
    TweakKind kind = TweakKind::RegistryOnly;
    std::vector<RegOp> applyOps;
    std::vector<RegOp> undoOps;
    std::vector<std::wstring> extraTargets; // Appx names, OptionalFeature names, or scope ("AllUsers")
};

enum class AppCategory : uint8_t {
    SafeBloat = 0,
    OemSoftware = 1,
    XboxGaming = 2,
    OptionalWindows = 3,
    UnsafeSystem = 4,
};

enum class AppRemovalMethod : uint8_t {
    Appx = 0,
    OneDrive = 1,
    Edge = 2,
};

struct AppSpec {
    std::wstring primaryId;
    std::vector<std::wstring> matchIds;
    std::wstring displayName;
    std::wstring description;
    AppCategory category = AppCategory::SafeBloat;
    std::wstring oemVendor; // e.g. L"HP", L"Samsung", L"Dell", L"ASUS", L"Lenovo", L"Acer", L"MSI", L"LG"
    AppRemovalMethod method = AppRemovalMethod::Appx;
    bool selectedByDefault = false;
};

struct TweakLiveState {
    std::wstring id;
    bool supportedOnBuild = true;
    bool currentlyApplied = false;
};

struct AppLiveState {
    std::wstring primaryId;
    bool installed = false;
    std::vector<std::wstring> installedFullNames;
};

struct DebloatScanResult {
    uint32_t windowsBuild = 0;
    bool isWindows11 = false;
    bool isAdmin = false;
    std::wstring oemManufacturer;
    std::vector<TweakLiveState> tweakStates;
    std::vector<AppLiveState> appStates;
    uint32_t installedSafeBloatCount = 0;
    uint32_t installedOemBloatCount = 0;
    uint32_t installedGamingBloatCount = 0;
    uint32_t activeRecommendedTweaksCount = 0; // how many Recommended tweaks are NOT yet applied
    uint32_t activePrivacyAiTweaksCount = 0;   // how many Privacy+AI tweaks are NOT yet applied
};

struct DebloatPlan {
    bool createRestorePoint = true;
    std::vector<std::wstring> tweakIdsToApply;
    std::vector<std::wstring> tweakIdsToUndo;
    std::vector<std::wstring> appIdsToRemove;
    bool forceRemoveEdge = false;
};

struct DebloatProgress {
    uint32_t stepIndex = 0;
    uint32_t totalSteps = 0;
    std::wstring currentAction;
    std::wstring detail;
};

struct DebloatRunResult {
    bool cancelled = false;
    std::wstring snapshotId;
    std::wstring snapshotPath;
    uint32_t tweaksApplied = 0;
    uint32_t tweaksUndone = 0;
    uint32_t appsRemoved = 0;
    uint32_t failures = 0;
    bool restorePointCreated = false;
    bool rebootRequired = false;
    bool explorerRestartRecommended = false;
    std::vector<std::wstring> logs;
    std::vector<std::wstring> errors;
};

struct DebloatSnapshotInfo {
    std::wstring id;
    std::wstring timestamp;
    std::wstring path;
    std::wstring summary;
    uint32_t registryEntryCount = 0;
};

struct RegBackupEntry {
    RegHive hive = RegHive::HKCU;
    std::wstring subKey;
    std::wstring valueName;
    bool keyExisted = false;
    bool valueExisted = false;
    uint32_t valueType = 0; // REG_DWORD, REG_SZ, REG_BINARY, etc.
    std::vector<uint8_t> rawData;
};

using DebloatProgressCallback = std::function<void(const DebloatProgress&)>;
using DebloatCancelCheck = std::function<bool()>;

} // namespace syspulse
