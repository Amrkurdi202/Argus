#include "pch.h"
#include "MainWindow.xaml.h"
#include "syspulse/auto_optimizer.hpp"
#include "syspulse/debloat_engine.hpp"

#include <winrt/Microsoft.UI.Text.h>

#include <format>
#include <thread>

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Xaml::Controls::Primitives;
using namespace winrt::Microsoft::UI::Xaml::Media;

namespace winrt::SysPulse::implementation
{
    namespace
    {
        Brush OptResBrush(const wchar_t* key) {
            auto res = Application::Current().Resources();
            if (res.HasKey(box_value(key))) {
                return res.Lookup(box_value(key)).try_as<Brush>();
            }
            return nullptr;
        }

        std::wstring FormatDiskSpace(uint64_t bytes) {
            const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
            if (mb >= 1024.0) return std::format(L"{:.2f} GB", mb / 1024.0);
            if (mb >= 1.0) return std::format(L"{:.0f} MB", mb);
            return L"0 MB";
        }

        std::wstring ShortLevelTag(syspulse::OptimizeLevel lvl) {
            switch (lvl) {
                case syspulse::OptimizeLevel::VerySoft:       return L"Very Soft";
                case syspulse::OptimizeLevel::Soft:           return L"Soft";
                case syspulse::OptimizeLevel::Balanced:       return L"Balanced";
                case syspulse::OptimizeLevel::Aggressive:     return L"Aggressive";
                case syspulse::OptimizeLevel::VeryAggressive: return L"Very Aggressive";
            }
            return L"Balanced";
        }

        Border MakeOptBadge(std::wstring const& text, const wchar_t* bgKey) {
            Border b;
            b.CornerRadius(CornerRadiusHelper::FromUniformRadius(10));
            b.Padding(ThicknessHelper::FromLengths(8, 2, 8, 2));
            b.VerticalAlignment(VerticalAlignment::Center);
            if (auto br = OptResBrush(bgKey)) b.Background(br);
            TextBlock tb;
            tb.Text(text);
            tb.FontSize(11);
            tb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
            b.Child(tb);
            return b;
        }
    } // namespace

    void MainWindow::RenderOptimizePage()
    {
        if (!m_optimizeScanDone && !m_optimizeScanning) {
            StartOptimizeScanAsync();
        }
        SetOptimizeMode(m_optimizeAutonomousMode);
    }

    void MainWindow::StartOptimizeScanAsync()
    {
        if (m_optimizeScanning || m_optimizeRunning) return;
        m_optimizeScanning = true;

        OptimizeScanRing().IsActive(true);
        OptimizeScanRing().Visibility(Visibility::Visible);
        OptimizeScoreText().Visibility(Visibility::Collapsed);
        OptimizeHeroHeadline().Text(L"Scanning your entire PC for safe performance wins...");
        OptimizeHeroSubtext().Text(L"Checking junk files, display Hz, CPU boost, startup apps, tasks, bloatware & privacy settings.");
        OptimizeRescanBtn().IsEnabled(false);
        OptimizeRunBtn().IsEnabled(false);

        auto dq = DispatcherQueue();
        auto weak = get_weak();
        auto collector = m_collector;
        auto cachedSnap = m_lastSnapshot;

        std::thread([dq, weak, collector, cachedSnap = std::move(cachedSnap)]() mutable {
            syspulse::SystemSnapshot sysSnap = cachedSnap;
            if (collector) {
                collector->ForceRefreshSlowSources();
                sysSnap = collector->CaptureSnapshot();
            } else if (sysSnap.processes.empty()) {
                auto tmp = std::make_shared<syspulse::NtTelemetryCollector>();
                sysSnap = tmp->CaptureSnapshot();
            }
            auto debloatSnap = syspulse::DebloatEngine::ScanSystem();
            auto scan = syspulse::AutoOptimizerEngine::ScanAll(sysSnap, debloatSnap);

            dq.TryEnqueue([weak, scan = std::move(scan)]() mutable {
                auto self = weak.get();
                if (!self) return;

                self->m_optimizeScan = std::move(scan);
                self->m_optimizeScanning = false;
                self->m_optimizeScanDone = true;

                self->OptimizeScanRing().IsActive(false);
                self->OptimizeScanRing().Visibility(Visibility::Collapsed);
                self->OptimizeScoreText().Visibility(Visibility::Visible);
                self->OptimizeScoreText().Text(std::to_wstring(self->m_optimizeScan.healthScore));
                self->OptimizeRescanBtn().IsEnabled(true);

                // Score badge color
                const wchar_t* scoreBg = (self->m_optimizeScan.healthScore >= 85)
                    ? L"SystemFillColorSuccessBackgroundBrush"
                    : (self->m_optimizeScan.healthScore >= 60
                           ? L"SystemFillColorAttentionBackgroundBrush"
                           : L"SystemFillColorCautionBackgroundBrush");
                if (auto br = OptResBrush(scoreBg)) self->OptimizeScoreBadge().Background(br);

                if (self->m_optimizeScan.items.empty()) {
                    self->OptimizeHeroHeadline().Text(L"Your PC is already in top shape!");
                    self->OptimizeHeroSubtext().Text(L"No major junk, hardware traps, bloatware, or tracking issues detected.");
                } else {
                    self->OptimizeHeroHeadline().Text(
                        L"Found " + std::to_wstring(self->m_optimizeScan.items.size()) +
                        L" safe optimization(s) across your PC" +
                        (self->m_optimizeScan.totalJunkBytes > 0
                             ? (L"  •  " + FormatDiskSpace(self->m_optimizeScan.totalJunkBytes) + L" junk")
                             : L""));
                    std::wstring sub = L"Slide to pick how deep you want to clean, or switch to Customized to pick checkboxes individually.";
                    if (!self->m_optimizeScan.isAdmin) {
                        sub += L"  Tip: Run as Administrator to unlock Restore Points & system-wide policies.";
                    }
                    self->OptimizeHeroSubtext().Text(sub);
                }

                self->ApplyOptimizeLevelSelection(self->m_optimizeLevel);
            });
        }).detach();
    }

