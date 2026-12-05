#include "syspulse/auto_optimizer.hpp"
#include "syspulse/cpu_topology.hpp"
#include "syspulse/debloat_catalog.hpp"
#include "syspulse/debloat_engine.hpp"
#include "syspulse/ipc_ringbuffer.hpp"
#include "syspulse/nt_collector.hpp"
#include "syspulse/remediation.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <thread>

int main() {
    using namespace syspulse;

    std::cout << "=== SysPulse.Core Phase 1 Verification ===\n";

    // 1. CPUID & Topology
    const auto topo = QueryCpuTopology();
    std::cout << "CPU Vendor : " << topo.vendor << "\n";
    std::cout << "CPU Brand  : " << topo.brand << "\n";
    std::cout << "Cores      : " << topo.physicalCores << "P / " << topo.logicalCores << "L"
              << " (Hybrid=" << (topo.isHybrid ? "Yes" : "No")
              << ", P-Cores=" << topo.pCoreCount << ", E-Cores=" << topo.eCoreCount << ")\n";
    std::cout << "Caches (KB): L1=" << topo.l1CacheKB << " L2=" << topo.l2CacheKB << " L3=" << topo.l3CacheKB << "\n";
    std::cout << "ISA Flags  : AVX2=" << topo.hasAvx2 << " AVX512=" << topo.hasAvx512
              << " BMI2=" << topo.hasBmi2 << " InvariantTSC=" << topo.hasInvariantTsc << "\n";
    assert(topo.logicalCores >= 1);

    // 2. SMBIOS RAM Hardware Info
    const auto ramHw = QueryRamHardwareInfo();
    std::cout << "RAM HW     : " << (ramHw.totalPhysicalBytes / (1024ULL * 1024 * 1024)) << " GiB "
              << ramHw.memoryType << " @ " << ramHw.configuredSpeedMTs << " MT/s ("
              << ramHw.populatedSlots << "/" << ramHw.totalSlots << " slots)\n";
    assert(ramHw.totalPhysicalBytes > 0);

    // 3. AVX2 SIMD Series Stats & Leak Slope Test
    const double testSeries[10] = {100.0, 102.0, 104.0, 106.0, 108.0, 110.0, 112.0, 114.0, 116.0, 118.0};
    const auto stats = ComputeSeriesStats(testSeries);
    std::cout << "SIMD Stats : min=" << stats.minVal << " max=" << stats.maxVal
              << " mean=" << stats.meanVal << " slope=" << stats.slopePerStep << "\n";
    assert(std::abs(stats.minVal - 100.0) < 1e-6);
    assert(std::abs(stats.maxVal - 118.0) < 1e-6);
    assert(std::abs(stats.meanVal - 109.0) < 1e-6);
    assert(std::abs(stats.slopePerStep - 2.0) < 1e-6);

    // 4. Lock-free SPSC Ring Buffer Test
    LockFreeSpscRingBuffer<uint64_t, 8> rb;
    if (!rb.Empty()) return 1;
    for (uint64_t i = 1; i <= 7; ++i) {
        if (!rb.TryPush(i)) return 1;
    }
    if (rb.TryPush(99)) return 1; // Full (Capacity - 1)
    for (uint64_t i = 1; i <= 7; ++i) {
        uint64_t v = 0;
        if (!rb.TryPop(v) || v != i) return 1;
    }
    if (!rb.Empty()) return 1;
    std::cout << "SPSC Ring  : PASS\n";

    // 5. Live ntdll Telemetry Collector (2 ticks for CPU delta)
    NtTelemetryCollector collector;
    (void)collector.CaptureSnapshot();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    auto snap = collector.CaptureSnapshot();

    std::cout << "Collector  : " << snap.collectorDurationUs << " us | CPU="
              << std::fixed << std::setprecision(1) << snap.totalCpuPercent << "% | RAM="
              << snap.ramUsagePercent << "% | Commit=" << snap.commitPercent
              << "% | Timer=" << snap.timerResolutionMs << " ms | Procs="
              << snap.processes.size() << " | PoolTags=" << snap.topPoolTags.size() << "\n";
    assert(!snap.processes.empty());
    assert(!snap.cores.empty());

    // Print top 5 RAM processes
    std::sort(snap.processes.begin(), snap.processes.end(), [](const auto& a, const auto& b) {
        return a.workingSetBytes > b.workingSetBytes;
    });
    std::cout << "Top 5 RAM Processes:\n";
    for (size_t i = 0; i < std::min<size_t>(5, snap.processes.size()); ++i) {
        const auto& p = snap.processes[i];
        std::wcout << L"  [" << p.pid << L"] " << p.name << L" - "
                   << (p.workingSetBytes / (1024 * 1024)) << L" MB (Threads=" << p.threadCount
                   << L", Handles=" << p.handleCount << L", GDI=" << p.gdiObjectCount << L")\n";
    }

    // 6. Phase 2 Subsystems Verification
    std::cout << "--- Phase 2 Subsystems ---\n";
    std::cout << "Storage    : " << snap.storage.drives.size() << " drives, "
              << snap.storage.volumes.size() << " volumes\n";
    for (const auto& d : snap.storage.drives) {
        std::wcout << L"  Drive[" << d.driveIndex << L"] " << d.model << L" (" << d.busType
                   << (d.isSsd ? L", SSD" : L", HDD") << L") SMART=" << d.hasSmartData
                   << L" Temp=" << d.temperatureC << L"C Wear=" << d.wearPercentUsed << L"%\n";
    }
    std::cout << "GPUs       : " << snap.gpu.adapters.size() << " adapter(s), "
              << snap.gpu.displays.size() << " display(s)\n";
    for (const auto& g : snap.gpu.adapters) {
        std::wcout << L"  GPU: " << g.name << L" | VRAM "
                   << (g.dedicatedVramUsedBytes / (1024 * 1024)) << L" / "
                   << (g.dedicatedVramLimitBytes / (1024 * 1024)) << L" MB (" << g.vramUsagePercent << L"%)\n";
    }
    for (const auto& dm : snap.gpu.displays) {
        std::wcout << L"  Display: " << dm.deviceName << L" " << dm.width << L"x" << dm.height
                   << L" @ " << dm.currentHz << L"Hz (Max " << dm.maxSupportedHz << L"Hz)\n";
    }
    std::cout << "Network    : " << snap.network.nics.size() << " active NIC(s), TCP="
              << snap.network.totalTcpConnections << " UDP=" << snap.network.totalUdpEndpoints << "\n";
    for (const auto& n : snap.network.nics) {
        std::wcout << L"  NIC: " << n.name << L" @ " << n.linkSpeedMbps << L" Mbps\n";
    }
    std::cout << "ETW/Sec    : ETWActive=" << snap.etwSecurity.etwSessionActive
              << " Minifilters=" << snap.etwSecurity.minifilters.size()
              << " EventErrors24h=" << snap.etwSecurity.recentErrors.size()
              << " DefenderPID=" << snap.etwSecurity.defenderPid << "\n";

    std::cout << "--- Phase 3 Subsystems ---\n";
    std::wcout << L"Power/Boot : Plan=" << snap.startupPower.activePowerPlan
               << L" | Boot=" << snap.startupPower.lastBootDurationMs << L" ms"
               << L" | StartupItems=" << snap.startupPower.startupItems.size()
               << L" | Services=" << snap.startupPower.services.size() << L"\n";

    std::cout << "--- Phase 4 Sensors & Timeline ---\n";
    if (snap.sensors.nvidiaGpu.available) {
        const auto& ng = snap.sensors.nvidiaGpu;
        std::wcout << L"NVML GPU   : " << ng.name << L" | Temp=" << ng.temperatureC
                   << L"C | Fan=" << ng.fanPercent << L"% | Power=" << ng.powerWatts
                   << L"/" << ng.powerLimitWatts << L"W | Clocks=" << ng.graphicsClockMHz
                   << L"/" << ng.memoryClockMHz << L" MHz\n";
    } else {
        std::cout << "NVML GPU   : Not detected\n";
    }
    std::cout << "ACPI Zones : " << snap.sensors.acpiZones.size() << "\n";

    std::cout << "--- Phase 5 Diagnostics (AV/EDR, Boot Culprits, Junk & Ceilings) ---\n";
    std::cout << "AV Engines : " << snap.etwSecurity.avProcesses.size()
              << " | BootCulprits=" << snap.startupPower.bootCulprits.size()
              << " | JunkLocations=" << snap.storage.junkLocations.size() << "\n";
    for (const auto& av : snap.etwSecurity.avProcesses) {
        std::wcout << L"  AV: " << av.vendorLabel << L" (" << av.processName << L", PID " << av.pid << L")\n";
    }
    for (const auto& j : snap.storage.junkLocations) {
        std::wcout << L"  Junk: " << j.displayName << L" = " << (j.totalBytes / (1024 * 1024))
                   << L" MB (" << j.fileCount << L" files)\n";
    }

    std::cout << "--- Deep Diagnostics & Hardware Integrity Verification ---\n";
    std::cout << "Stalls     : " << snap.stalledThreads.size() << " frozen/deadlocked/stalled thread(s)\n";
    std::cout << "RAM XMP    : Running=" << snap.hardwareAudit.ramRunningSpeedMTs
              << " MT/s, Rated=" << snap.hardwareAudit.ramRatedSpeedMTs
              << " MT/s, XmpOff=" << snap.hardwareAudit.xmpLikelyDisabled << "\n";
    std::cout << "CPU Caps   : MaxState=" << snap.hardwareAudit.cpuMaxStatePct
              << "%, TurboOff=" << snap.hardwareAudit.turboBoostDisabled
              << ", HVCI_PreMBEC=" << snap.hardwareAudit.hvciEnabledOnPreMbecCpu
              << ", NTFS83=" << snap.hardwareAudit.ntfs8dot3Enabled << "\n";
    std::cout << "PCIe Links : " << snap.hardwareAudit.pcieLinks.size()
              << " | ProblemDevs=" << snap.hardwareAudit.problemDevices.size()
              << " | StaleDrives=" << snap.hardwareAudit.staleDrives.size()
              << " | SchedTasks=" << snap.hardwareAudit.scheduledTasks.size() << "\n";
    for (const auto& pl : snap.hardwareAudit.pcieLinks) {
        std::wcout << L"  PCIe[" << pl.deviceClass << L"] " << pl.deviceName
                   << L" x" << pl.currentWidth << L"/x" << pl.maxWidth
                   << L" Gen" << pl.currentGen << L"/Gen" << pl.maxGen << L"\n";
    }
    std::cout << "Integrity  : BadRamPages=" << snap.hardwareIntegrity.badMemoryPages
              << " | SataSMART=" << snap.hardwareIntegrity.sataSmart.size()
              << " | FaultEvents7d=" << snap.hardwareIntegrity.faultEvents.size() << "\n";

    // Run all 3 on-demand hardware integrity spot-checks!
    const auto ramTest = HardwareIntegrityCollector::RunRamSpotCheck();
    std::wcout << L"  Test[RAM]  : " << ramTest.details << L"\n";
    assert(ramTest.passed);

    const auto vramTest = HardwareIntegrityCollector::RunVramSpotCheck();
    std::wcout << L"  Test[VRAM] : " << vramTest.details << L"\n";
    assert(vramTest.passed);

    const auto cpuTest = HardwareIntegrityCollector::RunCpuCoreIntegrityCheck(topo.logicalCores);
    std::wcout << L"  Test[CPU]  : " << cpuTest.details << L"\n";
    assert(cpuTest.passed);

    // 7. Safety Guardrail Verification (must block killing System PID 4)
    RemediationEngine engine(topo);
    const auto blocked = engine.ApplyFix(FixActionType::KillProcess, 4, L"System");
    assert(!blocked.success);
    std::wcout << L"Guardrail  : PASS (" << blocked.message << L")\n";

    // 8. Clear Bloatware Engine Verification (Catalog + Scan + Registry Snapshot Roundtrip)
    std::cout << "--- Clear Bloatware Engine Verification ---\n";
    const auto& tweakCatalog = GetDebloatTweakCatalog();
    const auto& appCatalog = GetDebloatAppCatalog();
    std::cout << "DebloatCat : " << tweakCatalog.size() << " tweaks, " << appCatalog.size() << " apps\n";
    assert(tweakCatalog.size() >= 90);
    assert(appCatalog.size() >= 160);
    for (const auto& t : tweakCatalog) {
        if (t.kind == TweakKind::RegistryOnly) {
            assert(!t.applyOps.empty());
        }
    }
    assert(FindDebloatTweak(L"DisableTelemetry") != nullptr);
    assert(FindDebloatTweak(L"DisableDeliveryOptimization") != nullptr);
    assert(FindDebloatApp(L"Clipchamp.Clipchamp") != nullptr);

    const uint32_t winBuild = DebloatEngine::GetWindowsBuildNumber();
    assert(winBuild >= 10240);
    const auto debloatScan = DebloatEngine::ScanSystem();
    assert(debloatScan.tweakStates.size() == tweakCatalog.size());
    assert(debloatScan.appStates.size() == appCatalog.size());
    const auto recPlan = DebloatEngine::BuildPresetPlan(DebloatPreset::Recommended, debloatScan, false);
    std::wcout << L"DebloatScan: Build=" << winBuild
               << L" | OEM=" << (debloatScan.oemManufacturer.empty() ? L"(none)" : debloatScan.oemManufacturer)
               << L" | SafeBloat=" << debloatScan.installedSafeBloatCount
               << L" | RecDelta=" << recPlan.tweakIdsToApply.size() << L" tweaks, "
               << recPlan.appIdsToRemove.size() << L" apps\n";

    // Isolated HKCU registry apply + snapshot save/load + exact rollback test
    const std::wstring testSubKey = L"Software\\SysPulse_UnitTest_Debloat";
    std::vector<RegOp> testOps = {
        { RegHive::HKCU, testSubKey, L"TestDword", RegOpKind::SetDword, 42u, L"", {} },
        { RegHive::HKCU, testSubKey, L"TestStr", RegOpKind::SetString, 0u, L"ArgusClean", {} },
        { RegHive::HKCU, testSubKey, L"TestBin", RegOpKind::SetBinary, 0u, L"", { 0xDE, 0xAD, 0xBE, 0xEF } },
    };
    std::vector<RegBackupEntry> beforeSnap;
    assert(DebloatEngine::CaptureRegBackups(testOps, beforeSnap));
    std::wstring regErr;
    assert(DebloatEngine::ApplyRegOps(testOps, regErr));
    assert(DebloatEngine::TestRegOpsApplied(testOps));

    const auto tmpSnapPath = (std::filesystem::temp_directory_path() / L"argus_debloat_unit_test.dat").wstring();
    assert(DebloatEngine::SaveSnapshotFile(tmpSnapPath, L"Unit Test Snapshot", beforeSnap));
    std::wstring loadedSummary;
    std::vector<RegBackupEntry> loadedBackups;
    assert(DebloatEngine::LoadSnapshotFile(tmpSnapPath, loadedSummary, loadedBackups));
    assert(loadedSummary == L"Unit Test Snapshot");
    assert(loadedBackups.size() == beforeSnap.size());
    assert(DebloatEngine::RestoreRegBackups(loadedBackups, regErr));
    assert(!DebloatEngine::TestRegOpsApplied(testOps));
    std::error_code ec;
    std::filesystem::remove(tmpSnapPath, ec);
    std::cout << "DebloatSnap: PASS (exact apply + snapshot save/load + rollback)\n";

    // 9. Auto Optimize Engine Verification (Protected Essential Apps + 5-Level Planner)
    std::cout << "--- Auto Optimize Engine Verification ---\n";
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Microsoft.Edge"));
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Google.Chrome"));
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Microsoft.Paint"));
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Microsoft.MSPaint"));
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Microsoft.WindowsNotepad"));
    assert(AutoOptimizerEngine::IsProtectedEssentialApp(L"Microsoft.WindowsStore"));
    assert(!AutoOptimizerEngine::IsProtectedEssentialApp(L"Clipchamp.Clipchamp"));

    const auto optScan = AutoOptimizerEngine::ScanAll(snap, debloatScan);
    assert(optScan.healthScore >= 18 && optScan.healthScore <= 100);
    for (const auto& item : optScan.items) {
        if (item.actionKind == OptimizeActionKind::RemoveBloatApp) {
            assert(!AutoOptimizerEngine::IsProtectedEssentialApp(item.targetKey));
        }
    }
    const auto lvl1 = AutoOptimizerEngine::SummarizeLevel(optScan, OptimizeLevel::VerySoft);
    const auto lvl3 = AutoOptimizerEngine::SummarizeLevel(optScan, OptimizeLevel::Balanced);
    const auto lvl5 = AutoOptimizerEngine::SummarizeLevel(optScan, OptimizeLevel::VeryAggressive);
    assert(lvl1.totalItems <= lvl3.totalItems && lvl3.totalItems <= lvl5.totalItems);
    std::cout << "AutoOptScan: Score=" << optScan.healthScore << "/100 | L1=" << lvl1.totalItems
              << " L3=" << lvl3.totalItems << " L5=" << lvl5.totalItems << " items (Protected apps guardrail PASS)\n";

    std::cout << "=== ALL CORE TESTS PASSED ===\n";
    return 0;
}
