#pragma once

#include "types.hpp"

namespace syspulse {

/// Audits 10 hidden Windows x86-64 hardware & OS configuration traps in pure user-mode:
/// - SMBIOS Type 17 RAM XMP/EXPO rated-vs-running & single-channel DIMM slot layout
/// - PCIe Link Width & Gen for GPUs and NVMe controllers (SetupAPI)
/// - CPU Max State (<100%) & Turbo Boost Disabled (PowerReadACValueIndex)
/// - VBS/HVCI on pre-MBEC older x86-64 CPUs
/// - NTFS 8.3 legacy short names & Pagefile missing / placed on HDD
/// - Broken / looping PnP devices (CfgMgr32)
/// - Stale offline mapped network drives (MPR)
/// - Active non-Microsoft Scheduled Tasks (ITaskService)
class HardwareAuditCollector {
public:
    SystemSnapshot::HardwareAuditSnapshot Capture(
        const CpuTopologyInfo& topo,
        const StorageSnapshot& storage);
};

} // namespace syspulse
