#pragma once

#include "types.hpp"

namespace syspulse {

/// Collects Windows Boot performance (Event ID 100), active Power Plan & Battery state,
/// Registry Startup apps (HKCU/HKLM Run + reversible SysPulse disabled backup),
/// and auto-start background services.
class StartupAndPowerCollector {
public:
    SystemSnapshot::StartupAndPowerSnapshot Capture();

    // Resolves executable FileVersionInfo (CompanyName, FileDescription) and generates a
    // plain-English safety classification ("Safe", "Caution", "Keep") + human advice.
    static void ExplainItem(const std::wstring& name,
                            const std::wstring& displayName,
                            const std::wstring& rawCommandOrPath,
                            bool isService,
                            bool isTask,
                            std::wstring& inOutPublisher,
                            std::wstring& inOutDescription,
                            std::wstring& outSafetyTag,
                            std::wstring& outAdvice);
};

} // namespace syspulse
