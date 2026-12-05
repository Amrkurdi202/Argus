#include "pch.h"
#include "MainWindow.xaml.h"
#include "syspulse/debloat_catalog.hpp"
#include "syspulse/debloat_engine.hpp"

#include <winrt/Microsoft.UI.Text.h>

#include <algorithm>
#include <cwctype>
#include <map>
#include <thread>

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Xaml::Input;
using namespace winrt::Microsoft::UI::Xaml::Media;
using namespace winrt::Windows::UI;

namespace winrt::SysPulse::implementation
{
    namespace
    {
        std::wstring ToLowerW(std::wstring s) {
            std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
            return s;
        }

        Brush ResBrush(const wchar_t* key) {
            auto res = Application::Current().Resources();
            if (res.HasKey(box_value(key))) {
                return res.Lookup(box_value(key)).try_as<Brush>();
            }
            return nullptr;
        }

        const wchar_t* PillarGlyph(syspulse::DebloatPillar p) {
            switch (p) {
                case syspulse::DebloatPillar::BloatApps:        return L"\uE71D";
                case syspulse::DebloatPillar::PrivacyAndAds:    return L"\uE72E";
                case syspulse::DebloatPillar::AiAndCopilot:     return L"\uE99A";
                case syspulse::DebloatPillar::StartAndTaskbar:  return L"\uE75B";
                case syspulse::DebloatPillar::ExplorerAndLook:  return L"\uEC50";
                case syspulse::DebloatPillar::SystemAndUpdates: return L"\uE713";
            }
            return L"\uE713";
        }

        Border MakePillBadge(std::wstring const& text, const wchar_t* bgResourceKey) {
            Border b;
            b.CornerRadius(CornerRadiusHelper::FromUniformRadius(10));
            b.Padding(ThicknessHelper::FromLengths(8, 2, 8, 2));
            b.VerticalAlignment(VerticalAlignment::Center);
            if (auto br = ResBrush(bgResourceKey)) b.Background(br);
            TextBlock tb;
            tb.Text(text);
            tb.FontSize(11);
            tb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
            b.Child(tb);
            return b;
        }
    } // namespace

    void MainWindow::RenderDebloatPage()
    {
        if (!m_debloatScanDone && !m_debloatScanning) {
            StartDebloatScanAsync();
        }
        SetDebloatStep(m_debloatStep);
    }

    void MainWindow::StartDebloatScanAsync()
    {
        if (m_debloatScanning || m_debloatApplying) return;
        m_debloatScanning = true;
        DebloatScanRing().IsActive(true);
        DebloatScanRing().Visibility(Visibility::Visible);
        DebloatScanHeadline().Text(L"Scanning your PC for bloatware and active tracking...");
        DebloatScanSubtext().Text(L"Checking installed packages, telemetry policies, AI settings, and OEM apps.");
        DebloatRescanBtn().IsEnabled(false);

        auto dq = DispatcherQueue();
        auto weak = get_weak();
        std::thread([dq, weak]() {
            auto scan = syspulse::DebloatEngine::ScanSystem();
            dq.TryEnqueue([weak, scan = std::move(scan)]() mutable {
                auto self = weak.get();
                if (!self) return;

                self->m_debloatScan = std::move(scan);
                self->m_debloatLiveTweaks.clear();
                self->m_debloatSupportedTweaks.clear();
                for (const auto& ts : self->m_debloatScan.tweakStates) {
                    self->m_debloatLiveTweaks[ts.id] = ts.currentlyApplied;
                    self->m_debloatSupportedTweaks[ts.id] = ts.supportedOnBuild;
                }
                self->m_debloatLiveApps.clear();
                for (const auto& as : self->m_debloatScan.appStates) {
                    self->m_debloatLiveApps[as.primaryId] = as.installed;
                }

                self->m_debloatScanning = false;
                self->m_debloatScanDone = true;
                self->DebloatScanRing().IsActive(false);
                self->DebloatScanRing().Visibility(Visibility::Collapsed);
                self->DebloatRescanBtn().IsEnabled(true);

                // Update Hero Headline
                const std::wstring osName = self->m_debloatScan.isWindows11 ? L"Windows 11" : L"Windows 10";
                const uint32_t bloatTotal = self->m_debloatScan.installedSafeBloatCount + self->m_debloatScan.installedOemBloatCount;
                if (bloatTotal == 0 && self->m_debloatScan.activeRecommendedTweaksCount == 0) {
                    self->DebloatScanHeadline().Text(L"Your PC is already clean!");
                } else {
                    self->DebloatScanHeadline().Text(
                        L"Found " + std::to_wstring(bloatTotal) + L" bloat app(s) & " +
                        std::to_wstring(self->m_debloatScan.activeRecommendedTweaksCount) + L" active tracking/AI setting(s)");
                }

                std::wstring sub = osName + L" (Build " + std::to_wstring(self->m_debloatScan.windowsBuild) + L")";
                if (!self->m_debloatScan.oemManufacturer.empty()) {
                    sub += L"  •  Manufacturer: " + self->m_debloatScan.oemManufacturer;
                }
                if (self->m_debloatScan.installedOemBloatCount > 0) {
                    sub += L" (" + std::to_wstring(self->m_debloatScan.installedOemBloatCount) + L" OEM apps detected)";
                }
                if (!self->m_debloatScan.isAdmin) {
                    sub += L"  •  Tip: Run Argus as Administrator for system-wide policies & Restore Points.";
                }
                self->DebloatScanSubtext().Text(sub);

                // Update Preset Card stats
                auto recPlan = syspulse::DebloatEngine::BuildPresetPlan(syspulse::DebloatPreset::Recommended, self->m_debloatScan, true);
                auto privPlan = syspulse::DebloatEngine::BuildPresetPlan(syspulse::DebloatPreset::PrivacyAndAiFree, self->m_debloatScan, true);
                self->PresetRecommendedStats().Text(
                    std::to_wstring(recPlan.appIdsToRemove.size()) + L" apps  •  " +
                    std::to_wstring(recPlan.tweakIdsToApply.size()) + L" settings to clean");
                self->PresetPrivacyStats().Text(
                    std::to_wstring(privPlan.appIdsToRemove.size()) + L" apps  •  " +
                    std::to_wstring(privPlan.tweakIdsToApply.size()) + L" settings to clean");

                self->SelectDebloatPreset(self->m_debloatPreset);
                if (self->m_debloatStep == 2) {
                    self->RenderDebloatPillarRail();
                    self->RenderDebloatActivePillar();
                }
            });
        }).detach();
    }

