#pragma once

#include "types.hpp"

namespace syspulse {

/// Monitors aging/faulty hardware health & executes safe on-demand integrity spot-checks:
/// - SATA SMART bad sectors, wear %, temp & UDMA CRC cable errors (IOCTL_STORAGE_PREDICT_FAILURE)
/// - 7-Day Hardware Fault Event Log correlation (WHEA CPU/RAM, Disk 7/51/55/129/153, Display 4101 / nvlddmkm)
/// - NVIDIA NVML retired/remapped VRAM pages & ECC errors
/// - On-demand 512 MB RAM Pattern Check, 256 MB D3D11 VRAM Pattern Check, & Per-Core CPU Register Check
class HardwareIntegrityCollector {
public:
    SystemSnapshot::HardwareIntegritySnapshot Capture(
        const StorageSnapshot& storage,
        uint64_t badMemoryPages);

    static SystemSnapshot::IntegrityTestResult RunRamSpotCheck();
    static SystemSnapshot::IntegrityTestResult RunVramSpotCheck();
    static SystemSnapshot::IntegrityTestResult RunCpuCoreIntegrityCheck(uint32_t logicalCores);
};

} // namespace syspulse
