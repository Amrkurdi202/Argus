#include "pch.h"
#include "MainWindow.xaml.h"
#include "syspulse/cpu_topology.hpp"
#include <winrt/Microsoft.UI.Input.h>
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#if __has_include("MainWindow.xaml.g.hpp")
#include "MainWindow.xaml.g.hpp"
#endif

#include <algorithm>
#include <chrono>
#include <cwctype>
#include <format>
#include <functional>
#include <thread>

using namespace syspulse;

namespace {

constexpr size_t kMaxBottlenecks = 12;
constexpr size_t kMaxRamChart = 8;
constexpr size_t kMaxRamRows = 50;
constexpr size_t kMaxCpuRows = 50;
constexpr size_t kMaxHandleRows = 35;
constexpr size_t kMaxPoolTagRows = 25;

std::wstring ToWide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

bool ContainsCaseInsensitive(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) return true;
    auto it = std::search(hay.begin(), hay.end(), needle.begin(), needle.end(),
                          [](wchar_t a, wchar_t b) { return std::towlower(a) == std::towlower(b); });
    return it != hay.end();
}

bool CompareNamesLess(const std::wstring& a, const std::wstring& b) {
    return _wcsicmp(a.c_str(), b.c_str()) < 0;
}

int CompareWstr(const std::wstring& a, const std::wstring& b) {
    const int r = _wcsicmp(a.c_str(), b.c_str());
    return (r < 0) ? -1 : (r > 0 ? 1 : 0);
}

template <typename T>
int CompareNum(T a, T b) {
    return (a < b) ? -1 : (a > b ? 1 : 0);
}

int SafetyRank(const std::wstring& tag) {
    if (tag == L"Safe") return 0;
    if (tag == L"Caution") return 1;
    return 2; // Keep
}