    void MainWindow::SelectDebloatPreset(syspulse::DebloatPreset preset)
    {
        m_debloatPreset = preset;

        auto accent = ResBrush(L"AccentFillColorDefaultBrush");
        auto normal = ResBrush(L"CardStrokeColorDefaultBrush");

        auto styleCard = [&](Border const& card, bool selected) {
            card.BorderBrush(selected ? accent : normal);
            card.BorderThickness(ThicknessHelper::FromUniformLength(selected ? 2.0 : 1.0));
        };

        styleCard(PresetRecommendedCard(), preset == syspulse::DebloatPreset::Recommended);
        styleCard(PresetPrivacyCard(), preset == syspulse::DebloatPreset::PrivacyAndAiFree);
        styleCard(PresetCustomCard(), preset == syspulse::DebloatPreset::Custom);

        if (m_debloatScanDone && preset != syspulse::DebloatPreset::Custom) {
            auto plan = syspulse::DebloatEngine::BuildPresetPlan(preset, m_debloatScan, true);
            m_debloatSelectedApps.clear();
            m_debloatSelectedTweaks.clear();
            m_debloatUndoTweaks.clear();
            m_debloatForceRemoveEdge = false;

            for (const auto& a : plan.appIdsToRemove) m_debloatSelectedApps.insert(a);
            for (const auto& t : plan.tweakIdsToApply) m_debloatSelectedTweaks.insert(t);
        }

        UpdateDebloatFooter();
    }

    void MainWindow::SetDebloatStep(int step)
    {
        m_debloatStep = step;

        DebloatStep1View().Visibility(step == 1 ? Visibility::Visible : Visibility::Collapsed);
        DebloatStep2View().Visibility(step == 2 ? Visibility::Visible : Visibility::Collapsed);
        DebloatStep3View().Visibility(step == 3 ? Visibility::Visible : Visibility::Collapsed);
        DebloatSnapshotsView().Visibility(step == 4 ? Visibility::Visible : Visibility::Collapsed);
        DebloatFooterBar().Visibility((step == 4 || m_debloatApplying) ? Visibility::Collapsed : Visibility::Visible);

        auto accent = ResBrush(L"AccentFillColorDefaultBrush");
        auto neutral = ResBrush(L"LayerFillColorDefaultBrush");
        auto textPri = ResBrush(L"TextFillColorPrimaryBrush");
        SolidColorBrush whiteBrush(ColorHelper::FromArgb(255, 255, 255, 255));

        auto stylePill = [&](Border const& pill, TextBlock const& tb, bool active) {
            pill.Background(active ? accent : neutral);
            tb.Foreground(active ? static_cast<Brush>(whiteBrush) : textPri);
        };
        stylePill(DebloatStep1Pill(), DebloatStep1PillText(), step == 1);
        stylePill(DebloatStep2Pill(), DebloatStep2PillText(), step == 2);
        stylePill(DebloatStep3Pill(), DebloatStep3PillText(), step == 3);

        if (step == 2) {
            RenderDebloatPillarRail();
            RenderDebloatActivePillar();
        } else if (step == 3) {
            RenderDebloatReview();
        } else if (step == 4) {
            RenderDebloatSnapshots();
        }

        UpdateDebloatFooter();
    }