    void MainWindow::SetOptimizeMode(bool autonomous)
    {
        m_optimizeAutonomousMode = autonomous;
        OptimizeModeAutoBtn().IsChecked(autonomous);
        OptimizeModeCustomBtn().IsChecked(!autonomous);

        if (!m_optimizeRunning && OptimizeDoneView().Visibility() == Visibility::Collapsed) {
            OptimizeAutoView().Visibility(autonomous ? Visibility::Visible : Visibility::Collapsed);
            OptimizeCustomView().Visibility(autonomous ? Visibility::Collapsed : Visibility::Visible);
            OptimizeFooterBar().Visibility(Visibility::Visible);
        }

        if (autonomous) {
            // Re-sync selection to the hardcoded level preset when returning to Autonomous mode
            if (m_optimizeScanDone) {
                m_optimizeSelectedIds.clear();
                for (const auto& item : m_optimizeScan.items) {
                    if (static_cast<uint8_t>(item.minLevel) <= static_cast<uint8_t>(m_optimizeLevel)) {
                        m_optimizeSelectedIds.insert(item.id);
                    }
                }
            }
            RenderOptimizeAutoSummary();
        } else {
            RenderOptimizeCustomChecklist();
        }
        OptimizeCustomizePlanBtn().Visibility(autonomous ? Visibility::Visible : Visibility::Collapsed);
        UpdateOptimizeFooter();
    }

    void MainWindow::ApplyOptimizeLevelSelection(syspulse::OptimizeLevel level)
    {
        m_optimizeLevel = level;
        const double targetVal = static_cast<double>(static_cast<uint8_t>(level));
        if (OptimizeLevelSlider().Value() != targetVal) {
            OptimizeLevelSlider().Value(targetVal);
        }

        m_optimizeSelectedIds.clear();
        for (const auto& item : m_optimizeScan.items) {
            if (static_cast<uint8_t>(item.minLevel) <= static_cast<uint8_t>(level)) {
                m_optimizeSelectedIds.insert(item.id);
            }
        }

        RenderOptimizeAutoSummary();
        if (!m_optimizeAutonomousMode) {
            RenderOptimizeCustomChecklist();
        }
        UpdateOptimizeFooter();
    }

