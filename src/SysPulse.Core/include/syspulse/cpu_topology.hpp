#pragma once

#include "types.hpp"
#include <cstddef>
#include <span>

namespace syspulse {

/// Queries x86-64 CPUID leaves and Windows CPU Set / Logical Processor APIs
/// to extract exact hybrid P-Core/E-Core topology, caches, and ISA extensions.
CpuTopologyInfo QueryCpuTopology();

/// Reads SMBIOS Type 17 tables via GetSystemFirmwareTable('RSMB') + GlobalMemoryStatusEx.
RamHardwareInfo QueryRamHardwareInfo();

/// High-resolution x86-64 RDTSC timestamp counter.
uint64_t ReadTsc() noexcept;

/// Runtime CPUID-dispatched SIMD (AVX2 / scalar fallback) statistics helpers.
struct SeriesStats {
    double minVal = 0.0;
    double maxVal = 0.0;
    double meanVal = 0.0;
    double slopePerStep = 0.0; // Linear regression slope for leak detection
};

SeriesStats ComputeSeriesStats(std::span<const double> samples) noexcept;

} // namespace syspulse
