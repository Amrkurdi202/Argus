#pragma once

#include "types.hpp"

namespace syspulse {

/// Queries physical drive bus types, SSD seek-penalty, NVMe SMART health logs
/// (temperature, wear %, spare %, unsafe shutdowns, media errors), and logical volume space.
class StorageCollector {
public:
    StorageSnapshot Capture();
};

} // namespace syspulse
