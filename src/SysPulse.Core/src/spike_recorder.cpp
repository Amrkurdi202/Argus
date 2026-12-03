#include "syspulse/spike_recorder.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>

namespace syspulse {

namespace {

std::wstring FormatLocalTimeHMS() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    return std::format(L"{:02d}:{:02d}:{:02d}", st.wHour, st.wMinute, st.wSecond);
}

std::wstring ToWide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

} // namespace

void SpikeRecorder::Record(const SystemSnapshot& snap) {
    SpikeFrame f{};
    f.timeLabel = FormatLocalTimeHMS();
    f.cpuPercent = snap.totalCpuPercent;
    f.ramPercent = snap.ramUsagePercent;
    f.diskTotalMBps = snap.storage.totalReadMBps + snap.storage.totalWriteMBps;
    f.netTotalMBps = snap.network.totalRxMBps + snap.network.totalTxMBps;
    f.maxDpcLatencyUs = snap.etwSecurity.maxDpcLatencyUs;
    f.gpuTempC = snap.sensors.nvidiaGpu.available ? snap.sensors.nvidiaGpu.temperatureC : 0;

    for (const auto& p : snap.processes) {
        if (p.cpuPercent > f.topCpuPct) {
            f.topCpuPct = p.cpuPercent;
            f.topCpuApp = std::format(L"{} (PID {})", p.name, p.pid);
        }
        const double ramMB = static_cast<double>(p.workingSetBytes) / (1024.0 * 1024.0);
        if (ramMB > f.topRamMB) {
            f.topRamMB = ramMB;
            f.topRamApp = std::format(L"{} (PID {})", p.name, p.pid);
        }
        const double diskMB = p.diskReadMBps + p.diskWriteMBps;
        if (diskMB > f.topDiskMBps) {
            f.topDiskMBps = diskMB;
            f.topDiskApp = std::format(L"{} (PID {})", p.name, p.pid);
        }
    }

    if (m_frames.size() >= kMaxFrames) {
        m_frames.pop_front();
    }
    m_frames.push_back(std::move(f));
}

size_t SpikeRecorder::FindPeakCpuIndex() const noexcept {
    if (m_frames.empty()) return 0;
    size_t best = 0;
    for (size_t i = 1; i < m_frames.size(); ++i) {
        if (m_frames[i].cpuPercent > m_frames[best].cpuPercent) best = i;
    }
    return best;
}

size_t SpikeRecorder::FindPeakDiskIndex() const noexcept {
    if (m_frames.empty()) return 0;
    size_t best = 0;
    for (size_t i = 1; i < m_frames.size(); ++i) {
        if (m_frames[i].diskTotalMBps > m_frames[best].diskTotalMBps) best = i;
    }
    return best;
}

size_t SpikeRecorder::FindPeakDpcIndex() const noexcept {
    if (m_frames.empty()) return 0;
    size_t best = 0;
    for (size_t i = 1; i < m_frames.size(); ++i) {
        if (m_frames[i].maxDpcLatencyUs > m_frames[best].maxDpcLatencyUs) best = i;
    }
    return best;
}

