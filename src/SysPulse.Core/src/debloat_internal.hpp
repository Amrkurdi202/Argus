#pragma once

#include "syspulse/debloat_types.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace syspulse::detail {

// ---- debloat_apps.cpp ----
struct InstalledAppxPackage {
    std::wstring name;
    std::wstring fullName;
    std::wstring familyName;
};

std::vector<InstalledAppxPackage> EnumerateInstalledAppxPackages();
bool IsOneDriveInstalled();
bool IsEdgeInstalled();

bool RemoveAppxPackagesMatching(const std::vector<std::wstring>& matchIds, bool deprovisionAllUsers, std::wstring& outLog);
bool UninstallOneDriveNative(std::wstring& outLog);
bool ForceUninstallEdgeNative(std::wstring& outLog);

// ---- debloat_system.cpp ----
bool SetTelemetryScheduledTasksState(bool enable, std::wstring& outLog);
bool SetWindowsServiceStartType(const std::wstring& serviceName, uint32_t startType, std::wstring& outLog);
bool QueryWindowsServiceStartType(const std::wstring& serviceName, uint32_t& outStartType);

bool IsWindowsOptionalFeatureEnabledNative(const std::wstring& featureName);
bool SetWindowsOptionalFeatureNative(const std::wstring& featureName, bool enable, std::wstring& outLog);

bool IsStoreSearchSuggestionsDisabledNative();
bool SetStoreSearchSuggestionsNative(bool disable, std::wstring& outLog);

bool ClearStartMenuPinsNative(bool allUsers, std::wstring& outLog);
void TerminateProcessesContaining(const std::wstring& substringLower);
bool CreateRestorePointNative(const std::wstring& description, std::wstring& outLog);
std::wstring QuerySystemManufacturerNative();
bool RestartExplorerNative(std::wstring& outLog);
void BroadcastSettingChangeNative();

} // namespace syspulse::detail
