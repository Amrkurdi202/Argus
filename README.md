<p align="center">
  <img src="docs/social-preview.png" alt="Argus — Your Eyes inside Windows" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/Amrkurdi202/Argus/releases/latest">
    <img src="https://img.shields.io/github/v/release/Amrkurdi202/Argus?style=flat-square&logo=github&label=Release" alt="Latest Release" />
  </a>
  <a href="https://github.com/Amrkurdi202/Argus/releases">
    <img src="https://img.shields.io/github/downloads/Amrkurdi202/Argus/total?style=flat-square&label=Downloads" alt="Downloads" />
  </a>
  <a href="https://github.com/Amrkurdi202/Argus/actions/workflows/build.yml">
    <img src="https://img.shields.io/github/actions/workflow/status/Amrkurdi202/Argus/build.yml?style=flat-square&label=CI%20Build" alt="CI Build" />
  </a>
  <img src="https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D4?style=flat-square&logo=windows" alt="Windows 10/11 x64" />
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-Unlicense-blue?style=flat-square" alt="The Unlicense" />
  </a>
</p>

<p align="center">
  <strong>Native C++20 &bull; WinUI 3 (Windows App SDK) &bull; Zero Kernel Drivers &bull; Zero Telemetry &bull; Reversible Fixes</strong>
</p>

<br/>

<p align="center">
  <a href="https://github.com/Amrkurdi202/Argus/releases/latest/download/ArgusSetup.exe">
    <img src="https://img.shields.io/badge/⬇%20Download%20Argus%20for%20Windows-Free%20Installer%20(ArgusSetup.exe)-2EA44F?style=for-the-badge" alt="Download Argus for Windows" height="44" />
  </a>
</p>

<p align="center">
  <sub>
    <strong>Windows 10 &amp; 11 (64-bit)</strong> &bull; Just download and double-click to install &bull;
    <a href="https://github.com/Amrkurdi202/Argus/releases/latest/download/Argus-x64-Portable.zip">Portable ZIP (No Install)</a> &bull;
    <a href="https://github.com/Amrkurdi202/Argus/releases/latest">All Release Files</a>
  </sub>
</p>

---

## Download