    void MainWindow::RenderOptimizeAutoSummary()
    {
        OptimizeLevelTitleText().Text(syspulse::AutoOptimizerEngine::GetLevelTitle(m_optimizeLevel));
        OptimizeLevelDescText().Text(syspulse::AutoOptimizerEngine::GetLevelDescription(m_optimizeLevel));

        auto sum = syspulse::AutoOptimizerEngine::SummarizeLevel(m_optimizeScan, m_optimizeLevel);
        OptimizeStatDisk().Text(FormatDiskSpace(sum.estimatedDiskBytes));
        OptimizeStatApps().Text(std::to_wstring(sum.bloatAppsCount));
        OptimizeStatTweaks().Text(std::to_wstring(sum.tweaksCount));
        OptimizeStatSystem().Text(std::to_wstring(sum.startupTasksServicesCount + sum.hardwareFixesCount));
    }

    void MainWindow::RenderOptimizeCustomChecklist()
    {
        auto host = OptimizeCustomGroupsPanel();
        host.Children().Clear();

        auto secText = OptResBrush(L"TextFillColorSecondaryBrush");

        constexpr syspulse::OptimizeCategory kCats[] = {
            syspulse::OptimizeCategory::JunkAndDisk,
            syspulse::OptimizeCategory::HardwareAndPower,
            syspulse::OptimizeCategory::StartupAndTasks,
            syspulse::OptimizeCategory::BloatwareApps,
            syspulse::OptimizeCategory::PrivacyAndTweaks,
            syspulse::OptimizeCategory::MemoryAndLive,
        };

        for (auto cat : kCats) {
            StackPanel list;
            list.Spacing(6);
            int catCount = 0;
            int checkedCount = 0;

            for (const auto& item : m_optimizeScan.items) {
                if (item.category != cat) continue;
                catCount++;
                const bool isChecked = m_optimizeSelectedIds.count(item.id) > 0;
                if (isChecked) checkedCount++;

                Grid row;
                ColumnDefinition c1; c1.Width(GridLengthHelper::Auto());
                ColumnDefinition c2; c2.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
                ColumnDefinition c3; c3.Width(GridLengthHelper::Auto());
                row.ColumnDefinitions().Append(c1);
                row.ColumnDefinitions().Append(c2);
                row.ColumnDefinitions().Append(c3);
                row.ColumnSpacing(8);
                row.Padding(ThicknessHelper::FromLengths(4, 3, 4, 3));

                CheckBox cb;
                cb.MinWidth(28);
                cb.IsChecked(isChecked);
                std::wstring idCopy = item.id;
                cb.Click([this, idCopy, cb](IInspectable const&, RoutedEventArgs const&) {
                    if (cb.IsChecked().GetBoolean()) m_optimizeSelectedIds.insert(idCopy);
                    else m_optimizeSelectedIds.erase(idCopy);
                    UpdateOptimizeFooter();
                });
                Grid::SetColumn(cb, 0);
                row.Children().Append(cb);

                StackPanel info;
                info.Spacing(1);
                TextBlock t1;
                t1.Text(item.title);
                t1.FontSize(13);
                t1.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
                info.Children().Append(t1);

                if (!item.reason.empty()) {
                    TextBlock t2;
                    t2.Text(item.reason);
                    t2.FontSize(11);
                    t2.Foreground(secText);
                    t2.TextWrapping(TextWrapping::Wrap);
                    info.Children().Append(t2);
                }
                Grid::SetColumn(info, 1);
                row.Children().Append(info);

                StackPanel badges;
                badges.Orientation(Orientation::Horizontal);
                badges.Spacing(6);
                if (!item.impactBadge.empty()) {
                    badges.Children().Append(MakeOptBadge(item.impactBadge, L"SystemFillColorSuccessBackgroundBrush"));
                }
                badges.Children().Append(MakeOptBadge(ShortLevelTag(item.minLevel), L"LayerFillColorDefaultBrush"));
                if (item.requiresReboot) {
                    badges.Children().Append(MakeOptBadge(L"Reboot", L"SystemFillColorCautionBackgroundBrush"));
                }
                Grid::SetColumn(badges, 2);
                row.Children().Append(badges);

                list.Children().Append(row);
            }

            if (catCount == 0) continue;

            Expander exp;
            exp.Header(box_value(
                syspulse::AutoOptimizerEngine::GetCategoryTitle(cat) +
                L"  (" + std::to_wstring(checkedCount) + L" / " + std::to_wstring(catCount) + L" selected)"));
            exp.HorizontalAlignment(HorizontalAlignment::Stretch);
            exp.HorizontalContentAlignment(HorizontalAlignment::Stretch);
            exp.IsExpanded(checkedCount > 0 && (cat == syspulse::OptimizeCategory::JunkAndDisk || cat == syspulse::OptimizeCategory::HardwareAndPower));
            exp.Content(list);
            host.Children().Append(exp);
        }

        if (host.Children().Size() == 0) {
            TextBlock emptyTb;
            emptyTb.Text(L"No pending optimizations detected — your PC is already clean!");
            emptyTb.Foreground(secText);
            host.Children().Append(emptyTb);
        }
    }