    void MainWindow::UpdateDebloatFooter()
    {
        const size_t appsCount = m_debloatSelectedApps.size() + (m_debloatForceRemoveEdge ? 1 : 0);
        const size_t tweaksCount = m_debloatSelectedTweaks.size() + m_debloatUndoTweaks.size();
        const size_t total = appsCount + tweaksCount;

        DebloatSelectionSummary().Text(
            L"Selected: " + std::to_wstring(appsCount) + L" app(s), " +
            std::to_wstring(tweaksCount) + L" setting(s)");

        DebloatBackBtn().Visibility((m_debloatStep == 2 || (m_debloatStep == 3 && !m_debloatApplying && DebloatDoneBox().Visibility() == Visibility::Collapsed))
                                        ? Visibility::Visible
                                        : Visibility::Collapsed);
        DebloatCustomizeBtn().Visibility(m_debloatStep == 1 ? Visibility::Visible : Visibility::Collapsed);

        if (m_debloatStep == 1 || m_debloatStep == 2) {
            DebloatPrimaryBtn().Visibility(Visibility::Visible);
            DebloatPrimaryBtn().Content(box_value(L"Review & Clean (" + std::to_wstring(total) + L")"));
            DebloatPrimaryBtn().IsEnabled(total > 0 && !m_debloatScanning);
        } else if (m_debloatStep == 3) {
            bool inReview = (DebloatReviewBox().Visibility() == Visibility::Visible);
            DebloatPrimaryBtn().Visibility(inReview ? Visibility::Visible : Visibility::Collapsed);
            DebloatPrimaryBtn().Content(box_value(L"Apply Changes Now"));
            DebloatPrimaryBtn().IsEnabled(total > 0 && !m_debloatApplying);
        }
    }

    void MainWindow::RenderDebloatPillarRail()
    {
        DebloatPillarRail().Children().Clear();

        constexpr syspulse::DebloatPillar kPillars[] = {
            syspulse::DebloatPillar::BloatApps,
            syspulse::DebloatPillar::PrivacyAndAds,
            syspulse::DebloatPillar::AiAndCopilot,
            syspulse::DebloatPillar::StartAndTaskbar,
            syspulse::DebloatPillar::ExplorerAndLook,
            syspulse::DebloatPillar::SystemAndUpdates,
        };

        auto accentBg = ResBrush(L"SystemFillColorAttentionBackgroundBrush");
        auto transparent = SolidColorBrush(ColorHelper::FromArgb(0, 0, 0, 0));

        for (auto p : kPillars) {
            size_t count = 0;
            if (p == syspulse::DebloatPillar::BloatApps) {
                count = m_debloatSelectedApps.size() + (m_debloatForceRemoveEdge ? 1 : 0);
            } else {
                for (const auto& t : syspulse::GetDebloatTweakCatalog()) {
                    if (t.pillar != p) continue;
                    if (m_debloatSelectedTweaks.count(t.id) || m_debloatUndoTweaks.count(t.id)) count++;
                }
            }

            Button btn;
            btn.HorizontalAlignment(HorizontalAlignment::Stretch);
            btn.HorizontalContentAlignment(HorizontalAlignment::Stretch);
            btn.Padding(ThicknessHelper::FromLengths(10, 9, 10, 9));
            btn.BorderThickness(ThicknessHelper::FromUniformLength(0));
            btn.Background(p == m_debloatActivePillar ? accentBg : static_cast<Brush>(transparent));

            Grid g;
            ColumnDefinition c1; c1.Width(GridLengthHelper::Auto());
            ColumnDefinition c2; c2.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c3; c3.Width(GridLengthHelper::Auto());
            g.ColumnDefinitions().Append(c1);
            g.ColumnDefinitions().Append(c2);
            g.ColumnDefinitions().Append(c3);
            g.ColumnSpacing(10);

            FontIcon ico;
            ico.Glyph(PillarGlyph(p));
            ico.FontSize(14);
            ico.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(ico, 0);
            g.Children().Append(ico);

            TextBlock lbl;
            lbl.Text(syspulse::GetPillarTitle(p));
            lbl.FontSize(13);
            lbl.FontWeight(p == m_debloatActivePillar
                               ? winrt::Microsoft::UI::Text::FontWeights::SemiBold()
                               : winrt::Microsoft::UI::Text::FontWeights::Normal());
            lbl.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(lbl, 1);
            g.Children().Append(lbl);

            if (count > 0) {
                auto badge = MakePillBadge(std::to_wstring(count), L"SystemFillColorSuccessBackgroundBrush");
                Grid::SetColumn(badge, 2);
                g.Children().Append(badge);
            }

            btn.Content(g);
            btn.Click([this, p](IInspectable const&, RoutedEventArgs const&) {
                m_debloatActivePillar = p;
                RenderDebloatPillarRail();
                RenderDebloatActivePillar();
            });
            DebloatPillarRail().Children().Append(btn);
        }
    }