- **[Download Installer (`ArgusSetup.exe`)](https://github.com/Amrkurdi202/Argus/releases/latest/download/ArgusSetup.exe)** — Easiest option: creates Start Menu & Desktop shortcuts and registers a clean uninstaller in Windows Installed Apps (supports `/S` silent install).
- **[Download Portable ZIP (`Argus-x64-Portable.zip`)](https://github.com/Amrkurdi202/Argus/releases/latest/download/Argus-x64-Portable.zip)** — Zero-install archive; unzip and run `Argus.exe`.

> **Tip:** Right-click and choose **Run as Administrator** to unlock real-time Kernel ETW tracing, `1.0 ms` timer offender attribution, SMART/SMBIOS hardware audits, and service/WFP remediations.

---

## Screenshots

| Overview & Bottleneck Detection | Auto Optimize (5-Level Autonomous + Customized) |
| :---: | :---: |
| [![Overview](docs/screenshots/overview.png)](docs/screenshots/overview.png) | [![Auto Optimize](docs/screenshots/auto-optimize.png)](docs/screenshots/auto-optimize.png) |
| **RAM & Memory Diagnostics (Resizable Columns)** | **CPU, Threading & `1.0 ms` Timer Offenders** |
| [![RAM & Memory](docs/screenshots/ram-memory.png)](docs/screenshots/ram-memory.png) | [![CPU & Threading](docs/screenshots/cpu-threading.png)](docs/screenshots/cpu-threading.png) |

---

## Why Argus?

Task Manager shows *what* is using CPU or RAM, but rarely explains **why** your PC feels sluggish—or how to fix it safely without breaking Windows. **Argus** pairs native NT/ETW/DXGI/NVML/SMART diagnostics with plain-English explanations and reversible 1-click fixes.

| Capability | Windows Task Manager | Process Explorer | **Argus** |
| :--- | :---: | :---: | :---: |
| Pinpoints exact app forcing `1.0 ms` / `0.5 ms` CPU timer tick (Kernel-Power ETW) | — | — | **Yes** |
| Identifies **which app triggered** an Antivirus file-open storm | — | — | **Yes** |
| Detects frozen UI windows & cross-process deadlocks (WCT) + **Kill Blocker Only** | — | Manual | **Yes** |
| Plain-English safety ratings (`Safe` / `Caution` / `Keep`) for Services, Startup & Tasks | — | — | **Yes** |
| Hardware trap audit (XMP off, degraded PCIe lanes, 60 Hz on 144 Hz panel, SATA SMART) | — | — | **Yes** |
| Built-in non-destructive RAM, VRAM & CPU Core Integrity spot-checks | — | — | **Yes** |
| Temporary per-app internet block (WFP, auto-clears on exit) | — | — | **Yes** |
| Persistent **Audit & Undo Log** for reversible fixes | — | — | **Yes** |
| Native C++20 + WinUI 3, **zero kernel drivers** | Yes | Kernel driver | **Yes** |

---

## Key Capabilities

> **Want to see every single feature in detail?** Read the **[Complete End-User Feature List (`FEATURES.md`)](FEATURES.md)** covering all 14 sections, every 1-click fix, all 5 Auto Optimize levels, and all 97 native bloatware/privacy/AI tweaks.

- **Auto Optimize (Whole-PC Health Score & 2-Mode Optimizer)**
  - Scans every Argus subsystem at once (temp junk, display Hz caps, CPU boost caps, NTFS 8.3, stale drives, safe startup/tasks/services, AV file-storms, bloatware, and privacy/AI settings) and computes a **0–100 PC Health & Speed Score**.
  - **Autonomous Mode**: One-click 5-level intensity slider (**Very Soft → Soft → Balanced → Aggressive → Very Aggressive**) with live impact preview, **Customize This Plan** handoff, and automatic Restore Point + Undo Snapshot.
  - **Protected Essential Apps Guardrail**: Never removes Edge, Chrome, Paint, Notepad, Microsoft Store, Terminal, Calculator, Photos, Camera, or Snipping Tool.
- **Clear Bloatware (100% Native WinAPI — Zero PowerShell / Zero Scripts)**
  - 3-step progressive Fluent wizard covering **97 native Windows tweaks** (privacy, ads, Copilot/Recall/AI, Start Menu, Taskbar, Explorer, Windows Update, Sandbox/WSL) and **162 bloatware/OEM apps** via WinRT `PackageManager`, `advapi32`, `ITaskService`, `SCM`, and `dismapi.dll`.
  - Automatically saves exact pre-change registry snapshots (`snap_*.dat`) for 1-click exact rollback.
- **CPU & Threading Diagnostics**
  - Per-core utilization & DPC latency bars, P-core / E-core hybrid topology detection, and **High-Frequency Timer (`1.0 ms` / `0.5 ms`) offender attribution** via `Microsoft-Windows-Kernel-Power` ETW.
  - **Frozen App, Deadlock & Stall Detector** using Wait Chain Traversal (WCT) and thread wait-reason analysis, with 1-click **Kill Blocker Process Only**.
- **RAM & Memory Diagnostics**
  - Working set, private bytes, commit charge, standby list, and slope-based **memory leak detection**.
  - Plain-English clarity for **Windows Memory Compression (`MemCompression`)** with safe toggle + Working Set Trim, EcoQoS, and Standby List purge.
- **Storage, Disk I/O & Cleanup**
  - Live per-process throughput, IOPS, and % of drive bus ceiling (NVMe / SATA SSD / HDD).
  - NVMe & SATA SMART health (temperature, wear, reallocated/pending sectors, UDMA CRC cable errors) plus 1-click temp/cache cleanup.
- **GPU, VRAM & Display**
  - DXGI per-adapter VRAM, NVIDIA NVML live thermals/fan/power/clocks, per-process VRAM & GPU %, and **1-click Display Refresh Rate fix** (detects 60 Hz on 144 Hz+ panels).
- **Network & Temporary WFP Firewall**
  - Active NIC link speed (flags degraded 100 Mbps links), TCP/UDP sockets, DNS flush, and **temporary per-app internet blocking** via Windows Filtering Platform (auto-clears on exit).
- **ETW Security & Antivirus File-Storm Attribution**
  - Real-time kernel ETW DPC/ISR/FileIO tracing, detects Defender & third-party AV/EDR engines, and pinpoints **which app triggered a high-churn AV file-open storm**—with 1-click throttle or safe folder exclusion.
- **Startup Apps, Background Services & Scheduled Tasks**
  - Pulls official Windows Service Descriptions, Task Scheduler metadata, and EXE `FileVersionInfo` (`Publisher` + `FileDescription`).
  - Automatic plain-English **Safety Ratings (`Safe` / `Caution` / `Keep`)**, rich hover explanations, visual dimming for disabled/stopped items, and **multi-level sorting** across all columns (`Left-click` 3-state cycle, `Right-click` to remove).
- **Hardware Health & Integrity**
  - Audits RAM XMP/EXPO speed, PCIe link width/gen degradation, CPU Turbo Boost / Max State caps, HVCI on pre-MBEC CPUs, NTFS 8.3 legacy short names, stale mapped drives, and failing PnP devices.
  - Built-in non-destructive **RAM, VRAM, and CPU Core Integrity spot-checks**.
- **Spike Recorder & Persistent Undo Journal**
  - Rolling 15-minute timeline with Peak CPU / Disk / DPC jump buttons, Desktop diagnostic report export (`Argus_Diagnostic_Report.txt`), and an **Audit & Undo Log** so changes can be reversed safely.

---

## Security, Privacy & Safety

- **Zero Kernel Drivers:** Uses documented user-mode Windows APIs (`ntdll`, ETW, DXGI, NVML, WCT, WFP, SCM, Task Scheduler) — never installs a kernel `.sys` driver.
- **Zero Telemetry & Zero Network Calls:** Argus never phones home, collects analytics, or checks remote servers.
- **Protected System Guardrails:** Critical Windows kernel/session processes (`System`, `csrss.exe`, `lsass.exe`, `smss.exe`, `dwm.exe`, etc.) are protected from kill/suspend, and Defender exclusions block dangerous paths (`C:\`, `C:\Windows`, `Downloads`).
- **Verify Releases:** Every release built via `package_release.ps1` outputs `SHA256SUMS.txt` so you can verify downloads with `Get-FileHash ArgusSetup.exe -Algorithm SHA256`.

---

## Building from Source

### Prerequisites
- Visual Studio 2022 or 2026 with **Desktop development with C++** (`v143` / `v145`) and **Windows 11 SDK**
- Windows 10 (19041+) or Windows 11 (**x86-64**)

### One-Command Build, Test & Package
```powershell
powershell -ExecutionPolicy Bypass -File .\package_release.ps1
```

This runs the full 4-step pipeline:
1. Builds `SysPulse.sln` (`Release | x64`)
2. Runs `SysPulse.Tests.exe` (CPU topology, AVX2 SIMD, SPSC ring buffer, live telemetry & RAM integrity spot-check)
3. Produces a clean portable archive: `build\Argus-x64-Portable.zip`
4. Compiles the native single-file UAC installer: `build\ArgusSetup.exe` + `build\SHA256SUMS.txt`

---

## Project Structure

```text
├── SysPulse.sln                 # Visual Studio solution (Release | x64)
├── package_release.ps1          # Automated build, test, portable ZIP, installer & SHA-256 pipeline
├── docs/social-preview.png      # 1280×640 GitHub Social Preview banner
├── .github/workflows/build.yml  # GitHub Actions CI build & test workflow
├── src/
│   ├── SysPulse.Core/           # Static C++20 telemetry, ETW, SMART, WFP & remediation library
│   ├── SysPulse.App/            # Unpackaged self-contained WinUI 3 desktop application (Argus.exe)
│   ├── SysPulse.Tests/          # CLI verification & hardware integrity test suite
│   └── Argus.Installer/         # Native C++20 single-file UAC installer (ArgusSetup.exe)
```

---

## Acknowledgments

Built with the assistance of **Antigravity** (Google DeepMind).

---

## License

Released into the public domain under [The Unlicense](LICENSE).
