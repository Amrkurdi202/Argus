#pragma once

#include "types.hpp"
#include <cstddef>
#include <deque>
#include <string>

namespace syspulse {

struct SpikeFrame {
    std::wstring timeLabel; // HH:MM:SS
    double cpuPercent = 0.0;
    double ramPercent = 0.0;
    double diskTotalMBps = 0.0;
    double netTotalMBps = 0.0;
    double maxDpcLatencyUs = 0.0;
    uint32_t gpuTempC = 0;

    std::wstring topCpuApp;
    double topCpuPct = 0.0;

    std::wstring topRamApp;
    double topRamMB = 0.0;

    std::wstring topDiskApp;
    double topDiskMBps = 0.0;
};

/// Rolling 5-minute circular spike buffer (~200 frames at 1.5s interval)
/// so users can scrub back immediately after a lag/stutter spike and see the exact culprit.
class SpikeRecorder {
public:
    static constexpr size_t kMaxFrames = 200;

    void Record(const SystemSnapshot& snap);

    size_t Size() const noexcept { return m_frames.size(); }
    const SpikeFrame& At(size_t index) const { return m_frames.at(index); }

    size_t FindPeakCpuIndex() const noexcept;
    size_t FindPeakDiskIndex() const noexcept;
    size_t FindPeakDpcIndex() const noexcept;

    /// Exports a full human-readable diagnostic report to Desktop\SysPulse_Report.txt.
    static bool ExportDiagnosticReport(
        const CpuTopologyInfo& topo,
        const RamHardwareInfo& ramHw,
        const SystemSnapshot& snap,
        std::wstring& outFilePath);

private:
    std::deque<SpikeFrame> m_frames;
};

} // namespace syspulse