    void MainWindow::UpdateOptimizeFooter()
    {
        const size_t count = m_optimizeSelectedIds.size();
        OptimizeSelectionText().Text(std::to_wstring(count) + L" fix(es) selected");
        OptimizeRunBtn().Content(box_value(
            count > 0 ? (L"Optimize My PC Now (" + std::to_wstring(count) + L")") : L"Nothing Selected"));
        OptimizeRunBtn().IsEnabled(count > 0 && !m_optimizeScanning && !m_optimizeRunning);
    }

    void MainWindow::ExecuteOptimizeAsync()
    {
        if (m_optimizeRunning || m_optimizeSelectedIds.empty() || !m_remediation) return;
        m_optimizeRunning = true;
        m_optimizeCancelRequested.store(false);

        std::vector<syspulse::OptimizeItem> selected;
        for (const auto& item : m_optimizeScan.items) {
            if (m_optimizeSelectedIds.count(item.id)) {
                selected.push_back(item);
            }
        }
        if (selected.empty()) {
            m_optimizeRunning = false;
            return;
        }

        const bool createRp = OptimizeRestorePointCb().IsChecked().GetBoolean();

        OptimizeAutoView().Visibility(Visibility::Collapsed);
        OptimizeCustomView().Visibility(Visibility::Collapsed);
        OptimizeDoneView().Visibility(Visibility::Collapsed);
        OptimizeFooterBar().Visibility(Visibility::Collapsed);
        OptimizeProgressView().Visibility(Visibility::Visible);
        OptimizeCancelBtn().IsEnabled(true);
        OptimizeProgressBar().Value(0);
        OptimizeProgressTitle().Text(L"Optimizing your PC...");
        OptimizeProgressDetail().Text(L"Starting native WinAPI optimization...");
        OptimizeLiveLogText().Text(L"");

        auto dq = DispatcherQueue();
        auto weak = get_weak();
        auto beforeScan = m_optimizeScan;
        auto* rem = m_remediation.get();

        std::thread([selected = std::move(selected), beforeScan = std::move(beforeScan), createRp, rem, dq, weak]() {
            auto res = syspulse::AutoOptimizerEngine::ExecuteItems(
                selected,
                beforeScan,
                *rem,
                createRp,
                [dq, weak](const syspulse::OptimizeProgress& p) {
                    dq.TryEnqueue([weak, p]() {
                        auto self = weak.get();
                        if (!self) return;
                        double pct = (p.totalSteps > 0) ? (100.0 * p.stepIndex / p.totalSteps) : 100.0;
                        self->OptimizeProgressBar().Value(pct);
                        self->OptimizeProgressTitle().Text(
                            L"Step " + std::to_wstring(p.stepIndex) + L" of " + std::to_wstring(p.totalSteps));
                        self->OptimizeProgressDetail().Text(p.currentAction);
                        std::wstring prev = self->OptimizeLiveLogText().Text().c_str();
                        self->OptimizeLiveLogText().Text(prev + p.currentAction + L"\n");
                    });
                },
                [weak]() -> bool {
                    auto self = weak.get();
                    return self ? self->m_optimizeCancelRequested.load() : true;
                });

            dq.TryEnqueue([weak, res = std::move(res)]() {
                auto self = weak.get();
                if (!self) return;

                self->m_optimizeRunning = false;
                self->OptimizeProgressView().Visibility(Visibility::Collapsed);
                self->OptimizeDoneView().Visibility(Visibility::Visible);

                self->OptimizeScoreText().Text(std::to_wstring(res.scoreAfter));
                if (auto br = OptResBrush(L"SystemFillColorSuccessBackgroundBrush")) {
                    self->OptimizeScoreBadge().Background(br);
                }

                if (res.cancelled) {
                    self->OptimizeDoneTitle().Text(L"Optimization Cancelled");
                } else {
                    self->OptimizeDoneTitle().Text(
                        L"Optimization Complete!  Score: " + std::to_wstring(res.scoreBefore) +
                        L" → " + std::to_wstring(res.scoreAfter) + L" / 100");
                }

                std::wstring sum = L"Applied " + std::to_wstring(res.succeededCount) + L" fix(es)";
                if (res.diskFreedBytes > 0) sum += L"  •  Freed " + FormatDiskSpace(res.diskFreedBytes) + L" disk";
                if (res.ramFreedBytes > 16LL * 1024 * 1024) {
                    sum += L"  •  Reclaimed " + FormatDiskSpace(static_cast<uint64_t>(res.ramFreedBytes)) + L" RAM";
                }
                if (res.failedCount > 0) sum += L"  •  " + std::to_wstring(res.failedCount) + L" skipped/warning(s)";
                if (!res.debloatSnapshotId.empty()) sum += L"  •  Undo snapshot: " + res.debloatSnapshotId;
                if (res.rebootRequired) sum += L"  •  Restart Windows for full effect.";
                self->OptimizeDoneSummary().Text(sum);

                self->OptimizeRestartExplorerBtn().Visibility(
                    res.explorerRestartRecommended ? Visibility::Visible : Visibility::Collapsed);

                std::wstring logAll;
                for (const auto& l : res.logs) logAll += l + L"\n";
                for (const auto& e : res.errors) logAll += e + L"\n";
                self->OptimizeDoneLogText().Text(logAll);

                self->ShowBanner(
                    res.failedCount == 0 ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                    L"Auto Optimize",
                    sum);

                if (self->m_collector) self->m_collector->ForceRefreshSlowSources();
            });
        }).detach();
    }