    void MainWindow::RenderDebloatActivePillar()
    {
        DebloatPillarHeader().Text(syspulse::GetPillarTitle(m_debloatActivePillar));
        DebloatPillarSubheader().Text(syspulse::GetPillarSubtitle(m_debloatActivePillar));
        DebloatAppsFilterBar().Visibility(m_debloatActivePillar == syspulse::DebloatPillar::BloatApps ? Visibility::Visible : Visibility::Collapsed);

        auto container = DebloatPillarContent();
        container.Children().Clear();

        auto cardBg = ResBrush(L"CardBackgroundFillColorDefaultBrush");
        auto cardStroke = ResBrush(L"CardStrokeColorDefaultBrush");
        auto secText = ResBrush(L"TextFillColorSecondaryBrush");

        // ==================== PILLAR 1: BLOAT APPS ====================
        if (m_debloatActivePillar == syspulse::DebloatPillar::BloatApps) {
            const std::wstring filter = ToLowerW(DebloatAppsSearchBox().Text().c_str());
            const bool showNotInstalled = DebloatShowNotInstalledCb().IsChecked().GetBoolean();

            auto buildAppExpander = [&](std::wstring const& title, syspulse::AppCategory cat, bool defaultExpanded) {
                StackPanel listPanel;
                listPanel.Spacing(6);
                int matchedCount = 0;

                for (const auto& app : syspulse::GetDebloatAppCatalog()) {
                    if (app.category != cat) continue;
                    const bool installed = m_debloatLiveApps.count(app.primaryId) ? m_debloatLiveApps[app.primaryId] : false;
                    if (!installed && !showNotInstalled) continue;
                    if (!filter.empty()) {
                        if (ToLowerW(app.displayName).find(filter) == std::wstring::npos &&
                            ToLowerW(app.primaryId).find(filter) == std::wstring::npos &&
                            ToLowerW(app.description).find(filter) == std::wstring::npos) {
                            continue;
                        }
                    }

                    matchedCount++;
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
                    cb.IsChecked(m_debloatSelectedApps.count(app.primaryId) > 0);
                    cb.IsEnabled(installed);
                    std::wstring pid = app.primaryId;
                    cb.Click([this, pid, cb](IInspectable const&, RoutedEventArgs const&) {
                        if (cb.IsChecked().GetBoolean()) m_debloatSelectedApps.insert(pid);
                        else m_debloatSelectedApps.erase(pid);
                        RenderDebloatPillarRail();
                        UpdateDebloatFooter();
                    });
                    Grid::SetColumn(cb, 0);
                    row.Children().Append(cb);

                    StackPanel info;
                    info.Spacing(1);
                    TextBlock nameTb;
                    nameTb.Text(app.displayName);
                    nameTb.FontSize(13);
                    nameTb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
                    info.Children().Append(nameTb);

                    if (!app.description.empty()) {
                        TextBlock descTb;
                        descTb.Text(app.description);
                        descTb.FontSize(11);
                        descTb.Foreground(secText);
                        descTb.TextWrapping(TextWrapping::Wrap);
                        info.Children().Append(descTb);
                    }
                    Grid::SetColumn(info, 1);
                    row.Children().Append(info);

                    StackPanel badges;
                    badges.Orientation(Orientation::Horizontal);
                    badges.Spacing(6);
                    if (!installed) {
                        badges.Children().Append(MakePillBadge(L"Not Installed", L"LayerFillColorDefaultBrush"));
                    } else if (cat == syspulse::AppCategory::UnsafeSystem) {
                        badges.Children().Append(MakePillBadge(L"Caution", L"SystemFillColorCriticalBackgroundBrush"));
                    } else if (!app.oemVendor.empty()) {
                        badges.Children().Append(MakePillBadge(app.oemVendor, L"SystemFillColorAttentionBackgroundBrush"));
                    } else {
                        badges.Children().Append(MakePillBadge(L"Installed", L"SystemFillColorSuccessBackgroundBrush"));
                    }
                    Grid::SetColumn(badges, 2);
                    row.Children().Append(badges);

                    listPanel.Children().Append(row);
                }

                if (matchedCount == 0) return;

                Expander exp;
                exp.Header(box_value(title + L" (" + std::to_wstring(matchedCount) + L")"));
                exp.HorizontalAlignment(HorizontalAlignment::Stretch);
                exp.HorizontalContentAlignment(HorizontalAlignment::Stretch);
                exp.IsExpanded(defaultExpanded);
                exp.Content(listPanel);
                container.Children().Append(exp);
            };

            buildAppExpander(L"Safe to Remove (Bloatware & Pre-installed)", syspulse::AppCategory::SafeBloat, true);
            std::wstring oemTitle = L"OEM Software";
            if (!m_debloatScan.oemManufacturer.empty()) oemTitle += L" — " + m_debloatScan.oemManufacturer;
            buildAppExpander(oemTitle, syspulse::AppCategory::OemSoftware, m_debloatScan.installedOemBloatCount > 0);
            buildAppExpander(L"Xbox & Gaming Apps", syspulse::AppCategory::XboxGaming, false);
            buildAppExpander(L"Optional Built-in Windows Apps", syspulse::AppCategory::OptionalWindows, false);
            buildAppExpander(L"System & Caution Apps (Not Recommended)", syspulse::AppCategory::UnsafeSystem, false);

            // Collapsed Danger Zone for Force Remove Edge
            Expander dangerExp;
            dangerExp.Header(box_value(L"Danger Zone — Force Uninstall Microsoft Edge"));
            dangerExp.HorizontalAlignment(HorizontalAlignment::Stretch);
            dangerExp.HorizontalContentAlignment(HorizontalAlignment::Stretch);
            dangerExp.IsExpanded(false);

            StackPanel dangerBody;
            dangerBody.Spacing(8);
            TextBlock warnTb;
            warnTb.Text(L"Not recommended for most users. Some Windows components rely on Edge/WebView2. Only enable if you explicitly want Edge forcefully removed.");
            warnTb.FontSize(12);
            warnTb.Foreground(secText);
            warnTb.TextWrapping(TextWrapping::Wrap);
            dangerBody.Children().Append(warnTb);

            ToggleSwitch edgeTs;
            edgeTs.Header(box_value(L"Forcefully uninstall Microsoft Edge"));
            edgeTs.IsOn(m_debloatForceRemoveEdge);
            edgeTs.Toggled([this, edgeTs](IInspectable const&, RoutedEventArgs const&) {
                m_debloatForceRemoveEdge = edgeTs.IsOn();
                RenderDebloatPillarRail();
                UpdateDebloatFooter();
            });
            dangerBody.Children().Append(edgeTs);
            dangerExp.Content(dangerBody);
            container.Children().Append(dangerExp);

            if (container.Children().Size() <= 1) {
                TextBlock emptyTb;
                emptyTb.Text(L"No matching installed bloatware apps found on this PC.");
                emptyTb.Foreground(secText);
                container.Children().InsertAt(0, emptyTb);
            }
            return;
        }

        // ==================== PILLARS 2-6: TWEAK CARDS & DROPDOWN GROUPS ====================
        auto makeTweakCard = [&](const syspulse::TweakSpec& t) -> Border {
            const bool liveApplied = m_debloatLiveTweaks.count(t.id) ? m_debloatLiveTweaks[t.id] : false;
            const bool desiredOn = (liveApplied && !m_debloatUndoTweaks.count(t.id)) || m_debloatSelectedTweaks.count(t.id);

            Border card;
            card.CornerRadius(CornerRadiusHelper::FromUniformRadius(8));
            card.Padding(ThicknessHelper::FromLengths(14, 10, 14, 10));
            card.Background(cardBg);
            card.BorderBrush(cardStroke);
            card.BorderThickness(ThicknessHelper::FromUniformLength(1));

            Grid g;
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::Auto());
            g.ColumnDefinitions().Append(c1);
            g.ColumnDefinitions().Append(c2);
            g.ColumnSpacing(12);

            StackPanel textCol;
            textCol.Spacing(3);
            StackPanel titleRow;
            titleRow.Orientation(Orientation::Horizontal);
            titleRow.Spacing(8);

            TextBlock titleTb;
            titleTb.Text(t.label);
            titleTb.FontSize(13);
            titleTb.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
            titleTb.VerticalAlignment(VerticalAlignment::Center);
            titleRow.Children().Append(titleTb);

            if (liveApplied) {
                const bool isPositiveFeature =
                    (t.id.rfind(L"Enable", 0) == 0 && t.kind != syspulse::TweakKind::OptionalFeature) ||
                    (t.id.rfind(L"Show", 0) == 0) ||
                    (t.id.rfind(L"Add", 0) == 0);
                titleRow.Children().Append(MakePillBadge(
                    isPositiveFeature ? L"Enabled" : L"Already Clean",
                    L"SystemFillColorSuccessBackgroundBrush"));
            }
            if (t.requiresReboot) {
                titleRow.Children().Append(MakePillBadge(L"Reboot", L"SystemFillColorCautionBackgroundBrush"));
            }
            if (t.safety == syspulse::DebloatSafety::Caution) {
                titleRow.Children().Append(MakePillBadge(L"Caution", L"SystemFillColorCriticalBackgroundBrush"));
            }
            textCol.Children().Append(titleRow);

            if (!t.description.empty()) {
                TextBlock descTb;
                descTb.Text(t.description);
                descTb.FontSize(12);
                descTb.Foreground(secText);
                descTb.TextWrapping(TextWrapping::Wrap);
                textCol.Children().Append(descTb);
            }
            Grid::SetColumn(textCol, 0);
            g.Children().Append(textCol);

            ToggleSwitch ts;
            ts.MinWidth(44);
            ts.OnContent(box_value(L""));
            ts.OffContent(box_value(L""));
            ts.VerticalAlignment(VerticalAlignment::Center);

            std::wstring tid = t.id;
            bool canUndo = !t.undoOps.empty() || t.kind == syspulse::TweakKind::StoreSearchAcl ||
                           t.kind == syspulse::TweakKind::OptionalFeature || t.kind == syspulse::TweakKind::ServiceManualStart;

            auto initializing = std::make_shared<bool>(true);
            ts.IsOn(desiredOn);
            ts.Loaded([initializing, desiredOn, ts](IInspectable const&, RoutedEventArgs const&) {
                *initializing = true;
                ts.IsOn(desiredOn);
                *initializing = false;
            });

            ts.Toggled([this, tid, liveApplied, canUndo, initializing, ts](IInspectable const&, RoutedEventArgs const&) {
                if (*initializing) return;
                bool on = ts.IsOn();
                m_debloatSelectedTweaks.erase(tid);
                m_debloatUndoTweaks.erase(tid);
                if (on && !liveApplied) {
                    m_debloatSelectedTweaks.insert(tid);
                } else if (!on && liveApplied && canUndo) {
                    m_debloatUndoTweaks.insert(tid);
                }
                RenderDebloatPillarRail();
                UpdateDebloatFooter();
            });
            *initializing = false;
            Grid::SetColumn(ts, 1);
            g.Children().Append(ts);

            card.Child(g);
            return card;
        };

