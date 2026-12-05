#include "syspulse/debloat_catalog.hpp"
#include <unordered_map>

namespace syspulse {

std::wstring GetPillarTitle(DebloatPillar pillar) {
    switch (pillar) {
        case DebloatPillar::BloatApps:        return L"Bloat Apps";
        case DebloatPillar::PrivacyAndAds:    return L"Privacy & Ads";
        case DebloatPillar::AiAndCopilot:     return L"AI & Copilot";
        case DebloatPillar::StartAndTaskbar:  return L"Start & Taskbar";
        case DebloatPillar::ExplorerAndLook:  return L"Explorer & Look";
        case DebloatPillar::SystemAndUpdates: return L"System & Updates";
    }
    return L"Other";
}

std::wstring GetPillarSubtitle(DebloatPillar pillar) {
    switch (pillar) {
        case DebloatPillar::BloatApps:        return L"Pre-installed Microsoft, OEM, and promotional apps currently on this PC.";
        case DebloatPillar::PrivacyAndAds:    return L"Telemetry, diagnostic data, ad IDs, lock screen tips, and browser ads.";
        case DebloatPillar::AiAndCopilot:     return L"Windows Copilot, Recall snapshots, AI services, and browser/app AI.";
        case DebloatPillar::StartAndTaskbar:  return L"Start menu clutter, Bing search, Widgets, taskbar alignment and buttons.";
        case DebloatPillar::ExplorerAndLook:  return L"File extensions, classic context menu, Dark Mode, and navigation pane.";
        case DebloatPillar::SystemAndUpdates: return L"Windows Update control, input feel, gaming overlays, Sandbox & WSL.";
    }
    return L"";
}

const std::vector<TweakSpec>& GetDebloatTweakCatalog() {
    static const std::vector<TweakSpec> catalog = []() {
        std::vector<TweakSpec> v;
        v.reserve(104);
        {
            TweakSpec t;
            t.id = L"DisableTelemetry";
            t.label = L"Disable telemetry, tracking & targeted ads";
            t.description = L"This setting disables telemetry, diagnostic data collection, activity history, app-launch tracking, targeted ads and more. It limits the data that is sent to Microsoft about your device and usage. If you are a Windows Insider, updates may be blocked until optional diagnostic data collection is turned back on.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryAndTasks;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", L"Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Privacy", L"TailoredExperiencesWithDiagnosticDataEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Speech_OneCore\\Settings\\OnlineSpeechPrivacy", L"HasAccepted", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Input\\TIPC", L"Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization", L"RestrictImplicitInkCollection", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization", L"RestrictImplicitTextCollection", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization\\TrainedDataStore", L"HarvestContacts", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Personalization\\Settings", L"AcceptedPrivacyPolicy", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\DataCollection", L"AllowTelemetry", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_TrackProgs", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\System", L"PublishUserActivities", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Siuf\\Rules", L"NumberOfSIUFInPeriod", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Siuf\\Rules", L"PeriodInNanoSeconds", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"PersonalizationReportingEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DiagnosticData", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\DiagTrack", L"Start", RegOpKind::SetDword, 4u, L"", {} },
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\WerSvc", L"Start", RegOpKind::SetDword, 4u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Spynet", L"SubmitSamplesConsent", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo", L"Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Privacy", L"TailoredExperiencesWithDiagnosticDataEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Speech_OneCore\\Settings\\OnlineSpeechPrivacy", L"HasAccepted", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Input\\TIPC", L"Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization", L"RestrictImplicitInkCollection", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization", L"RestrictImplicitTextCollection", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\InputPersonalization\\TrainedDataStore", L"HarvestContacts", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Personalization\\Settings", L"AcceptedPrivacyPolicy", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Diagnostics\\DiagTrack", L"ShowedToastAtLevel", RegOpKind::SetDword, 3u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\DataCollection", L"AllowTelemetry", RegOpKind::SetDword, 3u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\DataCollection", L"MaxTelemetryAllowed", RegOpKind::SetDword, 3u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_TrackProgs", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\System", L"PublishUserActivities", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Siuf\\Rules", L"NumberOfSIUFInPeriod", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Siuf\\Rules", L"PeriodInNanoSeconds", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"PersonalizationReportingEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DiagnosticData", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\DiagTrack", L"Start", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\WerSvc", L"Start", RegOpKind::SetDword, 3u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Spynet", L"SubmitSamplesConsent", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableSuggestions";
            t.label = L"Disable tips, tricks & suggested content throughout Windows";
            t.description = L"This setting removes many annoying distractions from Windows. This includes things like notifications, reminders, ads and other interruptions. It also prevents automated installation of suggested apps.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-310093Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338388Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SystemPaneSuggestionsEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_IrisRecommendations", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338389Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SoftLandingEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338393Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353694Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353696Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353698Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\SystemSettings\\AccountNotifications", L"EnableAccountNotifications", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\UserProfileEngagement", L"ScoobeSystemSettingEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowSyncProviderNotifications", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SilentInstalledAppsEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings\\Windows.SystemToast.Suggested", L"Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Mobility", L"OptedIn", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_AccountNotifications", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings\\Windows.SystemToast.BackupReminder", L"Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableCopilotPinScreen", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", L"HideRecommendedPersonalizedSites", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-310093Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338388Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SystemPaneSuggestionsEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_IrisRecommendations", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338389Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SoftLandingEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338393Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353694Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353696Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-353698Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\SystemSettings\\AccountNotifications", L"EnableAccountNotifications", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\UserProfileEngagement", L"ScoobeSystemSettingEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowSyncProviderNotifications", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SilentInstalledAppsEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings\\Windows.SystemToast.Suggested", L"Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Mobility", L"OptedIn", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_AccountNotifications", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings\\Windows.SystemToast.BackupReminder", L"Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\WindowsBackup", L"DisableMonitoring", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableCopilotPinScreen", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", L"HideRecommendedPersonalizedSites", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableNotifications";
            t.label = L"Disable Windows system and app notifications";
            t.description = L"Disables native Windows system and app notifications, this includes notifications from apps like Discord, WhatsApp, Teams, and Slack.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Caution;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\PushNotifications", L"ToastEnabled", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\PushNotifications", L"ToastEnabled", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableLocationServices";
            t.label = L"Disable Windows location services & app location access";
            t.description = L"This will turn off Windows Location Services and deny apps access to your location. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Optional;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\LocationAndSensors", L"DisableLocation", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\LocationAndSensors", L"DisableLocation", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableFindMyDevice";
            t.label = L"Disable Find My Device location tracking";
            t.description = L"This will turn off the 'Find My Device' feature, which periodically sends your device's location to Microsoft. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Optional;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\FindMyDevice", L"AllowFindMyDevice", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\FindMyDevice", L"AllowFindMyDevice", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableLockscreenTips";
            t.label = L"Disable tips & tricks on the lock screen";
            t.description = L"This will turn off the lockscreen spotlight option and disable the tips, tricks and fun facts that appear on the lock screen.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338387Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"RotatingLockScreenOverlayEnabled", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338387Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"RotatingLockScreenOverlayEnabled", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableDesktopSpotlight";
            t.label = L"Enable Windows spotlight desktop background and shortcut";
            t.description = L"Restores the Windows spotlight desktop background and the 'Learn about this picture' shortcut.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DesktopSpotlight";
            t.groupLabel = L"Windows spotlight on the desktop";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableSpotlightCollectionOnDesktop", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel", L"{2cc5ca98-6485-489a-920e-b3e88a6ccce3}", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableDesktopSpotlight";
            t.label = L"Disable Windows spotlight desktop background";
            t.description = L"Turns off Windows spotlight for the desktop background, which displays rotating images and may show tips and fun facts. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DesktopSpotlight";
            t.groupLabel = L"Windows spotlight on the desktop";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableSpotlightCollectionOnDesktop", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel", L"{2cc5ca98-6485-489a-920e-b3e88a6ccce3}", RegOpKind::DeleteValue, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableSpotlightCollectionOnDesktop", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel", L"{2cc5ca98-6485-489a-920e-b3e88a6ccce3}", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideDesktopSpotlightIcon";
            t.label = L"Hide the 'Learn about this picture' desktop shortcut";
            t.description = L"Hides the 'Learn about this picture' desktop shortcut while keeping Windows spotlight wallpaper rotation enabled. It does not disable Windows spotlight.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DesktopSpotlight";
            t.groupLabel = L"Windows spotlight on the desktop";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableSpotlightCollectionOnDesktop", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel", L"{2cc5ca98-6485-489a-920e-b3e88a6ccce3}", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel", L"{2cc5ca98-6485-489a-920e-b3e88a6ccce3}", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableEdgeAds";
            t.label = L"Disable ads, suggestions and newsfeed in Edge";
            t.description = L"This will turn off various distractions from Microsoft Edge such as ads, suggestions and the MSN news feed. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageContentEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageHideDefaultTopSites", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeShoppingAssistantEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"TabServicesEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"AlternateErrorPagesEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"UserFeedbackAllowed", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowRecommendationsEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"WalletDonationEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"HideFirstRunExperience", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowMicrosoftRewards", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DefaultBrowserSettingEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DefaultBrowserSettingsCampaignEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"SpotlightExperiencesAndRecommendationsEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowAcrobatSubscriptionButton", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageContentEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageHideDefaultTopSites", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeShoppingAssistantEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"TabServicesEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"AlternateErrorPagesEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"UserFeedbackAllowed", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowRecommendationsEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"WalletDonationEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"HideFirstRunExperience", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowMicrosoftRewards", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DefaultBrowserSettingEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DefaultBrowserSettingsCampaignEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"SpotlightExperiencesAndRecommendationsEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ShowAcrobatSubscriptionButton", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableCopilot";
            t.label = L"Disable Microsoft Copilot";
            t.description = L"This will disable and uninstall Microsoft Copilot, Windows' built-in AI assistant.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryAndAppx;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowCopilotButton", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsCopilot", L"TurnOffWindowsCopilot", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsCopilot", L"TurnOffWindowsCopilot", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowCopilotButton", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsCopilot", L"TurnOffWindowsCopilot", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsCopilot", L"TurnOffWindowsCopilot", RegOpKind::DeleteValue, 0, L"", {} },
            };
            t.extraTargets = { L"Microsoft.Copilot", L"XP9CXNGPPJ97XX" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableRecall";
            t.label = L"Disable Windows Recall";
            t.description = L"This will disable Windows Recall, an AI-powered feature that provides quick access to recently used files, apps and activities. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableAIDataAnalysis", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableAIDataAnalysis", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"AllowRecallEnablement", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"TurnOffSavingSnapshots", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableClickToDo", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableClickToDo", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\PolicyManager\\default\\WindowsAI\\DisableAIDataAnalysis", L"value", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableAIDataAnalysis", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableAIDataAnalysis", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"AllowRecallEnablement", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"TurnOffSavingSnapshots", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableClickToDo", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableClickToDo", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableAISvcAutoStart";
            t.label = L"Prevent AI service from starting automatically";
            t.description = L"This will set the WSAIFabricSvc service to manual startup, preventing the service from starting automatically with Windows.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::ServiceManualStart;
            t.applyOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\WSAIFabricSvc", L"Start", RegOpKind::SetDword, 3u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Services\\WSAIFabricSvc", L"Start", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.extraTargets = { L"WSAIFabricSvc" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableDVR";
            t.label = L"Disable Xbox game/screen recording";
            t.description = L"This will disable the Xbox game/screen recording features included with the Game Bar app. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"System\\GameConfigStore", L"GameDVR_Enabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\GameDVR", L"AppCaptureEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\GameDVR", L"AllowGameDVR", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"System\\GameConfigStore", L"GameDVR_Enabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\GameDVR", L"AppCaptureEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\GameDVR", L"AllowGameDVR", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableGameBarIntegration";
            t.label = L"Disable Game Bar integration";
            t.description = L"This will disable the Game Bar integration with games and controllers. This stops annoying ms-gamebar popups when launching games or connecting a controller.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\GameBar", L"UseNexusForGameBarEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCR, L"ms-gamebar", L"", RegOpKind::SetString, 0, L"URL:ms-gamebar", {} },
                { RegHive::HKCR, L"ms-gamebar", L"URL Protocol", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebar", L"NoOpenWith", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebar\\shell\\open\\command", L"", RegOpKind::SetString, 0, L"%SystemRoot%/System32/systray.exe", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"", RegOpKind::SetString, 0, L"URL:ms-gamebarservices", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"URL Protocol", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"NoOpenWith", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebarservices\\shell\\open\\command", L"", RegOpKind::SetString, 0, L"%SystemRoot%/System32/systray.exe", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\GameBar", L"UseNexusForGameBarEnabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCR, L"ms-gamebar", L"", RegOpKind::SetString, 0, L"URL:ms-gamebar", {} },
                { RegHive::HKCR, L"ms-gamebar", L"URL Protocol", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebar", L"NoOpenWith", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebar\\shell\\open\\command", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"", RegOpKind::SetString, 0, L"URL:ms-gamebarservices", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"URL Protocol", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebarservices", L"NoOpenWith", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCR, L"ms-gamebarservices\\shell\\open\\command", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ClearStart";
            t.label = L"Remove all pinned apps from the start menu for this user only";
            t.description = L"Removing all pinned apps from the start menu";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"ClearStart";
            t.groupLabel = L"Remove pinned apps from the start menu";
            t.safety = DebloatSafety::Optional;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::ClearStartMenu;
            t.extraTargets = { L"CurrentUser" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ClearStartAllUsers";
            t.label = L"Remove all pinned apps from the start menu for all existing and new users";
            t.description = L"Removing all pinned apps from the start menu for all users";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"ClearStart";
            t.groupLabel = L"Remove pinned apps from the start menu";
            t.safety = DebloatSafety::Optional;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::ClearStartMenu;
            t.extraTargets = { L"AllUsers" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStartRecommended";
            t.label = L"Hide recommended section in the start menu";
            t.description = L"This will hide the recommended section in the start menu, which shows recently added apps, recently opened files and app recommendations. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", L"HideRecommendedSection", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", L"HideRecommendedSection", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer", L"HideRecommendedSection", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\PolicyManager\\current\\device\\Start", L"HideRecommendedSection", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\PolicyManager\\current\\device\\Education", L"IsEducationEnvironment", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_Layout", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStartAllApps";
            t.label = L"Hide 'All Apps' section in the start menu";
            t.description = L"This will hide the 'All Apps' section in the start menu, which shows all installed apps. WARNING: Hiding this section may make it harder to find installed apps on your system. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"StartAllAppsView";
            t.groupLabel = L"Start menu 'All Apps' view";
            t.safety = DebloatSafety::Caution;
            t.minBuild = 26200u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStartPhoneLink";
            t.label = L"Disable Phone Link integration in the start menu";
            t.description = L"This will remove the Phone Link integration in the start menu when you have a mobile device linked to your PC.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start\\Companions\\Microsoft.YourPhone_8wekyb3d8bbwe", L"IsEnabled", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start\\Companions\\Microsoft.YourPhone_8wekyb3d8bbwe", L"IsEnabled", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableBing";
            t.label = L"Disable Bing web search & Copilot integration in search";
            t.description = L"This will turn off Bing web search results and Copilot integration in the Windows search experience. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryAndAppx;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\Explorer", L"DisableSearchBoxSuggestions", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", L"AllowCortana", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", L"CortanaConsent", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Policies\\Microsoft\\Windows\\Explorer", L"DisableSearchBoxSuggestions", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", L"AllowCortana", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", L"CortanaConsent", RegOpKind::DeleteValue, 0, L"", {} },
            };
            t.extraTargets = { L"Microsoft.BingSearch" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStoreSearchSuggestions";
            t.label = L"Disable Microsoft Store app suggestions in search";
            t.description = L"This will disable the Microsoft Store app suggestions in Windows search.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::StoreSearchAcl;
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStartWebView2";
            t.label = L"Optimize Windows search memory usage by disabling WebView2";
            t.description = L"Reduces memory usage by preventing Windows search from using WebView2. This setting applies to all users.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\FeatureManagement\\Overrides\\8\\1694661260", L"EnabledState", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\FeatureManagement\\Overrides\\8\\1694661260", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableSettings365Ads";
            t.label = L"Hide Microsoft 365 Copilot ads in Settings Home";
            t.description = L"This will turn off the Microsoft 365 Copilot ads that appear in the Settings Home page.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableConsumerAccountStateContent", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\CloudContent", L"DisableConsumerAccountStateContent", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableSettingsHome";
            t.label = L"Hide Settings 'Home' page";
            t.description = L"Removes the 'Home' page from the Settings app.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"SettingsPageVisibility", RegOpKind::SetString, 0, L"hide:home", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"SettingsPageVisibility", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableEdgeAI";
            t.label = L"Disable AI features in Microsoft Edge";
            t.description = L"This will turn off AI features in Microsoft Edge, such as the AI-powered sidebar and Copilot features. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"CopilotCDPPageContext", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"CopilotPageContext", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"HubsSidebarEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"Microsoft365CopilotChatIconEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeEntraCopilotPageContext", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeHistoryAISearchEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ComposeInlineEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"GenAILocalFoundationalModelSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageBingChatEnabled", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"CopilotCDPPageContext", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"CopilotPageContext", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"HubsSidebarEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"Microsoft365CopilotChatIconEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeEntraCopilotPageContext", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"EdgeHistoryAISearchEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"ComposeInlineEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"GenAILocalFoundationalModelSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"NewTabPageBingChatEnabled", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableChromeAI";
            t.label = L"Disable AI features in Google Chrome";
            t.description = L"Disables Google Chrome's built-in AI tools and integrations, including Gemini, AI search & suggestions, writing assistance, autofill and more. It also removes local AI models. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google", L"", RegOpKind::CreateKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"AIModeSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"AutofillPredictionSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"ChromeSuggestionsSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"CreateThemesSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"DevToolsGenAiSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"FindAndFillWithGeminiSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GeminiSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GeminiSparkSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GenAILocalFoundationalModelSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"HelpMeWriteSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"HistorySearchSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"SearchContentSharingSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"SmartTabSharingSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"TabCompareSettings", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"ThirdPartyAiChatSettings", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"VoiceTypingSettings", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"AIModeSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"AutofillPredictionSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"ChromeSuggestionsSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"CreateThemesSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"DevToolsGenAiSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"FindAndFillWithGeminiSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GeminiSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GeminiSparkSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"GenAILocalFoundationalModelSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"HelpMeWriteSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"HistorySearchSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"SearchContentSharingSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"SmartTabSharingSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"TabCompareSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"ThirdPartyAiChatSettings", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Google\\Chrome", L"VoiceTypingSettings", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisablePaintAI";
            t.label = L"Disable AI features in Paint";
            t.description = L"This will turn off AI features in Paint, such as the AI-powered image generation and editing tools. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableCocreator", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableGenerativeFill", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableImageCreator", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableGenerativeErase", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableRemoveBackground", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableCocreator", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableGenerativeFill", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableImageCreator", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableGenerativeErase", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Paint", L"DisableRemoveBackground", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableNotepadAI";
            t.label = L"Disable AI features in Notepad";
            t.description = L"This will turn off AI features in Notepad, such as the AI-powered writing suggestions. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::AiAndCopilot;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22621u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\WindowsNotepad", L"DisableAIFeatures", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\WindowsNotepad", L"DisableAIFeatures", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableDarkMode";
            t.label = L"Enable dark theme for system and apps";
            t.description = L"This will set the app and system theme to dark mode.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"RevertContextMenu";
            t.label = L"Use classic Windows 10 context menu style";
            t.description = L"This will restore the classic Windows 10 style context menu, which is normally hidden behind the 'Show more options' entry in the new Windows 11 context menu.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}\\InprocServer32", L"", RegOpKind::SetString, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{51668040-5e31-4023-bbe3-149163bd80f1}\\InprocServer32", L"", RegOpKind::SetString, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{51668040-5e31-4023-bbe3-149163bd80f1}", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableMouseAcceleration";
            t.label = L"Disable Enhance Pointer Precision (mouse acceleration)";
            t.description = L"This will disable mouse acceleration which is enabled by default in Windows. This makes mouse movement more consistent and predictable.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseSpeed", RegOpKind::SetString, 0, L"0", {} },
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseThreshold1", RegOpKind::SetString, 0, L"0", {} },
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseThreshold2", RegOpKind::SetString, 0, L"0", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseSpeed", RegOpKind::SetString, 0, L"1", {} },
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseThreshold1", RegOpKind::SetString, 0, L"6", {} },
                { RegHive::HKCU, L"Control Panel\\Mouse", L"MouseThreshold2", RegOpKind::SetString, 0, L"10", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStickyKeys";
            t.label = L"Disable Sticky Keys keyboard shortcut (5x shift)";
            t.description = L"This will prevent the Sticky Keys dialog from appearing when you press the Shift key 5 times in a row.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 26100u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Control Panel\\Accessibility\\StickyKeys", L"Flags", RegOpKind::SetString, 0, L"506", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Control Panel\\Accessibility\\StickyKeys", L"Flags", RegOpKind::SetString, 0, L"510", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableWindowSnapping";
            t.label = L"Disable window snapping";
            t.description = L"This will turn off the ability to snap windows to the sides or corners of the screen.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Control Panel\\Desktop", L"WindowArrangementActive", RegOpKind::SetString, 0, L"0", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Control Panel\\Desktop", L"WindowArrangementActive", RegOpKind::SetString, 0, L"1", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableSnapAssist";
            t.label = L"Disable showing app suggestions when snapping windows";
            t.description = L"This will turn off app suggestions when you snap windows to the sides or corners of the screen.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"SnapAssist", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"SnapAssist", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableSnapLayouts";
            t.label = L"Hide snap layout flyout at top of screen and on maximize button";
            t.description = L"This will turn off the snap layout flyout that appears when you hover over the maximize button or drag windows to the top of the screen.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"EnableSnapBar", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"EnableSnapAssistFlyout", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"EnableSnapBar", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"EnableSnapAssistFlyout", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideTabsInAltTab";
            t.label = L"Hide tabs from apps when snapping or pressing Alt+Tab";
            t.description = L"Disable showing tabs from apps when snapping or pressing Alt+Tab";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.groupId = L"ShowTabsInAltTab";
            t.groupLabel = L"Show tabs from apps when snapping or pressing Alt+Tab";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MultiTaskingAltTabFilter", RegOpKind::SetDword, 3u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"Show3TabsInAltTab";
            t.label = L"Show 3 tabs from apps when snapping or pressing Alt+Tab";
            t.description = L"Enable showing 3 tabs from apps when snapping or pressing Alt+Tab";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.groupId = L"ShowTabsInAltTab";
            t.groupLabel = L"Show tabs from apps when snapping or pressing Alt+Tab";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MultiTaskingAltTabFilter", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"Show5TabsInAltTab";
            t.label = L"Show 5 tabs from apps when snapping or pressing Alt+Tab";
            t.description = L"Enable showing 5 tabs from apps when snapping or pressing Alt+Tab";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.groupId = L"ShowTabsInAltTab";
            t.groupLabel = L"Show tabs from apps when snapping or pressing Alt+Tab";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MultiTaskingAltTabFilter", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"Show20TabsInAltTab";
            t.label = L"Show 20 tabs from apps when snapping or pressing Alt+Tab";
            t.description = L"Enable showing 20 tabs from apps when snapping or pressing Alt+Tab";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.groupId = L"ShowTabsInAltTab";
            t.groupLabel = L"Show tabs from apps when snapping or pressing Alt+Tab";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MultiTaskingAltTabFilter", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"TaskbarAlignLeft";
            t.label = L"Align taskbar to the left";
            t.description = L"By default, Windows 11 has the taskbar buttons centered. Enabling this setting will move the taskbar buttons to the left, similar to previous versions of Windows.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarAl", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarAl", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideSearchTb";
            t.label = L"Hide search icon from the taskbar";
            t.description = L"Hiding the search icon from the taskbar";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"SearchIcon";
            t.groupLabel = L"Taskbar search style";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowSearchIconTb";
            t.label = L"Show search icon on the taskbar";
            t.description = L"Changing taskbar search to icon only";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"SearchIcon";
            t.groupLabel = L"Taskbar search style";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowSearchLabelTb";
            t.label = L"Show search icon with label on the taskbar";
            t.description = L"Changing taskbar search to icon with label";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"SearchIcon";
            t.groupLabel = L"Taskbar search style";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 3u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowSearchBoxTb";
            t.label = L"Show search box on the taskbar";
            t.description = L"Changing taskbar search to search box";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"SearchIcon";
            t.groupLabel = L"Taskbar search style";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"SearchboxTaskbarMode", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideTaskview";
            t.label = L"Hide 'Task view' button on the taskbar";
            t.description = L"This will disable the 'Task view' button on the taskbar, which allows you to see all your open windows and virtual desktops.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowTaskViewButton", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowTaskViewButton", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableWidgets";
            t.label = L"Disable widgets on the taskbar & lock screen";
            t.description = L"This will disable the widgets features in Windows, including the widgets button on the taskbar and the widgets that can appear on the lock screen.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::WidgetsAppx;
            t.extraTargets = { L"Microsoft.StartExperiencesApp", L"MicrosoftWindows.Client.WebExperience", L"Microsoft.WidgetsPlatformRuntime" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideChat";
            t.label = L"Hide Chat (meet now) icon on the taskbar";
            t.description = L"This will disable the Chat (meet now) icon on the taskbar.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 22621u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarMn", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"HideSCAMeetNow", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarMn", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"HideSCAMeetNow", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStorageSense";
            t.label = L"Disable Storage Sense automatic disk cleanup";
            t.description = L"This will disable Storage Sense, which automatically frees up disk space by deleting temporary files, emptying the recycle bin and cleaning up files in the Downloads folder.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Caution;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\StorageSense\\Parameters\\StoragePolicy", L"01", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\StorageSense\\Parameters\\StoragePolicy", L"01", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableStartupDelay";
            t.label = L"Disable delayed launch of startup apps";
            t.description = L"Disables the delay before Windows runs startup apps after you sign in, allowing them to start sooner. This can make Windows less responsive after sign-in on less powerful or older devices.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Serialize", L"Startupdelayinmsec", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Serialize", L"WaitForIdleState", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Serialize", L"Startupdelayinmsec", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Serialize", L"WaitForIdleState", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableFastStartup";
            t.label = L"Disable fast start-up";
            t.description = L"Fast Start-up helps your PC start faster after shutdown by saving a system image to disk. Disabling Fast Start-up can help with certain issues, but may result in slightly longer boot times.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Caution;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power", L"HiberbootEnabled", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power", L"HiberbootEnabled", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableBitlockerAutoEncryption";
            t.label = L"Disable BitLocker automatic device encryption";
            t.description = L"For devices that support it, Windows 11 automatically enables BitLocker device encryption. Disabling this will turn off automatic encryption of the device, but you can still manually enable BitLocker encryption if desired. Drives that are already encrypted with BitLocker will remain encrypted when this setting is applied.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Caution;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\BitLocker", L"PreventDeviceEncryption", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SYSTEM\\CurrentControlSet\\Control\\BitLocker", L"PreventDeviceEncryption", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableModernStandbyNetworking";
            t.label = L"Disable Modern Standby network connectivity";
            t.description = L"By default, devices that support Modern Standby maintain network connectivity while in sleep mode. Disabling network connectivity during Modern Standby can help save battery life.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Power\\PowerSettings\\f15576e8-98b7-4186-b944-eafa664402d9", L"ACSettingIndex", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Power\\PowerSettings\\f15576e8-98b7-4186-b944-eafa664402d9", L"DCSettingIndex", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Power\\PowerSettings\\f15576e8-98b7-4186-b944-eafa664402d9", L"ACSettingIndex", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Power\\PowerSettings\\f15576e8-98b7-4186-b944-eafa664402d9", L"DCSettingIndex", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableEndTask";
            t.label = L"Show 'End Task' option in taskbar context menu";
            t.description = L"When enabled, adds an 'End Task' option to the right-click context menu for apps in the taskbar, allowing you to quickly force close apps.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22631u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\TaskbarDeveloperSettings", L"TaskbarEndTask", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\TaskbarDeveloperSettings", L"TaskbarEndTask", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableLastActiveClick";
            t.label = L"Enable 'Last Active Click' behavior for taskbar apps";
            t.description = L"When enabled, clicking on an app in the taskbar will switch to the last active window of that app, instead of only showing the thumbnail preview.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LastActiveClick", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LastActiveClick", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineTaskbarAlways";
            t.label = L"Always combine taskbar buttons and hide labels for the main display";
            t.description = L"Setting the taskbar on the main display to always combine buttons and hide labels";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineButtons";
            t.groupLabel = L"Combine taskbar buttons on the main display";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineMMTaskbarAlways";
            t.label = L"Always combine taskbar buttons and hide labels for secondary displays";
            t.description = L"Setting the taskbar on secondary displays to always combine buttons and hide labels";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineMMButtons";
            t.groupLabel = L"Combine taskbar buttons on secondary displays";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineTaskbarWhenFull";
            t.label = L"Combine taskbar buttons and hide labels when taskbar is full for the main display";
            t.description = L"Setting the taskbar on the main display to only combine buttons and hide labels when the taskbar is full";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineButtons";
            t.groupLabel = L"Combine taskbar buttons on the main display";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineMMTaskbarWhenFull";
            t.label = L"Combine taskbar buttons and hide labels when taskbar is full for secondary displays";
            t.description = L"Setting the taskbar on secondary displays to only combine buttons and hide labels when the taskbar is full";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineMMButtons";
            t.groupLabel = L"Combine taskbar buttons on secondary displays";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarGlomLevel", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineTaskbarNever";
            t.label = L"Never combine taskbar buttons and show labels for the main display";
            t.description = L"Setting the taskbar on the main display to never combine buttons or hide labels";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineButtons";
            t.groupLabel = L"Combine taskbar buttons on the main display";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"CombineMMTaskbarNever";
            t.label = L"Never combine taskbar buttons and show labels for secondary displays";
            t.description = L"Setting the taskbar on secondary displays to never combine buttons or hide labels";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"CombineMMButtons";
            t.groupLabel = L"Combine taskbar buttons on secondary displays";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarGlomLevel", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarGlomLevel", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"MMTaskbarModeAll";
            t.label = L"Show app icons on all taskbars";
            t.description = L"Setting the taskbar to show app icons on all taskbars";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"MultiMon";
            t.groupLabel = L"Show taskbar apps on";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"MMTaskbarModeMainActive";
            t.label = L"Show app icons on main taskbar and on taskbar where the window is open";
            t.description = L"Setting the taskbar to show app icons on main taskbar and on taskbar where the window is open";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"MultiMon";
            t.groupLabel = L"Show taskbar apps on";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"MMTaskbarModeActive";
            t.label = L"Show app icons only on taskbar where the window is open";
            t.description = L"Setting the taskbar to only show app icons on the taskbar where the window is open";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"MultiMon";
            t.groupLabel = L"Show taskbar apps on";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"MMTaskbarMode", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ExplorerToHome";
            t.label = L"Change the default location that File Explorer opens to 'Home'";
            t.description = L"Changing the default location that File Explorer opens to, to 'Home'";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"ExplorerLocation";
            t.groupLabel = L"Open File Explorer to";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ExplorerToThisPC";
            t.label = L"Change the default location that File Explorer opens to 'This PC'";
            t.description = L"Changing the default location that File Explorer opens to, to 'This PC'";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"ExplorerLocation";
            t.groupLabel = L"Open File Explorer to";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ExplorerToDownloads";
            t.label = L"Change the default location that File Explorer opens to 'Downloads'";
            t.description = L"Changing the default location that File Explorer opens to, to 'Downloads'";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"ExplorerLocation";
            t.groupLabel = L"Open File Explorer to";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 3u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ExplorerToOneDrive";
            t.label = L"Change the default location that File Explorer opens to 'OneDrive'";
            t.description = L"Changing the default location that File Explorer opens to, to 'OneDrive'";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"ExplorerLocation";
            t.groupLabel = L"Open File Explorer to";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 4u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"LaunchTo", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowKnownFileExt";
            t.label = L"Show file extensions for known file types";
            t.description = L"This will show file extensions for known file types. By default, Windows hides file extensions for known file types which can lead to confusion and security risks.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"HideFileExt", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"HideFileExt", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowHiddenFolders";
            t.label = L"Show hidden files, folders and drives";
            t.description = L"By default, Windows hides certain files, folders and drives to prevent accidental modification or deletion. Turn this on to show all files in File Explorer.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Hidden", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Hidden", RegOpKind::SetDword, 2u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideDupliDrive";
            t.label = L"Hide duplicate removable drive entries";
            t.description = L"By default, Windows shows removable drives both under 'This PC' and in the navigation pane with its own entry. Enable this setting to only show removable drives under 'This PC'.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Desktop\\NameSpace\\DelegateFolders\\{F5FB2C77-0E2F-4A16-A381-3E560C68BC83}", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Desktop\\NameSpace\\DelegateFolders\\{F5FB2C77-0E2F-4A16-A381-3E560C68BC83}", L"", RegOpKind::SetString, 0, L"Removable Drives", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideHome";
            t.label = L"Hide 'Home' from navigation pane";
            t.description = L"Hides the 'Home' section from the File Explorer navigation pane. Warning: This may prevent Quick access links from updating until you restart your PC or Windows Explorer.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", L"", RegOpKind::SetString, 0, L"CLSID_MSGraphHomeFolder", {} },
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"DefaultValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Text", RegOpKind::SetString, 0, L"Show Home", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", L"", RegOpKind::SetString, 0, L"CLSID_MSGraphHomeFolder", {} },
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"DefaultValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Text", RegOpKind::SetString, 0, L"Show Home", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowHome", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideGallery";
            t.label = L"Hide 'Gallery' from navigation pane";
            t.description = L"Hides the 'Gallery' section from the File Explorer navigation pane.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"DefaultValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Text", RegOpKind::SetString, 0, L"Show Gallery", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"DefaultValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Text", RegOpKind::SetString, 0, L"Show Gallery", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowGallery", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableTransparency";
            t.label = L"Disable transparency effects";
            t.description = L"This will disable transparency effects on Windows and interfaces. Which can help improve performance on older hardware.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableAnimations";
            t.label = L"Disable animations and visual effects";
            t.description = L"This will disable animations and some visual effects in Windows, which can make the interface feel snappier, especially on older hardware.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Control Panel\\Desktop", L"UserPreferencesMask", RegOpKind::SetBinary, 0, L"", { 0x90, 0x12, 0x07, 0x80, 0x10, 0x00, 0x00, 0x00 } },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Control Panel\\Desktop", L"UserPreferencesMask", RegOpKind::SetBinary, 0, L"", { 0x9e, 0x1e, 0x07, 0x80, 0x12, 0x00, 0x00, 0x00 } },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableUpdateASAP";
            t.label = L"Prevent getting updates as soon as they're available";
            t.description = L"This will prevent your PC from being among the first to receive new non-security updates. Your PC will still receive these updates eventually.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\WindowsUpdate\\UX\\Settings", L"IsContinuousInnovationOptedIn", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\WindowsUpdate\\UX\\Settings", L"IsContinuousInnovationOptedIn", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"PreventUpdateAutoReboot";
            t.label = L"Prevent automatic restarts after updates while signed in";
            t.description = L"This will prevent your PC from automatically restarting after updates while any user is signed in.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", L"NoAutoRebootWithLoggedOnUsers", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", L"NoAutoRebootWithLoggedOnUsers", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableDriverUpdates";
            t.label = L"Disable driver updates through Windows Update";
            t.description = L"Prevents Windows from automatically downloading and installing driver updates via regular Windows quality updates. Windows can still automatically install drivers for new devices. Drivers included in security, critical, or feature updates may still be installed.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Caution;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate", L"ExcludeWUDriversInQualityUpdate", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\DriverSearching", L"SearchOrderConfig", RegOpKind::SetDword, 3u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\WindowsUpdate\\UpdatePolicy\\PolicyState", L"ExcludeWUDrivers", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate", L"ExcludeWUDriversInQualityUpdate", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\DriverSearching", L"SearchOrderConfig", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\WindowsUpdate\\UpdatePolicy\\PolicyState", L"ExcludeWUDrivers", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableDeliveryOptimization";
            t.label = L"Disable sharing downloaded updates with other PCs";
            t.description = L"This will prevent your PC from sharing downloaded updates with other PCs on the local network or on the internet. This also prevents your PC from downloading updates from other PCs.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKU, L"S-1-5-20\\Software\\Microsoft\\Windows\\CurrentVersion\\DeliveryOptimization\\Settings", L"DownloadMode", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKU, L"S-1-5-20\\Software\\Microsoft\\Windows\\CurrentVersion\\DeliveryOptimization\\Settings", L"DownloadMode", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableDeviceAutoAppDownload";
            t.label = L"Prevent Windows from auto-installing device companion apps";
            t.description = L"Stops Windows from silently installing device companion apps via Windows Update when you connect certain devices, like monitors from LG and Alienware. These devices will still work as expected, this only stops Windows Update from automatically installing additional apps without consent.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = false;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Device Metadata", L"PreventDeviceMetadataFromNetwork", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Device Metadata", L"PreventDeviceMetadataFromNetwork", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideOnedrive";
            t.label = L"Hide 'OneDrive' from navigation pane";
            t.description = L"Hides the 'OneDrive' section from the File Explorer navigation pane.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{018D5C66-4533-4307-9B53-224DE2ED1FE6}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"DefaultValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{018D5C66-4533-4307-9B53-224DE2ED1FE6}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Text", RegOpKind::SetString, 0, L"Show OneDrive", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Classes\\CLSID\\{018D5C66-4533-4307-9B53-224DE2ED1FE6}", L"System.IsPinnedToNameSpaceTree", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"CheckedValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"DefaultValue", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"HKeyRoot", RegOpKind::SetDword, 2147483649u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Id", RegOpKind::SetDword, 13u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"RegPath", RegOpKind::SetString, 0, L"Software\\Classes\\CLSID\\{018D5C66-4533-4307-9B53-224DE2ED1FE6}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Text", RegOpKind::SetString, 0, L"Show OneDrive", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"Type", RegOpKind::SetString, 0, L"checkbox", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"UncheckedValue", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\\NavPane\\ShowOneDrive", L"ValueName", RegOpKind::SetString, 0, L"System.IsPinnedToNameSpaceTree", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"Hide3dObjects";
            t.label = L"Hide '3D objects' folder under 'This PC'";
            t.description = L"Hides the '3D objects' folder from the File Explorer navigation pane.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 21999u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = true; t.inPrivacyAiPreset = true; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{0DB7E03F-FC29-4DC6-9020-FF41B59E513A}", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{0DB7E03F-FC29-4DC6-9020-FF41B59E513A}", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{0DB7E03F-FC29-4DC6-9020-FF41B59E513A}", L"", RegOpKind::CreateKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace", L"", RegOpKind::CreateKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideMusic";
            t.label = L"Hide 'Music' folder under 'This PC'";
            t.description = L"Hides the 'Music' folder from the File Explorer navigation pane.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 21999u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"", RegOpKind::CreateKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"", RegOpKind::CreateKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"AddFoldersToThisPC";
            t.label = L"Add common folders back to 'This PC' page";
            t.description = L"This setting will add common folders like Desktop, Documents, Downloads, Music, Pictures and Videos back to the 'This PC' page in File Explorer.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{d3162b92-9365-467a-956b-92703aca08af}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{d3162b92-9365-467a-956b-92703aca08af}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{088e3905-0323-4b02-9826-5d99428e115f}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{088e3905-0323-4b02-9826-5d99428e115f}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{1CF1260C-4DD0-4ebb-811F-33C572699FDE}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{24ad3ad4-a569-4530-98e1-ab02f9417aa8}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{24ad3ad4-a569-4530-98e1-ab02f9417aa8}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{f86fa3ab-70d2-4fc7-9c99-fcbf05467f3a}", L"HideIfEnabled", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{f86fa3ab-70d2-4fc7-9c99-fcbf05467f3a}", L"HiddenByDefault", RegOpKind::SetDword, 0u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{d3162b92-9365-467a-956b-92703aca08af}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{d3162b92-9365-467a-956b-92703aca08af}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{088e3905-0323-4b02-9826-5d99428e115f}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{088e3905-0323-4b02-9826-5d99428e115f}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{1CF1260C-4DD0-4ebb-811F-33C572699FDE}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{24ad3ad4-a569-4530-98e1-ab02f9417aa8}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{24ad3ad4-a569-4530-98e1-ab02f9417aa8}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{f86fa3ab-70d2-4fc7-9c99-fcbf05467f3a}", L"HideIfEnabled", RegOpKind::SetDword, 36354489u, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\MyComputer\\NameSpace\\{f86fa3ab-70d2-4fc7-9c99-fcbf05467f3a}", L"HiddenByDefault", RegOpKind::SetDword, 1u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideIncludeInLibrary";
            t.label = L"Hide 'Include in library' option in the context menu";
            t.description = L"Hides the 'Include in library' option from the File Explorer context menu.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 21999u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCR, L"Folder\\ShellEx\\ContextMenuHandlers\\Library Location", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Classes\\Folder\\ShellEx\\ContextMenuHandlers\\Library Location", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCR, L"Folder\\ShellEx\\ContextMenuHandlers\\Library Location", L"", RegOpKind::SetString, 0, L"{3dad6c5d-2167-4cae-9914-f99e41c12cfa}", {} },
                { RegHive::HKLM, L"SOFTWARE\\Classes\\Folder\\ShellEx\\ContextMenuHandlers\\Library Location", L"", RegOpKind::SetString, 0, L"{3dad6c5d-2167-4cae-9914-f99e41c12cfa}", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideGiveAccessTo";
            t.label = L"Hide 'Give access to' option in the context menu";
            t.description = L"Hides the 'Give access to' option from the File Explorer context menu.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 21999u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCR, L"*\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"Directory\\Background\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"Directory\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"Drive\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"LibraryFolder\\background\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
                { RegHive::HKCR, L"UserLibraryFolder\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCR, L"*\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCR, L"Directory\\Background\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCR, L"Directory\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCR, L"Drive\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCR, L"LibraryFolder\\background\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCR, L"UserLibraryFolder\\shellex\\ContextMenuHandlers\\Sharing", L"", RegOpKind::SetString, 0, L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", {} },
                { RegHive::HKCU, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoInplaceSharing", RegOpKind::DeleteValue, 0, L"", {} },
                { RegHive::HKLM, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Shell Extensions\\Blocked", L"{f81e9010-6ea4-11ce-a7ff-00aa003ca9f6}", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideShare";
            t.label = L"Hide 'Share' option in the context menu";
            t.description = L"Hides the 'Share' option from the File Explorer context menu.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 21999u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCR, L"*\\shellex\\ContextMenuHandlers\\ModernSharing", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCR, L"*\\shellex\\ContextMenuHandlers\\ModernSharing", L"", RegOpKind::SetString, 0, L"{e2bf9676-5f8f-435c-97eb-11607a5bedf7}", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"DisableBraveBloat";
            t.label = L"Disable bloat in Brave browser (AI, Crypto, etc.)";
            t.description = L"This will disable Brave's built-in AI features, Crypto wallet, News, Rewards, Talk and VPN. This feature uses policies, which will lock down certain settings.";
            t.pillar = DebloatPillar::PrivacyAndAds;
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = true; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveVPNDisabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveWalletDisabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveAIChatEnabled", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveRewardsDisabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveTalkDisabled", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"BraveNewsDisabled", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKLM, L"Software\\Policies\\BraveSoftware\\Brave", L"", RegOpKind::DeleteKey, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableWindowsSandbox";
            t.label = L"Disable Windows Sandbox";
            t.description = L"Disables Windows Sandbox (isolated lightweight desktop environment). Turning this toggle ON disables the feature; turning it OFF enables it. Only supported on Windows 11 Pro, Workstation, Enterprise, and Education editions.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Optional;
            t.minBuild = 22483u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::OptionalFeature;
            t.extraTargets = { L"Containers-DisposableClientVM" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"EnableWindowsSubsystemForLinux";
            t.label = L"Disable Windows Subsystem for Linux (WSL)";
            t.description = L"Disables Windows Subsystem for Linux and Virtual Machine Platform. Turning this toggle ON disables WSL; turning it OFF enables it.";
            t.pillar = DebloatPillar::SystemAndUpdates;
            t.safety = DebloatSafety::Optional;
            t.minBuild = 22000u; t.maxBuild = 0u;
            t.requiresReboot = true; t.requiresExplorerRestart = false;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = false;
            t.kind = TweakKind::OptionalFeature;
            t.extraTargets = { L"VirtualMachinePlatform", L"Microsoft-Windows-Subsystem-Linux" };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowDriveLettersFirst";
            t.label = L"Show drive letters before drive label";
            t.description = L"This setting will show drive letters before the drive label in File Explorer.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DriveLetterPosition";
            t.groupLabel = L"Drive letter position";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 4u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowDriveLettersLast";
            t.label = L"Show drive letters after drive label";
            t.description = L"This setting will show drive letters after the drive label in File Explorer (Default Windows behavior).";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DriveLetterPosition";
            t.groupLabel = L"Drive letter position";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"ShowNetworkDriveLettersFirst";
            t.label = L"Show network drive letters before drive label";
            t.description = L"This setting will show only network drive letters before the drive label in File Explorer.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DriveLetterPosition";
            t.groupLabel = L"Drive letter position";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 1u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"HideDriveLetters";
            t.label = L"Hide all drive letters";
            t.description = L"This setting will hide all drive letters from the File Explorer navigation pane and 'This PC'.";
            t.pillar = DebloatPillar::ExplorerAndLook;
            t.groupId = L"DriveLetterPosition";
            t.groupLabel = L"Drive letter position";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 0u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 2u, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowDriveLettersFirst", RegOpKind::SetDword, 0u, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"StartAllAppsCategory";
            t.label = L"Show All Apps in Category view (Default)";
            t.description = L"This will set the All Apps section in the start menu to show apps grouped by category.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"StartAllAppsView";
            t.groupLabel = L"Start menu 'All Apps' view";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 26200u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start", L"AllAppsViewMode", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"StartAllAppsGrid";
            t.label = L"Show All Apps in Grid view";
            t.description = L"This will set the All Apps section in the start menu to show apps in an alphabetical grid layout.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"StartAllAppsView";
            t.groupLabel = L"Start menu 'All Apps' view";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 26200u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start", L"AllAppsViewMode", RegOpKind::SetDword, 1u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start", L"AllAppsViewMode", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        {
            TweakSpec t;
            t.id = L"StartAllAppsList";
            t.label = L"Show All Apps in List view";
            t.description = L"This will set the All Apps section in the start menu to show apps in an alphabetical list layout.";
            t.pillar = DebloatPillar::StartAndTaskbar;
            t.groupId = L"StartAllAppsView";
            t.groupLabel = L"Start menu 'All Apps' view";
            t.safety = DebloatSafety::Safe;
            t.minBuild = 26200u; t.maxBuild = 0u;
            t.requiresReboot = false; t.requiresExplorerRestart = true;
            t.inRecommendedPreset = false; t.inPrivacyAiPreset = false; t.isAdvanced = true;
            t.kind = TweakKind::RegistryOnly;
            t.applyOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start", L"AllAppsViewMode", RegOpKind::SetDword, 2u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            t.undoOps = {
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Start", L"AllAppsViewMode", RegOpKind::SetDword, 0u, L"", {} },
                { RegHive::HKCU, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", L"NoStartMenuMorePrograms", RegOpKind::DeleteValue, 0, L"", {} },
            };
            v.push_back(std::move(t));
        }
        return v;
    }();
    return catalog;
}

const std::vector<AppSpec>& GetDebloatAppCatalog() {
    static const std::vector<AppSpec> catalog = []() {
        std::vector<AppSpec> v;
        v.reserve(162);
        v.push_back(AppSpec{ L"Clipchamp.Clipchamp", { L"Clipchamp.Clipchamp" }, L"Microsoft Clipchamp", L"Create and edit videos with trimming, captions, and audio", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.3DBuilder", { L"Microsoft.3DBuilder" }, L"3D Builder", L"Basic 3D modeling software (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.549981C3F5F10", { L"Microsoft.549981C3F5F10" }, L"Cortana", L"Microsoft Cortana voice assistant (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingFinance", { L"Microsoft.BingFinance" }, L"Money", L"Finance news and tracking app from Microsoft", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingFoodAndDrink", { L"Microsoft.BingFoodAndDrink" }, L"MSN Food & Drink", L"Recipes and food news (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingHealthAndFitness", { L"Microsoft.BingHealthAndFitness" }, L"MSN Health & Fitness", L"Health and fitness tracking/news (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingNews", { L"Microsoft.BingNews" }, L"News", L"Personalized news feeds and breaking-news alerts", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingSports", { L"Microsoft.BingSports" }, L"MSN Sports", L"Sports news and scores (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingTranslator", { L"Microsoft.BingTranslator" }, L"Microsoft Translator", L"Translation app from Microsoft (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingTravel", { L"Microsoft.BingTravel" }, L"MSN Travel", L"Travel planning and news (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingWeather", { L"Microsoft.BingWeather" }, L"Weather", L"Weather forecast app from Microsoft", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"XP9CXNGPPJ97XX", { L"XP9CXNGPPJ97XX" }, L"Microsoft Copilot", L"AI assistant for answering questions, drafting text, and generating images", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Windows.AIHub", { L"Microsoft.Windows.AIHub" }, L"Copilot+ AI Hub", L"Explore AI features and apps for Copilot+ PCs", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.PCManager", { L"Microsoft.PCManager", L"Microsoft.MicrosoftPCManager" }, L"PC Manager", L"Microsoft PC Manager system cleanup and optimization tool (often preinstalled)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Getstarted", { L"Microsoft.Getstarted" }, L"Tips", L"Tips and guides for using Windows features (deprecated)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Messaging", { L"Microsoft.Messaging" }, L"Operator messages", L"Receive data-plan and billing SMS on cellular-capable PCs; cannot send messages", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Microsoft3DViewer", { L"Microsoft.Microsoft3DViewer" }, L"3D Viewer", L"Viewer for 3D models (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MicrosoftJournal", { L"Microsoft.MicrosoftJournal" }, L"Journal", L"Take handwritten notes and draw sketches with a digital pen", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MicrosoftOfficeHub", { L"Microsoft.MicrosoftOfficeHub" }, L"Microsoft 365 Copilot", L"AI chat, content creation, file search, and access to Microsoft 365 apps", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MicrosoftPowerBIForWindows", { L"Microsoft.MicrosoftPowerBIForWindows" }, L"Power BI", L"Business analytics service client (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MicrosoftSolitaireCollection", { L"Microsoft.MicrosoftSolitaireCollection" }, L"Solitaire & Casual Games", L"Collection of solitaire card games", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MicrosoftStickyNotes", { L"Microsoft.MicrosoftStickyNotes" }, L"Sticky Notes", L"Create desktop notes and sync them across devices", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.MixedReality.Portal", { L"Microsoft.MixedReality.Portal" }, L"Mixed Reality Portal", L"Portal for Windows Mixed Reality headsets (deprecated)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.NetworkSpeedTest", { L"Microsoft.NetworkSpeedTest" }, L"Network Speed Test", L"Measure download and upload speeds and network latency", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Office.OneNote", { L"Microsoft.Office.OneNote" }, L"OneNote for Windows 10", L"Digital note-taking app (Universal Windows Platform version; discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Office.Sway", { L"Microsoft.Office.Sway" }, L"Sway", L"Create and share interactive presentations, reports, and stories", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.OneConnect", { L"Microsoft.OneConnect" }, L"Mobile Plans", L"Choose a mobile data plan for a compatible PC with a supported SIM", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Print3D", { L"Microsoft.Print3D" }, L"Print 3D", L"Prepare 3D models for printing (deprecated)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.PowerAutomateDesktop", { L"Microsoft.PowerAutomateDesktop" }, L"Power Automate", L"Automate repetitive PC tasks with desktop workflows", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.SkypeApp", { L"Microsoft.SkypeApp" }, L"Skype", L"Skype communication app, Universal Windows Platform version (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Todos", { L"Microsoft.Todos" }, L"Microsoft To Do", L"To-do list and task management app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.Windows.DevHome", { L"Microsoft.Windows.DevHome" }, L"Dev Home", L"Developer dashboard and tool configuration utility (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.WindowsAlarms", { L"Microsoft.WindowsAlarms" }, L"Clock", L"App for alarms, timers, stopwatch, and focus sessions", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.WindowsFeedbackHub", { L"Microsoft.WindowsFeedbackHub" }, L"Feedback Hub", L"App for providing feedback to Microsoft on Windows", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.WindowsMaps", { L"Microsoft.WindowsMaps" }, L"Maps", L"Maps and navigation app (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.WindowsSoundRecorder", { L"Microsoft.WindowsSoundRecorder" }, L"Sound Recorder", L"Record and play audio from a microphone", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.XboxApp", { L"Microsoft.XboxApp" }, L"Xbox Console Companion", L"Old Xbox Console Companion App (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.ZuneVideo", { L"Microsoft.ZuneVideo" }, L"Movies & TV", L"App for playing purchased video content (new rentals and purchases have been discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"MicrosoftCorporationII.MicrosoftFamily", { L"MicrosoftCorporationII.MicrosoftFamily" }, L"Family", L"App for managing family screen time, content filters, and activity reports", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"MicrosoftCorporationII.QuickAssist", { L"MicrosoftCorporationII.QuickAssist" }, L"Quick Assist", L"Screen sharing and remote control for PC troubleshooting", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"MicrosoftTeams", { L"MicrosoftTeams" }, L"Microsoft Teams (Old)", L"Legacy Teams client for personal chats and calls", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"MSTeams", { L"MSTeams" }, L"Microsoft Teams (New)", L"Chat, calls, and meetings for work, school, and personal accounts", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"ACGMediaPlayer", { L"ACGMediaPlayer" }, L"ACG Player", L"Play local audio and video with subtitles and DLNA streaming", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"ActiproSoftwareLLC", { L"ActiproSoftwareLLC" }, L"Actipro apps (Code Writer)", L"Actipro apps, including the Code Writer text and code editor", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"AdobeSystemsIncorporated.AdobePhotoshopExpress", { L"AdobeSystemsIncorporated.AdobePhotoshopExpress" }, L"Adobe Express Photos", L"Edit photos, remove objects and backgrounds, and annotate screenshots", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Amazon.com.Amazon", { L"Amazon.com.Amazon" }, L"Amazon", L"Amazon shopping app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"AmazonVideo.PrimeVideo", { L"AmazonVideo.PrimeVideo" }, L"Prime Video", L"Amazon Prime Video streaming service app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Asphalt8Airborne", { L"Asphalt8Airborne" }, L"Asphalt 8: Airborne", L"Arcade racing with cars, motorcycles, and multiplayer races", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"AutodeskSketchBook", { L"AutodeskSketchBook" }, L"Autodesk SketchBook", L"Legacy Autodesk drawing and sketching app (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"CaesarsSlotsFreeCasino", { L"CaesarsSlotsFreeCasino" }, L"Caesars Casino - Casino Slots Game", L"Casino slot machine game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"COOKINGFEVER", { L"COOKINGFEVER" }, L"Cooking Fever", L"Cooking and restaurant time-management game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"CyberLinkMediaSuiteEssentials", { L"CyberLinkMediaSuiteEssentials" }, L"CyberLink Media Suite", L"Multimedia software suite (often preinstalled by OEMs)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"DisneyMagicKingdoms", { L"DisneyMagicKingdoms" }, L"Disney Magic Kingdoms", L"Disney theme park building game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Disney.37853FC22B2CE", { L"Disney.37853FC22B2CE" }, L"Disney+", L"Disney+ streaming service app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"DrawboardPDF", { L"DrawboardPDF" }, L"Drawboard PDF", L"View, edit, and annotate PDF documents with a pen, touch, or mouse", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Duolingo-LearnLanguagesforFree", { L"Duolingo-LearnLanguagesforFree" }, L"Duolingo", L"Language learning app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"FACEBOOK.FACEBOOK", { L"FACEBOOK.FACEBOOK" }, L"Facebook", L"Facebook social media app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"FarmVille2CountryEscape", { L"FarmVille2CountryEscape" }, L"FarmVille 2: Country Escape", L"Farming simulation game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Flipboard", { L"Flipboard" }, L"Flipboard", L"News and social network aggregator styled as a magazine", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"HiddenCity", { L"HiddenCity" }, L"Hidden City: Hidden Object Adventure", L"Hidden object puzzle adventure game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"HULULLC.HULUPLUS", { L"HULULLC.HULUPLUS" }, L"Hulu", L"Hulu streaming service app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"iHeartRadio", { L"iHeartRadio" }, L"iHeart: Radio, Music, Podcasts", L"Stream live radio, music, and podcasts", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Facebook.Instagram", { L"Facebook.Instagram" }, L"Instagram", L"Instagram social media app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"king.com.BubbleWitch3Saga", { L"king.com.BubbleWitch3Saga" }, L"Bubble Witch 3 Saga", L"Bubble-shooting puzzle game with magical challenges", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"king.com.CandyCrushSaga", { L"king.com.CandyCrushSaga" }, L"Candy Crush Saga", L"Match-three candy puzzle game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"king.com.CandyCrushSodaSaga", { L"king.com.CandyCrushSodaSaga" }, L"Candy Crush Soda Saga", L"Match-three candy puzzles with soda-themed levels and game modes", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"LinkedInforWindows", { L"LinkedInforWindows" }, L"LinkedIn", L"LinkedIn professional networking app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"MarchofEmpires", { L"MarchofEmpires" }, L"March of Empires", L"Strategy game", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"4DF9E0F8.Netflix", { L"4DF9E0F8.Netflix" }, L"Netflix", L"Netflix streaming service app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"NYTCrossword", { L"NYTCrossword" }, L"NYT Crossword", L"New York Times crossword puzzle app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"OneCalendar", { L"OneCalendar" }, L"One Calendar", L"View and manage calendars from multiple accounts in one place", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"PandoraMediaInc", { L"PandoraMediaInc" }, L"Pandora", L"Pandora music streaming app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"PhototasticCollage", { L"PhototasticCollage" }, L"Phototastic Collage", L"Photo collage creation app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"PicsArt-PhotoStudio", { L"PicsArt-PhotoStudio" }, L"Picsart - Photo Studio", L"Photo editing and creative app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"PolarrPhotoEditorAcademicEdition", { L"PolarrPhotoEditorAcademicEdition" }, L"Polarr Pro Photo Editor", L"Edit photos with filters, color adjustments, and selective masks", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"flaregamesGmbH.RoyalRevolt", { L"flaregamesGmbH.RoyalRevolt" }, L"Royal Revolt! / Royal Revolt 2", L"Lead troops and cast spells to conquer castles in action strategy battles", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Sidia.LiveWallpaper", { L"Sidia.LiveWallpaper" }, L"Samsung Live Wallpaper", L"Static and animated wallpapers for Samsung Galaxy Books", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"SlingTV", { L"SlingTV" }, L"Sling TV", L"Live TV streaming service app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"SpotifyAB.SpotifyMusic", { L"SpotifyAB.SpotifyMusic" }, L"Spotify", L"Stream music and podcasts and manage playlists", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"BytedancePte.Ltd.TikTok", { L"BytedancePte.Ltd.TikTok" }, L"TikTok", L"TikTok short-form video app", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"TuneInRadio", { L"TuneInRadio" }, L"TuneIn Radio", L"Stream live radio, sports, news, and podcasts", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"WinZipUniversal", { L"WinZipUniversal" }, L"WinZip Universal", L"File compression and extraction utility (Universal Windows Platform version)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, true });
        v.push_back(AppSpec{ L"Microsoft.BingSearch", { L"Microsoft.BingSearch" }, L"Microsoft Bing", L"This app integrates Web Search from Microsoft Bing into Windows Search", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.Edge", { L"Microsoft.Edge", L"XPFFTQ037JWMHS" }, L"Microsoft Edge", L"Windows' default browser, WARNING: Removing this app also removes the only browser from Windows Sandbox and could affect other apps", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Edge, false });
        v.push_back(AppSpec{ L"Microsoft.GamingApp", { L"Microsoft.GamingApp" }, L"XBOX", L"Xbox gaming app for Windows, required to install some PC games", AppCategory::XboxGaming, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.GetHelp", { L"Microsoft.GetHelp" }, L"Get Help", L"Required for some Windows 11 Troubleshooters and support interactions", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.M365Companions", { L"Microsoft.M365Companions" }, L"Microsoft 365 Companions", L"Taskbar companions for Microsoft 365 calendars, people, and files (retiring)", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.MSPaint", { L"Microsoft.MSPaint" }, L"Paint 3D", L"3D drawing app (discontinued)", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.OneDrive", { L"Microsoft.OneDrive" }, L"OneDrive", L"Sync and back up files with OneDrive cloud storage", AppCategory::OptionalWindows, L"", AppRemovalMethod::OneDrive, false });
        v.push_back(AppSpec{ L"Microsoft.OutlookForWindows", { L"Microsoft.OutlookForWindows" }, L"Outlook", L"Email and calendar app for Microsoft and other supported accounts", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.Paint", { L"Microsoft.Paint" }, L"Paint", L"Draw, crop, resize, and edit images", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.People", { L"Microsoft.People" }, L"People", L"Stores and organizes contacts for Mail and Calendar (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"MicrosoftCorporationII.Windows365", { L"MicrosoftCorporationII.Windows365" }, L"Windows App", L"Remote desktop and cloud PC client (replaces the Remote Desktop app)", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.RemoteDesktop", { L"Microsoft.RemoteDesktop" }, L"Remote Desktop", L"Remote Desktop client app (Microsoft Store version; discontinued)", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.ScreenSketch", { L"Microsoft.ScreenSketch" }, L"Snipping Tool", L"Capture, annotate, save, and share screenshots", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.StartExperiencesApp", { L"Microsoft.StartExperiencesApp" }, L"Start Experiences App", L"This app powers Windows Widgets (My Feed)", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.SurfaceHub", { L"Microsoft.SurfaceHub" }, L"Surface", L"Surface device settings and support, including smart charging controls on supported models", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.Whiteboard", { L"Microsoft.Whiteboard" }, L"Microsoft Whiteboard", L"Digital collaborative whiteboard app", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.Windows.Photos", { L"Microsoft.Windows.Photos" }, L"Photos", L"View and organize photos and videos, and edit pictures", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WindowsCalculator", { L"Microsoft.WindowsCalculator" }, L"Calculator", L"Basic, scientific, and graphing calculations, plus unit conversions", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WindowsCamera", { L"Microsoft.WindowsCamera" }, L"Camera", L"Take photos and record videos with a built-in or connected camera", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.windowscommunicationsapps", { L"Microsoft.windowscommunicationsapps" }, L"Mail and Calendar", L"Mail and Calendar app suite (discontinued)", AppCategory::SafeBloat, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WindowsNotepad", { L"Microsoft.WindowsNotepad" }, L"Notepad", L"Create and edit plain-text files, notes, and scripts", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WindowsStore", { L"Microsoft.WindowsStore" }, L"Microsoft Store", L"Install and update Windows apps and games. Warning: Removing the Store can make app installation and recovery more difficult", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WindowsTerminal", { L"Microsoft.WindowsTerminal" }, L"Terminal", L"Default terminal app in windows 11 (Command Prompt, PowerShell, WSL), WARNING: Do not remove if you launched Win11Debloat from Windows Terminal, as this will cause the script to fail.", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.Xbox.TCUI", { L"Microsoft.Xbox.TCUI" }, L"Xbox Live (TCUI)", L"Provides Xbox profile cards, invitations, and other in-game Xbox interfaces", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.XboxGameOverlay", { L"Microsoft.XboxGameOverlay" }, L"Xbox Game Overlay", L"Game overlay that's part of Xbox Game Bar. This app is required for certain games. Warning: Uninstalling this app may reduce game performance on PCs with certain modern processors.", AppCategory::XboxGaming, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.XboxGamingOverlay", { L"Microsoft.XboxGamingOverlay" }, L"Game Bar", L"This app provides an in-game overlay and integration with Xbox services. This app is required for certain games. Warning: Uninstalling this app may reduce game performance on PCs with certain modern processors.", AppCategory::XboxGaming, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.XboxIdentityProvider", { L"Microsoft.XboxIdentityProvider" }, L"Xbox Identity Provider", L"Xbox sign-in framework, required for some games and Xbox services", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.XboxSpeechToTextOverlay", { L"Microsoft.XboxSpeechToTextOverlay" }, L"Game Speech Window", L"Speech-to-text and text-to-speech for chat in supported games. Warning: This Windows component can be difficult to reinstall after removal", AppCategory::UnsafeSystem, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.YourPhone", { L"Microsoft.YourPhone" }, L"Phone Link", L"Connect an Android phone or iPhone to receive notifications, view messages, and make calls on your PC", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.ZuneMusic", { L"Microsoft.ZuneMusic" }, L"Media Player", L"Play local audio and video files and organize your music library", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"MicrosoftWindows.CrossDevice", { L"MicrosoftWindows.CrossDevice" }, L"Mobile devices", L"Mobile device integration with File Explorer and camera features", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"MicrosoftWindows.Client.WebExperience", { L"MicrosoftWindows.Client.WebExperience" }, L"Windows Widgets", L"Helps deliver and update certain features, like Widgets, through the Microsoft Store", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"Microsoft.WidgetsPlatformRuntime", { L"Microsoft.WidgetsPlatformRuntime" }, L"Widgets Platform Runtime", L"Runtime required for Windows Widgets to function", AppCategory::OptionalWindows, L"", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.OMENCommandCenter", { L"AD2F1837.OMENCommandCenter" }, L"HP OMEN Gaming Hub", L"HP gaming hub for performance monitoring and device settings", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AcerIncorporated.AcerCareCenterS", { L"AcerIncorporated.AcerCareCenterS" }, L"Acer Care Center", L"Acer device information, diagnostics, and maintenance tools", AppCategory::OemSoftware, L"Acer", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"B9ECED6F.ASUSPCAssistant", { L"B9ECED6F.ASUSPCAssistant" }, L"MyASUS", L"ASUS device settings, diagnostics, and support, including battery and fan controls on supported models", AppCategory::OemSoftware, L"ASUS", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"B9ECED6F.Glidex", { L"B9ECED6F.Glidex" }, L"ASUS GlideX", L"ASUS app for screen sharing and file transfer between devices", AppCategory::OemSoftware, L"ASUS", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCoLtd.SamsungQuickShare", { L"SAMSUNGELECTRONICSCoLtd.SamsungQuickShare" }, L"Samsung Quick Share", L"Samsung app for file sharing between nearby devices", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"9426MICRO-STARINTERNATION.MSICenter", { L"9426MICRO-STARINTERNATION.MSICenter" }, L"MSI Center", L"MSI device settings and performance monitoring", AppCategory::OemSoftware, L"MSI", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.PCGallery", { L"SAMSUNGELECTRONICSCO.LTD.PCGallery" }, L"Samsung Gallery", L"Samsung photo and video gallery", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCoLtd.SamsungFlux", { L"SAMSUNGELECTRONICSCoLtd.SamsungFlux" }, L"Samsung Flow", L"Samsung phone-to-PC connectivity, file sharing, and notification syncing", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCoLtd.SamsungNotes", { L"SAMSUNGELECTRONICSCoLtd.SamsungNotes" }, L"Samsung Notes", L"Notes, handwriting, and PDF annotation on supported Galaxy Books", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"B9ECED6F.ScreenPadMaster", { L"B9ECED6F.ScreenPadMaster" }, L"ASUS ScreenXpert", L"ASUS window management and ScreenPad controls on supported models", AppCategory::OemSoftware, L"ASUS", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.SamsungStudio", { L"SAMSUNGELECTRONICSCO.LTD.SamsungStudio" }, L"Samsung Studio", L"Samsung video editing app", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.SamsungScreenRecording", { L"SAMSUNGELECTRONICSCO.LTD.SamsungScreenRecording" }, L"Samsung Screen recorder", L"Record the screen and webcam on supported Galaxy Books", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.Bixby", { L"SAMSUNGELECTRONICSCO.LTD.Bixby" }, L"Samsung Bixby", L"Voice commands for apps, files, and settings on supported Galaxy Books", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.SamsungWelcome", { L"SAMSUNGELECTRONICSCO.LTD.SamsungWelcome" }, L"Samsung Galaxy Book Experience", L"Samsung app launcher and feature guides for Galaxy Book", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.SmartThingsWindows", { L"SAMSUNGELECTRONICSCO.LTD.SmartThingsWindows" }, L"Samsung SmartThings", L"Samsung app for connecting, monitoring, and controlling smart home devices", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCoLtd.MultiControl", { L"SAMSUNGELECTRONICSCoLtd.MultiControl" }, L"Samsung Multi control", L"Samsung keyboard and mouse sharing across compatible Galaxy devices", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCoLtd.SecondScreen", { L"SAMSUNGELECTRONICSCoLtd.SecondScreen" }, L"Samsung Second screen", L"Samsung app for using a compatible Galaxy tablet as an additional PC display", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"SAMSUNGELECTRONICSCO.LTD.PENUP", { L"SAMSUNGELECTRONICSCO.LTD.PENUP" }, L"Samsung PENUP", L"Samsung drawing and coloring app", AppCategory::OemSoftware, L"Samsung", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"9426MICRO-STARINTERNATION.BusinessCenter", { L"9426MICRO-STARINTERNATION.BusinessCenter" }, L"MSI Center Pro", L"MSI device settings, diagnostics, and performance optimization", AppCategory::OemSoftware, L"MSI", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AcerIncorporated.AcerRegistration", { L"AcerIncorporated.AcerRegistration" }, L"Acer Product Registration", L"Acer product registration app", AppCategory::OemSoftware, L"Acer", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"E0469640.SmartAppearance", { L"E0469640.SmartAppearance" }, L"Lenovo Smart Appearance", L"Lenovo camera effects and video call enhancements", AppCategory::OemSoftware, L"Lenovo", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"LGElectronics.LGMonitorApp", { L"LGElectronics.LGMonitorApp" }, L"LG Monitor App Installer", L"Installs compatible LG monitor utilities. Windows Update may reinstall it when an LG monitor is connected", AppCategory::OemSoftware, L"LG", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPAIExperienceCenter", { L"AD2F1837.HPAIExperienceCenter" }, L"HP AI Experience Center", L"HP app preinstalled on select HP AI PCs", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPConnectedMusic", { L"AD2F1837.HPConnectedMusic" }, L"HP Connected Music", L"Legacy HP app for local music, iTunes libraries, and streaming services", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPConnectedPhotopoweredbySnapfish", { L"AD2F1837.HPConnectedPhotopoweredbySnapfish" }, L"HP Connected Photo", L"Legacy HP app for photo syncing, Snapfish sharing, and print orders", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPDesktopSupportUtilities", { L"AD2F1837.HPDesktopSupportUtilities" }, L"HP Desktop Support Utilities", L"Displays the HP PC model, serial number, and BIOS information", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPEasyClean", { L"AD2F1837.HPEasyClean" }, L"HP Easy Clean", L"Temporarily disables input devices for cleaning", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPFileViewer", { L"AD2F1837.HPFileViewer" }, L"HP File Viewer", L"HP file viewer; supported formats are unverified", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPJumpStarts", { L"AD2F1837.HPJumpStarts" }, L"HP JumpStarts", L"HP PC setup, product registration, and app recommendations", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPPCHardwareDiagnosticsWindows", { L"AD2F1837.HPPCHardwareDiagnosticsWindows" }, L"HP PC Hardware Diagnostics Windows", L"Tests PC hardware, such as memory and storage, to help diagnose faults", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPPowerManager", { L"AD2F1837.HPPowerManager" }, L"HP Power Manager", L"Monitor battery health and manage charging settings on supported HP laptops", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPPrinterControl", { L"AD2F1837.HPPrinterControl" }, L"HP Smart", L"Print, scan, and manage supported HP printers", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPPrivacySettings", { L"AD2F1837.HPPrivacySettings" }, L"HP PC Privacy Settings", L"Manage privacy and data-sharing preferences for HP apps", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPQuickDrop", { L"AD2F1837.HPQuickDrop" }, L"HP QuickDrop", L"HP OEM software for quick file transfer between devices (discontinued)", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPQuickTouch", { L"AD2F1837.HPQuickTouch" }, L"HP QuickTouch", L"HP QuickTouch component; exact functionality is unverified", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPRegistration", { L"AD2F1837.HPRegistration" }, L"HP Registration", L"HP OEM software for product registration", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPSupportAssistant", { L"AD2F1837.HPSupportAssistant" }, L"HP Support Assistant", L"HP OEM software for support, updates, and troubleshooting", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPSureShieldAI", { L"AD2F1837.HPSureShieldAI" }, L"HP Sure Shield AI", L"HP utility; exact functionality is unverified", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPSystemInformation", { L"AD2F1837.HPSystemInformation" }, L"HP System Information", L"Displays the HP PC model, serial number, and BIOS information", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPWelcome", { L"AD2F1837.HPWelcome" }, L"HP Welcome", L"HP welcome and support app", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.HPWorkWell", { L"AD2F1837.HPWorkWell" }, L"HP WorkWell", L"Break reminders, stretching exercises, and tips for healthier PC use (discontinued)", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"AD2F1837.myHP", { L"AD2F1837.myHP" }, L"HP", L"HP device settings, support, and printer features on supported devices", AppCategory::OemSoftware, L"HP", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"E046963F.LenovoCompanion", { L"E046963F.LenovoCompanion" }, L"Lenovo Vantage", L"Lenovo OEM hub app for device settings, updates, and support", AppCategory::OemSoftware, L"Lenovo", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"LenovoCompanyLimited.LenovoVantageService", { L"LenovoCompanyLimited.LenovoVantageService" }, L"Lenovo Vantage Service", L"Background service component for Lenovo Vantage", AppCategory::OemSoftware, L"Lenovo", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"DellInc.DellSupportAssistforPCs", { L"DellInc.DellSupportAssistforPCs" }, L"Dell SupportAssist", L"Dell OEM support, diagnostic, and update tool", AppCategory::OemSoftware, L"Dell", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"DellInc.DellDigitalDelivery", { L"DellInc.DellDigitalDelivery" }, L"Dell Digital Delivery", L"Dell OEM software for delivering pre-purchased software (discontinued)", AppCategory::OemSoftware, L"Dell", AppRemovalMethod::Appx, false });
        v.push_back(AppSpec{ L"DellInc.DellMobileConnect", { L"DellInc.DellMobileConnect" }, L"Dell Mobile Connect", L"Connect Android phones and iPhones to a Dell PC (discontinued)", AppCategory::OemSoftware, L"Dell", AppRemovalMethod::Appx, false });
        return v;
    }();
    return catalog;
}

const TweakSpec* FindDebloatTweak(const std::wstring& id) {
    static const std::unordered_map<std::wstring, size_t> index = []() {
        std::unordered_map<std::wstring, size_t> m;
        const auto& cat = GetDebloatTweakCatalog();
        for (size_t i = 0; i < cat.size(); ++i) m[cat[i].id] = i;
        return m;
    }();
    auto it = index.find(id);
    return (it == index.end()) ? nullptr : &GetDebloatTweakCatalog()[it->second];
}

const AppSpec* FindDebloatApp(const std::wstring& primaryId) {
    static const std::unordered_map<std::wstring, size_t> index = []() {
        std::unordered_map<std::wstring, size_t> m;
        const auto& cat = GetDebloatAppCatalog();
        for (size_t i = 0; i < cat.size(); ++i) m[cat[i].primaryId] = i;
        return m;
    }();
    auto it = index.find(primaryId);
    return (it == index.end()) ? nullptr : &GetDebloatAppCatalog()[it->second];
}

} // namespace syspulse
