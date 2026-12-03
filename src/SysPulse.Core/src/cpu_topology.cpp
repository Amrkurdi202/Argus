#include "syspulse/cpu_topology.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <intrin.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <limits>
#include <set>
#include <vector>

namespace syspulse {

namespace detail {
SeriesStats ComputeSeriesStatsAvx2(std::span<const double> samples) noexcept;
}

namespace {

bool DetectAvx2Runtime() noexcept {
    int regs[4] = {};
    __cpuid(regs, 0);
    if (regs[0] < 7) return false;
    __cpuid(regs, 1);
    const bool osxsave = (regs[2] & (1 << 27)) != 0;
    const bool avx = (regs[2] & (1 << 28)) != 0;
    if (!osxsave || !avx) return false;

    const unsigned long long xcr0 = _xgetbv(0);
    if ((xcr0 & 0x6) != 0x6) return false;

    __cpuidex(regs, 7, 0);
    return (regs[1] & (1 << 5)) != 0;
}

SeriesStats ComputeSeriesStatsScalar(std::span<const double> samples) noexcept {
    SeriesStats st{};
    if (samples.empty()) return st;

    double minV = samples[0];
    double maxV = samples[0];
    double sumY = 0.0;
    double sumXY = 0.0;

    const size_t n = samples.size();
    for (size_t i = 0; i < n; ++i) {
        const double y = samples[i];
        if (y < minV) minV = y;
        if (y > maxV) maxV = y;
        sumY += y;
        sumXY += static_cast<double>(i) * y;
    }

    st.minVal = minV;
    st.maxVal = maxV;
    st.meanVal = sumY / static_cast<double>(n);

    if (n >= 2) {
        const double nd = static_cast<double>(n);
        const double sumX = (nd - 1.0) * nd * 0.5;
        const double sumX2 = (nd - 1.0) * nd * (2.0 * nd - 1.0) / 6.0;
        const double denom = nd * sumX2 - sumX * sumX;
        if (denom > 1e-12) {
            st.slopePerStep = (nd * sumXY - sumX * sumY) / denom;
        }
    }
    return st;
}

#pragma pack(push, 1)
struct RawSmbiosData {
    BYTE Used20CallingMethod;
    BYTE SMBIOSMajorVersion;
    BYTE SMBIOSMinorVersion;
    BYTE DmiRevision;
    DWORD Length;
    BYTE SMBIOSTableData[1];
};

struct SmbiosHeader {
    BYTE Type;
    BYTE Length;
    WORD Handle;
};
#pragma pack(pop)

std::string MemoryTypeToString(uint8_t code) {
    switch (code) {
        case 0x18: return "DDR3";
        case 0x1A: return "DDR4";
        case 0x1B: return "LPDDR";
        case 0x1C: return "LPDDR2";
        case 0x1D: return "LPDDR3";
        case 0x1E: return "LPDDR4";
        case 0x22: return "DDR5";
        case 0x23: return "LPDDR5";
        default:   return "DRAM";
    }
}

} // namespace

uint64_t ReadTsc() noexcept {
    return __rdtsc();
}

SeriesStats ComputeSeriesStats(std::span<const double> samples) noexcept {
    static const bool s_hasAvx2 = DetectAvx2Runtime();
    if (s_hasAvx2 && samples.size() >= 8) {
        return detail::ComputeSeriesStatsAvx2(samples);
    }
    return ComputeSeriesStatsScalar(samples);
}

CpuTopologyInfo QueryCpuTopology() {
    CpuTopologyInfo info{};

    int regs[4] = {};
    __cpuid(regs, 0);
    const int maxLeaf = regs[0];

    char vendorBuf[13] = {};
    std::memcpy(vendorBuf + 0, &regs[1], 4);
    std::memcpy(vendorBuf + 4, &regs[3], 4);
    std::memcpy(vendorBuf + 8, &regs[2], 4);
    info.vendor = vendorBuf;

    if (maxLeaf >= 1) {
        __cpuid(regs, 1);
        info.isHypervisor = (regs[2] & (1 << 31)) != 0;
    }

    if (maxLeaf >= 7) {
        __cpuidex(regs, 7, 0);
        info.hasAvx2 = DetectAvx2Runtime();
        info.hasBmi2 = (regs[1] & (1 << 8)) != 0;
        info.hasAvx512 = (regs[1] & (1 << 16)) != 0;
        info.isHybrid = (regs[3] & (1 << 15)) != 0;
    }

    __cpuid(regs, 0x80000000);
    const uint32_t maxExtLeaf = static_cast<uint32_t>(regs[0]);
    if (maxExtLeaf >= 0x80000004) {
        char brandBuf[49] = {};
        for (uint32_t i = 0; i < 3; ++i) {
            __cpuid(regs, static_cast<int>(0x80000002 + i));
            std::memcpy(brandBuf + i * 16, regs, 16);
        }
        std::string b(brandBuf);
        const auto start = b.find_first_not_of(' ');
        const auto end = b.find_last_not_of(' ');
        if (start != std::string::npos) {
            info.brand = b.substr(start, end - start + 1);
        }
    }

    if (maxExtLeaf >= 0x80000007) {
        __cpuid(regs, 0x80000007);
        info.hasInvariantTsc = (regs[3] & (1 << 8)) != 0;
    }

    // Physical cores & cache hierarchy via GetLogicalProcessorInformationEx
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationAll, nullptr, &len);
    if (len > 0) {
        std::vector<uint8_t> buf(len);
        if (GetLogicalProcessorInformationEx(RelationAll, reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()), &len)) {
            uint64_t l1Bytes = 0, l2Bytes = 0, l3Bytes = 0;
            size_t offset = 0;
            while (offset < len) {
                auto* rec = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data() + offset);
                if (rec->Relationship == RelationProcessorCore) {
                    info.physicalCores++;
                    for (WORD g = 0; g < rec->Processor.GroupCount; ++g) {
                        info.logicalCores += static_cast<uint32_t>(std::popcount(static_cast<uint64_t>(rec->Processor.GroupMask[g].Mask)));
                    }
                } else if (rec->Relationship == RelationCache) {
                    if (rec->Cache.Level == 1) l1Bytes += rec->Cache.CacheSize;
                    else if (rec->Cache.Level == 2) l2Bytes += rec->Cache.CacheSize;
                    else if (rec->Cache.Level == 3) l3Bytes += rec->Cache.CacheSize;
                }
                offset += rec->Size;
            }
            info.l1CacheKB = static_cast<uint32_t>(l1Bytes / 1024);
            info.l2CacheKB = static_cast<uint32_t>(l2Bytes / 1024);
            info.l3CacheKB = static_cast<uint32_t>(l3Bytes / 1024);
        }
    }

    // Hybrid P-Core / E-Core classification via GetSystemCpuSetInformation
    ULONG cpuSetLen = 0;
    GetSystemCpuSetInformation(nullptr, 0, &cpuSetLen, GetCurrentProcess(), 0);
    if (cpuSetLen > 0) {
        std::vector<uint8_t> csBuf(cpuSetLen);
        if (GetSystemCpuSetInformation(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(csBuf.data()), cpuSetLen, &cpuSetLen, GetCurrentProcess(), 0)) {
            uint8_t maxEff = 0;
            uint8_t minEff = 255;
            size_t off = 0;
            while (off < cpuSetLen) {
                auto* cs = reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(csBuf.data() + off);
                if (cs->Type == CpuSetInformation) {
                    maxEff = std::max(maxEff, cs->CpuSet.EfficiencyClass);
                    minEff = std::min(minEff, cs->CpuSet.EfficiencyClass);
                }
                off += cs->Size;
            }

            if (maxEff > minEff) {
                info.isHybrid = true;
            }

            std::set<uint8_t> pCoreIndices, eCoreIndices;
            off = 0;
            while (off < cpuSetLen) {
                auto* cs = reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(csBuf.data() + off);
                if (cs->Type == CpuSetInformation) {
                    if (info.isHybrid && cs->CpuSet.EfficiencyClass < maxEff) {
                        info.eCoreCpuSetIds.push_back(cs->CpuSet.Id);
                        eCoreIndices.insert(cs->CpuSet.CoreIndex);
                    } else {
                        info.pCoreCpuSetIds.push_back(cs->CpuSet.Id);
                        pCoreIndices.insert(cs->CpuSet.CoreIndex);
                    }
                }
                off += cs->Size;
            }
            info.pCoreCount = static_cast<uint32_t>(pCoreIndices.size());
            info.eCoreCount = static_cast<uint32_t>(eCoreIndices.size());
        }
    }

    if (info.pCoreCount == 0 && info.eCoreCount == 0) {
        info.pCoreCount = info.physicalCores;
    }

    return info;
}