std::wstring FormatBytesMB(uint64_t bytes) {
    return std::format(L"{:.1f} MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
}

std::wstring FormatBytesGB(uint64_t bytes) {
    return std::format(L"{:.2f} GiB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
}

std::wstring ActionName(FixActionType a) {
    switch (a) {
        case FixActionType::KillProcess:           return L"Kill Process";
        case FixActionType::TrimWorkingSet:        return L"Trim Working Set";
        case FixActionType::EnableEcoQoS:          return L"Enable EcoQoS";
        case FixActionType::DisableEcoQoS:         return L"Disable EcoQoS";
        case FixActionType::LowerPriority:         return L"Lower CPU/IO Priority";
        case FixActionType::RestoreNormalPriority: return L"Restore Priority";
        case FixActionType::PinToEfficiencyCores:  return L"Pin to E-Cores";
        case FixActionType::ClearCpuAffinity:      return L"Clear CPU Affinity";
        case FixActionType::SuspendProcess:        return L"Suspend Process";
        case FixActionType::ResumeProcess:         return L"Resume Process";
        case FixActionType::PurgeStandbyList:      return L"Purge Standby List";
        case FixActionType::ThrottleIoPriorityOnly:return L"Throttle Disk I/O";
        case FixActionType::PauseBackgroundService:return L"Pause Service";
        case FixActionType::ResumeBackgroundService:return L"Resume Service";
        case FixActionType::FlushDnsCache:         return L"Flush DNS Cache";
        case FixActionType::SetDefenderCpuCap:     return L"Cap Defender CPU";
        case FixActionType::FixDisplayRefreshRate: return L"Fix Display Refresh Rate";
        case FixActionType::BlockProcessNetworkWfp:return L"Block Internet (WFP)";
        case FixActionType::UnblockAllNetworkWfp:  return L"Unblock All (WFP)";
        case FixActionType::DisableStartupItem:    return L"Disable Startup App";
        case FixActionType::EnableStartupItem:     return L"Re-Enable Startup App";
        case FixActionType::SetServiceManualStart: return L"Service -> Manual Start";
        case FixActionType::SetServiceAutoStart:   return L"Service -> Auto Start";
        case FixActionType::SetPowerPlanBalanced:  return L"Power Plan -> Balanced";
        case FixActionType::SetPowerPlanHighPerf:  return L"Power Plan -> High Perf";
        case FixActionType::SetPowerPlanPowerSaver:return L"Power Plan -> Power Saver";
        case FixActionType::CreateRestorePoint:    return L"Create Restore Point";
        case FixActionType::AddDefenderFolderExclusion:    return L"Add Defender Exclusion";
        case FixActionType::RemoveDefenderFolderExclusion: return L"Remove Defender Exclusion";
        case FixActionType::CleanJunkLocation:     return L"Clean Temp / Cache";
        case FixActionType::KillBlockerProcess:    return L"Kill Blocker Process";
        case FixActionType::RestartExplorer:       return L"Restart Explorer";
        case FixActionType::RestoreCpuBoostAndMaxState: return L"Restore CPU Boost";
        case FixActionType::DisableNtfs8dot3:      return L"Disable NTFS 8.3";
        case FixActionType::EnableNtfs8dot3:       return L"Enable NTFS 8.3";
        case FixActionType::DisconnectNetworkDrive:return L"Disconnect Stale Drive";
        case FixActionType::DisableScheduledTask:  return L"Disable Scheduled Task";
        case FixActionType::EnableScheduledTask:   return L"Enable Scheduled Task";
        case FixActionType::RunOnlineChkdskScan:   return L"Online chkdsk /scan";
        case FixActionType::LaunchWindowsMemoryDiagnostic: return L"Windows Memory Diagnostic";
        case FixActionType::DisableMemoryCompression: return L"Disable Memory Compression";
        case FixActionType::EnableMemoryCompression:  return L"Enable Memory Compression";
        default:                                   return L"Action";
    }
}

} // namespace

namespace winrt::SysPulse::implementation
{
    using namespace winrt;
    using namespace winrt::Windows::Foundation;
    using namespace winrt::Microsoft::UI::Xaml;
    using namespace winrt::Microsoft::UI::Xaml::Controls;
    using namespace winrt::Microsoft::UI::Xaml::Media;

    MainWindow::MainWindow()
    {
        InitializeComponent();

        if (auto appWindow = this->AppWindow()) {
            appWindow.Resize({ 1280, 840 });

            // Native Fluent Windows 11 integrated Mica title bar (replaces legacy white Win32 bar)
            this->ExtendsContentIntoTitleBar(true);
            this->SetTitleBar(AppTitleBarDragRegion());
            if (auto tb = appWindow.TitleBar()) {
                tb.PreferredHeightOption(winrt::Microsoft::UI::Windowing::TitleBarHeightOption::Tall);
                tb.ButtonBackgroundColor(winrt::Windows::UI::Color{ 0, 0, 0, 0 });
                tb.ButtonInactiveBackgroundColor(winrt::Windows::UI::Color{ 0, 0, 0, 0 });
                tb.ButtonHoverBackgroundColor(winrt::Windows::UI::Color{ 28, 255, 255, 255 });
                tb.ButtonPressedBackgroundColor(winrt::Windows::UI::Color{ 48, 255, 255, 255 });
            }

            wchar_t exeBuf[MAX_PATH] = {};
            if (GetModuleFileNameW(nullptr, exeBuf, MAX_PATH) > 0) {
                std::wstring exeDir(exeBuf);
                if (auto pos = exeDir.find_last_of(L"\\/"); pos != std::wstring::npos) {
                    exeDir.resize(pos);
                    const std::wstring icoPath = exeDir + L"\\Assets\\Argus.ico";
                    appWindow.SetIcon(icoPath);
                    const std::wstring pngPath = exeDir + L"\\Assets\\ArgusLogo.png";
                    Microsoft::UI::Xaml::Media::Imaging::BitmapImage bmp;
                    bmp.UriSource(Windows::Foundation::Uri(pngPath));
                    AppLogoImage().Source(bmp);
                }
            }
        }

        // Instant startup: only lightweight local UI setup before Activate().
        // Heavy PDH/NVML/ETW/SMBIOS collector initialization runs on a background thread.
        const auto quickTopo = QueryCpuTopology();
        m_remediation = std::make_unique<RemediationEngine>(quickTopo);

        if (RemediationEngine::IsRunningAsAdmin()) {
            PrivilegeText().Text(L"Administrator (Full Telemetry)");
        } else {
            PrivilegeText().Text(L"Standard User (Run as Admin for Standby/Kernel)");
        }

        // Adapt CPU controls gracefully for non-hybrid x86-64 CPUs (no E-Cores)
        if (!quickTopo.isHybrid || quickTopo.eCoreCpuSetIds.empty()) {
            PinECoresButton().IsEnabled(false);
            ToolTipService::SetToolTip(
                PinECoresButton(),
                box_value(std::format(
                    L"Not applicable on this CPU ({}).\n\nAll {} physical cores on this processor are equal Performance Cores (no separate Efficiency Cores).",
                    ToWide(quickTopo.brand), quickTopo.physicalCores)));
        }

        InitOverviewPool();
        InitSectionSplitters();

        CollectorLatencyText().Text(L"Collector: Loading sensors & telemetry...");
        OverviewCpuBrand().Text(ToWide(quickTopo.brand));
        OverviewRamHw().Text(L"Loading hardware & live telemetry...");

        m_timer = DispatcherTimer();
        m_timer.Interval(std::chrono::milliseconds(1500));
        m_timer.Tick([this](auto&&, auto&&) {
            if (!m_paused && m_collector) {
                RefreshTelemetry();
            }
        });

        // Initialize NtTelemetryCollector (PDH/NVML/ETW/SMBIOS) + first snapshot completely off the UI thread
        auto dq = DispatcherQueue();
        auto weak = get_weak();
        std::thread([dq, weak]() {
            auto collector = std::make_shared<NtTelemetryCollector>();
            auto firstSnap = collector->CaptureSnapshot();

            dq.TryEnqueue([weak, collector = std::move(collector), snap = std::move(firstSnap)]() mutable {
                auto self = weak.get();
                if (!self) return;

                self->m_collector = std::move(collector);
                const uint64_t totalRamGiB = self->m_collector->RamHardware().totalPhysicalBytes / (1024ULL * 1024 * 1024);
                if (totalRamGiB < 30) {
                    ToolTipService::SetToolTip(
                        self->DisableMemCompButton(),
                        box_value(std::format(
                            L"NOT RECOMMENDED on this PC ({} GiB RAM).\n\nWhat is Memory Compression? A built-in Windows feature that shrinks idle RAM instead of writing to your slower SSD/HDD. Disabling it under 32 GB RAM usually causes more stuttering.",
                            totalRamGiB)));
                } else {
                    ToolTipService::SetToolTip(
                        self->DisableMemCompButton(),
                        box_value(std::format(
                            L"Optional on this workstation ({} GiB RAM).\n\nWhat is Memory Compression? Windows shrinks idle RAM in the background. On 32+ GB PCs with plenty of free RAM, disabling it (requires Admin + reboot, reversible in Audit Log) avoids minor compression CPU overhead.",
                            totalRamGiB)));
                }

                self->m_lastSnapshot = std::move(snap);
                self->m_spikeRecorder.Record(self->m_lastSnapshot);
                self->CollectorLatencyText().Text(std::format(L"Collector: {} us | Procs: {}",
                    self->m_lastSnapshot.collectorDurationUs, self->m_lastSnapshot.processes.size()));

                if (self->m_activeTag == L"overview") self->RenderOverview();
                else if (self->m_activeTag == L"ram" && self->m_secondaryPoolsReady) self->RenderRamPage();
                else if (self->m_activeTag == L"cpu" && self->m_secondaryPoolsReady) self->RenderCpuPage();
                else if (self->m_activeTag == L"handles" && self->m_secondaryPoolsReady) self->RenderHandlesPage();
                else if (self->m_activeTag == L"storage" && self->m_secondaryPoolsReady) self->RenderStoragePage();
                else if (self->m_activeTag == L"gpu" && self->m_secondaryPoolsReady) self->RenderGpuPage();
                else if (self->m_activeTag == L"network" && self->m_secondaryPoolsReady) self->RenderNetworkPage();
                else if (self->m_activeTag == L"security" && self->m_secondaryPoolsReady) self->RenderSecurityPage();
                else if (self->m_activeTag == L"startup" && self->m_secondaryPoolsReady) self->RenderStartupPage();
                else if (self->m_activeTag == L"timeline" && self->m_secondaryPoolsReady) self->RenderTimelinePage();
                else if (self->m_activeTag == L"hwh" && self->m_secondaryPoolsReady) self->RenderHardwareHealthPage();
                else if (self->m_activeTag == L"audit") self->RenderAuditPage();

                self->m_timer.Start();
            });
        }).detach();
    }

    void MainWindow::InitOverviewPool()
    {
        auto bList = BottlenecksList();
        m_bottleneckRows.reserve(kMaxBottlenecks);
        for (size_t i = 0; i < kMaxBottlenecks; ++i) {
            TextBlock tb;
            tb.TextWrapping(TextWrapping::Wrap);
            tb.Visibility(Visibility::Collapsed);
            bList.Children().Append(tb);
            m_bottleneckRows.push_back(tb);
        }
    }

    void MainWindow::InitSectionSplitters()
    {
        auto attachSplitter = [](Grid const& grid, uint32_t leftCol, uint32_t rightCol,
                                 Border const& grip, double minLeft, double minRight,
                                 GridLength defaultLeft, GridLength defaultRight, bool fixedLeftMode)
        {
            struct DragState {
                bool dragging = false;
                double startX = 0.0;
                double startLeftW = 0.0;
                double startRightW = 0.0;
            };
            auto st = std::make_shared<DragState>();
            auto normalBrush = SolidColorBrush(winrt::Windows::UI::Color{ 70, 160, 160, 160 });
            auto hoverBrush  = SolidColorBrush(winrt::Windows::UI::Color{ 220, 0, 160, 255 });

            auto setIndicatorBrush = [grip](Brush const& b) {
                if (auto inner = grip.Child().try_as<Border>()) inner.Background(b);
            };

            grip.PointerEntered([setIndicatorBrush, hoverBrush](auto&&, auto&&) {
                setIndicatorBrush(hoverBrush);
            });
            grip.PointerExited([st, setIndicatorBrush, normalBrush](auto&&, auto&&) {
                if (!st->dragging) setIndicatorBrush(normalBrush);
            });
            grip.PointerPressed([grid, leftCol, rightCol, grip, st](auto&&, Input::PointerRoutedEventArgs const& e) {
                auto cols = grid.ColumnDefinitions();
                if (leftCol >= cols.Size() || rightCol >= cols.Size()) return;
                st->dragging = true;
                st->startX = e.GetCurrentPoint(grid).Position().X;
                st->startLeftW = cols.GetAt(leftCol).ActualWidth();
                st->startRightW = cols.GetAt(rightCol).ActualWidth();
                grip.CapturePointer(e.Pointer());
                e.Handled(true);
            });
            grip.PointerMoved([grid, leftCol, rightCol, minLeft, minRight, fixedLeftMode, st](auto&&, Input::PointerRoutedEventArgs const& e) {
                if (!st->dragging) return;
                auto cols = grid.ColumnDefinitions();
                const double dx = e.GetCurrentPoint(grid).Position().X - st->startX;
                if (fixedLeftMode) {
                    const double maxW = (std::max)(minLeft, grid.ActualWidth() - minRight - 16.0);
                    const double newLeft = std::clamp(st->startLeftW + dx, minLeft, maxW);
                    cols.GetAt(leftCol).Width(GridLengthHelper::FromPixels(newLeft));
                } else {
                    const double total = st->startLeftW + st->startRightW;
                    if (total <= minLeft + minRight) return;
                    const double newLeft = std::clamp(st->startLeftW + dx, minLeft, total - minRight);
                    const double newRight = total - newLeft;
                    cols.GetAt(leftCol).Width(GridLengthHelper::FromValueAndType(newLeft, GridUnitType::Star));
                    cols.GetAt(rightCol).Width(GridLengthHelper::FromValueAndType(newRight, GridUnitType::Star));
                }
                e.Handled(true);
            });
            grip.PointerReleased([grip, st, setIndicatorBrush, normalBrush](auto&&, Input::PointerRoutedEventArgs const& e) {
                if (!st->dragging) return;
                st->dragging = false;
                grip.ReleasePointerCapture(e.Pointer());
                setIndicatorBrush(normalBrush);
                e.Handled(true);
            });
            grip.PointerCaptureLost([st, setIndicatorBrush, normalBrush](auto&&, auto&&) {
                st->dragging = false;
                setIndicatorBrush(normalBrush);
            });
            grip.DoubleTapped([grid, leftCol, rightCol, defaultLeft, defaultRight](auto&&, auto&&) {
                auto cols = grid.ColumnDefinitions();
                if (leftCol < cols.Size()) cols.GetAt(leftCol).Width(defaultLeft);
                if (rightCol < cols.Size()) cols.GetAt(rightCol).Width(defaultRight);
            });
        };

        attachSplitter(CpuSplitGrid(), 0, 2, CpuSplitter(), 240.0, 200.0,
                       GridLengthHelper::FromValueAndType(3, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(2, GridUnitType::Star), false);

        attachSplitter(HandlesSplitGrid(), 0, 2, HandlesSplitter(), 220.0, 180.0,
                       GridLengthHelper::FromValueAndType(3, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(2, GridUnitType::Star), false);

        attachSplitter(SecuritySplitGrid(), 0, 2, SecuritySplitter1(), 180.0, 160.0,
                       GridLengthHelper::FromValueAndType(2, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(2, GridUnitType::Star), false);

        attachSplitter(SecuritySplitGrid(), 2, 4, SecuritySplitter2(), 160.0, 130.0,
                       GridLengthHelper::FromValueAndType(2, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star), false);

        attachSplitter(StartupSplitGrid(), 0, 2, StartupSplitter1(), 180.0, 180.0,
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star), false);

        attachSplitter(StartupSplitGrid(), 2, 4, StartupSplitter2(), 180.0, 180.0,
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star),
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star), false);

        attachSplitter(DebloatStep2View(), 0, 2, DebloatRailSplitter(), 150.0, 300.0,
                       GridLengthHelper::FromPixels(220.0),
                       GridLengthHelper::FromValueAndType(1, GridUnitType::Star), true);
    }

    void MainWindow::EnsureSecondaryPools()
    {
        if (m_secondaryPoolsReady) return;
        m_secondaryPoolsReady = true;
        InitPools();
    }

    void MainWindow::UpdateSortHeaderLabels(TableSortState& state)
    {
        for (size_t i = 0; i < state.headerButtons.size() && i < state.baseLabels.size(); ++i) {
            std::wstring lbl = state.baseLabels[i];
            for (size_t lvl = 0; lvl < state.keys.size(); ++lvl) {
                if (state.keys[lvl].col == static_cast<int>(i)) {
                    const wchar_t* arrow = state.keys[lvl].desc ? L"▼" : L"▲";
                    if (lvl == 0) lbl += std::format(L" {}", arrow);
                    else lbl += std::format(L" {}{}", lvl + 1, arrow);
                    break;
                }
            }
            state.headerButtons[i].Content(box_value(lbl));
        }
    }

    void MainWindow::InitPools()
    {
        // Helper: inserts a flat, pixel-aligned multi-level sortable column header bar
        auto addSortableHeader = [this](
            StackPanel const& host,
            double checkColPx,
            std::vector<double> const& colWidths, // 0.0 means Star (*)
            std::vector<std::wstring> const& labels,
            TableSortState& state,
            std::function<void()> onSort)
        {
            Grid hdr;
            hdr.Padding({ 8, 2, 8, 6 });
            ColumnDefinition cChk; cChk.Width(GridLengthHelper::FromPixels(checkColPx));
            hdr.ColumnDefinitions().Append(cChk);
            for (double w : colWidths) {
                ColumnDefinition cd;
                cd.Width(w <= 0.0 ? GridLengthHelper::FromValueAndType(1, GridUnitType::Star) : GridLengthHelper::FromPixels(w));
                hdr.ColumnDefinitions().Append(cd);
            }

            state.baseLabels = labels;
            state.headerButtons.clear();
            auto defaultWidths = colWidths;
            auto applyColWidthToAllRows = [host](uint32_t gridColIdx, GridLength const& len) {
                for (auto const& child : host.Children()) {
                    if (auto rowGrid = child.try_as<Grid>()) {
                        auto cols = rowGrid.ColumnDefinitions();
                        if (gridColIdx < cols.Size()) {
                            cols.GetAt(gridColIdx).Width(len);
                        }
                    }
                }
            };

            auto gripNormal = SolidColorBrush(winrt::Windows::UI::Color{ 55, 160, 160, 160 });
            auto gripHover  = SolidColorBrush(winrt::Windows::UI::Color{ 220, 0, 160, 255 });

            for (size_t i = 0; i < labels.size(); ++i) {
                Grid cell;
                ColumnDefinition cBtn; cBtn.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition cGrip; cGrip.Width(GridLengthHelper::FromPixels(8));
                cell.ColumnDefinitions().Append(cBtn);
                cell.ColumnDefinitions().Append(cGrip);

                Button btn;
                btn.Background(SolidColorBrush(winrt::Windows::UI::Color{ 0, 0, 0, 0 }));
                btn.BorderThickness({ 0, 0, 0, 0 });
                btn.Padding({ 2, 2, 4, 2 });
                btn.FontSize(12);
                btn.HorizontalAlignment(HorizontalAlignment::Left);
                ToolTipService::SetToolTip(btn, box_value(
                    L"Left-click: sort → flip → remove (3rd click).\nRight-click: remove this column from sort.\nDrag the right edge to resize this column."));
                const int colIdx = static_cast<int>(i);
                btn.Click([this, &state, colIdx, onSort](auto&&, auto&&) {
                    if (!state.keys.empty() && state.keys[0].col == colIdx) {
                        if (!state.keys[0].flipped) {
                            state.keys[0].desc = !state.keys[0].desc;
                            state.keys[0].flipped = true;
                        } else {
                            // 3rd click removes this column from the sort stack
                            state.keys.erase(state.keys.begin());
                        }
                    } else {
                        state.keys.erase(
                            std::remove_if(state.keys.begin(), state.keys.end(),
                                           [colIdx](const SortKey& k) { return k.col == colIdx; }),
                            state.keys.end());
                        const bool defaultDesc = (colIdx != 0);
                        state.keys.insert(state.keys.begin(), SortKey{ colIdx, defaultDesc, false });
                        if (state.keys.size() > 3) state.keys.resize(3);
                    }
                    UpdateSortHeaderLabels(state);
                    onSort();
                });
                btn.RightTapped([this, &state, colIdx, onSort](auto&&, auto&&) {
                    const size_t before = state.keys.size();
                    state.keys.erase(
                        std::remove_if(state.keys.begin(), state.keys.end(),
                                       [colIdx](const SortKey& k) { return k.col == colIdx; }),
                        state.keys.end());
                    if (state.keys.size() != before) {
                        UpdateSortHeaderLabels(state);
                        onSort();
                    }
                });
                Grid::SetColumn(btn, 0);
                cell.Children().Append(btn);

                // Drag-to-resize grip at right edge of every column header
                Border grip;
                grip.Width(8);
                grip.Background(SolidColorBrush(winrt::Windows::UI::Color{ 0, 0, 0, 0 }));
                grip.VerticalAlignment(VerticalAlignment::Stretch);
                ToolTipService::SetToolTip(grip, box_value(L"Drag to resize column • Double-click to reset"));

                Border bar;
                bar.Width(2);
                bar.Height(14);
                bar.CornerRadius(CornerRadiusHelper::FromUniformRadius(1));
                bar.HorizontalAlignment(HorizontalAlignment::Center);
                bar.VerticalAlignment(VerticalAlignment::Center);
                bar.Background(gripNormal);
                grip.Child(bar);

                struct ColDrag { bool active = false; double startX = 0.0; double startW = 0.0; };
                auto cd = std::make_shared<ColDrag>();
                const uint32_t gridCol = static_cast<uint32_t>(i + 1);

                grip.PointerEntered([bar, gripHover](auto&&, auto&&) { bar.Background(gripHover); });
                grip.PointerExited([cd, bar, gripNormal](auto&&, auto&&) {
                    if (!cd->active) bar.Background(gripNormal);
                });
                grip.PointerPressed([hdr, grip, cd, gridCol](auto&&, Input::PointerRoutedEventArgs const& e) {
                    auto cols = hdr.ColumnDefinitions();
                    if (gridCol >= cols.Size()) return;
                    cd->active = true;
                    cd->startX = e.GetCurrentPoint(hdr).Position().X;
                    cd->startW = cols.GetAt(gridCol).ActualWidth();
                    grip.CapturePointer(e.Pointer());
                    e.Handled(true);
                });
                grip.PointerMoved([hdr, cd, gridCol, applyColWidthToAllRows](auto&&, Input::PointerRoutedEventArgs const& e) {
                    if (!cd->active) return;
                    const double dx = e.GetCurrentPoint(hdr).Position().X - cd->startX;
                    const double newW = std::clamp(cd->startW + dx, 55.0, 900.0);
                    applyColWidthToAllRows(gridCol, GridLengthHelper::FromPixels(newW));
                    e.Handled(true);
                });
                grip.PointerReleased([grip, bar, gripNormal, cd](auto&&, Input::PointerRoutedEventArgs const& e) {
                    if (!cd->active) return;
                    cd->active = false;
                    grip.ReleasePointerCapture(e.Pointer());
                    bar.Background(gripNormal);
                    e.Handled(true);
                });
                grip.PointerCaptureLost([bar, gripNormal, cd](auto&&, auto&&) {
                    cd->active = false;
                    bar.Background(gripNormal);
                });
                grip.DoubleTapped([defaultWidths, applyColWidthToAllRows](auto&&, auto&&) {
                    for (size_t k = 0; k < defaultWidths.size(); ++k) {
                        const double w = defaultWidths[k];
                        auto len = (w <= 0.0) ? GridLengthHelper::FromValueAndType(1, GridUnitType::Star)
                                              : GridLengthHelper::FromPixels(w);
                        applyColWidthToAllRows(static_cast<uint32_t>(k + 1), len);
                    }
                });

                Grid::SetColumn(grip, 1);
                cell.Children().Append(grip);

                Grid::SetColumn(cell, static_cast<int32_t>(i + 1));
                hdr.Children().Append(cell);
                state.headerButtons.push_back(btn);
            }
            UpdateSortHeaderLabels(state);
            host.Children().Append(hdr);
        };

        // 2. RAM Top-8 Chart pool
        auto rChart = RamChartPanel();
        m_ramChartRows.reserve(kMaxRamChart);
        for (size_t i = 0; i < kMaxRamChart; ++i) {
            ChartBarRow r{};
            r.root = Grid();
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(200));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(140));
            r.root.ColumnDefinitions().Append(c0);
            r.root.ColumnDefinitions().Append(c1);
            r.root.ColumnDefinitions().Append(c2);

            r.nameTb = TextBlock();
            r.nameTb.TextTrimming(TextTrimming::CharacterEllipsis);
            r.nameTb.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(r.nameTb, 0);

            r.bar = ProgressBar();
            r.bar.Maximum(100.0);
            r.bar.VerticalAlignment(VerticalAlignment::Center);
            r.bar.Margin({ 8, 0, 8, 0 });
            Grid::SetColumn(r.bar, 1);

            r.valueTb = TextBlock();
            r.valueTb.HorizontalAlignment(HorizontalAlignment::Right);
            r.valueTb.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(r.valueTb, 2);

            r.root.Children().Append(r.nameTb);
            r.root.Children().Append(r.bar);
            r.root.Children().Append(r.valueTb);
            r.root.Visibility(Visibility::Collapsed);
            rChart.Children().Append(r.root);
            m_ramChartRows.push_back(std::move(r));
        }

        // 3. RAM Process rows pool
        auto rList = RamProcessList();
        addSortableHeader(rList, 36, { 0.0, 110, 110, 120, 110 },
                          { L"Process", L"Working Set", L"Private", L"Leak Rate", L"Status" },
                          m_ramSort, [this]() { RenderRamPage(); });
        m_ramProcRows.reserve(kMaxRamRows);
        for (size_t i = 0; i < kMaxRamRows; ++i) {
            RamProcessRow r{};
            r.root = Grid();
            r.root.Padding({ 8, 4, 8, 4 });
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(36));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(110));
            ColumnDefinition c3; c3.Width(GridLengthHelper::FromPixels(110));
            ColumnDefinition c4; c4.Width(GridLengthHelper::FromPixels(120));
            ColumnDefinition c5; c5.Width(GridLengthHelper::FromPixels(110));
            r.root.ColumnDefinitions().Append(c0);
            r.root.ColumnDefinitions().Append(c1);
            r.root.ColumnDefinitions().Append(c2);
            r.root.ColumnDefinitions().Append(c3);
            r.root.ColumnDefinitions().Append(c4);
            r.root.ColumnDefinitions().Append(c5);

            r.cb = CheckBox();
            r.cb.MinWidth(28);
            const size_t rowIdx = i;
            r.cb.Checked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedRamPids.insert(m_ramProcRows[rowIdx].currentPid);
            });
            r.cb.Unchecked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedRamPids.erase(m_ramProcRows[rowIdx].currentPid);
            });
            Grid::SetColumn(r.cb, 0);

            r.nameTb = TextBlock(); r.nameTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.nameTb, 1);
            r.wsTb = TextBlock(); r.wsTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.wsTb, 2);
            r.privTb = TextBlock(); r.privTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.privTb, 3);
            r.leakTb = TextBlock(); r.leakTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.leakTb, 4);
            r.badgeTb = TextBlock(); r.badgeTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.badgeTb, 5);

            r.root.Children().Append(r.cb);
            r.root.Children().Append(r.nameTb);
            r.root.Children().Append(r.wsTb);
            r.root.Children().Append(r.privTb);
            r.root.Children().Append(r.leakTb);
            r.root.Children().Append(r.badgeTb);
            r.root.Visibility(Visibility::Collapsed);
            rList.Children().Append(r.root);
            m_ramProcRows.push_back(std::move(r));
        }

        // 4. Per-Core CPU bars pool
        const uint32_t rawCores = m_collector ? m_collector->Topology().logicalCores : std::thread::hardware_concurrency();
        const uint32_t coreCount = rawCores > 0 ? rawCores : 1u;
        auto coresPanel = CpuCoresPanel();
        m_coreBarRows.resize(coreCount);
        for (uint32_t i = 0; i < coreCount; i += 2) {
            Grid pairRow;
            pairRow.ColumnSpacing(16);
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            pairRow.ColumnDefinitions().Append(c0);
            pairRow.ColumnDefinitions().Append(c1);

            for (uint32_t k = 0; k < 2 && (i + k) < coreCount; ++k) {
                auto& r = m_coreBarRows[i + k];
                r.root = Grid();
                ColumnDefinition a0; a0.Width(GridLengthHelper::FromPixels(75));
                ColumnDefinition a1; a1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition a2; a2.Width(GridLengthHelper::FromPixels(125));
                r.root.ColumnDefinitions().Append(a0);
                r.root.ColumnDefinitions().Append(a1);
                r.root.ColumnDefinitions().Append(a2);

                r.nameTb = TextBlock();
                r.nameTb.Text(std::format(L"Core {:02d}", i + k));
                r.nameTb.FontSize(12);
                Grid::SetColumn(r.nameTb, 0);

                r.bar = ProgressBar();
                r.bar.Maximum(100.0);
                r.bar.VerticalAlignment(VerticalAlignment::Center);
                r.bar.Margin({ 6, 0, 6, 0 });
                Grid::SetColumn(r.bar, 1);

                r.valueTb = TextBlock();
                r.valueTb.FontSize(12);
                r.valueTb.HorizontalAlignment(HorizontalAlignment::Right);
                Grid::SetColumn(r.valueTb, 2);

                r.root.Children().Append(r.nameTb);
                r.root.Children().Append(r.bar);
                r.root.Children().Append(r.valueTb);
                Grid::SetColumn(r.root, static_cast<int32_t>(k));
                pairRow.Children().Append(r.root);
            }
            coresPanel.Children().Append(pairRow);
        }

        // 5. CPU Process rows pool
        auto cList = CpuProcessList();
        addSortableHeader(cList, 36, { 0.0, 90, 100, 110 },
                          { L"Process", L"CPU %", L"Threads", L"Status" },
                          m_cpuSort, [this]() { RenderCpuPage(); });
        m_cpuProcRows.reserve(kMaxCpuRows);
        for (size_t i = 0; i < kMaxCpuRows; ++i) {
            CpuProcessRow r{};
            r.root = Grid();
            r.root.Padding({ 8, 4, 8, 4 });
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(36));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(90));
            ColumnDefinition c3; c3.Width(GridLengthHelper::FromPixels(100));
            ColumnDefinition c4; c4.Width(GridLengthHelper::FromPixels(110));
            r.root.ColumnDefinitions().Append(c0);
            r.root.ColumnDefinitions().Append(c1);
            r.root.ColumnDefinitions().Append(c2);
            r.root.ColumnDefinitions().Append(c3);
            r.root.ColumnDefinitions().Append(c4);

            r.cb = CheckBox();
            r.cb.MinWidth(28);
            const size_t rowIdx = i;
            r.cb.Checked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedCpuPids.insert(m_cpuProcRows[rowIdx].currentPid);
            });
            r.cb.Unchecked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedCpuPids.erase(m_cpuProcRows[rowIdx].currentPid);
            });
            Grid::SetColumn(r.cb, 0);

            r.nameTb = TextBlock(); r.nameTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.nameTb, 1);
            r.cpuTb = TextBlock(); r.cpuTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.cpuTb, 2);
            r.thTb = TextBlock(); r.thTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.thTb, 3);
            r.badgeTb = TextBlock(); r.badgeTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.badgeTb, 4);

            r.root.Children().Append(r.cb);
            r.root.Children().Append(r.nameTb);
            r.root.Children().Append(r.cpuTb);
            r.root.Children().Append(r.thTb);
            r.root.Children().Append(r.badgeTb);
            r.root.Visibility(Visibility::Collapsed);
            cList.Children().Append(r.root);
            m_cpuProcRows.push_back(std::move(r));
        }

        // 6. Handle Process rows pool
        auto hList = HandleProcessList();
        addSortableHeader(hList, 34, { 0.0, 95, 90, 90 },
                          { L"Process", L"Handles", L"GDI", L"USER" },
                          m_handleSort, [this]() { RenderHandlesPage(); });
        m_handleProcRows.reserve(kMaxHandleRows);
        for (size_t i = 0; i < kMaxHandleRows; ++i) {
            HandleProcessRow r{};
            r.root = Grid();
            r.root.Padding({ 4, 3, 4, 3 });
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(34));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(95));
            ColumnDefinition c3; c3.Width(GridLengthHelper::FromPixels(90));
            ColumnDefinition c4; c4.Width(GridLengthHelper::FromPixels(90));
            r.root.ColumnDefinitions().Append(c0);
            r.root.ColumnDefinitions().Append(c1);
            r.root.ColumnDefinitions().Append(c2);
            r.root.ColumnDefinitions().Append(c3);
            r.root.ColumnDefinitions().Append(c4);

            r.cb = CheckBox();
            r.cb.MinWidth(28);
            const size_t rowIdx = i;
            r.cb.Checked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedHandlePids.insert(m_handleProcRows[rowIdx].currentPid);
            });
            r.cb.Unchecked([this, rowIdx](auto&&, auto&&) {
                if (!m_updatingUi) m_selectedHandlePids.erase(m_handleProcRows[rowIdx].currentPid);
            });
            Grid::SetColumn(r.cb, 0);

            r.nameTb = TextBlock(); r.nameTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.nameTb, 1);
            r.hndTb = TextBlock(); r.hndTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.hndTb, 2);
            r.gdiTb = TextBlock(); r.gdiTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.gdiTb, 3);
            r.usrTb = TextBlock(); r.usrTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.usrTb, 4);

            r.root.Children().Append(r.cb);
            r.root.Children().Append(r.nameTb);
            r.root.Children().Append(r.hndTb);
            r.root.Children().Append(r.gdiTb);
            r.root.Children().Append(r.usrTb);
            r.root.Visibility(Visibility::Collapsed);
            hList.Children().Append(r.root);
            m_handleProcRows.push_back(std::move(r));
        }

        // 7. Kernel Pool Tags pool
        auto pList = PoolTagsList();
        m_poolTagRows.reserve(kMaxPoolTagRows);
        for (size_t i = 0; i < kMaxPoolTagRows; ++i) {
            TextBlock tb;
            tb.FontFamily(FontFamily(L"Consolas"));
            tb.FontSize(12);
            tb.Visibility(Visibility::Collapsed);
            pList.Children().Append(tb);
            m_poolTagRows.push_back(tb);
        }

        // Helper to build a pooled 5-column checkbox process row
        auto initProcPool = [&](StackPanel const& host, std::vector<CpuProcessRow>& pool,
                                std::unordered_set<uint32_t>& selSet, size_t count) {
            pool.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                CpuProcessRow r{};
                r.root = Grid();
                r.root.Padding({ 8, 4, 8, 4 });
                ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(36));
                ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(185));
                ColumnDefinition c3; c3.Width(GridLengthHelper::FromPixels(130));
                ColumnDefinition c4; c4.Width(GridLengthHelper::FromPixels(100));
                r.root.ColumnDefinitions().Append(c0);
                r.root.ColumnDefinitions().Append(c1);
                r.root.ColumnDefinitions().Append(c2);
                r.root.ColumnDefinitions().Append(c3);
                r.root.ColumnDefinitions().Append(c4);

                r.cb = CheckBox();
                r.cb.MinWidth(28);
                const size_t rowIdx = i;
                r.cb.Checked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi) selSet.insert(pool[rowIdx].currentPid);
                });
                r.cb.Unchecked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi) selSet.erase(pool[rowIdx].currentPid);
                });
                Grid::SetColumn(r.cb, 0);

                r.nameTb = TextBlock(); r.nameTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.nameTb, 1);
                r.cpuTb = TextBlock(); r.cpuTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.cpuTb, 2);
                r.thTb = TextBlock(); r.thTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.thTb, 3);
                r.badgeTb = TextBlock(); r.badgeTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.badgeTb, 4);

                r.root.Children().Append(r.cb);
                r.root.Children().Append(r.nameTb);
                r.root.Children().Append(r.cpuTb);
                r.root.Children().Append(r.thTb);
                r.root.Children().Append(r.badgeTb);
                r.root.Visibility(Visibility::Collapsed);
                host.Children().Append(r.root);
                pool.push_back(std::move(r));
            }
        };

        auto initTextPool = [&](StackPanel const& host, std::vector<TextBlock>& pool, size_t count, bool mono = false) {
            pool.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                TextBlock tb;
                tb.TextWrapping(TextWrapping::Wrap);
                if (mono) {
                    tb.FontFamily(FontFamily(L"Consolas"));
                    tb.FontSize(12);
                }
                tb.Visibility(Visibility::Collapsed);
                host.Children().Append(tb);
                pool.push_back(tb);
            }
        };

        auto initBarPool = [&](StackPanel const& host, std::vector<ChartBarRow>& pool, size_t count) {
            pool.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                ChartBarRow r{};
                r.root = Grid();
                ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(180));
                ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(170));
                r.root.ColumnDefinitions().Append(c0);
                r.root.ColumnDefinitions().Append(c1);
                r.root.ColumnDefinitions().Append(c2);

                r.nameTb = TextBlock(); r.nameTb.TextTrimming(TextTrimming::CharacterEllipsis); r.nameTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.nameTb, 0);
                r.bar = ProgressBar(); r.bar.Maximum(100.0); r.bar.VerticalAlignment(VerticalAlignment::Center); r.bar.Margin({ 8, 0, 8, 0 }); Grid::SetColumn(r.bar, 1);
                r.valueTb = TextBlock(); r.valueTb.HorizontalAlignment(HorizontalAlignment::Right); r.valueTb.VerticalAlignment(VerticalAlignment::Center); Grid::SetColumn(r.valueTb, 2);

                r.root.Children().Append(r.nameTb);
                r.root.Children().Append(r.bar);
                r.root.Children().Append(r.valueTb);
                r.root.Visibility(Visibility::Collapsed);
                host.Children().Append(r.root);
                pool.push_back(std::move(r));
            }
        };

        // 8. Phase 2 Pools (Storage, GPU, Network, Security)
        initTextPool(StorageDrivesPanel(), m_driveRows, 8);
        initBarPool(StorageVolumesPanel(), m_volumeRows, 8);
        addSortableHeader(StorageProcessList(), 36, { 0.0, 185, 130, 100 },
                          { L"Process", L"Read / Write", L"% of Cap", L"IOPS" },
                          m_storageSort, [this]() { RenderStoragePage(); });
        initProcPool(StorageProcessList(), m_storageProcRows, m_selectedStoragePids, 35);

        initBarPool(GpuAdaptersPanel(), m_gpuAdapterRows, 4);
        initTextPool(GpuDisplaysPanel(), m_displayRows, 6);
        addSortableHeader(GpuProcessList(), 36, { 0.0, 185, 130, 100 },
                          { L"Process", L"Dedicated VRAM", L"GPU %", L"Status" },
                          m_gpuSort, [this]() { RenderGpuPage(); });
        initProcPool(GpuProcessList(), m_gpuProcRows, m_selectedGpuPids, 35);

        initTextPool(NetworkNicsPanel(), m_nicRows, 8);
        addSortableHeader(NetworkProcessList(), 36, { 0.0, 185, 130, 100 },
                          { L"Process", L"TCP Conns", L"UDP Endpoints", L"Status" },
                          m_netSort, [this]() { RenderNetworkPage(); });
        initProcPool(NetworkProcessList(), m_netProcRows, m_selectedNetPids, 35);

        initTextPool(EventLogList(), m_eventLogRows, 25, true);
        initTextPool(MinifiltersList(), m_minifilterRows, 30, true);

        // 9. Phase 3 Pools (Startup Apps, Background Services, Scheduled Tasks, Junk & Hot Folders)
        auto initStringCheckPool = [&](StackPanel const& host, std::vector<StringCheckRow>& pool,
                                       std::unordered_set<std::wstring>& selSet, size_t count) {
            pool.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                StringCheckRow r{};
                r.root = Grid();
                r.root.Background(SolidColorBrush(winrt::Windows::UI::Color{ 0, 0, 0, 0 }));
                r.root.Padding({ 8, 3, 8, 3 });
                ColumnDefinition c0; c0.Width(GridLengthHelper::FromPixels(34));
                ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition c2; c2.Width(GridLengthHelper::FromPixels(135));
                r.root.ColumnDefinitions().Append(c0);
                r.root.ColumnDefinitions().Append(c1);
                r.root.ColumnDefinitions().Append(c2);

                r.cb = CheckBox();
                r.cb.MinWidth(28);
                const size_t rowIdx = i;
                r.cb.Checked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi && !pool[rowIdx].key.empty()) selSet.insert(pool[rowIdx].key);
                });
                r.cb.Unchecked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi && !pool[rowIdx].key.empty()) selSet.erase(pool[rowIdx].key);
                });
                Grid::SetColumn(r.cb, 0);

                r.titleTb = TextBlock();
                r.titleTb.TextTrimming(TextTrimming::CharacterEllipsis);
                r.titleTb.VerticalAlignment(VerticalAlignment::Center);
                Grid::SetColumn(r.titleTb, 1);

                r.metaTb = TextBlock();
                r.metaTb.HorizontalAlignment(HorizontalAlignment::Right);
                r.metaTb.VerticalAlignment(VerticalAlignment::Center);
                r.metaTb.FontSize(12);
                Grid::SetColumn(r.metaTb, 2);

                r.tipTb = TextBlock();
                r.tipTb.TextWrapping(TextWrapping::Wrap);
                r.tipTb.MaxWidth(420);
                ToolTip tip;
                tip.Content(r.tipTb);
                ToolTipService::SetToolTip(r.root, tip);

                r.root.Children().Append(r.cb);
                r.root.Children().Append(r.titleTb);
                r.root.Children().Append(r.metaTb);
                r.root.Visibility(Visibility::Collapsed);
                host.Children().Append(r.root);
                pool.push_back(std::move(r));
            }
        };

        auto initMultiColCheckPool = [&](StackPanel const& host, std::vector<MultiColCheckRow>& pool,
                                         std::unordered_set<std::wstring>& selSet,
                                         std::vector<double> const& colWidths, size_t count) {
            pool.reserve(count);
            for (size_t i = 0; i < count; ++i) {
                MultiColCheckRow r{};
                r.root = Grid();
                r.root.Background(SolidColorBrush(winrt::Windows::UI::Color{ 0, 0, 0, 0 }));
                r.root.Padding({ 8, 3, 8, 3 });
                ColumnDefinition cChk; cChk.Width(GridLengthHelper::FromPixels(34));
                r.root.ColumnDefinitions().Append(cChk);
                for (double w : colWidths) {
                    ColumnDefinition cd;
                    cd.Width(w <= 0.0 ? GridLengthHelper::FromValueAndType(1, GridUnitType::Star) : GridLengthHelper::FromPixels(w));
                    r.root.ColumnDefinitions().Append(cd);
                }

                r.cb = CheckBox();
                r.cb.MinWidth(28);
                const size_t rowIdx = i;
                r.cb.Checked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi && !pool[rowIdx].key.empty()) selSet.insert(pool[rowIdx].key);
                });
                r.cb.Unchecked([this, &pool, &selSet, rowIdx](auto&&, auto&&) {
                    if (!m_updatingUi && !pool[rowIdx].key.empty()) selSet.erase(pool[rowIdx].key);
                });
                Grid::SetColumn(r.cb, 0);
                r.root.Children().Append(r.cb);

                r.cols.reserve(colWidths.size());
                for (size_t c = 0; c < colWidths.size(); ++c) {
                    TextBlock tb;
                    tb.TextTrimming(TextTrimming::CharacterEllipsis);
                    tb.VerticalAlignment(VerticalAlignment::Center);
                    tb.Margin({ 0, 0, 8, 0 });
                    if (c > 0) tb.FontSize(12);
                    Grid::SetColumn(tb, static_cast<int32_t>(c + 1));
                    r.root.Children().Append(tb);
                    r.cols.push_back(tb);
                }

                // Stable pre-allocated ToolTip (updating tipTb.Text does not dismiss open tooltips on 1.5s tick!)
                r.tipTb = TextBlock();
                r.tipTb.TextWrapping(TextWrapping::Wrap);
                r.tipTb.MaxWidth(440);
                ToolTip tip;
                tip.Content(r.tipTb);
                ToolTipService::SetToolTip(r.root, tip);

                r.root.Visibility(Visibility::Collapsed);
                host.Children().Append(r.root);
                pool.push_back(std::move(r));
            }
        };

        const std::vector<double> kStartupCols = { 0.0, 130, 75, 65 };
        addSortableHeader(StartupItemsList(), 34, kStartupCols,
                          { L"Startup App", L"Publisher", L"State", L"Safety" }, m_startupSort, [this]() { RenderStartupPage(); });
        initMultiColCheckPool(StartupItemsList(), m_startupRows, m_selectedStartupKeys, kStartupCols, 35);

        const std::vector<double> kServiceCols = { 0.0, 120, 65, 70, 65 };
        addSortableHeader(ServicesList(), 34, kServiceCols,
                          { L"Service", L"Publisher", L"Start", L"State", L"Safety" }, m_serviceSort, [this]() { RenderStartupPage(); });
        initMultiColCheckPool(ServicesList(), m_serviceRows, m_selectedServiceKeys, kServiceCols, 45);

        initStringCheckPool(StorageJunkPanel(), m_junkRows, m_selectedJunkIds, 6);
        initStringCheckPool(HotFoldersList(), m_hotFolderRows, m_selectedHotFolders, 10);

        const std::vector<double> kTaskCols = { 0.0, 120, 75, 65 };
        addSortableHeader(ScheduledTasksList(), 34, kTaskCols,
                          { L"Scheduled Task", L"Publisher", L"State", L"Safety" }, m_taskSort, [this]() { RenderStartupPage(); });
        initMultiColCheckPool(ScheduledTasksList(), m_taskRows, m_selectedTaskPaths, kTaskCols, 35);

        initTextPool(StalledThreadsList(), m_stalledRows, 10);
        initTextPool(TimerOffendersList(), m_timerOffenderRows, 12);
        initTextPool(AuditPcieList(), m_pcieRows, 8);
        initTextPool(HardwareFaultsList(), m_faultRows, 15);
        initTextPool(ProblemDevicesList(), m_problemDevRows, 15);

        // 10. Phase 4: 60-Bar Visual Sparkline Pool for Spike Recorder
        auto chartGrid = TimelineChartGrid();
        constexpr size_t kChartBars = 60;
        m_timelineBars.reserve(kChartBars);
        for (size_t i = 0; i < kChartBars; ++i) {
            ColumnDefinition cd;
            cd.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            chartGrid.ColumnDefinitions().Append(cd);

            Border bar;
            bar.CornerRadius({ 2, 2, 0, 0 });
            bar.Margin({ 1, 0, 1, 0 });
            bar.VerticalAlignment(VerticalAlignment::Bottom);
            bar.Height(4.0);
            bar.Opacity(0.25);
            Grid::SetColumn(bar, static_cast<int32_t>(i));
            chartGrid.Children().Append(bar);
            m_timelineBars.push_back(bar);
        }
    }

    void MainWindow::OnNavSelectionChanged(NavigationView const&, NavigationViewSelectionChangedEventArgs const& args)
    {
        if (auto item = args.SelectedItemContainer()) {
            if (auto tag = item.Tag().try_as<hstring>()) {
                m_activeTag = tag->c_str();
            }
        }

        OverviewPanel().Visibility(m_activeTag == L"overview" ? Visibility::Visible : Visibility::Collapsed);
        OptimizePanel().Visibility(m_activeTag == L"optimize" ? Visibility::Visible : Visibility::Collapsed);
        RamPanel().Visibility(m_activeTag == L"ram" ? Visibility::Visible : Visibility::Collapsed);
        CpuPanel().Visibility(m_activeTag == L"cpu" ? Visibility::Visible : Visibility::Collapsed);
        HandlesPanel().Visibility(m_activeTag == L"handles" ? Visibility::Visible : Visibility::Collapsed);
        StoragePanel().Visibility(m_activeTag == L"storage" ? Visibility::Visible : Visibility::Collapsed);
        GpuPanel().Visibility(m_activeTag == L"gpu" ? Visibility::Visible : Visibility::Collapsed);
        NetworkPanel().Visibility(m_activeTag == L"network" ? Visibility::Visible : Visibility::Collapsed);
        SecurityPanel().Visibility(m_activeTag == L"security" ? Visibility::Visible : Visibility::Collapsed);
        StartupPanel().Visibility(m_activeTag == L"startup" ? Visibility::Visible : Visibility::Collapsed);
        TimelinePanel().Visibility(m_activeTag == L"timeline" ? Visibility::Visible : Visibility::Collapsed);
        HardwareHealthPanel().Visibility(m_activeTag == L"hwh" ? Visibility::Visible : Visibility::Collapsed);
        DebloatPanel().Visibility(m_activeTag == L"debloat" ? Visibility::Visible : Visibility::Collapsed);
        AuditPanel().Visibility(m_activeTag == L"audit" ? Visibility::Visible : Visibility::Collapsed);

        if (m_activeTag != L"overview" && m_activeTag != L"optimize" && m_activeTag != L"debloat" && m_activeTag != L"audit") {
            EnsureSecondaryPools();
        }

        if (m_activeTag == L"overview") RenderOverview();
        else if (m_activeTag == L"optimize") RenderOptimizePage();
        else if (m_activeTag == L"ram") RenderRamPage();
        else if (m_activeTag == L"cpu") RenderCpuPage();
        else if (m_activeTag == L"handles") RenderHandlesPage();
        else if (m_activeTag == L"storage") RenderStoragePage();
        else if (m_activeTag == L"gpu") RenderGpuPage();
        else if (m_activeTag == L"network") RenderNetworkPage();
        else if (m_activeTag == L"security") RenderSecurityPage();
        else if (m_activeTag == L"startup") RenderStartupPage();
        else if (m_activeTag == L"timeline") RenderTimelinePage();
        else if (m_activeTag == L"hwh") RenderHardwareHealthPage();
        else if (m_activeTag == L"debloat") RenderDebloatPage();
        else if (m_activeTag == L"audit") RenderAuditPage();
    }

    void MainWindow::OnPauseToggleClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_paused = PauseToggle().IsChecked().GetBoolean();
        PauseToggle().Content(box_value(m_paused ? L"Resume Updates" : L"Pause Updates"));
    }

    void MainWindow::OnRefreshNowClick(IInspectable const&, RoutedEventArgs const&)
    {
        RefreshTelemetry();
    }

    void MainWindow::OnFilterChanged(IInspectable const&, TextChangedEventArgs const&)
    {
        if (m_activeTag == L"ram") RenderRamPage();
        else if (m_activeTag == L"cpu") RenderCpuPage();
    }

    void MainWindow::RefreshTelemetry()
    {
        if (!m_collector) return;
        bool expected = false;
        if (!m_telemetryBusy.compare_exchange_strong(expected, true)) {
            return;
        }

        auto dq = DispatcherQueue();
        auto weak = get_weak();
        auto collector = m_collector;

        std::thread([dq, weak, collector]() {
            auto snap = collector->CaptureSnapshot();
            dq.TryEnqueue([weak, snap = std::move(snap)]() mutable {
                auto self = weak.get();
                if (!self) return;

                self->m_lastSnapshot = std::move(snap);
                self->m_spikeRecorder.Record(self->m_lastSnapshot);
                self->CollectorLatencyText().Text(std::format(L"Collector: {} us | Procs: {}",
                    self->m_lastSnapshot.collectorDurationUs, self->m_lastSnapshot.processes.size()));

                if (self->m_activeTag == L"overview") self->RenderOverview();
                else if (self->m_activeTag == L"ram" && self->m_secondaryPoolsReady) self->RenderRamPage();
                else if (self->m_activeTag == L"cpu" && self->m_secondaryPoolsReady) self->RenderCpuPage();
                else if (self->m_activeTag == L"handles" && self->m_secondaryPoolsReady) self->RenderHandlesPage();
                else if (self->m_activeTag == L"storage" && self->m_secondaryPoolsReady) self->RenderStoragePage();
                else if (self->m_activeTag == L"gpu" && self->m_secondaryPoolsReady) self->RenderGpuPage();
                else if (self->m_activeTag == L"network" && self->m_secondaryPoolsReady) self->RenderNetworkPage();
                else if (self->m_activeTag == L"security" && self->m_secondaryPoolsReady) self->RenderSecurityPage();
                else if (self->m_activeTag == L"startup" && self->m_secondaryPoolsReady) self->RenderStartupPage();
                else if (self->m_activeTag == L"timeline" && self->m_secondaryPoolsReady) self->RenderTimelinePage();
                else if (self->m_activeTag == L"hwh" && self->m_secondaryPoolsReady) self->RenderHardwareHealthPage();
                else if (self->m_activeTag == L"audit") self->RenderAuditPage();

                self->m_telemetryBusy.store(false);
            });
        }).detach();
    }

    void MainWindow::RenderOverview()
    {
        if (!m_collector) return;
        const auto& topo = m_collector->Topology();
        const auto& ramHw = m_collector->RamHardware();
        const auto& s = m_lastSnapshot;

        OverviewCpuBrand().Text(ToWide(topo.brand));
        OverviewCpuValue().Text(std::format(L"{:.1f}%", s.totalCpuPercent));
        OverviewCpuBar().Value(s.totalCpuPercent);
        const std::wstring coreDesc = topo.isHybrid
            ? std::format(L"{} P-Cores + {} E-Cores ({} threads)", topo.pCoreCount, topo.eCoreCount, topo.logicalCores)
            : std::format(L"{} cores / {} threads", topo.physicalCores, topo.logicalCores);
        const std::wstring simdDesc = topo.hasAvx512 ? L"AVX-512" : (topo.hasAvx2 ? L"AVX2" : L"SSE2");
        OverviewCpuDetails().Text(std::format(L"{} | L3: {} MB | SIMD: {}",
            coreDesc, topo.l3CacheKB / 1024, simdDesc));

        OverviewRamHw().Text(std::format(L"{} @ {} MT/s ({}/{} DIMMs)",
            ToWide(ramHw.memoryType), ramHw.configuredSpeedMTs, ramHw.populatedSlots, ramHw.totalSlots));
        OverviewRamValue().Text(std::format(L"{:.1f}%", s.ramUsagePercent));
        OverviewRamBar().Value(s.ramUsagePercent);
        OverviewRamDetails().Text(std::format(L"Used: {} / {} | Commit: {:.1f}% | Standby: {}",
            FormatBytesGB(s.usedPhysicalBytes), FormatBytesGB(s.totalPhysicalBytes),
            s.commitPercent, FormatBytesGB(s.standbyBytes)));

        OverviewThreadValue().Text(std::format(L"{} threads ({} processes)", s.totalThreads, s.totalProcesses));
        OverviewTimerDetails().Text(std::format(L"System Timer Resolution: {:.2f} ms (Min supported: {:.2f} ms)",
            s.timerResolutionMs, s.minTimerResolutionMs));

        OverviewHandleValue().Text(std::format(L"{} open handles", s.totalHandles));
        OverviewPoolDetails().Text(std::format(L"Non-Paged Pool: {} | Paged Pool: {}",
            FormatBytesMB(s.kernelNonPagedBytes), FormatBytesMB(s.kernelPagedBytes)));

        // Update pooled bottleneck TextBlocks in-place
        size_t idx = 0;
        auto pushAlert = [&](std::wstring const& text) {
            if (idx < m_bottleneckRows.size()) {
                m_bottleneckRows[idx].Text(text);
                m_bottleneckRows[idx].Visibility(Visibility::Visible);
                idx++;
            }
        };

        if (s.ramUsagePercent >= 80.0) {
            pushAlert(std::format(L"[HIGH RAM] Physical RAM at {:.1f}% — open RAM & Memory to trim or kill top consumers.", s.ramUsagePercent));
        }
        if (s.totalCpuPercent >= 80.0) {
            pushAlert(std::format(L"[HIGH CPU] CPU utilization at {:.1f}% — open CPU & Threading to apply EcoQoS or lower priority.", s.totalCpuPercent));
        }
        if (s.timerResolutionMs <= 2.0) {
            std::wstring culpritStr;
            if (!s.timerOffenders.empty()) {
                culpritStr = L" — requested by: ";
                const size_t nOff = (std::min)(static_cast<size_t>(3), s.timerOffenders.size());
                for (size_t i = 0; i < nOff; ++i) {
                    if (i > 0) culpritStr += L", ";
                    culpritStr += std::format(L"{} (PID {}, {:.2f} ms)",
                        s.timerOffenders[i].processName, s.timerOffenders[i].pid, s.timerOffenders[i].requestedMs);
                }
            } else if (!RemediationEngine::IsRunningAsAdmin()) {
                culpritStr = L" — run Argus as Administrator to pinpoint the exact app(s).";
            }
            pushAlert(std::format(L"[TIMER TICK] High-frequency Windows timer active ({:.2f} ms){}", s.timerResolutionMs, culpritStr));
        }
        for (const auto& dm : s.gpu.displays) {
            if (dm.refreshRateSuboptimal) {
                pushAlert(std::format(L"[DISPLAY HZ] {} is running at {} Hz on a {} Hz panel — open GPU, VRAM & Display to fix in one click.",
                    dm.deviceName, dm.currentHz, dm.maxSupportedHz));
            }
        }
        for (const auto& v : s.storage.volumes) {
            if (v.lowFreeSpaceWarning) {
                pushAlert(std::format(L"[LOW SSD SPACE] Volume {} is {:.1f}% full ({} free) — below 15% free slows SSD writes.",
                    v.rootPath, v.usedPercent, FormatBytesGB(v.freeBytes)));
            }
        }
        for (const auto& n : s.network.nics) {
            if (n.degradedLinkWarning) {
                pushAlert(std::format(L"[DEGRADED NIC] {} negotiated at {} Mbps (possible bad Ethernet cable/port).",
                    n.name, n.linkSpeedMbps));
            }
            if (n.linkSpeedMbps > 0) {
                const double maxMBps = static_cast<double>(n.linkSpeedMbps) / 8.0;
                const double usedMBps = n.rxMBps + n.txMBps;
                const double satPct = (usedMBps / maxMBps) * 100.0;
                if (satPct >= 70.0) {
                    pushAlert(std::format(L"[HIGH NETWORK] {} at {:.0f}% of its {} Mbps limit ({:.1f} / {:.0f} MB/s) — open Network & Sockets to throttle/block.",
                        n.name, satPct, n.linkSpeedMbps, usedMBps, maxMBps));
                }
            }
        }
        if (!s.storage.drives.empty()) {
            const auto& d0 = s.storage.drives[0];
            const double diskTotMB = s.storage.totalReadMBps + s.storage.totalWriteMBps;
            const double diskSatPct = (d0.estimatedMaxMBps > 0.0) ? (diskTotMB / d0.estimatedMaxMBps) * 100.0 : 0.0;
            if (diskSatPct >= 65.0) {
                pushAlert(std::format(L"[HIGH DISK I/O] Disk throughput {:.1f} MB/s ({:.0f}% of {} {} ~{:.0f} MB/s ceiling) — open Storage & Disk I/O to throttle.",
                    diskTotMB, diskSatPct, d0.busType, d0.isSsd ? L"SSD" : L"HDD", d0.estimatedMaxMBps));
            }
        }
        if (s.etwSecurity.etwSessionActive && s.etwSecurity.etwFileIoEventsPerSec >= 1500 && !s.etwSecurity.avProcesses.empty()) {
            std::wstring hotHint;
            if (!s.etwSecurity.hotFolders.empty()) {
                const auto& hf = s.etwSecurity.hotFolders[0];
                hotHint = hf.triggeredByAvSelf
                    ? std::format(L" Top folder: {} (AV self-scan by {})", hf.folderPath, hf.topTriggerName)
                    : (!hf.topTriggerName.empty()
                        ? std::format(L" Top folder: {} — triggered by {} (PID {})", hf.folderPath, hf.topTriggerName, hf.topTriggerPid)
                        : std::format(L" Top folder: {}", hf.folderPath));
            }
            pushAlert(std::format(L"[FILE-OPEN STORM] {} file ops/sec under active Antivirus ({}) — synchronous AV scanning can slow workloads 3–5x.{}",
                s.etwSecurity.etwFileIoEventsPerSec, s.etwSecurity.avProcesses[0].vendorLabel, hotHint));
        }
        // Smart MemCompression pressure note (never alarm as corruption/leak!)
        for (const auto& p : s.processes) {
            if (_wcsicmp(p.name.c_str(), L"MemCompression") == 0) {
                const double pct = s.totalPhysicalBytes > 0
                    ? (static_cast<double>(p.workingSetBytes) * 100.0 / static_cast<double>(s.totalPhysicalBytes))
                    : 0.0;
                if (pct >= 15.0) {
                    pushAlert(std::format(L"[MEMORY COMPRESSION] Windows is compressing {} ({:.1f}% of RAM) of idle app data to avoid slow SSD paging — Trim or close your largest apps to shrink it.",
                        FormatBytesGB(p.workingSetBytes), pct));
                }
                break;
            }
        }
        if (s.etwSecurity.etwSessionActive && s.etwSecurity.maxDpcLatencyUs >= 1000.0) {
            pushAlert(std::format(L"[DPC SPIKE] Max kernel DPC latency hit {:.0f} us (>1000 us can cause audio crackle / stutter).",
                s.etwSecurity.maxDpcLatencyUs));
        }
        if (s.etwSecurity.defenderCpuPercent >= 15.0 || s.etwSecurity.defenderDiskMBps >= 20.0) {
            pushAlert(std::format(L"[DEFENDER LOAD] MsMpEng.exe using {:.1f}% CPU and {:.1f} MB/s Disk — open ETW & Antivirus to cap scan CPU.",
                s.etwSecurity.defenderCpuPercent, s.etwSecurity.defenderDiskMBps));
        }
        for (const auto& p : s.processes) {
            if (p.gdiObjectCount >= 4000 || p.userObjectCount >= 4000) {
                pushAlert(std::format(L"[GDI/USER LIMIT] {} (PID {}) using {} GDI / {} USER objects (hard Windows limit is 10,000).",
                    p.name, p.pid, p.gdiObjectCount, p.userObjectCount));
            }
            if (p.leakRateMBPerMin >= 15.0) {
                pushAlert(std::format(L"[POSSIBLE LEAK] {} (PID {}) private memory growing at +{:.1f} MB/min.",
                    p.name, p.pid, p.leakRateMBPerMin));
            }
        }
        if (s.sensors.nvidiaGpu.available) {
            const auto& ng = s.sensors.nvidiaGpu;
            if (ng.thermalThrottling) {
                pushAlert(std::format(L"[GPU THERMAL THROTTLE] {} is at {}°C and thermally throttling — check fan airflow/cooling.", ng.name, ng.temperatureC));
            }
            if (ng.powerThrottling) {
                pushAlert(std::format(L"[GPU POWER LIMIT] {} is hitting its {:.0f}W power limit.", ng.name, ng.powerLimitWatts));
            }
        }
        // Deep Diagnostics & Hardware Integrity bottlenecks
        for (const auto& st : s.stalledThreads) {
            if (st.isDeadlockCycle) {
                pushAlert(std::format(L"[DEADLOCK] {} (PID {}) has a deadlocked thread (DLL: {}) — open CPU & Threading to resolve.",
                    st.processName, st.pid, st.owningModule.empty() ? L"Unknown" : st.owningModule));
            } else if (st.blockerPid != 0) {
                pushAlert(std::format(L"[FROZEN APP] {} (PID {}) is blocked by {} (PID {}) — open CPU & Threading to kill only the blocker.",
                    st.processName, st.pid, st.blockerName, st.blockerPid));
            } else {
                pushAlert(std::format(L"[{}] {} (PID {}) stalled on {} ({}s).",
                    st.stallKind, st.processName, st.pid, st.waitReason, st.waitSeconds));
            }
        }
        if (s.hardwareIntegrity.badMemoryPages > 0) {
            pushAlert(std::format(L"[FAULTY RAM] Windows quarantined {} bad memory page(s) — open Hardware Health & Audit to test RAM.",
                s.hardwareIntegrity.badMemoryPages));
        }
        for (const auto& sm : s.hardwareIntegrity.sataSmart) {
            if (sm.predictFailure || sm.reallocatedSectors > 0 || sm.pendingSectors > 0) {
                pushAlert(std::format(L"[FAILING DRIVE] {} reports SMART health warnings (Reallocated: {}, Pending: {}) — back up data!",
                    sm.model, sm.reallocatedSectors, sm.pendingSectors));
            } else if (sm.crcCableErrors > 5) {
                pushAlert(std::format(L"[SATA CABLE ERRORS] {} has {} lifetime UDMA CRC errors — if this number keeps increasing, check or replace the SATA cable.",
                    sm.model, sm.crcCableErrors));
            }
        }
        if (s.hardwareAudit.xmpLikelyDisabled) {
            pushAlert(std::format(L"[RAM XMP OFF] RAM running at {} MT/s instead of rated {} MT/s — enable XMP/EXPO in BIOS.",
                s.hardwareAudit.ramRunningSpeedMTs, s.hardwareAudit.ramRatedSpeedMTs));
        }
        for (const auto& pl : s.hardwareAudit.pcieLinks) {
            if (pl.degraded) {
                pushAlert(std::format(L"[DEGRADED PCIE] {} running at PCIe x{} instead of x{} max — check motherboard slot/seating.",
                    pl.deviceName, pl.currentWidth, pl.maxWidth));
            }
        }
        if (s.hardwareAudit.cpuMaxStatePct < 100 || s.hardwareAudit.turboBoostDisabled) {
            pushAlert(std::format(L"[CPU CAPPED] Max Processor State {}% / Turbo Boost {} — open Hardware Health & Audit for 1-click restore.",
                s.hardwareAudit.cpuMaxStatePct, s.hardwareAudit.turboBoostDisabled ? L"OFF" : L"ON"));
        }
        for (const auto& sd : s.hardwareAudit.staleDrives) {
            if (sd.unreachable) {
                pushAlert(std::format(L"[STALE DRIVE] Offline network drive {} ({}) can freeze Explorer — disconnect in Hardware Health.",
                    sd.localDrive, sd.remotePath));
            }
        }
        if (idx == 0) {
            pushAlert(L"No critical bottlenecks detected right now. All monitored limits are within healthy margins.");
        }
        for (; idx < m_bottleneckRows.size(); ++idx) {
            m_bottleneckRows[idx].Visibility(Visibility::Collapsed);
        }

        // Update Overview Hardware Sensors summary
        std::wstring sensSummary;
        if (s.sensors.nvidiaGpu.available) {
            const auto& ng = s.sensors.nvidiaGpu;
            const std::wstring pwrPart = (ng.powerLimitWatts > 0.1 || ng.powerWatts > 0.1)
                ? std::format(L" | Power: {:.1f}W / {:.1f}W", ng.powerWatts, ng.powerLimitWatts)
                : L"";
            sensSummary = std::format(L"NVIDIA {}: {}°C | Fan: {}%{} | Clocks: {} / {} MHz",
                ng.name, ng.temperatureC, ng.fanPercent, pwrPart,
                ng.graphicsClockMHz, ng.memoryClockMHz);
        } else {
            sensSummary = L"GPU Hardware Sensors: No NVIDIA NVML device detected (using DXGI/PDH metrics).";
        }
        if (!s.sensors.acpiZones.empty()) {
            sensSummary += L"\nACPI Thermal Zones: ";
            for (size_t z = 0; z < s.sensors.acpiZones.size(); ++z) {
                if (z > 0) sensSummary += L"  |  ";
                sensSummary += std::format(L"{}: {:.1f}°C", s.sensors.acpiZones[z].name, s.sensors.acpiZones[z].temperatureC);
            }
        }
        OverviewSensorsText().Text(sensSummary);
    }

    void MainWindow::RenderRamPage()
    {
        const auto& s = m_lastSnapshot;
        RamSummaryText().Text(std::format(
            L"Physical RAM: {} / {} ({:.1f}%) | Commit: {} / {} ({:.1f}%) | Standby: {}",
            FormatBytesGB(s.usedPhysicalBytes), FormatBytesGB(s.totalPhysicalBytes), s.ramUsagePercent,
            FormatBytesGB(s.commitTotalBytes), FormatBytesGB(s.commitLimitBytes), s.commitPercent,
            FormatBytesGB(s.standbyBytes)));

        auto chartSorted = s.processes;
        std::sort(chartSorted.begin(), chartSorted.end(), [](const auto& a, const auto& b) {
            return a.workingSetBytes > b.workingSetBytes;
        });

        // 1. Update pooled Top-8 Bar Chart in-place (always top 8 by Working Set)
        const double maxBytes = chartSorted.empty() ? 1.0 : static_cast<double>(std::max<uint64_t>(chartSorted[0].workingSetBytes, 1));
        for (size_t i = 0; i < m_ramChartRows.size(); ++i) {
            auto& row = m_ramChartRows[i];
            if (i < chartSorted.size()) {
                const auto& p = chartSorted[i];
                const double pctOfTotal = s.totalPhysicalBytes > 0
                    ? (static_cast<double>(p.workingSetBytes) * 100.0 / static_cast<double>(s.totalPhysicalBytes))
                    : 0.0;
                row.nameTb.Text(std::format(L"{} ({})", p.name, p.pid));
                row.bar.Value((static_cast<double>(p.workingSetBytes) / maxBytes) * 100.0);
                row.valueTb.Text(std::format(L"{} ({:.1f}%)", FormatBytesMB(p.workingSetBytes), pctOfTotal));
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }

        // 2. Multi-level sort & update pooled Checkbox Rows in-place
        auto sorted = s.processes;
        const auto& keys = m_ramSort.keys;
        std::stable_sort(sorted.begin(), sorted.end(), [&keys](const auto& a, const auto& b) {
            for (const auto& k : keys) {
                int c = 0;
                switch (k.col) {
                    case 0: c = CompareWstr(a.name, b.name); break;
                    case 2: c = CompareNum(a.privateBytes, b.privateBytes); break;
                    case 3: c = CompareNum(a.leakRateMBPerMin, b.leakRateMBPerMin); break;
                    case 4: c = CompareNum(a.isProtected ? 1 : 0, b.isProtected ? 1 : 0); break;
                    default: c = CompareNum(a.workingSetBytes, b.workingSetBytes); break;
                }
                if (c != 0) return k.desc ? (c > 0) : (c < 0);
            }
            return CompareWstr(a.name, b.name) < 0;
        });

        const std::wstring filter = RamFilterBox().Text().c_str();
        m_updatingUi = true;
        size_t shown = 0;
        for (const auto& p : sorted) {
            if (!ContainsCaseInsensitive(p.name, filter)) continue;
            if (shown >= m_ramProcRows.size()) break;

            auto& row = m_ramProcRows[shown++];
            const bool isMemComp = (_wcsicmp(p.name.c_str(), L"MemCompression") == 0);
            row.currentPid = p.pid;
            row.cb.IsEnabled(!p.isProtected);
            row.cb.IsChecked(m_selectedRamPids.contains(p.pid));
            row.nameTb.Text(isMemComp
                ? std::format(L"Memory Compression (Windows RAM Saver)  [PID {}]", p.pid)
                : std::format(L"{}  [PID {}]", p.name, p.pid));
            if (isMemComp) {
                ToolTipService::SetToolTip(row.nameTb, box_value(
                    L"What is Memory Compression? A built-in Windows feature that shrinks idle app data in RAM instead of writing it to your slower SSD/HDD.\n\nIt is NOT memory corruption or a bug — it actually speeds up your PC! If it grows large, it just means other open apps are using heavy RAM."));
            } else {
                ToolTipService::SetToolTip(row.nameTb, nullptr);
            }
            row.wsTb.Text(FormatBytesMB(p.workingSetBytes));
            row.privTb.Text(std::format(L"Priv: {}", FormatBytesMB(p.privateBytes)));
            row.leakTb.Text(isMemComp ? L"OS Cache" : (p.leakRateMBPerMin > 1.0 ? std::format(L"+{:.1f} MB/m", p.leakRateMBPerMin) : L"Stable"));
            row.badgeTb.Text(isMemComp ? L"Windows Cache" : (p.isProtected ? L"Protected" : L"Remediable"));
            row.root.Opacity(p.isProtected ? 0.65 : 1.0);
            row.root.Visibility(Visibility::Visible);
        }
        for (; shown < m_ramProcRows.size(); ++shown) {
            m_ramProcRows[shown].root.Visibility(Visibility::Collapsed);
        }
        m_updatingUi = false;
    }

    void MainWindow::RenderCpuPage()
    {
        if (!m_collector) return;
        const auto& topo = m_collector->Topology();
        const auto& s = m_lastSnapshot;

        std::wstring timerNote = std::format(L"Timer: {:.2f} ms", s.timerResolutionMs);
        if (s.timerResolutionMs <= 5.0 && !s.timerOffenders.empty()) {
            timerNote += std::format(L" (by {} PID {})", s.timerOffenders[0].processName, s.timerOffenders[0].pid);
        }
        CpuSummaryText().Text(std::format(
            L"{} | Total CPU: {:.1f}% | Cores: {}P/{}L | {}",
            ToWide(topo.brand), s.totalCpuPercent, topo.physicalCores, topo.logicalCores, timerNote));

        // 1. Update pooled per-core bars in-place
        const size_t nCores = (std::min)(s.cores.size(), m_coreBarRows.size());
        for (size_t i = 0; i < nCores; ++i) {
            const auto& core = s.cores[i];
            m_coreBarRows[i].bar.Value(core.totalPercent);
            m_coreBarRows[i].valueTb.Text(std::format(L"{:.1f}% (DPC {:.1f}%)", core.totalPercent, core.dpcPercent));
        }

        // 2. Multi-level sort & update pooled CPU process rows in-place
        auto sorted = s.processes;
        {
            const auto& keys = m_cpuSort.keys;
            std::stable_sort(sorted.begin(), sorted.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 0: c = CompareWstr(a.name, b.name); break;
                        case 2: c = CompareNum(a.threadCount, b.threadCount); break;
                        case 3: c = CompareNum(a.isProtected ? 1 : 0, b.isProtected ? 1 : 0); break;
                        default: c = CompareNum(a.cpuPercent, b.cpuPercent); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        const std::wstring filter = CpuFilterBox().Text().c_str();
        m_updatingUi = true;
        size_t shown = 0;
        for (const auto& p : sorted) {
            if (!ContainsCaseInsensitive(p.name, filter)) continue;
            if (shown >= m_cpuProcRows.size()) break;

            auto& row = m_cpuProcRows[shown++];
            row.currentPid = p.pid;
            row.cb.IsEnabled(!p.isProtected);
            row.cb.IsChecked(m_selectedCpuPids.contains(p.pid));
            row.nameTb.Text(std::format(L"{}  [PID {}]", p.name, p.pid));
            row.cpuTb.Text(std::format(L"{:.1f}%", p.cpuPercent));
            row.thTb.Text(std::format(L"{} threads", p.threadCount));
            row.badgeTb.Text(p.isProtected ? L"Protected" : L"Remediable");
            row.root.Opacity(p.isProtected ? 0.65 : 1.0);
            row.root.Visibility(Visibility::Visible);
        }
        for (; shown < m_cpuProcRows.size(); ++shown) {
            m_cpuProcRows[shown].root.Visibility(Visibility::Collapsed);
        }
        m_updatingUi = false;

        // Render Frozen Apps, Deadlocks & Kernel Stalls card
        const auto& stalls = s.stalledThreads;
        bool hasBlocker = false;
        if (stalls.empty()) {
            StallStatusText().Text(L"All Responsive");
            m_stalledRows[0].Text(L"No frozen UI windows, deadlocks, or kernel/IO thread stalls detected.");
            m_stalledRows[0].Visibility(Visibility::Visible);
            for (size_t i = 1; i < m_stalledRows.size(); ++i) m_stalledRows[i].Visibility(Visibility::Collapsed);
        } else {
            StallStatusText().Text(std::format(L"{} Stalled", stalls.size()));
            for (size_t i = 0; i < m_stalledRows.size(); ++i) {
                if (i < stalls.size()) {
                    const auto& st = stalls[i];
                    if (st.blockerPid != 0) hasBlocker = true;
                    std::wstring mod = st.owningModule.empty() ? L"" : std::format(L" [DLL: {}]", st.owningModule);
                    std::wstring blk = st.blockerPid != 0 ? std::format(L" → Blocked by {} (PID {})", st.blockerName, st.blockerPid) : L"";
                    m_stalledRows[i].Text(std::format(L"[{}] {} (PID {}, TID {}) — {}{}{}",
                        st.stallKind, st.processName, st.pid, st.tid, st.waitReason, mod, blk));
                    m_stalledRows[i].Visibility(Visibility::Visible);
                } else {
                    m_stalledRows[i].Visibility(Visibility::Collapsed);
                }
            }
        }
        KillBlockerButton().IsEnabled(hasBlocker);

        // Render High-Frequency Timer Offenders card (1ms / 0.5ms apps)
        TimerOffendersBadgeText().Text(std::format(L"{:.2f} ms", s.timerResolutionMs));
        if (s.timerOffenders.empty()) {
            m_timerOffenderRows[0].Text(RemediationEngine::IsRunningAsAdmin()
                ? L"No apps are currently requesting a 1.0 ms / 0.5 ms system timer."
                : L"Run Argus as Administrator to identify exact apps requesting 1.0 ms / 0.5 ms timers.");
            m_timerOffenderRows[0].Visibility(Visibility::Visible);
            for (size_t i = 1; i < m_timerOffenderRows.size(); ++i) m_timerOffenderRows[i].Visibility(Visibility::Collapsed);
        } else {
            for (size_t i = 0; i < m_timerOffenderRows.size(); ++i) {
                if (i < s.timerOffenders.size()) {
                    const auto& o = s.timerOffenders[i];
                    m_timerOffenderRows[i].Text(std::format(L"{} (PID {}) — requesting {:.2f} ms tick",
                        o.processName, o.pid, o.requestedMs));
                    m_timerOffenderRows[i].Visibility(Visibility::Visible);
                } else {
                    m_timerOffenderRows[i].Visibility(Visibility::Collapsed);
                }
            }
        }
    }

    void MainWindow::RenderHandlesPage()
    {
        const auto& s = m_lastSnapshot;
        auto sorted = s.processes;
        {
            const auto& keys = m_handleSort.keys;
            std::stable_sort(sorted.begin(), sorted.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 0: c = CompareWstr(a.name, b.name); break;
                        case 2: c = CompareNum(a.gdiObjectCount, b.gdiObjectCount); break;
                        case 3: c = CompareNum(a.userObjectCount, b.userObjectCount); break;
                        default: c = CompareNum(a.handleCount, b.handleCount); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        m_updatingUi = true;
        const size_t count = (std::min)(m_handleProcRows.size(), sorted.size());
        for (size_t i = 0; i < m_handleProcRows.size(); ++i) {
            auto& row = m_handleProcRows[i];
            if (i < count) {
                const auto& p = sorted[i];
                row.currentPid = p.pid;
                row.cb.IsEnabled(!p.isProtected);
                row.cb.IsChecked(m_selectedHandlePids.contains(p.pid));
                row.nameTb.Text(std::format(L"{} ({})", p.name, p.pid));
                row.hndTb.Text(std::format(L"Hnd: {}", p.handleCount));
                row.gdiTb.Text(std::format(L"GDI: {}", p.gdiObjectCount));
                row.usrTb.Text(std::format(L"USR: {}", p.userObjectCount));
                row.root.Opacity(p.isProtected ? 0.65 : 1.0);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;

        for (size_t i = 0; i < m_poolTagRows.size(); ++i) {
            if (i < s.topPoolTags.size()) {
                const auto& tag = s.topPoolTags[i];
                m_poolTagRows[i].Text(std::format(L"[{}]  NonPaged: {}  |  Paged: {}",
                    ToWide(tag.tag), FormatBytesMB(tag.nonPagedUsedBytes), FormatBytesMB(tag.pagedUsedBytes)));
                m_poolTagRows[i].Visibility(Visibility::Visible);
            } else {
                m_poolTagRows[i].Visibility(Visibility::Collapsed);
            }
        }
    }

    void MainWindow::RenderStoragePage()
    {
        const auto& s = m_lastSnapshot;
        const double maxDriveMB = s.storage.drives.empty() ? 550.0 : s.storage.drives[0].estimatedMaxMBps;
        const uint32_t maxDriveIops = s.storage.drives.empty() ? 80000 : s.storage.drives[0].estimatedMaxIops;
        const double totMB = s.storage.totalReadMBps + s.storage.totalWriteMBps;
        const double satPct = maxDriveMB > 0.0 ? (totMB * 100.0 / maxDriveMB) : 0.0;

        StorageSummaryText().Text(std::format(
            L"Live Disk I/O: Read {:.1f} MB/s, Write {:.1f} MB/s ({:.1f}% of ~{:.0f} MB/s / ~{}k IOPS bus ceiling)",
            s.storage.totalReadMBps, s.storage.totalWriteMBps, satPct, maxDriveMB, maxDriveIops / 1000));

        for (size_t i = 0; i < m_driveRows.size(); ++i) {
            if (i < s.storage.drives.size()) {
                const auto& d = s.storage.drives[i];
                std::wstring smart = d.hasSmartData
                    ? std::format(L"Temp: {}°C | Wear: {}% | Spare: {}%", d.temperatureC, d.wearPercentUsed, d.availableSparePct)
                    : std::format(L"Ceiling: ~{:.0f} MB/s, ~{} IOPS", d.estimatedMaxMBps, d.estimatedMaxIops);
                m_driveRows[i].Text(std::format(L"[Disk {}] {} ({}, {}) — {}",
                    d.driveIndex, d.model, d.busType, d.isSsd ? L"SSD" : L"HDD", smart));
                m_driveRows[i].Visibility(Visibility::Visible);
            } else {
                m_driveRows[i].Visibility(Visibility::Collapsed);
            }
        }

        m_updatingUi = true;
        for (size_t i = 0; i < m_junkRows.size(); ++i) {
            auto& row = m_junkRows[i];
            if (i < s.storage.junkLocations.size()) {
                const auto& j = s.storage.junkLocations[i];
                row.key = j.id;
                row.cb.IsChecked(m_selectedJunkIds.contains(j.id));
                row.titleTb.Text(j.displayName);
                if (row.lastTip != j.path) {
                    row.lastTip = j.path;
                    row.tipTb.Text(j.path);
                }
                row.metaTb.Text(std::format(L"{} ({} files)", FormatBytesMB(j.totalBytes), j.fileCount));
                row.root.Visibility(Visibility::Visible);
            } else {
                row.key.clear();
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;

        for (size_t i = 0; i < m_volumeRows.size(); ++i) {
            auto& row = m_volumeRows[i];
            if (i < s.storage.volumes.size()) {
                const auto& v = s.storage.volumes[i];
                row.nameTb.Text(std::format(L"{} ({})", v.rootPath, v.label.empty() ? L"Local Disk" : v.label));
                row.bar.Value(v.usedPercent);
                row.valueTb.Text(std::format(L"{} free ({:.1f}% used){}",
                    FormatBytesGB(v.freeBytes), v.usedPercent, v.lowFreeSpaceWarning ? L" [!]" : L""));
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }

        auto sorted = s.processes;
        auto calcCap = [maxDriveMB, maxDriveIops](const auto& p) {
            const double pMBps = p.diskReadMBps + p.diskWriteMBps;
            const double mbPct = maxDriveMB > 0.0 ? (pMBps * 100.0 / maxDriveMB) : 0.0;
            const double iopsPct = maxDriveIops > 0 ? (p.diskIops * 100.0 / static_cast<double>(maxDriveIops)) : 0.0;
            return std::clamp((std::max)(mbPct, iopsPct), 0.0, 100.0);
        };
        {
            const auto& keys = m_storageSort.keys;
            std::stable_sort(sorted.begin(), sorted.end(), [&keys, &calcCap](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 0: c = CompareWstr(a.name, b.name); break;
                        case 2: c = CompareNum(calcCap(a), calcCap(b)); break;
                        case 3: c = CompareNum(a.diskIops, b.diskIops); break;
                        default: c = CompareNum(a.diskReadMBps + a.diskWriteMBps, b.diskReadMBps + b.diskWriteMBps); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        m_updatingUi = true;
        const size_t count = (std::min)(m_storageProcRows.size(), sorted.size());
        for (size_t i = 0; i < m_storageProcRows.size(); ++i) {
            auto& row = m_storageProcRows[i];
            if (i < count) {
                const auto& p = sorted[i];
                const double capPct = calcCap(p);

                row.currentPid = p.pid;
                row.cb.IsEnabled(!p.isProtected);
                row.cb.IsChecked(m_selectedStoragePids.contains(p.pid));
                row.nameTb.Text(std::format(L"{}  [PID {}]", p.name, p.pid));
                row.cpuTb.Text(std::format(L"R: {:.2f} | W: {:.2f} MB/s", p.diskReadMBps, p.diskWriteMBps));
                row.thTb.Text(std::format(L"{:.1f}% of cap", capPct));
                row.badgeTb.Text(std::format(L"{:.0f} IOPS", p.diskIops));
                row.root.Opacity(p.isProtected ? 0.65 : 1.0);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;
    }

    void MainWindow::RenderGpuPage()
    {
        const auto& s = m_lastSnapshot;
        GpuSummaryText().Text(std::format(
            L"Hardware GPUs: {} | Active Displays: {}",
            s.gpu.adapters.size(), s.gpu.displays.size()));

        for (size_t i = 0; i < m_gpuAdapterRows.size(); ++i) {
            auto& row = m_gpuAdapterRows[i];
            if (i < s.gpu.adapters.size()) {
                const auto& g = s.gpu.adapters[i];
                row.nameTb.Text(g.name);
                row.bar.Value(g.vramUsagePercent);
                row.valueTb.Text(std::format(L"{} / {} ({:.1f}%)",
                    FormatBytesMB(g.dedicatedVramUsedBytes), FormatBytesMB(g.dedicatedVramLimitBytes), g.vramUsagePercent));
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }

        bool anySuboptimal = false;
        for (size_t i = 0; i < m_displayRows.size(); ++i) {
            if (i < s.gpu.displays.size()) {
                const auto& dm = s.gpu.displays[i];
                if (dm.refreshRateSuboptimal) anySuboptimal = true;
                m_displayRows[i].Text(std::format(L"{}: {}x{} @ {} Hz (Max {} Hz){}",
                    dm.deviceName, dm.width, dm.height, dm.currentHz, dm.maxSupportedHz,
                    dm.refreshRateSuboptimal ? L"  [SUBOPTIMAL - CLICK FIX]" : L"  [Optimal]"));
                m_displayRows[i].Visibility(Visibility::Visible);
            } else {
                m_displayRows[i].Visibility(Visibility::Collapsed);
            }
        }
        FixDisplayHzButton().IsEnabled(anySuboptimal);

        auto sorted = s.processes;
        {
            const auto& keys = m_gpuSort.keys;
            std::stable_sort(sorted.begin(), sorted.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 0: c = CompareWstr(a.name, b.name); break;
                        case 2: c = CompareNum(a.gpuPercent, b.gpuPercent); break;
                        case 3: c = CompareNum(a.isProtected ? 1 : 0, b.isProtected ? 1 : 0); break;
                        default: c = CompareNum(a.gpuDedicatedVramBytes, b.gpuDedicatedVramBytes); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        m_updatingUi = true;
        const size_t count = (std::min)(m_gpuProcRows.size(), sorted.size());
        for (size_t i = 0; i < m_gpuProcRows.size(); ++i) {
            auto& row = m_gpuProcRows[i];
            if (i < count) {
                const auto& p = sorted[i];
                row.currentPid = p.pid;
                row.cb.IsEnabled(!p.isProtected);
                row.cb.IsChecked(m_selectedGpuPids.contains(p.pid));
                row.nameTb.Text(std::format(L"{}  [PID {}]", p.name, p.pid));
                row.cpuTb.Text(std::format(L"VRAM: {}", FormatBytesMB(p.gpuDedicatedVramBytes)));
                row.thTb.Text(std::format(L"GPU: {:.1f}%", p.gpuPercent));
                row.badgeTb.Text(p.isProtected ? L"Protected" : L"Remediable");
                row.root.Opacity(p.isProtected ? 0.65 : 1.0);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;
    }

    void MainWindow::RenderNetworkPage()
    {
        const auto& s = m_lastSnapshot;
        WfpUnblockAllButton().Content(box_value(std::format(L"Unblock All ({})", m_remediation->ActiveWfpBlockCount())));
        NetworkSummaryText().Text(std::format(
            L"Active NICs: {} | Total Rx: {:.2f} MB/s | Tx: {:.2f} MB/s | TCP: {} | UDP: {}",
            s.network.nics.size(), s.network.totalRxMBps, s.network.totalTxMBps,
            s.network.totalTcpConnections, s.network.totalUdpEndpoints));

        for (size_t i = 0; i < m_nicRows.size(); ++i) {
            if (i < s.network.nics.size()) {
                const auto& n = s.network.nics[i];
                const double maxMBps = n.linkSpeedMbps > 0 ? (static_cast<double>(n.linkSpeedMbps) / 8.0) : 0.0;
                const double satPct = maxMBps > 0.0 ? ((n.rxMBps + n.txMBps) * 100.0 / maxMBps) : 0.0;
                m_nicRows[i].Text(std::format(L"{} — Link: {} Mbps (Max {:.0f} MB/s, {:.1f}% used) | Rx: {:.2f} | Tx: {:.2f} MB/s{}",
                    n.name, n.linkSpeedMbps, maxMBps, satPct, n.rxMBps, n.txMBps,
                    n.degradedLinkWarning ? L"  [DEGRADED 100Mbps LINK]" : L""));
                m_nicRows[i].Visibility(Visibility::Visible);
            } else {
                m_nicRows[i].Visibility(Visibility::Collapsed);
            }
        }

        auto sorted = s.processes;
        {
            const auto& keys = m_netSort.keys;
            std::stable_sort(sorted.begin(), sorted.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 0: c = CompareWstr(a.name, b.name); break;
                        case 2: c = CompareNum(a.udpEndpointCount, b.udpEndpointCount); break;
                        case 3: c = CompareNum(a.isProtected ? 1 : 0, b.isProtected ? 1 : 0); break;
                        default: c = CompareNum(a.tcpConnectionCount, b.tcpConnectionCount); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        m_updatingUi = true;
        const size_t count = (std::min)(m_netProcRows.size(), sorted.size());
        for (size_t i = 0; i < m_netProcRows.size(); ++i) {
            auto& row = m_netProcRows[i];
            if (i < count) {
                const auto& p = sorted[i];
                row.currentPid = p.pid;
                row.cb.IsEnabled(!p.isProtected);
                row.cb.IsChecked(m_selectedNetPids.contains(p.pid));
                row.nameTb.Text(std::format(L"{}  [PID {}]", p.name, p.pid));
                row.cpuTb.Text(std::format(L"TCP: {}", p.tcpConnectionCount));
                row.thTb.Text(std::format(L"UDP: {}", p.udpEndpointCount));
                row.badgeTb.Text(p.isProtected ? L"Protected" : L"Remediable");
                row.root.Opacity(p.isProtected ? 0.65 : 1.0);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;
    }

    void MainWindow::RenderSecurityPage()
    {
        const auto& e = m_lastSnapshot.etwSecurity;
        EtwStatusText().Text(e.etwSessionActive
            ? L"Real-Time Kernel ETW Session: ACTIVE (DPC / ISR / Disk / Network tracing enabled)"
            : L"Real-Time Kernel ETW Session: INACTIVE (Launch Argus as Administrator to enable live DPC/ISR latency tracing)");

        EtwMetricsText().Text(std::format(
            L"Max DPC Latency: {:.1f} us  |  FileIO Opens/sec: {}\nDPC/sec: {}  |  ISR/sec: {}  |  Disk/sec: {}  |  Net/sec: {}",
            e.maxDpcLatencyUs, e.etwFileIoEventsPerSec, e.etwDpcEventsPerSec, e.etwIsrEventsPerSec,
            e.etwDiskEventsPerSec, e.etwNetEventsPerSec));

        if (!e.avProcesses.empty()) {
            std::wstring avStr;
            for (size_t i = 0; i < e.avProcesses.size(); ++i) {
                const auto& av = e.avProcesses[i];
                if (i > 0) avStr += L"\n";
                avStr += std::format(L"{} ({}, PID {}): CPU {:.1f}% | RAM {} | Disk {:.2f} MB/s",
                    av.vendorLabel, av.processName, av.pid, av.cpuPercent, FormatBytesMB(av.ramBytes), av.diskMBps);
            }
            DefenderMetricsText().Text(avStr);
        } else {
            DefenderMetricsText().Text(L"No known Antivirus / EDR engine process detected.");
        }

        m_updatingUi = true;
        for (size_t i = 0; i < m_hotFolderRows.size(); ++i) {
            auto& row = m_hotFolderRows[i];
            if (i < e.hotFolders.size()) {
                const auto& hf = e.hotFolders[i];
                row.key = hf.folderPath;
                row.cb.IsChecked(m_selectedHotFolders.contains(hf.folderPath));
                std::wstring trigger = hf.triggeredByAvSelf
                    ? std::format(L"AV Scan ({})", hf.topTriggerName)
                    : (!hf.topTriggerName.empty()
                        ? std::format(L"By {} ({})", hf.topTriggerName, hf.topTriggerPid)
                        : L"System/Unknown");
                row.titleTb.Text(std::format(L"{}  —  {}", hf.folderPath, trigger));
                const std::wstring hfTip = std::format(
                    L"Folder: {}\nRate: {} file opens/sec\nTop Trigger: {}", hf.folderPath, hf.fileOpsPerSec, trigger);
                if (row.lastTip != hfTip) {
                    row.lastTip = hfTip;
                    row.tipTb.Text(hfTip);
                }
                row.metaTb.Text(std::format(L"{} opens/s", hf.fileOpsPerSec));
                row.root.Visibility(Visibility::Visible);
            } else {
                row.key.clear();
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;

        for (size_t i = 0; i < m_eventLogRows.size(); ++i) {
            if (i < e.recentErrors.size()) {
                const auto& ev = e.recentErrors[i];
                m_eventLogRows[i].Text(std::format(L"[{} / {}] {} (EventID {}) — {} occurrences in 24h",
                    ev.logName, ev.level, ev.provider, ev.eventId, ev.count24h));
                m_eventLogRows[i].Visibility(Visibility::Visible);
            } else {
                m_eventLogRows[i].Visibility(Visibility::Collapsed);
            }
        }

        for (size_t i = 0; i < m_minifilterRows.size(); ++i) {
            if (i < e.minifilters.size()) {
                const auto& mf = e.minifilters[i];
                m_minifilterRows[i].Text(std::format(L"Frame {} | {}", mf.frameId, mf.name));
                m_minifilterRows[i].Visibility(Visibility::Visible);
            } else {
                m_minifilterRows[i].Visibility(Visibility::Collapsed);
            }
        }
    }

    void MainWindow::RenderStartupPage()
    {
        const auto& sp = m_lastSnapshot.startupPower;
        const std::wstring bootStr = sp.lastBootDurationMs > 0
            ? std::format(L"{:.1f}s", static_cast<double>(sp.lastBootDurationMs) / 1000.0)
            : L"N/A";
        const std::wstring battStr = sp.batteryPercent >= 0
            ? std::format(L" | Battery: {}% ({})", sp.batteryPercent, sp.onAcPower ? L"AC" : L"Discharging")
            : L" | AC Desktop Power";

        StartupPowerSummaryText().Text(std::format(
            L"Last Boot Time: {} | Active Power Plan: {}{} | Startup Apps: {} | Services: {}",
            bootStr, sp.activePowerPlan, battStr, sp.startupItems.size(), sp.services.size()));

        if (!sp.bootCulprits.empty()) {
            std::wstring bc;
            const size_t lim = (std::min)(static_cast<size_t>(5), sp.bootCulprits.size());
            for (size_t i = 0; i < lim; ++i) {
                const auto& c = sp.bootCulprits[i];
                if (i > 0) bc += L"  •  ";
                bc += std::format(L"[{}] {} (+{:.2f}s)", c.category, c.name, static_cast<double>(c.delayMs) / 1000.0);
            }
            BootCulpritsText().Text(bc);
        } else {
            BootCulpritsText().Text(L"No slow boot culprits logged by Windows Diagnostics-Performance (Event IDs 101–109).");
        }

        // 1. Startup Apps (Columns: 0=Name, 1=Publisher, 2=State, 3=Safety)
        auto sortedStartups = sp.startupItems;
        {
            const auto& keys = m_startupSort.keys;
            std::stable_sort(sortedStartups.begin(), sortedStartups.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 1: c = CompareWstr(a.publisher, b.publisher); break;
                        case 2: c = CompareNum(a.enabled ? 1 : 0, b.enabled ? 1 : 0); break;
                        case 3: c = CompareNum(SafetyRank(a.safetyTag), SafetyRank(b.safetyTag)); break;
                        default: c = CompareWstr(a.name, b.name); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        m_updatingUi = true;
        for (size_t i = 0; i < m_startupRows.size(); ++i) {
            auto& row = m_startupRows[i];
            if (i < sortedStartups.size()) {
                const auto& item = sortedStartups[i];
                row.key = std::format(L"{}|{}", item.scope, item.name);
                row.cb.IsChecked(m_selectedStartupKeys.contains(row.key));
                row.cols[0].Text(std::format(L"{} ({})", item.name, item.scope));
                row.cols[1].Text(item.publisher);
                row.cols[2].Text(item.enabled ? L"Enabled" : L"Disabled");
                row.cols[3].Text(item.safetyTag);

                const std::wstring tip = std::format(
                    L"[{}] {}\n\nWhat it is: {}\nPublisher: {}\nCommand: {}",
                    item.safetyTag == L"Safe" ? L"SAFE TO DISABLE" : (item.safetyTag == L"Keep" ? L"RECOMMENDED TO KEEP" : L"CAUTION"),
                    item.advice, item.description, item.publisher, item.command);
                if (row.lastTip != tip) {
                    row.lastTip = tip;
                    row.tipTb.Text(tip);
                }

                const double op = item.enabled ? 1.0 : 0.45;
                for (auto& tb : row.cols) tb.Opacity(op);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.key.clear();
                row.root.Visibility(Visibility::Collapsed);
            }
        }

        // 2. Background Services (Columns: 0=Service, 1=Publisher, 2=Start, 3=State, 4=Safety)
        auto sortedServices = sp.services;
        {
            const auto& keys = m_serviceSort.keys;
            std::stable_sort(sortedServices.begin(), sortedServices.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 1: c = CompareWstr(a.publisher, b.publisher); break;
                        case 2: c = CompareWstr(a.startType, b.startType); break;
                        case 3: c = CompareNum(a.state == L"Running" ? 1 : 0, b.state == L"Running" ? 1 : 0); break;
                        case 4: c = CompareNum(SafetyRank(a.safetyTag), SafetyRank(b.safetyTag)); break;
                        default: c = CompareWstr(a.displayName, b.displayName); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.displayName, b.displayName) < 0;
            });
        }

        for (size_t i = 0; i < m_serviceRows.size(); ++i) {
            auto& row = m_serviceRows[i];
            if (i < sortedServices.size()) {
                const auto& svc = sortedServices[i];
                row.key = svc.serviceName;
                row.cb.IsChecked(m_selectedServiceKeys.contains(row.key));
                row.cols[0].Text(std::format(L"{} ({})", svc.displayName, svc.serviceName));
                row.cols[1].Text(svc.publisher);
                row.cols[2].Text(svc.startType);
                row.cols[3].Text(svc.state);
                row.cols[4].Text(svc.safetyTag);

                const std::wstring tip = std::format(
                    L"[{}] {}\n\nWhat it is: {}\nPublisher: {}\nExecutable: {}",
                    svc.safetyTag == L"Safe" ? L"SAFE TO SET MANUAL" : (svc.safetyTag == L"Keep" ? L"RECOMMENDED TO KEEP" : L"CAUTION — OPTIONAL"),
                    svc.advice, svc.description, svc.publisher, svc.binaryPath);
                if (row.lastTip != tip) {
                    row.lastTip = tip;
                    row.tipTb.Text(tip);
                }

                const bool dimmed = (svc.startType == L"Disabled" || svc.state == L"Stopped");
                const double op = dimmed ? 0.48 : 1.0;
                for (auto& tb : row.cols) tb.Opacity(op);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.key.clear();
                row.root.Visibility(Visibility::Collapsed);
            }
        }

        // 3. Scheduled Tasks (Columns: 0=Task, 1=Publisher, 2=State, 3=Safety)
        auto sortedTasks = m_lastSnapshot.hardwareAudit.scheduledTasks;
        {
            const auto& keys = m_taskSort.keys;
            std::stable_sort(sortedTasks.begin(), sortedTasks.end(), [&keys](const auto& a, const auto& b) {
                for (const auto& k : keys) {
                    int c = 0;
                    switch (k.col) {
                        case 1: c = CompareWstr(a.publisher, b.publisher); break;
                        case 2: {
                            auto rankState = [](const auto& t) {
                                if (!t.enabled) return 0;
                                if (t.state == L"Running") return 3;
                                if (t.state == L"Ready") return 2;
                                return 1;
                            };
                            c = CompareNum(rankState(a), rankState(b));
                            break;
                        }
                        case 3: c = CompareNum(SafetyRank(a.safetyTag), SafetyRank(b.safetyTag)); break;
                        default: c = CompareWstr(a.name, b.name); break;
                    }
                    if (c != 0) return k.desc ? (c > 0) : (c < 0);
                }
                return CompareWstr(a.name, b.name) < 0;
            });
        }

        for (size_t i = 0; i < m_taskRows.size(); ++i) {
            auto& row = m_taskRows[i];
            if (i < sortedTasks.size()) {
                const auto& t = sortedTasks[i];
                row.key = t.taskPath;
                row.cb.IsChecked(m_selectedTaskPaths.contains(t.taskPath));
                row.cols[0].Text(t.name);
                row.cols[1].Text(t.publisher);
                row.cols[2].Text(t.enabled ? t.state : L"Disabled");
                row.cols[3].Text(t.safetyTag);

                const std::wstring tip = std::format(
                    L"[{}] {}\n\nWhat it is: {}\nPublisher: {}\nTask Path: {}{}",
                    t.safetyTag == L"Safe" ? L"SAFE TO DISABLE" : (t.safetyTag == L"Keep" ? L"RECOMMENDED TO KEEP" : L"CAUTION"),
                    t.advice, t.description, t.publisher, t.taskPath,
                    t.actionPath.empty() ? L"" : std::format(L"\nRuns: {}", t.actionPath));
                if (row.lastTip != tip) {
                    row.lastTip = tip;
                    row.tipTb.Text(tip);
                }

                const double op = t.enabled ? 1.0 : 0.45;
                for (auto& tb : row.cols) tb.Opacity(op);
                row.root.Visibility(Visibility::Visible);
            } else {
                row.key.clear();
                row.root.Visibility(Visibility::Collapsed);
            }
        }
        m_updatingUi = false;
    }

    void MainWindow::RenderTimelinePage()
    {
        const size_t n = m_spikeRecorder.Size();
        TimelineSummaryText().Text(std::format(
            L"Captured {} / {} frames (~{:.1f} min rolling buffer)",
            n, SpikeRecorder::kMaxFrames, (static_cast<double>(n) * 1.5) / 60.0));
        TimelineModeText().Text(m_timelineFollowLive ? L"LIVE" : L"HISTORY");

        static const SolidColorBrush s_normalBrush{ winrt::Windows::UI::Color{ 255, 96, 165, 250 } };
        static const SolidColorBrush s_highBrush{ winrt::Windows::UI::Color{ 255, 245, 158, 11 } };
        static const SolidColorBrush s_critBrush{ winrt::Windows::UI::Color{ 255, 239, 68, 68 } };
        static const SolidColorBrush s_selectedBrush{ winrt::Windows::UI::Color{ 255, 255, 255, 255 } };
        static const SolidColorBrush s_emptyBrush{ winrt::Windows::UI::Color{ 60, 148, 163, 184 } };

        if (n > 0) {
            m_updatingUi = true;
            TimelineSlider().Maximum(static_cast<double>(n - 1));
            if (m_timelineFollowLive) {
                TimelineSlider().Value(static_cast<double>(n - 1));
            }
            const size_t curIdx = (std::min)(static_cast<size_t>(TimelineSlider().Value()), n - 1);
            m_updatingUi = false;

            // Update 60-bar visual sparkline chart (showing most recent 60 frames or window around curIdx)
            const size_t barCount = m_timelineBars.size();
            const size_t startFrame = (n > barCount) ? (n - barCount) : 0;
            for (size_t b = 0; b < barCount; ++b) {
                auto& bar = m_timelineBars[b];
                if (startFrame + b < n) {
                    const size_t frameIdx = startFrame + b;
                    const auto& fr = m_spikeRecorder.At(frameIdx);
                    const double h = (std::max)(4.0, (fr.cpuPercent / 100.0) * 76.0);
                    bar.Height(h);
                    if (frameIdx == curIdx) {
                        bar.Background(s_selectedBrush);
                        bar.Opacity(1.0);
                    } else if (fr.cpuPercent >= 80.0) {
                        bar.Background(s_critBrush);
                        bar.Opacity(0.9);
                    } else if (fr.cpuPercent >= 50.0) {
                        bar.Background(s_highBrush);
                        bar.Opacity(0.85);
                    } else {
                        bar.Background(s_normalBrush);
                        bar.Opacity(0.75);
                    }
                } else {
                    bar.Height(4.0);
                    bar.Background(s_emptyBrush);
                    bar.Opacity(0.25);
                }
            }

            const auto& f = m_spikeRecorder.At(curIdx);
            TimelineSelectedTimeText().Text(std::format(L"Frame {}/{}  •  {}", curIdx + 1, n, f.timeLabel));
            FrameCpuValue().Text(std::format(L"{:.1f}%", f.cpuPercent));
            FrameCpuBar().Value(f.cpuPercent);
            FrameCpuCulprit().Text(f.topCpuApp.empty() ? L"Top: Idle" : std::format(L"Top: {} ({:.1f}%)", f.topCpuApp, f.topCpuPct));

            FrameRamValue().Text(std::format(L"{:.1f}%", f.ramPercent));
            FrameRamBar().Value(f.ramPercent);
            FrameRamCulprit().Text(f.topRamApp.empty() ? L"Top: None" : std::format(L"Top: {} ({:.0f} MB)", f.topRamApp, f.topRamMB));

            FrameDiskValue().Text(std::format(L"{:.2f} MB/s", f.diskTotalMBps));
            FrameDiskCulprit().Text(f.topDiskApp.empty() ? L"Top: Idle" : std::format(L"Top: {} ({:.2f} MB/s)", f.topDiskApp, f.topDiskMBps));

            FrameNetValue().Text(std::format(L"{:.2f} MB/s", f.netTotalMBps));
            FrameDpcValue().Text(std::format(L"Max DPC: {:.1f} us", f.maxDpcLatencyUs));
        }

        // Structured Hardware Sensors Cards
        if (m_lastSnapshot.sensors.nvidiaGpu.available) {
            const auto& ng = m_lastSnapshot.sensors.nvidiaGpu;
            SensorGpuNameText().Text(std::format(L"NVIDIA {} (Live NVML Hardware Telemetry)", ng.name));
            SensorTempValue().Text(std::format(L"{}°C", ng.temperatureC));
            SensorTempBar().Value(static_cast<double>(ng.temperatureC));
            SensorTempNote().Text(ng.thermalThrottling ? L"THERMAL THROTTLING!" : (ng.temperatureC >= 80 ? L"Running warm" : L"Healthy (<80°C)"));

            SensorFanValue().Text(std::format(L"{}%", ng.fanPercent));
            SensorFanBar().Value(static_cast<double>(ng.fanPercent));

            SensorClockCoreValue().Text(std::format(L"{} MHz", ng.graphicsClockMHz));
            SensorClockMemValue().Text(std::format(L"Memory: {} MHz", ng.memoryClockMHz));

            if (ng.powerLimitWatts > 0.1 || ng.powerWatts > 0.1) {
                SensorPowerValue().Text(std::format(L"{:.1f} W", ng.powerWatts));
                SensorPowerNote().Text(std::format(L"Limit: {:.0f} W{}", ng.powerLimitWatts, ng.powerThrottling ? L" (Throttling)" : L""));
            } else {
                SensorPowerValue().Text(L"Not Reported");
                SensorPowerNote().Text(L"Not exposed by this GPU BIOS");
            }

            SensorStatusText().Text((ng.thermalThrottling || ng.powerThrottling) ? L"Throttling Detected" : L"Thermals Healthy");
        } else {
            SensorGpuNameText().Text(L"No NVIDIA NVML sensor detected on this PC.");
            SensorTempValue().Text(L"N/A");
            SensorFanValue().Text(L"N/A");
            SensorClockCoreValue().Text(L"N/A");
            SensorClockMemValue().Text(L"");
            SensorPowerValue().Text(L"N/A");
            SensorPowerNote().Text(L"");
            SensorStatusText().Text(L"DXGI Mode");
        }

        if (!m_lastSnapshot.sensors.acpiZones.empty()) {
            std::wstring acpi = L"ACPI Motherboard Thermal Zones: ";
            for (size_t i = 0; i < m_lastSnapshot.sensors.acpiZones.size(); ++i) {
                if (i > 0) acpi += L"  •  ";
                acpi += std::format(L"{}: {:.1f}°C", m_lastSnapshot.sensors.acpiZones[i].name, m_lastSnapshot.sensors.acpiZones[i].temperatureC);
            }
            SensorAcpiText().Text(acpi);
            SensorAcpiText().Visibility(Visibility::Visible);
        } else {
            SensorAcpiText().Visibility(Visibility::Collapsed);
        }
    }

    void MainWindow::RenderHardwareHealthPage()
    {
        const auto& ha = m_lastSnapshot.hardwareAudit;
        const auto& hi = m_lastSnapshot.hardwareIntegrity;

        // 1. RAM Speed & PCIe Audit
        std::wstring ramTxt;
        if (ha.ramRatedSpeedMTs > 0 && ha.ramRunningSpeedMTs > 0) {
            ramTxt = std::format(L"RAM Speed: Running {} MT/s vs Rated {} MT/s — {}",
                ha.ramRunningSpeedMTs, ha.ramRatedSpeedMTs,
                ha.xmpLikelyDisabled ? L"XMP/EXPO looks OFF in BIOS!" : L"Running at rated speed");
        } else {
            ramTxt = L"RAM Speed: SMBIOS speed fields not reported by motherboard firmware.";
        }
        if (ha.singleChannelWarning) {
            ramTxt += L"\nWarning: 2 DIMMs appear to be in the same memory channel (Single-Channel halves bandwidth).";
        }
        AuditRamSpeedText().Text(ramTxt);

        for (size_t i = 0; i < m_pcieRows.size(); ++i) {
            if (i < ha.pcieLinks.size()) {
                const auto& pl = ha.pcieLinks[i];
                m_pcieRows[i].Text(std::format(L"[{}] {} — PCIe x{} / x{} max (Gen {} / Gen {} max){}",
                    pl.deviceClass, pl.deviceName, pl.currentWidth, pl.maxWidth, pl.currentGen, pl.maxGen,
                    pl.degraded ? L"  [DEGRADED WIDTH]" : L"  [Optimal]"));
                m_pcieRows[i].Visibility(Visibility::Visible);
            } else {
                m_pcieRows[i].Visibility(Visibility::Collapsed);
            }
        }

        // 2. CPU Boost, HVCI, Pagefile & NTFS 8.3
        AuditOsTrapsText().Text(std::format(
            L"CPU Max State: {}%  |  Turbo Boost: {}\n"
            L"Memory Integrity (HVCI on pre-MBEC CPU): {}\n"
            L"NTFS 8.3 Legacy Short Names: {}\n"
            L"Pagefile: {}{}",
            ha.cpuMaxStatePct, ha.turboBoostDisabled ? L"DISABLED (Stuck at base clock!)" : L"Enabled",
            ha.hvciEnabledOnPreMbecCpu ? L"Active (5–15% perf overhead on this older CPU)" : L"Optimal / No penalty",
            ha.ntfs8dot3Enabled ? L"Enabled (Slows high-file-count folders)" : L"Disabled / Per-Volume (Optimal)",
            ha.pagefileSummary.empty() ? L"System Managed" : ha.pagefileSummary,
            ha.pagefileOnHdd ? L"  [ON SLOW HDD!]" : L""));

        // 3. Aging Hardware Faults & SATA SMART
        std::wstring intSum = std::format(
            L"OS Quarantined Bad RAM Pages: {}  |  GPU Retired VRAM Pages: {}  |  GPU ECC Errors: {}",
            hi.badMemoryPages, hi.gpuRetiredVramPages, hi.gpuEccErrors);
        IntegritySummaryText().Text(intSum);

        size_t fIdx = 0;
        for (const auto& sm : hi.sataSmart) {
            if (fIdx >= m_faultRows.size()) break;
            m_faultRows[fIdx].Text(std::format(
                L"[SATA SMART] {} — Temp: {}°C | Wear Life: {}% | Reallocated: {} | Pending: {} | Cable CRC: {}{}",
                sm.model, sm.temperatureC, sm.wearLifeLeftPct, sm.reallocatedSectors, sm.pendingSectors, sm.crcCableErrors,
                (sm.predictFailure || sm.reallocatedSectors > 0 || sm.pendingSectors > 0) ? L"  [WARNING]" : L"  [Healthy]"));
            m_faultRows[fIdx].Visibility(Visibility::Visible);
            fIdx++;
        }
        for (const auto& fe : hi.faultEvents) {
            if (fIdx >= m_faultRows.size()) break;
            m_faultRows[fIdx].Text(std::format(L"[{}] {} ({}x in 7 days)", fe.component, fe.summary, fe.count7Days));
            m_faultRows[fIdx].Visibility(Visibility::Visible);
            fIdx++;
        }
        if (fIdx == 0) {
            m_faultRows[0].Text(L"No WHEA CPU/RAM errors, Disk bad blocks, or GPU driver resets logged in the last 7 days.");
            m_faultRows[0].Visibility(Visibility::Visible);
            fIdx = 1;
        }
        for (; fIdx < m_faultRows.size(); ++fIdx) m_faultRows[fIdx].Visibility(Visibility::Collapsed);

        // 4. Failing PnP Devices & Stale Mapped Drives
        size_t dIdx = 0;
        bool hasStale = false;
        for (const auto& sd : ha.staleDrives) {
            if (dIdx >= m_problemDevRows.size()) break;
            if (sd.unreachable) hasStale = true;
            m_problemDevRows[dIdx].Text(std::format(L"[Mapped Drive] {} → {} ({})",
                sd.localDrive, sd.remotePath, sd.unreachable ? L"OFFLINE / STALE" : L"Connected"));
            m_problemDevRows[dIdx].Visibility(Visibility::Visible);
            dIdx++;
        }
        for (const auto& pd : ha.problemDevices) {
            if (dIdx >= m_problemDevRows.size()) break;
            m_problemDevRows[dIdx].Text(std::format(L"[Device Error Code {}] {} ({})", pd.problemCode, pd.deviceName, pd.deviceClass));
            m_problemDevRows[dIdx].Visibility(Visibility::Visible);
            dIdx++;
        }
        if (dIdx == 0) {
            m_problemDevRows[0].Text(L"All Plug-and-Play devices and mapped drives are healthy.");
            m_problemDevRows[0].Visibility(Visibility::Visible);
            dIdx = 1;
        }
        for (; dIdx < m_problemDevRows.size(); ++dIdx) m_problemDevRows[dIdx].Visibility(Visibility::Collapsed);
        DisconnectStaleDrivesButton().IsEnabled(hasStale);
    }

    void MainWindow::RenderAuditPage()
    {
        const auto log = m_remediation->GetAuditLog();
        if (log.size() == m_lastRenderedAuditCount) {
            return; // Only rebuild when a new audit entry was actually recorded!
        }
        m_lastRenderedAuditCount = log.size();

        auto list = AuditLogList();
        list.Children().Clear();

        if (log.empty()) {
            TextBlock emptyTb;
            emptyTb.Text(L"No remediation actions have been applied yet.");
            list.Children().Append(emptyTb);
            return;
        }

        for (size_t i = log.size(); i > 0; --i) {
            const size_t idx = i - 1;
            const auto& entry = log[idx];

            Border card;
            card.CornerRadius({ 6, 6, 6, 6 });
            card.Padding({ 12, 8, 12, 8 });

            Grid row;
            ColumnDefinition c0; c0.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromPixels(90));
            row.ColumnDefinitions().Append(c0);
            row.ColumnDefinitions().Append(c1);

            TextBlock info;
            info.Text(std::format(L"[{}] {} on {} (PID {}) — {}",
                entry.success ? L"OK" : L"FAILED",
                ActionName(entry.action), entry.targetName, entry.targetPid, entry.message));
            info.TextWrapping(TextWrapping::Wrap);
            info.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(info, 0);
            row.Children().Append(info);

            if (entry.success && entry.reversible) {
                Button undoBtn;
                undoBtn.Content(box_value(L"Undo"));
                ToolTipService::SetToolTip(undoBtn, box_value(L"Reverse this change and restore the app or service back to its previous state."));
                undoBtn.HorizontalAlignment(HorizontalAlignment::Right);
                undoBtn.Click([this, idx](auto&&, auto&&) {
                    const auto res = m_remediation->UndoAuditEntry(idx);
                    ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Error,
                               L"Undo Result", res.message);
                    RenderAuditPage();
                });
                Grid::SetColumn(undoBtn, 1);
                row.Children().Append(undoBtn);
            }

            card.Child(row);
            list.Children().Append(card);
        }
    }

    void MainWindow::ApplyBatchToSelection(FixActionType action, std::unordered_set<uint32_t>& selectedPids)
    {
        if (selectedPids.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Processes Selected",
                       L"Check one or more processes in the list first.");
            return;
        }

        std::vector<std::pair<uint32_t, std::wstring>> targets;
        for (const auto& p : m_lastSnapshot.processes) {
            if (selectedPids.contains(p.pid)) {
                targets.emplace_back(p.pid, p.name);
            }
        }

        const auto results = m_remediation->ApplyBatch(action, targets);
        size_t okCount = 0;
        std::wstring lastError;
        for (const auto& r : results) {
            if (r.success) okCount++;
            else lastError = r.message;
        }

        if (action == FixActionType::KillProcess) {
            selectedPids.clear();
        }

        ShowBanner(okCount == results.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   ActionName(action),
                   std::format(L"Succeeded on {}/{} selected process(es). {}",
                       okCount, results.size(), lastError));

        RefreshTelemetry();
    }

    void MainWindow::ShowBanner(InfoBarSeverity severity, std::wstring const& title, std::wstring const& message)
    {
        ActionInfoBar().Severity(severity);
        ActionInfoBar().Title(title);
        ActionInfoBar().Message(message);
        ActionInfoBar().IsOpen(true);
    }

    void MainWindow::OnRamTrimClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::TrimWorkingSet, m_selectedRamPids); }
    void MainWindow::OnRamEcoClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::EnableEcoQoS, m_selectedRamPids); }
    void MainWindow::OnRamSuspendClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::SuspendProcess, m_selectedRamPids); }
    void MainWindow::OnRamKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedRamPids); }

    void MainWindow::OnPurgeStandbyClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::PurgeStandbyList, 0, L"Windows Standby List");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Purge Standby List", res.message);
        RefreshTelemetry();
    }

    void MainWindow::OnCpuEcoClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::EnableEcoQoS, m_selectedCpuPids); }
    void MainWindow::OnCpuLowerPrioClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::LowerPriority, m_selectedCpuPids); }
    void MainWindow::OnCpuPinECoresClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::PinToEfficiencyCores, m_selectedCpuPids); }
    void MainWindow::OnCpuSuspendClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::SuspendProcess, m_selectedCpuPids); }
    void MainWindow::OnCpuKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedCpuPids); }
    void MainWindow::OnHandleKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedHandlePids); }

    // Phase 2 Remediation Handlers
    void MainWindow::OnStorageThrottleIoClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::ThrottleIoPriorityOnly, m_selectedStoragePids); }
    void MainWindow::OnStorageKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedStoragePids); }

    void MainWindow::OnPauseSearchClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::PauseBackgroundService, 0, L"WSearch");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Pause Windows Search", res.message);
        RefreshTelemetry();
    }

    void MainWindow::OnPauseSysMainClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::PauseBackgroundService, 0, L"SysMain");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Pause SysMain", res.message);
        RefreshTelemetry();
    }

    void MainWindow::OnFixDisplayHzClick(IInspectable const&, RoutedEventArgs const&)
    {
        for (const auto& dm : m_lastSnapshot.gpu.displays) {
            if (dm.refreshRateSuboptimal) {
                const auto res = m_remediation->ApplyFix(FixActionType::FixDisplayRefreshRate, 0, dm.deviceName);
                ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Display Refresh Rate", res.message);
            }
        }
        RefreshTelemetry();
    }

    void MainWindow::OnGpuSuspendClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::SuspendProcess, m_selectedGpuPids); }
    void MainWindow::OnGpuKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedGpuPids); }

    void MainWindow::OnFlushDnsClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::FlushDnsCache, 0, L"DNS Resolver Cache");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Flush DNS Cache", res.message);
    }

    void MainWindow::OnPauseDoSvcClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::PauseBackgroundService, 0, L"DoSvc");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Pause Delivery Optimization", res.message);
    }

    void MainWindow::OnPauseBitsClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::PauseBackgroundService, 0, L"BITS");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Pause BITS", res.message);
    }

    void MainWindow::OnNetworkKillClick(IInspectable const&, RoutedEventArgs const&) { ApplyBatchToSelection(FixActionType::KillProcess, m_selectedNetPids); }

    void MainWindow::OnCapDefenderClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::SetDefenderCpuCap, 0, L"Windows Defender");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Cap Defender CPU", res.message);
    }

    // Phase 3 Remediation Handlers
    void MainWindow::OnWfpBlockClick(IInspectable const&, RoutedEventArgs const&)
    {
        ApplyBatchToSelection(FixActionType::BlockProcessNetworkWfp, m_selectedNetPids);
    }

    void MainWindow::OnWfpUnblockAllClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::UnblockAllNetworkWfp, 0, L"WFP Network Rules");
        ShowBanner(InfoBarSeverity::Success, L"WFP Unblock", res.message);
        RefreshTelemetry();
    }

    void MainWindow::OnPowerHighPerfClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::SetPowerPlanHighPerf, 0, L"High Performance");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Power Plan", res.message);
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnPowerBalancedClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::SetPowerPlanBalanced, 0, L"Balanced");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Power Plan", res.message);
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnPowerSaverClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::SetPowerPlanPowerSaver, 0, L"Power Saver");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Power Plan", res.message);
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnStartupDisableClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedStartupKeys.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Startup Apps Selected", L"Check one or more startup apps first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastErr;
        for (const auto& key : m_selectedStartupKeys) {
            const auto r = m_remediation->ApplyFix(FixActionType::DisableStartupItem, 0, key);
            if (r.success) ok++; else lastErr = r.message;
        }
        ShowBanner(ok == m_selectedStartupKeys.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Disable Startup Apps", std::format(L"Disabled {}/{} item(s). {}", ok, m_selectedStartupKeys.size(), lastErr));
        m_selectedStartupKeys.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnStartupEnableClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedStartupKeys.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Startup Apps Selected", L"Check one or more disabled startup apps first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastErr;
        for (const auto& key : m_selectedStartupKeys) {
            const auto r = m_remediation->ApplyFix(FixActionType::EnableStartupItem, 0, key);
            if (r.success) ok++; else lastErr = r.message;
        }
        ShowBanner(ok == m_selectedStartupKeys.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Re-Enable Startup Apps", std::format(L"Re-enabled {}/{} item(s). {}", ok, m_selectedStartupKeys.size(), lastErr));
        m_selectedStartupKeys.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnServiceManualClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedServiceKeys.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Services Selected", L"Check one or more services first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastErr;
        for (const auto& svc : m_selectedServiceKeys) {
            const auto r = m_remediation->ApplyFix(FixActionType::SetServiceManualStart, 0, svc);
            if (r.success) ok++; else lastErr = r.message;
        }
        ShowBanner(ok == m_selectedServiceKeys.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Set Service Manual Start", std::format(L"Updated {}/{} service(s). {}", ok, m_selectedServiceKeys.size(), lastErr));
        m_selectedServiceKeys.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnServiceAutoClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedServiceKeys.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Services Selected", L"Check one or more services first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastErr;
        for (const auto& svc : m_selectedServiceKeys) {
            const auto r = m_remediation->ApplyFix(FixActionType::SetServiceAutoStart, 0, svc);
            if (r.success) ok++; else lastErr = r.message;
        }
        ShowBanner(ok == m_selectedServiceKeys.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Restore Auto Start", std::format(L"Updated {}/{} service(s). {}", ok, m_selectedServiceKeys.size(), lastErr));
        m_selectedServiceKeys.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnCreateRestorePointClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::CreateRestorePoint, 0, L"Windows System Restore");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"System Restore Point", res.message);
        RenderAuditPage();
    }

    // Phase 4 Handlers
    void MainWindow::OnExportReportClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (!m_collector) {
            ShowBanner(InfoBarSeverity::Informational, L"Export", L"Telemetry is still loading — try again in a second.");
            return;
        }
        std::wstring path;
        if (SpikeRecorder::ExportDiagnosticReport(m_collector->Topology(), m_collector->RamHardware(), m_lastSnapshot, path)) {
            ShowBanner(InfoBarSeverity::Success, L"Diagnostic Report Exported", std::format(L"Saved report to {}", path));
        } else {
            ShowBanner(InfoBarSeverity::Error, L"Export Failed", L"Could not write diagnostic report to Desktop.");
        }
    }

    void MainWindow::OnTimelineSliderChanged(IInspectable const&, Controls::Primitives::RangeBaseValueChangedEventArgs const&)
    {
        if (m_updatingUi || m_spikeRecorder.Size() == 0) return;
        const size_t maxIdx = m_spikeRecorder.Size() - 1;
        const size_t curIdx = static_cast<size_t>(TimelineSlider().Value());
        m_timelineFollowLive = (curIdx >= maxIdx);
        RenderTimelinePage();
    }

    void MainWindow::OnJumpPeakCpuClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_spikeRecorder.Size() == 0) return;
        m_timelineFollowLive = false;
        m_updatingUi = true;
        TimelineSlider().Value(static_cast<double>(m_spikeRecorder.FindPeakCpuIndex()));
        m_updatingUi = false;
        RenderTimelinePage();
    }

    void MainWindow::OnJumpPeakDiskClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_spikeRecorder.Size() == 0) return;
        m_timelineFollowLive = false;
        m_updatingUi = true;
        TimelineSlider().Value(static_cast<double>(m_spikeRecorder.FindPeakDiskIndex()));
        m_updatingUi = false;
        RenderTimelinePage();
    }

    void MainWindow::OnJumpPeakDpcClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_spikeRecorder.Size() == 0) return;
        m_timelineFollowLive = false;
        m_updatingUi = true;
        TimelineSlider().Value(static_cast<double>(m_spikeRecorder.FindPeakDpcIndex()));
        m_updatingUi = false;
        RenderTimelinePage();
    }

    void MainWindow::OnJumpLatestClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_timelineFollowLive = true;
        RenderTimelinePage();
    }

    // Phase 5 Handlers (Temp/Cache Cleanup & Defender Hot-Folder Exclusions)
    void MainWindow::OnCleanJunkClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedJunkIds.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Caches Selected", L"Check one or more Temp/Cache folders first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastMsg;
        for (const auto& id : m_selectedJunkIds) {
            const auto r = m_remediation->ApplyFix(FixActionType::CleanJunkLocation, 0, id);
            if (r.success) ok++;
            lastMsg = r.message;
        }
        ShowBanner(InfoBarSeverity::Success, L"Storage Cleanup",
                   std::format(L"Cleaned {}/{} selected location(s). {}", ok, m_selectedJunkIds.size(), lastMsg));
        m_selectedJunkIds.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnExcludeFolderClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedHotFolders.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Folders Selected", L"Check one or more high-churn folders first (requires Admin ETW).");
            return;
        }
        size_t ok = 0;
        std::wstring lastMsg;
        for (const auto& folder : m_selectedHotFolders) {
            const auto r = m_remediation->ApplyFix(FixActionType::AddDefenderFolderExclusion, 0, folder);
            if (r.success) ok++;
            lastMsg = r.message;
        }
        ShowBanner(ok == m_selectedHotFolders.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Defender Folder Exclusion",
                   std::format(L"Excluded {}/{} folder(s). {}", ok, m_selectedHotFolders.size(), lastMsg));
        m_selectedHotFolders.clear();
        RenderAuditPage();
    }

    // Deep Diagnostics & Hardware Integrity Handlers
    void MainWindow::OnRestartExplorerClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::RestartExplorer, 0, L"explorer.exe");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Restart Explorer", res.message);
    }

    void MainWindow::OnKillBlockerClick(IInspectable const&, RoutedEventArgs const&)
    {
        for (const auto& st : m_lastSnapshot.stalledThreads) {
            if (st.blockerPid != 0) {
                const auto res = m_remediation->ApplyFix(FixActionType::KillBlockerProcess, st.blockerPid, st.blockerName);
                ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Kill Blocker Process", res.message);
                RefreshTelemetry();
                return;
            }
        }
        ShowBanner(InfoBarSeverity::Informational, L"No Blocker Found", L"No cross-process blocker is currently active.");
    }

    void MainWindow::OnTaskDisableClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedTaskPaths.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Tasks Selected", L"Check one or more scheduled tasks first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastMsg;
        for (const auto& p : m_selectedTaskPaths) {
            const auto r = m_remediation->ApplyFix(FixActionType::DisableScheduledTask, 0, p);
            if (r.success) ok++;
            lastMsg = r.message;
        }
        ShowBanner(ok == m_selectedTaskPaths.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Disable Scheduled Tasks", std::format(L"Disabled {}/{} task(s). {}", ok, m_selectedTaskPaths.size(), lastMsg));
        m_selectedTaskPaths.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnTaskEnableClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedTaskPaths.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Tasks Selected", L"Check one or more scheduled tasks first.");
            return;
        }
        size_t ok = 0;
        std::wstring lastMsg;
        for (const auto& p : m_selectedTaskPaths) {
            const auto r = m_remediation->ApplyFix(FixActionType::EnableScheduledTask, 0, p);
            if (r.success) ok++;
            lastMsg = r.message;
        }
        ShowBanner(ok == m_selectedTaskPaths.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Re-Enable Scheduled Tasks", std::format(L"Enabled {}/{} task(s). {}", ok, m_selectedTaskPaths.size(), lastMsg));
        m_selectedTaskPaths.clear();
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnRunRamTestClick(IInspectable const&, RoutedEventArgs const&)
    {
        RunRamTestButton().IsEnabled(false);
        RamTestRing().Visibility(Visibility::Visible);
        RamTestRing().IsActive(true);
        RamTestBadgeText().Text(L"Running...");
        auto dq = this->DispatcherQueue();
        auto weakThis = get_weak();
        std::thread([dq, weakThis]() {
            const auto res = HardwareIntegrityCollector::RunRamSpotCheck();
            dq.TryEnqueue([weakThis, res]() {
                if (auto self = weakThis.get()) {
                    self->RamTestRing().IsActive(false);
                    self->RamTestRing().Visibility(Visibility::Collapsed);
                    self->RunRamTestButton().IsEnabled(true);
                    self->RamTestBadgeText().Text(res.passed ? L"PASS" : L"FAIL");
                    self->RamTestResultText().Text(res.details);
                    self->ShowBanner(res.passed ? InfoBarSeverity::Success : InfoBarSeverity::Error, res.testName, res.details);
                }
            });
        }).detach();
    }

    void MainWindow::OnLaunchMdschedClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::LaunchWindowsMemoryDiagnostic, 0, L"mdsched.exe");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Windows Memory Diagnostic", res.message);
    }

    void MainWindow::OnRunVramTestClick(IInspectable const&, RoutedEventArgs const&)
    {
        RunVramTestButton().IsEnabled(false);
        VramTestRing().Visibility(Visibility::Visible);
        VramTestRing().IsActive(true);
        VramTestBadgeText().Text(L"Running...");
        auto dq = this->DispatcherQueue();
        auto weakThis = get_weak();
        std::thread([dq, weakThis]() {
            const auto res = HardwareIntegrityCollector::RunVramSpotCheck();
            dq.TryEnqueue([weakThis, res]() {
                if (auto self = weakThis.get()) {
                    self->VramTestRing().IsActive(false);
                    self->VramTestRing().Visibility(Visibility::Collapsed);
                    self->RunVramTestButton().IsEnabled(true);
                    self->VramTestBadgeText().Text(res.passed ? L"PASS" : L"FAIL");
                    self->VramTestResultText().Text(res.details);
                    self->ShowBanner(res.passed ? InfoBarSeverity::Success : InfoBarSeverity::Error, res.testName, res.details);
                }
            });
        }).detach();
    }

    void MainWindow::OnRunCpuTestClick(IInspectable const&, RoutedEventArgs const&)
    {
        RunCpuTestButton().IsEnabled(false);
        CpuTestRing().Visibility(Visibility::Visible);
        CpuTestRing().IsActive(true);
        CpuTestBadgeText().Text(L"Running...");
        const uint32_t cores = m_collector ? m_collector->Topology().logicalCores : std::thread::hardware_concurrency();
        auto dq = this->DispatcherQueue();
        auto weakThis = get_weak();
        std::thread([dq, weakThis, cores]() {
            const auto res = HardwareIntegrityCollector::RunCpuCoreIntegrityCheck(cores);
            dq.TryEnqueue([weakThis, res]() {
                if (auto self = weakThis.get()) {
                    self->CpuTestRing().IsActive(false);
                    self->CpuTestRing().Visibility(Visibility::Collapsed);
                    self->RunCpuTestButton().IsEnabled(true);
                    self->CpuTestBadgeText().Text(res.passed ? L"PASS" : L"FAIL");
                    self->CpuTestResultText().Text(res.details);
                    self->ShowBanner(res.passed ? InfoBarSeverity::Success : InfoBarSeverity::Error, res.testName, res.details);
                }
            });
        }).detach();
    }

    void MainWindow::OnRestoreCpuBoostClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::RestoreCpuBoostAndMaxState, 0, L"CPU Power & Turbo Boost");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"CPU Power & Turbo Boost", res.message);
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnDisableNtfs83Click(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::DisableNtfs8dot3, 0, L"NTFS 8.3 Short Names");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"NTFS 8.3 Names", res.message);
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    void MainWindow::OnRunChkdskClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::RunOnlineChkdskScan, 0, L"C:");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Online chkdsk /scan", res.message);
    }

    void MainWindow::OnDisconnectStaleDrivesClick(IInspectable const&, RoutedEventArgs const&)
    {
        size_t ok = 0, total = 0;
        for (const auto& sd : m_lastSnapshot.hardwareAudit.staleDrives) {
            if (!sd.unreachable) continue;
            total++;
            if (m_remediation->ApplyFix(FixActionType::DisconnectNetworkDrive, 0, sd.localDrive).success) ok++;
        }
        ShowBanner(ok == total ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Disconnect Stale Drives", std::format(L"Disconnected {}/{} offline mapped drive(s).", ok, total));
        if (m_collector) m_collector->ForceRefreshSlowSources();
        RefreshTelemetry();
    }

    // v2 Refinements Handlers
    void MainWindow::OnDisableMemCompClick(IInspectable const&, RoutedEventArgs const&)
    {
        const auto res = m_remediation->ApplyFix(FixActionType::DisableMemoryCompression, 0, L"Windows Memory Compression");
        ShowBanner(res.success ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Memory Compression", res.message);
        RenderAuditPage();
    }

    void MainWindow::OnThrottleStormTriggerClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_selectedHotFolders.empty()) {
            ShowBanner(InfoBarSeverity::Warning, L"No Folders Selected", L"Check one or more high-churn folders first.");
            return;
        }
        std::vector<std::pair<uint32_t, std::wstring>> targets;
        std::unordered_set<uint32_t> seen;
        for (const auto& hf : m_lastSnapshot.etwSecurity.hotFolders) {
            if (m_selectedHotFolders.contains(hf.folderPath) && hf.topTriggerPid > 4 && !hf.triggeredByAvSelf) {
                if (seen.insert(hf.topTriggerPid).second) {
                    targets.emplace_back(hf.topTriggerPid, hf.topTriggerName);
                }
            }
        }
        if (targets.empty()) {
            ShowBanner(InfoBarSeverity::Informational, L"AV Self-Scan or System Trigger",
                       L"The selected folder(s) are being scanned by Antivirus itself — use 'Cap Defender Background Scan CPU to 25%' instead.");
            return;
        }
        const auto results = m_remediation->ApplyBatch(FixActionType::EnableEcoQoS, targets);
        size_t ok = 0;
        for (const auto& r : results) if (r.success) ok++;
        ShowBanner(ok == results.size() ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                   L"Throttle File-Storm Trigger",
                   std::format(L"Applied EcoQoS (Efficiency Mode) to {}/{} triggering app(s).", ok, results.size()));
        RefreshTelemetry();
    }
}