bool SpikeRecorder::ExportDiagnosticReport(
    const CpuTopologyInfo& topo,
    const RamHardwareInfo& ramHw,
    const SystemSnapshot& s,
    std::wstring& outFilePath) {
    wchar_t prof[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", prof, MAX_PATH);
    std::filesystem::path dir = (n > 0 && n < MAX_PATH)
        ? (std::filesystem::path(prof) / L"Desktop")
        : std::filesystem::temp_directory_path();
    std::filesystem::path file = dir / L"Argus_Diagnostic_Report.txt";
    outFilePath = file.wstring();

    std::wofstream out(file);
    if (!out.is_open()) return false;

    out << L"===========================================================\n";
    out << L" Argus x86-64 System Diagnostic Report\n";
    out << L" Captured at: " << FormatLocalTimeHMS() << L"\n";
    out << L"===========================================================\n\n";

    out << L"[CPU]\n";
    out << L"  Model : " << ToWide(topo.brand) << L" (" << ToWide(topo.vendor) << L")\n";
    out << L"  Cores : " << topo.physicalCores << L" physical / " << topo.logicalCores
        << L" logical (Hybrid=" << (topo.isHybrid ? L"Yes" : L"No") << L")\n";
    out << L"  Caches: L1=" << topo.l1CacheKB << L" KB, L2=" << topo.l2CacheKB
        << L" KB, L3=" << (topo.l3CacheKB / 1024) << L" MB\n";
    out << L"  Usage : " << std::format(L"{:.1f}%", s.totalCpuPercent)
        << L" | Timer Resolution: " << std::format(L"{:.2f} ms", s.timerResolutionMs) << L"\n\n";

    out << L"[RAM & VIRTUAL MEMORY]\n";
    out << L"  Hardware: " << (ramHw.totalPhysicalBytes / (1024ULL * 1024 * 1024)) << L" GiB "
        << ToWide(ramHw.memoryType) << L" @ " << ramHw.configuredSpeedMTs << L" MT/s ("
        << ramHw.populatedSlots << L"/" << ramHw.totalSlots << L" DIMMs)\n";
    out << L"  Usage   : " << std::format(L"{:.1f}% (Commit {:.1f}%)\n\n", s.ramUsagePercent, s.commitPercent);

    out << L"[GPU & SENSORS]\n";
    for (const auto& g : s.gpu.adapters) {
        out << L"  GPU     : " << g.name << L" | VRAM "
            << (g.dedicatedVramUsedBytes / (1024 * 1024)) << L" / "
            << (g.dedicatedVramLimitBytes / (1024 * 1024)) << L" MB\n";
    }
    if (s.sensors.nvidiaGpu.available) {
        const auto& ng = s.sensors.nvidiaGpu;
        out << L"  NVML    : Temp=" << ng.temperatureC << L"C, Fan=" << ng.fanPercent
            << L"%, Power=" << std::format(L"{:.1f}/{:.1f}W", ng.powerWatts, ng.powerLimitWatts)
            << L", Clocks=" << ng.graphicsClockMHz << L"/" << ng.memoryClockMHz << L" MHz\n";
    }
    for (const auto& dm : s.gpu.displays) {
        out << L"  Display : " << dm.deviceName << L" " << dm.width << L"x" << dm.height
            << L" @ " << dm.currentHz << L"Hz (Max " << dm.maxSupportedHz << L"Hz)\n";
    }
    out << L"\n[STORAGE]\n";
    for (const auto& d : s.storage.drives) {
        out << L"  Drive " << d.driveIndex << L": " << d.model << L" (" << d.busType << L", "
            << (d.isSsd ? L"SSD" : L"HDD") << L")\n";
    }
    for (const auto& v : s.storage.volumes) {
        out << L"  Volume " << v.rootPath << L": " << std::format(L"{:.1f}% used ({:.1f} GiB free)\n",
            v.usedPercent, static_cast<double>(v.freeBytes) / (1024.0 * 1024.0 * 1024.0));
    }

    out << L"\n[NETWORK & POWER]\n";
    out << L"  Power Plan: " << s.startupPower.activePowerPlan
        << L" | TCP=" << s.network.totalTcpConnections << L" | UDP=" << s.network.totalUdpEndpoints << L"\n";
    for (const auto& nic : s.network.nics) {
        out << L"  NIC: " << nic.name << L" @ " << nic.linkSpeedMbps << L" Mbps\n";
    }

    out << L"\n[TOP 10 RAM PROCESSES]\n";
    auto sorted = s.processes;
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        return a.workingSetBytes > b.workingSetBytes;
    });
    for (size_t i = 0; i < (std::min)(static_cast<size_t>(10), sorted.size()); ++i) {
        const auto& p = sorted[i];
        out << L"  " << std::format(L"{:<28} PID {:<6} {:>7.1f} MB  CPU {:>5.1f}%\n",
            p.name, p.pid, static_cast<double>(p.workingSetBytes) / (1024.0 * 1024.0), p.cpuPercent);
    }

    return true;
}

} // namespace syspulse