    // ==================== EVENT HANDLERS ====================

    void MainWindow::OnOptimizeModeAutoClick(IInspectable const&, RoutedEventArgs const&) { SetOptimizeMode(true); }
    void MainWindow::OnOptimizeModeCustomClick(IInspectable const&, RoutedEventArgs const&) { SetOptimizeMode(false); }
    void MainWindow::OnOptimizeRescanClick(IInspectable const&, RoutedEventArgs const&) { StartOptimizeScanAsync(); }

    void MainWindow::OnOptimizeLevelSliderChanged(IInspectable const&, RangeBaseValueChangedEventArgs const& e)
    {
        if (!m_optimizeScanDone) return;
        int v = static_cast<int>(e.NewValue() + 0.5);
        if (v < 1) v = 1;
        if (v > 5) v = 5;
        ApplyOptimizeLevelSelection(static_cast<syspulse::OptimizeLevel>(v));
    }

    void MainWindow::OnOptimizeLevel1Click(IInspectable const&, RoutedEventArgs const&) { ApplyOptimizeLevelSelection(syspulse::OptimizeLevel::VerySoft); }
    void MainWindow::OnOptimizeLevel2Click(IInspectable const&, RoutedEventArgs const&) { ApplyOptimizeLevelSelection(syspulse::OptimizeLevel::Soft); }
    void MainWindow::OnOptimizeLevel3Click(IInspectable const&, RoutedEventArgs const&) { ApplyOptimizeLevelSelection(syspulse::OptimizeLevel::Balanced); }
    void MainWindow::OnOptimizeLevel4Click(IInspectable const&, RoutedEventArgs const&) { ApplyOptimizeLevelSelection(syspulse::OptimizeLevel::Aggressive); }
    void MainWindow::OnOptimizeLevel5Click(IInspectable const&, RoutedEventArgs const&) { ApplyOptimizeLevelSelection(syspulse::OptimizeLevel::VeryAggressive); }

    void MainWindow::OnOptimizeClearAllClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_optimizeSelectedIds.clear();
        RenderOptimizeCustomChecklist();
        UpdateOptimizeFooter();
    }

    void MainWindow::OnOptimizeRunClick(IInspectable const&, RoutedEventArgs const&) { ExecuteOptimizeAsync(); }

    void MainWindow::OnOptimizeCancelClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_optimizeCancelRequested.store(true);
        OptimizeCancelBtn().IsEnabled(false);
        OptimizeProgressDetail().Text(L"Cancelling after current step...");
    }

    void MainWindow::OnOptimizeFinishClick(IInspectable const&, RoutedEventArgs const&)
    {
        OptimizeDoneView().Visibility(Visibility::Collapsed);
        SetOptimizeMode(m_optimizeAutonomousMode);
        StartOptimizeScanAsync();
    }
}
