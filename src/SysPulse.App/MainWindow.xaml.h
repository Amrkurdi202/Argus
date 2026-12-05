#pragma once

#include "MainWindow.g.h"
#include "MainWindow.xaml.g.h"
#include "syspulse/nt_collector.hpp"
#include "syspulse/remediation.hpp"
#include "syspulse/spike_recorder.hpp"
#include "syspulse/debloat_engine.hpp"
#include "syspulse/auto_optimizer.hpp"

#include <atomic>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace winrt::SysPulse::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        void OnNavSelectionChanged(
            winrt::Microsoft::UI::Xaml::Controls::NavigationView const& sender,
            winrt::Microsoft::UI::Xaml::Controls::NavigationViewSelectionChangedEventArgs const& args);

        void OnPauseToggleClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRefreshNowClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnFilterChanged(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Controls::TextChangedEventArgs const&);

        // RAM Fixes
        void OnRamTrimClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRamEcoClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRamSuspendClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRamKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPurgeStandbyClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // CPU Fixes
        void OnCpuEcoClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnCpuLowerPrioClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnCpuPinECoresClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnCpuSuspendClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnCpuKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Handle Fixes
        void OnHandleKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Phase 2 Fixes (Storage, GPU, Network, Security)
        void OnStorageThrottleIoClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPauseSearchClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPauseSysMainClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnStorageKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        void OnFixDisplayHzClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnGpuSuspendClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnGpuKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        void OnFlushDnsClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPauseDoSvcClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPauseBitsClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnNetworkKillClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        void OnCapDefenderClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Phase 3 Fixes (WFP, Startup, Services, Power, Restore Point)
        void OnWfpBlockClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnWfpUnblockAllClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPowerHighPerfClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPowerBalancedClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPowerSaverClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnStartupDisableClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnStartupEnableClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnServiceManualClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnServiceAutoClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnCreateRestorePointClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Phase 4 (Spike Recorder Timeline & Report Export)
        void OnExportReportClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnTimelineSliderChanged(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const&);
        void OnJumpPeakCpuClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnJumpPeakDiskClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnJumpPeakDpcClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnJumpLatestClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Phase 5 (Junk Cleanup & Defender Hot-Folder Exclusions)
        void OnCleanJunkClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnExcludeFolderClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Deep Diagnostics & Hardware Integrity handlers
        void OnRestartExplorerClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnKillBlockerClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnTaskDisableClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnTaskEnableClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRunRamTestClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnLaunchMdschedClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRunVramTestClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRunCpuTestClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRestoreCpuBoostClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDisableNtfs83Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnRunChkdskClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDisconnectStaleDrivesClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // v2 Refinements
        void OnDisableMemCompClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnThrottleStormTriggerClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Clear Bloatware (3-Step Progressive Fluent Flow)
        void OnDebloatRescanClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatOpenSnapshotsClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatCloseSnapshotsClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnPresetRecommendedPressed(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&);
        void OnPresetPrivacyPressed(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&);
        void OnPresetCustomPressed(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const&);
        void OnDebloatAppsSearchChanged(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Controls::TextChangedEventArgs const&);
        void OnDebloatShowNotInstalledClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatBackClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatCustomizeClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatPrimaryClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatCancelClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatRestartExplorerClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnDebloatFinishClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

        // Auto Optimize (2-Mode: Autonomous 5-Level Slider + Customized Checkboxes)
        void OnOptimizeModeAutoClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeModeCustomClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeRescanClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeLevelSliderChanged(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const&);
        void OnOptimizeLevel1Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeLevel2Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeLevel3Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeLevel4Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeLevel5Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeClearAllClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeRunClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeCancelClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);
        void OnOptimizeFinishClick(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

    private:
        // Reusable pooled WinUI 3 row widgets (zero XAML visual-tree churn on timer ticks!)
        struct ChartBarRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock nameTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::ProgressBar bar{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock valueTb{ nullptr };
        };

        struct RamProcessRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::CheckBox cb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock nameTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock wsTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock privTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock leakTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock badgeTb{ nullptr };
            uint32_t currentPid = 0;
        };

        struct CpuProcessRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::CheckBox cb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock nameTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock cpuTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock thTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock badgeTb{ nullptr };
            uint32_t currentPid = 0;
        };

        struct HandleProcessRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::CheckBox cb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock nameTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock hndTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock gdiTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock usrTb{ nullptr };
            uint32_t currentPid = 0;
        };

        struct StringCheckRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::CheckBox cb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock titleTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock metaTb{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::TextBlock tipTb{ nullptr };
            std::wstring key;
            std::wstring lastTip;
        };

        struct MultiColCheckRow {
            winrt::Microsoft::UI::Xaml::Controls::Grid root{ nullptr };
            winrt::Microsoft::UI::Xaml::Controls::CheckBox cb{ nullptr };
            std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> cols;
            winrt::Microsoft::UI::Xaml::Controls::TextBlock tipTb{ nullptr };
            std::wstring key;
            std::wstring lastTip;
        };

        struct SortKey {
            int col = 1;
            bool desc = true;
            bool flipped = false;
        };

        struct TableSortState {
            std::vector<SortKey> keys; // [0]=primary, [1]=secondary, [2]=tertiary
            std::vector<winrt::Microsoft::UI::Xaml::Controls::Button> headerButtons;
            std::vector<std::wstring> baseLabels;
        };

        void UpdateSortHeaderLabels(TableSortState& state);

        void InitOverviewPool();
        void InitSectionSplitters();
        void EnsureSecondaryPools();
        void InitPools();
        void RefreshTelemetry();
        void RenderOverview();
        void RenderRamPage();
        void RenderCpuPage();
        void RenderHandlesPage();
        void RenderStoragePage();
        void RenderGpuPage();
        void RenderNetworkPage();
        void RenderSecurityPage();
        void RenderStartupPage();
        void RenderTimelinePage();
        void RenderHardwareHealthPage();
        void RenderDebloatPage();
        void RenderOptimizePage();
        void RenderAuditPage();

        // Auto Optimize helpers (implemented in MainWindow.Optimize.cpp)
        void StartOptimizeScanAsync();
        void SetOptimizeMode(bool autonomous);
        void ApplyOptimizeLevelSelection(syspulse::OptimizeLevel level);
        void RenderOptimizeAutoSummary();
        void RenderOptimizeCustomChecklist();
        void UpdateOptimizeFooter();
        void ExecuteOptimizeAsync();

        // Clear Bloatware helpers (implemented in MainWindow.Debloat.cpp)
        void StartDebloatScanAsync();
        void SelectDebloatPreset(syspulse::DebloatPreset preset);
        void SetDebloatStep(int step);
        void RenderDebloatPillarRail();
        void RenderDebloatActivePillar();
        void RenderDebloatReview();
        void RenderDebloatSnapshots();
        void UpdateDebloatFooter();
        syspulse::DebloatPlan BuildCurrentDebloatPlan();
        void ExecuteDebloatPlanAsync();

        void ApplyBatchToSelection(syspulse::FixActionType action, std::unordered_set<uint32_t>& selectedPids);
        void ShowBanner(winrt::Microsoft::UI::Xaml::Controls::InfoBarSeverity severity, std::wstring const& title, std::wstring const& message);

        std::shared_ptr<syspulse::NtTelemetryCollector> m_collector;
        std::unique_ptr<syspulse::RemediationEngine> m_remediation;
        syspulse::SpikeRecorder m_spikeRecorder;
        syspulse::SystemSnapshot m_lastSnapshot;
        bool m_timelineFollowLive{ true };

        winrt::Microsoft::UI::Xaml::DispatcherTimer m_timer{ nullptr };
        std::wstring m_activeTag{ L"overview" };
        bool m_paused{ false };
        bool m_updatingUi{ false };
        bool m_secondaryPoolsReady{ false };
        std::atomic<bool> m_telemetryBusy{ false };

        std::unordered_set<uint32_t> m_selectedRamPids;
        std::unordered_set<uint32_t> m_selectedCpuPids;
        std::unordered_set<uint32_t> m_selectedHandlePids;
        std::unordered_set<uint32_t> m_selectedStoragePids;
        std::unordered_set<uint32_t> m_selectedGpuPids;
        std::unordered_set<uint32_t> m_selectedNetPids;

        // Pooled UI elements created once and updated in-place
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_bottleneckRows;
        std::vector<ChartBarRow> m_ramChartRows;
        std::vector<RamProcessRow> m_ramProcRows;
        std::vector<ChartBarRow> m_coreBarRows;
        std::vector<CpuProcessRow> m_cpuProcRows;
        std::vector<HandleProcessRow> m_handleProcRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_poolTagRows;

        // Phase 2 pooled UI elements
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_driveRows;
        std::vector<ChartBarRow> m_volumeRows;
        std::vector<CpuProcessRow> m_storageProcRows;

        std::vector<ChartBarRow> m_gpuAdapterRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_displayRows;
        std::vector<CpuProcessRow> m_gpuProcRows;

        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_nicRows;
        std::vector<CpuProcessRow> m_netProcRows;

        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_eventLogRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_minifilterRows;

        // Phase 3, 4 & 5 pooled UI elements
        std::unordered_set<std::wstring> m_selectedStartupKeys;
        std::unordered_set<std::wstring> m_selectedServiceKeys;
        std::unordered_set<std::wstring> m_selectedJunkIds;
        std::unordered_set<std::wstring> m_selectedHotFolders;
        std::unordered_set<std::wstring> m_selectedTaskPaths;
        std::vector<MultiColCheckRow> m_startupRows;
        std::vector<MultiColCheckRow> m_serviceRows;
        std::vector<StringCheckRow> m_junkRows;
        std::vector<StringCheckRow> m_hotFolderRows;
        std::vector<MultiColCheckRow> m_taskRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_stalledRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_timerOffenderRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_pcieRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_faultRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::TextBlock> m_problemDevRows;
        std::vector<winrt::Microsoft::UI::Xaml::Controls::Border> m_timelineBars;

        // Per-table multi-level sort states (clickable column headers)
        TableSortState m_ramSort{ { { 1, true }, { 0, false } } };
        TableSortState m_cpuSort{ { { 1, true }, { 2, true } } };
        TableSortState m_handleSort{ { { 1, true }, { 0, false } } };
        TableSortState m_storageSort{ { { 1, true }, { 3, true } } };
        TableSortState m_gpuSort{ { { 1, true }, { 2, true } } };
        TableSortState m_netSort{ { { 1, true }, { 2, true } } };
        TableSortState m_startupSort{ { { 2, true }, { 3, false }, { 0, false } } };
        TableSortState m_serviceSort{ { { 3, true }, { 4, false }, { 0, false } } };
        TableSortState m_taskSort{ { { 2, true }, { 3, false }, { 0, false } } };

        size_t m_lastRenderedAuditCount = static_cast<size_t>(-1);

        // Clear Bloatware state
        bool m_debloatScanDone{ false };
        bool m_debloatScanning{ false };
        bool m_debloatApplying{ false };
        std::atomic<bool> m_debloatCancelRequested{ false };
        int m_debloatStep{ 1 }; // 1, 2, 3, or 4 (Snapshots)
        int m_debloatReturnStep{ 1 };
        syspulse::DebloatPreset m_debloatPreset{ syspulse::DebloatPreset::Recommended };
        syspulse::DebloatPillar m_debloatActivePillar{ syspulse::DebloatPillar::BloatApps };
        syspulse::DebloatScanResult m_debloatScan;
        std::unordered_map<std::wstring, bool> m_debloatLiveTweaks;
        std::unordered_map<std::wstring, bool> m_debloatSupportedTweaks;
        std::unordered_map<std::wstring, bool> m_debloatLiveApps;
        std::unordered_set<std::wstring> m_debloatSelectedTweaks; // tweaks user wants APPLIED
        std::unordered_set<std::wstring> m_debloatUndoTweaks;     // tweaks user wants UNDONE
        std::unordered_set<std::wstring> m_debloatSelectedApps;   // apps user wants REMOVED
        bool m_debloatForceRemoveEdge{ false };

        // Auto Optimize state
        bool m_optimizeScanDone{ false };
        bool m_optimizeScanning{ false };
        bool m_optimizeRunning{ false };
        bool m_optimizeAutonomousMode{ true };
        std::atomic<bool> m_optimizeCancelRequested{ false };
        syspulse::OptimizeLevel m_optimizeLevel{ syspulse::OptimizeLevel::Balanced };
        syspulse::OptimizeScanResult m_optimizeScan;
        std::unordered_set<std::wstring> m_optimizeSelectedIds;
    };
}

namespace winrt::SysPulse::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}