        // Group mutually exclusive tweaks into single clean ComboBoxes
        std::map<std::wstring, std::vector<const syspulse::TweakSpec*>> groups;
        std::vector<const syspulse::TweakSpec*> primaryTweaks;
        std::vector<const syspulse::TweakSpec*> advancedTweaks;

        for (const auto& t : syspulse::GetDebloatTweakCatalog()) {
            if (t.pillar != m_debloatActivePillar) continue;
            bool supported = m_debloatSupportedTweaks.count(t.id) ? m_debloatSupportedTweaks[t.id] : true;
            if (!supported) continue;

            if (!t.groupId.empty()) {
                groups[t.groupId].push_back(&t);
            } else if (t.isAdvanced) {
                advancedTweaks.push_back(&t);
            } else {
                primaryTweaks.push_back(&t);
            }
        }

        // Render primary single-toggle tweaks
        for (const auto* t : primaryTweaks) {
            container.Children().Append(makeTweakCard(*t));
        }

        // Render mutually exclusive groups as clean ComboBox SettingsCards
        for (const auto& [gid, items] : groups) {
            if (items.empty()) continue;
            Border card;
            card.CornerRadius(CornerRadiusHelper::FromUniformRadius(8));
            card.Padding(ThicknessHelper::FromLengths(14, 10, 14, 10));
            card.Background(cardBg);
            card.BorderBrush(cardStroke);
            card.BorderThickness(ThicknessHelper::FromUniformLength(1));

            Grid g;
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::Auto());
            g.ColumnDefinitions().Append(c1);
            g.ColumnDefinitions().Append(c2);
            g.ColumnSpacing(12);