RamHardwareInfo QueryRamHardwareInfo() {
    RamHardwareInfo ram{};

    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        ram.totalPhysicalBytes = mem.ullTotalPhys;
        ram.commitLimitBytes = mem.ullTotalPageFile;
    }

    // Parse SMBIOS Type 17 (Memory Device) for speed and DIMM slot layout
    const UINT size = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
    if (size > sizeof(RawSmbiosData)) {
        std::vector<uint8_t> buf(size);
        if (GetSystemFirmwareTable('RSMB', 0, buf.data(), size) == size) {
            const auto* raw = reinterpret_cast<const RawSmbiosData*>(buf.data());
            const uint8_t* ptr = raw->SMBIOSTableData;
            const uint8_t* end = ptr + raw->Length;

            while (ptr + sizeof(SmbiosHeader) <= end) {
                const auto* hdr = reinterpret_cast<const SmbiosHeader*>(ptr);
                if (hdr->Length < sizeof(SmbiosHeader) || ptr + hdr->Length > end) break;

                if (hdr->Type == 17 && hdr->Length >= 0x17) {
                    ram.totalSlots++;
                    const uint16_t sizeField = *reinterpret_cast<const uint16_t*>(ptr + 0x0C);
                    if (sizeField != 0 && sizeField != 0xFFFF) {
                        ram.populatedSlots++;
                        const uint8_t memType = ptr[0x12];
                        if (ram.memoryType.empty()) {
                            ram.memoryType = MemoryTypeToString(memType);
                        }
                        uint32_t speed = 0;
                        if (hdr->Length >= 0x22) {
                            speed = *reinterpret_cast<const uint16_t*>(ptr + 0x20); // Configured Memory Speed
                        }
                        if (speed == 0 && hdr->Length >= 0x17) {
                            speed = *reinterpret_cast<const uint16_t*>(ptr + 0x15); // Rated Speed
                        }
                        if (speed > ram.configuredSpeedMTs && speed < 20000) {
                            ram.configuredSpeedMTs = speed;
                        }
                    }
                }

                // Skip formatted section + double-null-terminated string section
                const uint8_t* next = ptr + hdr->Length;
                while (next + 1 < end && !(next[0] == 0 && next[1] == 0)) {
                    next++;
                }
                ptr = next + 2;
            }
        }
    }

    if (ram.memoryType.empty()) {
        ram.memoryType = "DRAM";
    }
    return ram;
}

} // namespace syspulse
