#pragma once

#include "debloat_types.hpp"
#include <vector>

namespace syspulse {

/// Returns the complete compile-time catalog of all native Windows debloat & tuning tweaks.
const std::vector<TweakSpec>& GetDebloatTweakCatalog();

/// Returns the complete compile-time catalog of all known bloatware, OEM, and optional Windows apps.
const std::vector<AppSpec>& GetDebloatAppCatalog();

/// Finds a tweak by its unique FeatureId, or returns nullptr.
const TweakSpec* FindDebloatTweak(const std::wstring& id);

/// Finds an app spec by its primaryId, or returns nullptr.
const AppSpec* FindDebloatApp(const std::wstring& primaryId);

/// Returns human-readable pillar display title.
std::wstring GetPillarTitle(DebloatPillar pillar);

/// Returns human-readable pillar subtitle.
std::wstring GetPillarSubtitle(DebloatPillar pillar);

} // namespace syspulse