            TextBlock lbl;
            lbl.Text(items[0]->groupLabel.empty() ? gid : items[0]->groupLabel);
            lbl.FontSize(13);
            lbl.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
            lbl.VerticalAlignment(VerticalAlignment::Center);
            Grid::SetColumn(lbl, 0);
            g.Children().Append(lbl);

            ComboBox combo;
            combo.MinWidth(230);
            combo.Items().Append(box_value(L"Keep current Windows setting"));
            int selectedIdx = 0;
            for (size_t i = 0; i < items.size(); ++i) {
                combo.Items().Append(box_value(items[i]->label));
                if (m_debloatSelectedTweaks.count(items[i]->id)) {
                    selectedIdx = static_cast<int>(i + 1);
                }
            }
            combo.SelectedIndex(selectedIdx);

            std::vector<std::wstring> optionIds;
            for (const auto* it : items) optionIds.push_back(it->id);
            combo.SelectionChanged([this, optionIds, combo](IInspectable const&, SelectionChangedEventArgs const&) {
                for (const auto& oid : optionIds) m_debloatSelectedTweaks.erase(oid);
                int idx = combo.SelectedIndex();
                if (idx > 0 && static_cast<size_t>(idx - 1) < optionIds.size()) {
                    m_debloatSelectedTweaks.insert(optionIds[idx - 1]);
                }
                RenderDebloatPillarRail();
                UpdateDebloatFooter();
            });

            Grid::SetColumn(combo, 1);
            g.Children().Append(combo);
            card.Child(g);
            container.Children().Append(card);
        }

        // Progressive Disclosure: tuck advanced tweaks into a single collapsed Expander
        if (!advancedTweaks.empty()) {
            Expander advExp;
            advExp.Header(box_value(L"More options (" + std::to_wstring(advancedTweaks.size()) + L")"));
            advExp.HorizontalAlignment(HorizontalAlignment::Stretch);
            advExp.HorizontalContentAlignment(HorizontalAlignment::Stretch);
            advExp.IsExpanded(false);

            StackPanel advList;
            advList.Spacing(8);
            for (const auto* t : advancedTweaks) {
                advList.Children().Append(makeTweakCard(*t));
            }
            advExp.Content(advList);
            container.Children().Append(advExp);
        }
    }

    syspulse::DebloatPlan MainWindow::BuildCurrentDebloatPlan()
    {
        syspulse::DebloatPlan plan;
        plan.createRestorePoint = DebloatRestorePointCb().IsChecked().GetBoolean();
        plan.forceRemoveEdge = m_debloatForceRemoveEdge;
        for (const auto& a : m_debloatSelectedApps) plan.appIdsToRemove.push_back(a);
        for (const auto& t : m_debloatSelectedTweaks) plan.tweakIdsToApply.push_back(t);
        for (const auto& u : m_debloatUndoTweaks) plan.tweakIdsToUndo.push_back(u);
        return plan;
    }

    void MainWindow::RenderDebloatReview()
    {
        DebloatReviewBox().Visibility(Visibility::Visible);
        DebloatProgressBox().Visibility(Visibility::Collapsed);
        DebloatDoneBox().Visibility(Visibility::Collapsed);

        auto plan = BuildCurrentDebloatPlan();
        int rebootCount = 0;
        for (const auto& tid : plan.tweakIdsToApply) {
            if (const auto* s = syspulse::FindDebloatTweak(tid)) {
                if (s->requiresReboot) rebootCount++;
            }
        }

        std::wstring summary = L"Argus will remove " + std::to_wstring(plan.appIdsToRemove.size() + (plan.forceRemoveEdge ? 1 : 0)) +
                               L" app(s), apply " + std::to_wstring(plan.tweakIdsToApply.size()) +
                               L" setting(s), and restore " + std::to_wstring(plan.tweakIdsToUndo.size()) + L" setting(s).";
        if (rebootCount > 0) {
            summary += L"  (" + std::to_wstring(rebootCount) + L" change(s) take full effect after a restart.)";
        }
        DebloatReviewSummaryText().Text(summary);

        auto list = DebloatReviewItemsList();
        list.Children().Clear();

        auto addLine = [&](std::wstring const& text) {
            TextBlock tb;
            tb.Text(text);
            tb.FontSize(12);
            tb.TextWrapping(TextWrapping::Wrap);
            list.Children().Append(tb);
        };

        if (plan.createRestorePoint) addLine(L"• Create Windows System Restore Point (plus exact Registry Snapshot)");
        else addLine(L"• Save exact pre-change Registry Snapshot for 1-click undo");

        for (const auto& tid : plan.tweakIdsToApply) {
            if (const auto* s = syspulse::FindDebloatTweak(tid)) addLine(L"• Apply: " + s->label);
        }
        for (const auto& tid : plan.tweakIdsToUndo) {
            if (const auto* s = syspulse::FindDebloatTweak(tid)) addLine(L"• Restore: " + s->label);
        }
        for (const auto& aid : plan.appIdsToRemove) {
            if (const auto* a = syspulse::FindDebloatApp(aid)) addLine(L"• Remove App: " + a->displayName);
        }
        if (plan.forceRemoveEdge) addLine(L"• Forcefully Uninstall Microsoft Edge");
    }

    void MainWindow::ExecuteDebloatPlanAsync()
    {
        if (m_debloatApplying) return;
        m_debloatApplying = true;
        m_debloatCancelRequested.store(false);

        DebloatReviewBox().Visibility(Visibility::Collapsed);
        DebloatProgressBox().Visibility(Visibility::Visible);
        DebloatDoneBox().Visibility(Visibility::Collapsed);
        DebloatFooterBar().Visibility(Visibility::Collapsed);
        DebloatCancelBtn().IsEnabled(true);
        DebloatProgressBar().Value(0);
        DebloatProgressTitle().Text(L"Applying changes...");
        DebloatProgressDetail().Text(L"Starting native WinAPI cleanup...");
        DebloatLiveLogText().Text(L"");

        auto plan = BuildCurrentDebloatPlan();
        auto dq = DispatcherQueue();
        auto weak = get_weak();

        std::thread([plan = std::move(plan), dq, weak]() {
            auto res = syspulse::DebloatEngine::ExecutePlan(
                plan,
                [dq, weak](const syspulse::DebloatProgress& p) {
                    dq.TryEnqueue([weak, p]() {
                        auto self = weak.get();
                        if (!self) return;
                        double pct = (p.totalSteps > 0) ? (100.0 * p.stepIndex / p.totalSteps) : 100.0;
                        self->DebloatProgressBar().Value(pct);
                        self->DebloatProgressTitle().Text(
                            L"Step " + std::to_wstring(p.stepIndex) + L" of " + std::to_wstring(p.totalSteps));
                        self->DebloatProgressDetail().Text(p.currentAction);
                        std::wstring prev = self->DebloatLiveLogText().Text().c_str();
                        self->DebloatLiveLogText().Text(prev + p.currentAction + L"\n");
                    });
                },
                [weak]() -> bool {
                    auto self = weak.get();
                    return self ? self->m_debloatCancelRequested.load() : true;
                });

            dq.TryEnqueue([weak, res = std::move(res)]() {
                auto self = weak.get();
                if (!self) return;
                self->m_debloatApplying = false;
                self->DebloatProgressBox().Visibility(Visibility::Collapsed);
                self->DebloatDoneBox().Visibility(Visibility::Visible);

                if (res.cancelled) {
                    self->DebloatDoneTitle().Text(L"Cleanup Cancelled");
                } else if (res.failures > 0) {
                    self->DebloatDoneTitle().Text(L"Cleanup Finished with " + std::to_wstring(res.failures) + L" Warning(s)");
                } else {
                    self->DebloatDoneTitle().Text(L"Cleanup Complete!");
                }

                std::wstring sum = L"Removed " + std::to_wstring(res.appsRemoved) + L" app(s), applied " +
                                   std::to_wstring(res.tweaksApplied) + L" setting(s), restored " +
                                   std::to_wstring(res.tweaksUndone) + L" setting(s).";
                if (!res.snapshotId.empty()) sum += L" Snapshot saved: " + res.snapshotId + L".";
                if (res.rebootRequired) sum += L" Please restart Windows for all changes to take full effect.";
                self->DebloatDoneSummary().Text(sum);

                self->DebloatRestartExplorerBtn().Visibility(
                    res.explorerRestartRecommended ? Visibility::Visible : Visibility::Collapsed);

                std::wstring logAll;
                for (const auto& l : res.logs) logAll += l + L"\n";
                for (const auto& e : res.errors) logAll += e + L"\n";
                self->DebloatDoneLogText().Text(logAll);

                self->ShowBanner(
                    res.failures == 0 ? InfoBarSeverity::Success : InfoBarSeverity::Warning,
                    L"Clear Bloatware",
                    sum);
            });
        }).detach();
    }

    void MainWindow::RenderDebloatSnapshots()
    {
        auto list = DebloatSnapshotsList();
        list.Children().Clear();

        auto snaps = syspulse::DebloatEngine::ListSnapshots();
        auto cardBg = ResBrush(L"CardBackgroundFillColorDefaultBrush");
        auto cardStroke = ResBrush(L"CardStrokeColorDefaultBrush");
        auto secText = ResBrush(L"TextFillColorSecondaryBrush");

        if (snaps.empty()) {
            TextBlock emptyTb;
            emptyTb.Text(L"No snapshots saved yet. Snapshots are created automatically whenever you apply settings.");
            emptyTb.Foreground(secText);
            list.Children().Append(emptyTb);
            return;
        }

        for (const auto& s : snaps) {
            Border card;
            card.CornerRadius(CornerRadiusHelper::FromUniformRadius(8));
            card.Padding(ThicknessHelper::FromLengths(14, 12, 14, 12));
            card.Background(cardBg);
            card.BorderBrush(cardStroke);
            card.BorderThickness(ThicknessHelper::FromUniformLength(1));

            Grid g;
            ColumnDefinition c1; c1.Width(GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
            ColumnDefinition c2; c2.Width(GridLengthHelper::Auto());
            g.ColumnDefinitions().Append(c1);
            g.ColumnDefinitions().Append(c2);

            StackPanel info;
            info.Spacing(2);
            TextBlock t1;
            t1.Text(s.timestamp + L"  (" + std::to_wstring(s.registryEntryCount) + L" registry values)");
            t1.FontWeight(winrt::Microsoft::UI::Text::FontWeights::SemiBold());
            info.Children().Append(t1);

            TextBlock t2;
            t2.Text(s.summary);
            t2.FontSize(12);
            t2.Foreground(secText);
            info.Children().Append(t2);
            Grid::SetColumn(info, 0);
            g.Children().Append(info);

            Button restoreBtn;
            restoreBtn.Content(box_value(L"Restore Exact State"));
            restoreBtn.VerticalAlignment(VerticalAlignment::Center);
            std::wstring path = s.path;
            restoreBtn.Click([this, path](IInspectable const&, RoutedEventArgs const&) {
                std::wstring msg;
                bool ok = syspulse::DebloatEngine::RestoreSnapshot(path, msg);
                ShowBanner(ok ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Snapshot Restore", msg);
                StartDebloatScanAsync();
            });
            Grid::SetColumn(restoreBtn, 1);
            g.Children().Append(restoreBtn);

            card.Child(g);
            list.Children().Append(card);
        }
    }

    // ==================== EVENT HANDLERS ====================

    void MainWindow::OnDebloatRescanClick(IInspectable const&, RoutedEventArgs const&) { StartDebloatScanAsync(); }

    void MainWindow::OnDebloatOpenSnapshotsClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_debloatStep != 4) m_debloatReturnStep = m_debloatStep;
        SetDebloatStep(4);
    }

    void MainWindow::OnDebloatCloseSnapshotsClick(IInspectable const&, RoutedEventArgs const&)
    {
        SetDebloatStep(m_debloatReturnStep);
    }

    void MainWindow::OnPresetRecommendedPressed(IInspectable const&, PointerRoutedEventArgs const&)
    {
        SelectDebloatPreset(syspulse::DebloatPreset::Recommended);
    }

    void MainWindow::OnPresetPrivacyPressed(IInspectable const&, PointerRoutedEventArgs const&)
    {
        SelectDebloatPreset(syspulse::DebloatPreset::PrivacyAndAiFree);
    }

    void MainWindow::OnPresetCustomPressed(IInspectable const&, PointerRoutedEventArgs const&)
    {
        SelectDebloatPreset(syspulse::DebloatPreset::Custom);
        SetDebloatStep(2);
    }

    void MainWindow::OnDebloatAppsSearchChanged(IInspectable const&, TextChangedEventArgs const&)
    {
        if (m_debloatActivePillar == syspulse::DebloatPillar::BloatApps) RenderDebloatActivePillar();
    }

    void MainWindow::OnDebloatShowNotInstalledClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_debloatActivePillar == syspulse::DebloatPillar::BloatApps) RenderDebloatActivePillar();
    }

    void MainWindow::OnDebloatBackClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_debloatStep == 3) SetDebloatStep(m_debloatPreset == syspulse::DebloatPreset::Custom ? 2 : 1);
        else if (m_debloatStep == 2) SetDebloatStep(1);
    }

    void MainWindow::OnDebloatCustomizeClick(IInspectable const&, RoutedEventArgs const&)
    {
        SetDebloatStep(2);
    }

    void MainWindow::OnDebloatPrimaryClick(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_debloatStep == 1 || m_debloatStep == 2) {
            SetDebloatStep(3);
        } else if (m_debloatStep == 3) {
            ExecuteDebloatPlanAsync();
        }
    }

    void MainWindow::OnDebloatCancelClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_debloatCancelRequested.store(true);
        DebloatCancelBtn().IsEnabled(false);
        DebloatProgressDetail().Text(L"Cancelling after current step...");
    }

    void MainWindow::OnDebloatRestartExplorerClick(IInspectable const&, RoutedEventArgs const&)
    {
        std::wstring msg;
        bool ok = syspulse::DebloatEngine::RestartExplorer(msg);
        ShowBanner(ok ? InfoBarSeverity::Success : InfoBarSeverity::Warning, L"Explorer Restart", msg);
    }

    void MainWindow::OnDebloatFinishClick(IInspectable const&, RoutedEventArgs const&)
    {
        m_debloatSelectedApps.clear();
        m_debloatSelectedTweaks.clear();
        m_debloatUndoTweaks.clear();
        m_debloatForceRemoveEdge = false;
        SetDebloatStep(1);
        StartDebloatScanAsync();
    }
}
