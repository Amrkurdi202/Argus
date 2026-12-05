# Argus — Complete End-User Feature List

**Argus** is a native Windows 10 & 11 system diagnostics, performance optimization, and bloatware removal app designed for both everyday users and power users. Every single feature below runs natively using documented Windows APIs — **no kernel drivers, no PowerShell scripts, no telemetry, and reversible fixes**.

---

## Table of Contents

1. [Overview (System Limits & Bottlenecks)](#1-overview-system-limits--bottlenecks)
2. [Auto Optimize (One-Click Whole-PC Speedup)](#2-auto-optimize-one-click-whole-pc-speedup)
3. [RAM & Memory Diagnostics](#3-ram--memory-diagnostics)
4. [CPU & Threading Diagnostics](#4-cpu--threading-diagnostics)
5. [Handles & Kernel Pools](#5-handles--kernel-pools)
6. [Storage, Disk I/O & Junk Cleanup](#6-storage-disk-io--junk-cleanup)
7. [GPU, VRAM & Display](#7-gpu-vram--display)
8. [Network, Sockets & Temporary Firewall](#8-network-sockets--temporary-firewall)
9. [ETW, Events & Antivirus Storm Detector](#9-etw-events--antivirus-storm-detector)
10. [Startup Apps, Background Services, Tasks & Power](#10-startup-apps-background-services-tasks--power)
11. [Spike Recorder & Live Hardware Sensors](#11-spike-recorder--live-hardware-sensors)
12. [Hardware Health, Integrity Tests & Hidden Traps](#12-hardware-health-integrity-tests--hidden-traps)
13. [Clear Bloatware (Apps, Privacy, AI & Windows Tweaks)](#13-clear-bloatware-apps-privacy-ai--windows-tweaks)
14. [Audit & Undo Log](#14-audit--undo-log)
15. [Interface, Usability & Safety Features](#15-interface-usability--safety-features)
16. [Appendix A — Complete List of All 97 Native Windows Tweaks](#appendix-a--complete-list-of-all-97-native-windows-tweaks)
17. [Appendix B — Complete List of All 162 Supported Bloatware, OEM & Optional Apps](#appendix-b--complete-list-of-all-162-supported-bloatware-oem--optional-apps)

---

## 1. Overview (System Limits & Bottlenecks)
Your live command center showing your PC's health at a glance:
- **Live CPU Card**: Shows exact processor brand, live utilization %, core/thread breakdown (including P-Core / E-Core hybrid split), L3 cache size, and SIMD capability (`AVX2` / `AVX-512` / `SSE2`).
- **Live RAM & Virtual Memory Card**: Shows installed RAM type and speed (e.g., `DDR4 @ 3200 MT/s`), DIMM slot occupancy, live usage %, physical used vs. total, commit charge %, and Standby cache size.
- **Threading & System Timers Card**: Shows total live threads, running processes, and active Windows system timer resolution (e.g., `15.62 ms` vs. `1.00 ms`).
- **Kernel Pools & Handles Card**: Shows total open system handles plus live Non-Paged and Paged kernel pool memory usage.
- **Automatic Bottleneck & Recommendations Feed**: Automatically surfaces active problems detected across your whole PC (such as `1.0 ms` timer offenders, low SSD space, antivirus file-open storms, SATA cable errors, or disabled RAM XMP/EXPO) in plain English.
- **Live Hardware Thermals & GPU Sensors Summary**: Displays live GPU temperature, fan speed, power draw, clocks, and ACPI motherboard thermal zones.

---

## 2. Auto Optimize (One-Click Whole-PC Speedup)
Designed so **anyone** can speed up and clean their PC in one click without needing technical knowledge:
- **Whole-PC Scan & 0–100 Health Score**: Scans junk files, display refresh rate traps, CPU boost caps, legacy NTFS settings, dead network drives, startup apps, scheduled tasks, background services, antivirus file-open storms, installed bloatware, and privacy/AI settings in one pass.
- **Autonomous Mode (5-Level Intensity Slider)**:
  - **Level 1 — Very Soft**: Zero-risk instant polish (cleans temp/cache junk, flushes DNS, purges bloated Standby RAM, unlocks 144 Hz+ displays stuck at 60 Hz, disconnects dead mapped network drives). Never touches apps or Windows settings.
  - **Level 2 — Soft**: Adds Windows ad, telemetry, Bing search, and Widget cleanup, restores capped CPU boost, and trims idle RAM hogs while keeping every installed app.
  - **Level 3 — Balanced (Recommended)**: Removes safe pre-installed bloatware apps, disables Copilot/Recall/AI service auto-start, disables Safe-rated startup apps and background updater tasks, disables legacy NTFS 8.3 short filenames, and throttles AV file-storm triggers.
  - **Level 4 — Aggressive**: Disables AI features inside Edge, Chrome, Paint, and Notepad (without removing the apps), disables Game Bar/DVR overlays and Windows Update P2P/auto-reboot, removes detected OEM bloatware, sets Safe-rated background services to Manual start, and switches to High Performance power plan.
  - **Level 5 — Very Aggressive**: Removes Xbox overlay apps, disables visual animations and transparency effects, disables startup app delay and Modern Standby networking, disables Location/Find My Device policies, pauses Windows Search (`WSearch`) and `SysMain` indexing, and caps Defender background scan CPU to 25%.
- **Live Impact Preview**: As you slide from Level 1 to Level 5, four live cards show exact disk space to free, bloat apps to remove, privacy/speed tweaks, and startup/task/hardware fixes.
- **Customize This Plan Handoff**: Click **Customize This Plan** from any slider level to jump straight into **Customized Mode** with that level's checkboxes pre-filled (without altering the built-in presets).
- **Customized Mode**: Six collapsible category groups with checkboxes, plain-English "why this helps" explanations, impact badges, and quick-fill level buttons.
- **Protected Essential Apps Guardrail**: Edge, Chrome, Paint, Notepad, Microsoft Store, Windows Terminal, Calculator, Photos, Camera, and Snipping Tool are strictly protected and **never** removed by Auto Optimize.
- **Before → After Results & Safety Net**: Optionally creates a Windows System Restore Point and exact pre-change registry snapshot before applying, supports mid-run **Cancel**, and displays your Before → After Health Score jump, disk freed, RAM reclaimed, and 1-click Explorer restart.

---

## 3. RAM & Memory Diagnostics
- **Top 8 RAM Consumers Live Chart**: Visual real-time horizontal bar chart of the biggest memory users on your PC.
- **Memory Leak Detection**: Tracks memory growth over time per process and flags apps with steadily rising private memory.
- **Process Search & Multi-Level Sorting**: Instant text filter plus clickable multi-column sorting (`Process`, `Working Set`, `Private`, `Leak Rate`, `Status`).
- **One-Click Safe Memory Fixes**:
  - **Trim Working Set (Safe)**: Asks checked apps to release unused RAM back to Windows without closing them or losing unsaved work.
  - **EcoQoS (Safe)**: Places checked background apps into Windows Efficiency Mode.
  - **Suspend (Caution)**: Freezes checked apps in place (reversible from Audit & Undo Log).
  - **Kill Selected (Caution)**: Force-closes checked apps (critical Windows system processes are strictly protected).
  - **Purge Standby List**: Reclaims cached standby memory without closing open apps.
  - **Windows Memory Compression Toggle**: Explains what `MemCompression` is in plain English with RAM-size-aware guidance (recommends keeping it on under 32 GB RAM, optional toggle on 32 GB+ workstations).

---

## 4. CPU & Threading Diagnostics
- **Per-Core Utilization & DPC Latency Bars**: Live bar for every logical CPU core showing both utilization % and kernel DPC % (helps spot stuttering and uneven thread load).
- **Hybrid P-Core / E-Core Awareness**: Automatically detects Intel/AMD hybrid architectures and adapts E-Core pinning controls gracefully on non-hybrid CPUs.
- **High-Frequency Timer (`1.0 ms` / `0.5 ms`) Offender Attribution**: Uses real-time `Microsoft-Windows-Kernel-Power` ETW to pinpoint the exact app forcing high-frequency CPU timer ticks (which drain battery and prevent deep CPU sleep).
- **Frozen App, Deadlock & Stall Detector**: Uses Windows Wait Chain Traversal (WCT) to detect hung windows and cross-process deadlocks, with **1-click Kill Blocker Process Only** (unfreezes App A by closing only the blocking App B, saving your unsaved work).
- **One-Click CPU Controls**:
  - **Apply EcoQoS (Safe)** (Efficiency Mode)
  - **Lower CPU/IO Priority (Safe)**
  - **Pin to E-Cores (Safe)** (on hybrid CPUs)
  - **Suspend (Caution)** & **Kill Selected (Caution)**
  - **Restart Explorer**: Cleanly restarts the Windows taskbar and desktop shell without closing your other apps.

---

## 5. Handles & Kernel Pools
- **Process Handle, GDI & USER Object Monitor**: Tracks every app approaching Windows' hard 10,000 GDI / 10,000 USER object limit (which causes UI glitches and freezes).
- **Kernel Pool Tag Monitor**: Lists top Non-Paged and Paged kernel memory pool tags to help spot leaking `.sys` drivers.
- **Kill Selected Handle Leakers**: Force-closes checked leaking apps with protected-system guardrails.
- **Resizable Split View**: Drag the divider between Process Handle Consumers and Kernel Pool Tags.

---

## 6. Storage, Disk I/O & Junk Cleanup
- **Physical Drives & SMART Health**: Lists NVMe, SATA SSD, and HDD drives with bus type, temperature, and SSD wear %.
- **Logical Volume Space Bars**: Live capacity and free-space bars with automatic low-space warnings (<15% free slows SSD writes).
- **Live Per-Process Disk Throughput & IOPS**: Shows exact Read/Write MB/s, % of drive bus ceiling, and IOPS per process.
- **Safe Temp & Cache Junk Cleaner**: Scans and 1-click cleans User Temp (`%TEMP%`), Windows Temp, Windows Update Download Cache, Kernel Crash Minidumps, and DirectX Shader Cache with exact size and file counts.
- **Disk I/O Controls**: Throttle checked apps to low I/O priority, pause Windows Search (`WSearch`) or `SysMain` indexing, or kill runaway disk hogs.

---

## 7. GPU, VRAM & Display
- **Per-Adapter GPU & VRAM Usage**: Live dedicated VRAM used vs. limit across NVIDIA, AMD, and Intel adapters.
- **Display Refresh Rate Audit & 1-Click Fix**: Detects monitors running at `60 Hz` when they support `120 Hz` / `144 Hz` / `240 Hz` and unlocks the full refresh rate in one click.
- **Per-Process VRAM & GPU % Table**: Identifies apps hogging GPU compute or video memory, with Suspend and Kill controls.

---

## 8. Network, Sockets & Temporary Firewall
- **Active NIC Link Speed Monitor**: Lists every active network adapter and flags degraded `100 Mbps` links on Gigabit hardware.
- **Live TCP & UDP Socket Counts per Process**: Shows which apps hold the most open connections.
- **One-Click Network Fixes**:
  - **Flush DNS Cache**: Clears stale DNS entries.
  - **Pause Delivery Optimization (`DoSvc`)** & **Pause `BITS`**: Stops background update downloads eating your bandwidth.
  - **Temporary Per-App Internet Block (WFP)**: Blocks checked apps from accessing the internet using Windows Filtering Platform — automatically unblocks everything when you click **Unblock All** or close Argus.

---

## 9. ETW, Events & Antivirus Storm Detector
- **Real-Time Kernel ETW Telemetry**: Live Max DPC latency, DPC/sec, ISR/sec, Disk I/O/sec, Network/sec, and FileIO opens/sec.
- **Antivirus & EDR Overhead Monitor**: Detects Windows Defender (`MsMpEng.exe`) and third-party AV/EDR engines (Sophos, CrowdStrike, Bitdefender, Kaspersky, ESET, etc.) with live CPU/RAM/Disk usage.
- **High-Churn Folder & AV File-Open Storm Attribution**: Pinpoints the exact folder being scanned hundreds/thousands of times per second **and the exact app triggering it**.
- **One-Click Antivirus Relief**:
  - **Throttle Trigger App (Safe)**: Puts the app causing the file storm into Efficiency Mode (`EcoQoS`).
  - **Exclude Trusted Folder (Caution)**: Adds trusted dev/build/game folders to Windows Defender exclusions (automatically blocks dangerous system paths like `C:\`, `C:\Windows`, or `Downloads`).
  - **Cap Defender Background Scan CPU to 25% (Safe)**: Keeps real-time protection on while stopping scans from lagging your PC.
- **24-Hour Critical & Error Event Log Summary**: Groups recurring Windows Application and System errors with counts and Event IDs.
- **Active Filesystem Minifilters List**: Shows every active filesystem filter driver and its altitude frame.
- **Resizable 3-Pane Layout**: Drag splitters between High-Churn Folders, Event Log, and Minifilters.

---

## 10. Startup Apps, Background Services, Tasks & Power
- **1-Click Power Plan Switcher**: Switch between **High Performance**, **Balanced**, and **Power Saver**.
- **Slow Boot Culprit Detector**: Surfaces apps/drivers recorded as slowing down Windows startup.
- **Plain-English Safety Ratings (`Safe` / `Caution` / `Keep`)**: Automatically classifies Startup Apps, Non-Critical Background Services, and Hidden Scheduled Tasks with official Windows descriptions, publisher metadata, rich hover tooltips, visual dimming for disabled items, and multi-level sorting.
- **Reversible Controls**:
  - Disable / Re-Enable Startup Apps
  - Switch Background Services to Manual Start / Restore Auto Start
  - Disable / Re-Enable Hidden Scheduled Tasks
- **Resizable 3-Pane Split View**: Drag splitters between Startup Apps, Services, and Scheduled Tasks.

---

## 11. Spike Recorder & Live Hardware Sensors
- **15-Minute Rolling Timeline**: Records CPU, Disk, and DPC spikes continuously with a 60-bar visual sparkline and scrubbable timeline slider.
- **Instant Jump Buttons**: Jump straight to **Peak CPU**, **Peak Disk**, **Peak DPC**, or **Latest** to inspect exactly what spiked while you were gaming or away.
- **Live Hardware Sensors**: NVIDIA GPU temperature, fan %, power draw vs. power limit, graphics/memory clocks (via NVML), and ACPI motherboard thermal zones.

---

## 12. Hardware Health, Integrity Tests & Hidden Traps
- **3 On-Demand Non-Destructive Hardware Integrity Spot-Checks**:
  - **RAM Integrity Test**: Tests 512 MB of free physical RAM with bit-flip & random patterns (~1 second) without closing apps — plus a button to launch Windows' full reboot Memory Diagnostic (`mdsched.exe`).
  - **GPU VRAM Integrity Test**: Uploads and verifies 256 MB of test patterns on your graphics card via Direct3D 11 (works on NVIDIA, AMD, and Intel).
  - **CPU Per-Core Integrity Test**: Pins an integer & floating-point register checksum test to every individual logical core to catch unstable silicon or voltage droop.
- **Hidden Hardware & OS Configuration Trap Audit**:
  - **RAM XMP / EXPO Check**: Flags RAM running below its rated speed (e.g., `2400 MT/s` instead of `3200 MT/s`).
  - **PCIe Lane & Gen Audit**: Detects GPUs or NVMe drives running at degraded link width/gen.
  - **CPU Boost & Max State Check**: Detects hidden power caps with **1-click Restore 100% CPU & Turbo Boost**.
  - **HVCI on Pre-MBEC CPUs** & **NTFS 8.3 Legacy Short Names** (with 1-click Disable NTFS 8.3).
- **Aging Hardware Faults & Broken Devices**:
  - SATA SMART health (reallocated/pending sectors, UDMA CRC cable errors), RAM bad pages, and 7-day WHEA/TDR hardware fault log, plus **1-click Online `chkdsk /scan`**.
  - **Failing PnP Devices** & **Stale Mapped Network Drives** (with 1-click **Disconnect Stale Drives**).

---

## 13. Clear Bloatware (Apps, Privacy, AI & Windows Tweaks)
A calm, **3-step progressive Fluent wizard** powered 100% by native Windows APIs (zero PowerShell, zero `.reg`/`.bat` scripts):
- **Step 1 — Live Scan & 3 Preset Cards**:
  - Instant scan showing exact bloat apps and active tracking/AI settings found on your Windows build (automatically hides unsupported Win10/Win11 tweaks).
  - Pick **Recommended Clean (Safest)**, **Privacy & AI-Free (Deep Clean)**, or **Custom Setup (6 Sections)**.
- **Step 2 — 6 Focused Customization Pillars** (with live badges, dropdowns for mutually exclusive choices, and collapsible `More options` drawers):
  1. **Bloat Apps (162 known apps)**: Shows only apps **actually installed** on your PC by default (with search & "Show not installed" toggle), grouped into **Safe to Remove**, **OEM Software** (auto-detects your PC brand: HP, Dell, ASUS, Lenovo, Acer, MSI, Samsung, LG), **Xbox & Gaming**, **Optional Built-in Apps**, **System & Caution Apps**, plus a collapsed **Danger Zone** for Force Uninstall Edge.
  2. **Privacy & Ads**: Disable telemetry & 8 telemetry scheduled tasks + `DiagTrack`/`WerSvc`, Windows tips & suggested apps, lockscreen tips, Edge ads & newsfeed, Settings 365 ads, Brave browser bloat, Location services, and Find My Device.
  3. **AI & Copilot**: Disable Microsoft Copilot (policy + Appx removal), Windows Recall snapshots, AI Fabric Service auto-start (`WSAIFabricSvc`), and AI features inside Edge, Chrome, Paint, and Notepad.
  4. **Start & Taskbar**: Disable Bing web search & Store search suggestions, disable Widgets, hide Chat/Task View, align taskbar left, enable taskbar right-click **End Task** & **Last Active Click**, clear pinned Start apps (current or all users, with `.bak` backup), optimize Search memory (WebView2), hide Start Recommended/Phone Link, and clean dropdowns for Search icon style, Start All Apps view, taskbar button combining, and multi-monitor taskbar mode.
  5. **Explorer & Look**: Show file extensions, show hidden files, restore classic Windows 10 right-click context menu, enable Dark Mode, disable transparency/animations, hide Home/Gallery/OneDrive/duplicate removable drives, restore common folders under This PC, and dropdowns for Explorer launch folder, Drive Letter position, and Desktop Spotlight.
  6. **System & Updates**: Prevent automatic update restarts while signed in, disable Delivery Optimization P2P sharing, disable ASAP feature updates, disable driver updates & companion app auto-installs, disable mouse acceleration, Sticky Keys shortcut, Fast Startup, Storage Sense, BitLocker auto-encryption, Modern Standby networking, Window Snapping/Snap Assist/Snap Layouts, Alt+Tab browser tabs, Xbox Game Bar/DVR, and disable/enable **Windows Sandbox** & **WSL**.
- **Step 3 — Review, Live Progress & Snapshots Undo**:
  - Shows a delta-only summary before changing anything, live progress bar with **Cancel**, **Restart File Explorer** button, and **Snapshots & Undo** view that restores the exact original value of every modified registry key in one click.

---

## 14. Audit & Undo Log
- **Persistent Change History**: Every remediation action is saved across restarts to `%LOCALAPPDATA%\SysPulse\audit_log.tsv`.
- **One-Click Undo**: Revert EcoQoS, priority changes, suspended processes, disabled startup apps, services, scheduled tasks, Defender exclusions, NTFS 8.3, and Memory Compression right from the log.
- **On-Demand Windows System Restore Point**: Create a safety checkpoint anytime in one click.

---

## 15. Interface, Usability & Safety Features
- **Instant Startup**: Heavy sensor, PDH, NVML, and ETW initialization runs off the UI thread so the window opens immediately.
- **Native Windows 11 Fluent Design**: Integrated dark Mica title bar (no legacy white Windows chrome), glowing backlit icon, and clean Windows 10 fallback.
- **Small-Screen Friendly**: Drag-to-resize columns on all 9 data tables (double-click to reset), draggable splitters between multi-pane sections, horizontal scrolling on all tables, and auto-compacting responsive navigation sidebar.
- **Global Quick Controls**: Top title bar **Export Report** (saves a full plain-text diagnostic summary `Argus_Diagnostic_Report.txt` to your Desktop), **Pause Updates** (freezes live numbers so you can read and check rows comfortably), and **Refresh Now**.
- **Zero Kernel Drivers, Zero Telemetry, Zero Shell Scripts**: 100% documented user-mode Windows APIs with strict critical-process guardrails (`System`, `csrss.exe`, `lsass.exe`, `smss.exe`, `dwm.exe`) and safe path validation.
- **Two Easy Ways to Run**: Single-file UAC installer (`ArgusSetup.exe` with silent `/S` support & clean Windows Apps uninstaller) or zero-install Portable ZIP (`Argus-x64-Portable.zip`), both verified with `SHA256SUMS.txt`.

---

## Appendix A — Complete List of All 97 Native Windows Tweaks

### Privacy & Ads (8)

- **Disable telemetry, tracking & targeted ads** — This setting disables telemetry, diagnostic data collection, activity history, app-launch tracking, targeted ads and more. It limits the data that is sent to Microsoft about your device and usage. If you are a Windows Insider, updates may be blocked until optional diagnostic data collection is turned back on.
- **Disable tips, tricks & suggested content throughout Windows** — This setting removes many annoying distractions from Windows. This includes things like notifications, reminders, ads and other interruptions. It also prevents automated installation of suggested apps.
- **Disable Windows location services & app location access** — This will turn off Windows Location Services and deny apps access to your location. This feature uses policies, which will lock down certain settings.
- **Disable Find My Device location tracking** — This will turn off the 'Find My Device' feature, which periodically sends your device's location to Microsoft. This feature uses policies, which will lock down certain settings.
- **Disable tips & tricks on the lock screen** — This will turn off the lockscreen spotlight option and disable the tips, tricks and fun facts that appear on the lock screen.
- **Disable ads, suggestions and newsfeed in Edge** — This will turn off various distractions from Microsoft Edge such as ads, suggestions and the MSN news feed. This feature uses policies, which will lock down certain settings.
- **Hide Microsoft 365 Copilot ads in Settings Home** — This will turn off the Microsoft 365 Copilot ads that appear in the Settings Home page.
- **Disable bloat in Brave browser (AI, Crypto, etc.)** — This will disable Brave's built-in AI features, Crypto wallet, News, Rewards, Talk and VPN. This feature uses policies, which will lock down certain settings.

### AI & Copilot (7)

- **Disable Microsoft Copilot** — This will disable and uninstall Microsoft Copilot, Windows' built-in AI assistant.
- **Disable Windows Recall** — This will disable Windows Recall, an AI-powered feature that provides quick access to recently used files, apps and activities. This feature uses policies, which will lock down certain settings.
- **Prevent AI service from starting automatically** — This will set the WSAIFabricSvc service to manual startup, preventing the service from starting automatically with Windows.
- **Disable AI features in Microsoft Edge** — This will turn off AI features in Microsoft Edge, such as the AI-powered sidebar and Copilot features. This feature uses policies, which will lock down certain settings.
- **Disable AI features in Google Chrome** — Disables Google Chrome's built-in AI tools and integrations, including Gemini, AI search & suggestions, writing assistance, autofill and more. It also removes local AI models. This feature uses policies, which will lock down certain settings.
- **Disable AI features in Paint** — This will turn off AI features in Paint, such as the AI-powered image generation and editing tools. This feature uses policies, which will lock down certain settings.
- **Disable AI features in Notepad** — This will turn off AI features in Notepad, such as the AI-powered writing suggestions. This feature uses policies, which will lock down certain settings.

### Start Menu & Taskbar (30)

- **Remove all pinned apps from the start menu for this user only** — Removing all pinned apps from the start menu
- **Remove all pinned apps from the start menu for all existing and new users** — Removing all pinned apps from the start menu for all users
- **Hide recommended section in the start menu** — This will hide the recommended section in the start menu, which shows recently added apps, recently opened files and app recommendations. This feature uses policies, which will lock down certain settings.
- **Hide 'All Apps' section in the start menu** — This will hide the 'All Apps' section in the start menu, which shows all installed apps. WARNING: Hiding this section may make it harder to find installed apps on your system. This feature uses policies, which will lock down certain settings.
- **Disable Phone Link integration in the start menu** — This will remove the Phone Link integration in the start menu when you have a mobile device linked to your PC.
- **Disable Bing web search & Copilot integration in search** — This will turn off Bing web search results and Copilot integration in the Windows search experience. This feature uses policies, which will lock down certain settings.
- **Disable Microsoft Store app suggestions in search** — This will disable the Microsoft Store app suggestions in Windows search.
- **Optimize Windows search memory usage by disabling WebView2** *(Requires restart)* — Reduces memory usage by preventing Windows search from using WebView2. This setting applies to all users.
- **Align taskbar to the left** — By default, Windows 11 has the taskbar buttons centered. Enabling this setting will move the taskbar buttons to the left, similar to previous versions of Windows.
- **Hide search icon from the taskbar** — Hiding the search icon from the taskbar
- **Show search icon on the taskbar** — Changing taskbar search to icon only
- **Show search icon with label on the taskbar** — Changing taskbar search to icon with label
- **Show search box on the taskbar** — Changing taskbar search to search box
- **Hide 'Task view' button on the taskbar** — This will disable the 'Task view' button on the taskbar, which allows you to see all your open windows and virtual desktops.
- **Disable widgets on the taskbar & lock screen** — This will disable the widgets features in Windows, including the widgets button on the taskbar and the widgets that can appear on the lock screen.
- **Hide Chat (meet now) icon on the taskbar** — This will disable the Chat (meet now) icon on the taskbar.
- **Show 'End Task' option in taskbar context menu** — When enabled, adds an 'End Task' option to the right-click context menu for apps in the taskbar, allowing you to quickly force close apps.
- **Enable 'Last Active Click' behavior for taskbar apps** — When enabled, clicking on an app in the taskbar will switch to the last active window of that app, instead of only showing the thumbnail preview.
- **Always combine taskbar buttons and hide labels for the main display** — Setting the taskbar on the main display to always combine buttons and hide labels
- **Always combine taskbar buttons and hide labels for secondary displays** — Setting the taskbar on secondary displays to always combine buttons and hide labels
- **Combine taskbar buttons and hide labels when taskbar is full for the main display** — Setting the taskbar on the main display to only combine buttons and hide labels when the taskbar is full
- **Combine taskbar buttons and hide labels when taskbar is full for secondary displays** — Setting the taskbar on secondary displays to only combine buttons and hide labels when the taskbar is full
- **Never combine taskbar buttons and show labels for the main display** — Setting the taskbar on the main display to never combine buttons or hide labels
- **Never combine taskbar buttons and show labels for secondary displays** — Setting the taskbar on secondary displays to never combine buttons or hide labels
- **Show app icons on all taskbars** — Setting the taskbar to show app icons on all taskbars
- **Show app icons on main taskbar and on taskbar where the window is open** — Setting the taskbar to show app icons on main taskbar and on taskbar where the window is open
- **Show app icons only on taskbar where the window is open** — Setting the taskbar to only show app icons on the taskbar where the window is open
- **Show All Apps in Category view (Default)** — This will set the All Apps section in the start menu to show apps grouped by category.
- **Show All Apps in Grid view** — This will set the All Apps section in the start menu to show apps in an alphabetical grid layout.
- **Show All Apps in List view** — This will set the All Apps section in the start menu to show apps in an alphabetical list layout.

### File Explorer & Appearance (26)

- **Enable Windows spotlight desktop background and shortcut** — Restores the Windows spotlight desktop background and the 'Learn about this picture' shortcut.
- **Disable Windows spotlight desktop background** — Turns off Windows spotlight for the desktop background, which displays rotating images and may show tips and fun facts. This feature uses policies, which will lock down certain settings.
- **Hide the 'Learn about this picture' desktop shortcut** — Hides the 'Learn about this picture' desktop shortcut while keeping Windows spotlight wallpaper rotation enabled. It does not disable Windows spotlight.
- **Enable dark theme for system and apps** — This will set the app and system theme to dark mode.
- **Change the default location that File Explorer opens to 'Home'** — Changing the default location that File Explorer opens to, to 'Home'
- **Change the default location that File Explorer opens to 'This PC'** — Changing the default location that File Explorer opens to, to 'This PC'
- **Change the default location that File Explorer opens to 'Downloads'** — Changing the default location that File Explorer opens to, to 'Downloads'
- **Change the default location that File Explorer opens to 'OneDrive'** — Changing the default location that File Explorer opens to, to 'OneDrive'
- **Show file extensions for known file types** — This will show file extensions for known file types. By default, Windows hides file extensions for known file types which can lead to confusion and security risks.
- **Show hidden files, folders and drives** — By default, Windows hides certain files, folders and drives to prevent accidental modification or deletion. Turn this on to show all files in File Explorer.
- **Hide duplicate removable drive entries** — By default, Windows shows removable drives both under 'This PC' and in the navigation pane with its own entry. Enable this setting to only show removable drives under 'This PC'.
- **Hide 'Home' from navigation pane** — Hides the 'Home' section from the File Explorer navigation pane. Warning: This may prevent Quick access links from updating until you restart your PC or Windows Explorer.
- **Hide 'Gallery' from navigation pane** — Hides the 'Gallery' section from the File Explorer navigation pane.
- **Disable transparency effects** — This will disable transparency effects on Windows and interfaces. Which can help improve performance on older hardware.
- **Disable animations and visual effects** *(Requires restart)* — This will disable animations and some visual effects in Windows, which can make the interface feel snappier, especially on older hardware.
- **Hide 'OneDrive' from navigation pane** — Hides the 'OneDrive' section from the File Explorer navigation pane.
- **Hide '3D objects' folder under 'This PC'** — Hides the '3D objects' folder from the File Explorer navigation pane.
- **Hide 'Music' folder under 'This PC'** — Hides the 'Music' folder from the File Explorer navigation pane.
- **Add common folders back to 'This PC' page** — This setting will add common folders like Desktop, Documents, Downloads, Music, Pictures and Videos back to the 'This PC' page in File Explorer.
- **Hide 'Include in library' option in the context menu** — Hides the 'Include in library' option from the File Explorer context menu.
- **Hide 'Give access to' option in the context menu** — Hides the 'Give access to' option from the File Explorer context menu.
- **Hide 'Share' option in the context menu** — Hides the 'Share' option from the File Explorer context menu.
- **Show drive letters before drive label** — This setting will show drive letters before the drive label in File Explorer.
- **Show drive letters after drive label** — This setting will show drive letters after the drive label in File Explorer (Default Windows behavior).
- **Show network drive letters before drive label** — This setting will show only network drive letters before the drive label in File Explorer.
- **Hide all drive letters** — This setting will hide all drive letters from the File Explorer navigation pane and 'This PC'.

### System, Gaming, Multi-Tasking, Updates & Optional Features (26)

- **Disable Windows system and app notifications** — Disables native Windows system and app notifications, this includes notifications from apps like Discord, WhatsApp, Teams, and Slack.
- **Disable Xbox game/screen recording** — This will disable the Xbox game/screen recording features included with the Game Bar app. This feature uses policies, which will lock down certain settings.
- **Disable Game Bar integration** — This will disable the Game Bar integration with games and controllers. This stops annoying ms-gamebar popups when launching games or connecting a controller.
- **Hide Settings 'Home' page** — Removes the 'Home' page from the Settings app.
- **Use classic Windows 10 context menu style** — This will restore the classic Windows 10 style context menu, which is normally hidden behind the 'Show more options' entry in the new Windows 11 context menu.
- **Disable Enhance Pointer Precision (mouse acceleration)** *(Requires restart)* — This will disable mouse acceleration which is enabled by default in Windows. This makes mouse movement more consistent and predictable.
- **Disable Sticky Keys keyboard shortcut (5x shift)** *(Requires restart)* — This will prevent the Sticky Keys dialog from appearing when you press the Shift key 5 times in a row.
- **Disable window snapping** *(Requires restart)* — This will turn off the ability to snap windows to the sides or corners of the screen.
- **Disable showing app suggestions when snapping windows** — This will turn off app suggestions when you snap windows to the sides or corners of the screen.
- **Hide snap layout flyout at top of screen and on maximize button** — This will turn off the snap layout flyout that appears when you hover over the maximize button or drag windows to the top of the screen.
- **Hide tabs from apps when snapping or pressing Alt+Tab** — Disable showing tabs from apps when snapping or pressing Alt+Tab
- **Show 3 tabs from apps when snapping or pressing Alt+Tab** — Enable showing 3 tabs from apps when snapping or pressing Alt+Tab
- **Show 5 tabs from apps when snapping or pressing Alt+Tab** — Enable showing 5 tabs from apps when snapping or pressing Alt+Tab
- **Show 20 tabs from apps when snapping or pressing Alt+Tab** — Enable showing 20 tabs from apps when snapping or pressing Alt+Tab
- **Disable Storage Sense automatic disk cleanup** — This will disable Storage Sense, which automatically frees up disk space by deleting temporary files, emptying the recycle bin and cleaning up files in the Downloads folder.
- **Disable delayed launch of startup apps** — Disables the delay before Windows runs startup apps after you sign in, allowing them to start sooner. This can make Windows less responsive after sign-in on less powerful or older devices.
- **Disable fast start-up** — Fast Start-up helps your PC start faster after shutdown by saving a system image to disk. Disabling Fast Start-up can help with certain issues, but may result in slightly longer boot times.
- **Disable BitLocker automatic device encryption** — For devices that support it, Windows 11 automatically enables BitLocker device encryption. Disabling this will turn off automatic encryption of the device, but you can still manually enable BitLocker encryption if desired. Drives that are already encrypted with BitLocker will remain encrypted when this setting is applied.
- **Disable Modern Standby network connectivity** — By default, devices that support Modern Standby maintain network connectivity while in sleep mode. Disabling network connectivity during Modern Standby can help save battery life.
- **Prevent getting updates as soon as they're available** — This will prevent your PC from being among the first to receive new non-security updates. Your PC will still receive these updates eventually.
- **Prevent automatic restarts after updates while signed in** — This will prevent your PC from automatically restarting after updates while any user is signed in.
- **Disable driver updates through Windows Update** *(Requires restart)* — Prevents Windows from automatically downloading and installing driver updates via regular Windows quality updates. Windows can still automatically install drivers for new devices. Drivers included in security, critical, or feature updates may still be installed.
- **Disable sharing downloaded updates with other PCs** — This will prevent your PC from sharing downloaded updates with other PCs on the local network or on the internet. This also prevents your PC from downloading updates from other PCs.
- **Prevent Windows from auto-installing device companion apps** — Stops Windows from silently installing device companion apps via Windows Update when you connect certain devices, like monitors from LG and Alienware. These devices will still work as expected, this only stops Windows Update from automatically installing additional apps without consent.
- **Disable Windows Sandbox** *(Requires restart)* — Disables Windows Sandbox (isolated lightweight desktop environment). Turning this toggle ON disables the feature; turning it OFF enables it. Only supported on Windows 11 Pro, Workstation, Enterprise, and Education editions.
- **Disable Windows Subsystem for Linux (WSL)** *(Requires restart)* — Disables Windows Subsystem for Linux and Virtual Machine Platform. Turning this toggle ON disables WSL; turning it OFF enables it.

---

## Appendix B — Complete List of All 162 Supported Bloatware, OEM & Optional Apps

### Safe to Remove (Pre-Installed Bloatware & Promo Apps) (84)

- **Microsoft Clipchamp** — Create and edit videos with trimming, captions, and audio
- **3D Builder** — Basic 3D modeling software (discontinued)
- **Cortana** — Microsoft Cortana voice assistant (discontinued)
- **Money** — Finance news and tracking app from Microsoft
- **MSN Food & Drink** — Recipes and food news (discontinued)
- **MSN Health & Fitness** — Health and fitness tracking/news (discontinued)
- **News** — Personalized news feeds and breaking-news alerts
- **MSN Sports** — Sports news and scores (discontinued)
- **Microsoft Translator** — Translation app from Microsoft (discontinued)
- **MSN Travel** — Travel planning and news (discontinued)
- **Weather** — Weather forecast app from Microsoft
- **Microsoft Copilot** — AI assistant for answering questions, drafting text, and generating images
- **Copilot+ AI Hub** — Explore AI features and apps for Copilot+ PCs
- **PC Manager** — Microsoft PC Manager system cleanup and optimization tool (often preinstalled)
- **Tips** — Tips and guides for using Windows features (deprecated)
- **Operator messages** — Receive data-plan and billing SMS on cellular-capable PCs; cannot send messages
- **3D Viewer** — Viewer for 3D models (discontinued)
- **Journal** — Take handwritten notes and draw sketches with a digital pen
- **Microsoft 365 Copilot** — AI chat, content creation, file search, and access to Microsoft 365 apps
- **Power BI** — Business analytics service client (discontinued)
- **Solitaire & Casual Games** — Collection of solitaire card games
- **Sticky Notes** — Create desktop notes and sync them across devices
- **Mixed Reality Portal** — Portal for Windows Mixed Reality headsets (deprecated)
- **Network Speed Test** — Measure download and upload speeds and network latency
- **OneNote for Windows 10** — Digital note-taking app (Universal Windows Platform version; discontinued)
- **Sway** — Create and share interactive presentations, reports, and stories
- **Mobile Plans** — Choose a mobile data plan for a compatible PC with a supported SIM
- **Print 3D** — Prepare 3D models for printing (deprecated)
- **Power Automate** — Automate repetitive PC tasks with desktop workflows
- **Skype** — Skype communication app, Universal Windows Platform version (discontinued)
- **Microsoft To Do** — To-do list and task management app
- **Dev Home** — Developer dashboard and tool configuration utility (discontinued)
- **Clock** — App for alarms, timers, stopwatch, and focus sessions
- **Feedback Hub** — App for providing feedback to Microsoft on Windows
- **Maps** — Maps and navigation app (discontinued)
- **Sound Recorder** — Record and play audio from a microphone
- **Xbox Console Companion** — Old Xbox Console Companion App (discontinued)
- **Movies & TV** — App for playing purchased video content (new rentals and purchases have been discontinued)
- **Family** — App for managing family screen time, content filters, and activity reports
- **Quick Assist** — Screen sharing and remote control for PC troubleshooting
- **Microsoft Teams (Old)** — Legacy Teams client for personal chats and calls
- **Microsoft Teams (New)** — Chat, calls, and meetings for work, school, and personal accounts
- **ACG Player** — Play local audio and video with subtitles and DLNA streaming
- **Actipro apps (Code Writer)** — Actipro apps, including the Code Writer text and code editor
- **Adobe Express Photos** — Edit photos, remove objects and backgrounds, and annotate screenshots
- **Amazon** — Amazon shopping app
- **Prime Video** — Amazon Prime Video streaming service app
- **Asphalt 8: Airborne** — Arcade racing with cars, motorcycles, and multiplayer races
- **Autodesk SketchBook** — Legacy Autodesk drawing and sketching app (discontinued)
- **Caesars Casino - Casino Slots Game** — Casino slot machine game
- **Cooking Fever** — Cooking and restaurant time-management game
- **CyberLink Media Suite** — Multimedia software suite (often preinstalled by OEMs)
- **Disney Magic Kingdoms** — Disney theme park building game
- **Disney+** — Disney+ streaming service app
- **Drawboard PDF** — View, edit, and annotate PDF documents with a pen, touch, or mouse
- **Duolingo** — Language learning app
- **Facebook** — Facebook social media app
- **FarmVille 2: Country Escape** — Farming simulation game
- **Flipboard** — News and social network aggregator styled as a magazine
- **Hidden City: Hidden Object Adventure** — Hidden object puzzle adventure game
- **Hulu** — Hulu streaming service app
- **iHeart: Radio, Music, Podcasts** — Stream live radio, music, and podcasts
- **Instagram** — Instagram social media app
- **Bubble Witch 3 Saga** — Bubble-shooting puzzle game with magical challenges
- **Candy Crush Saga** — Match-three candy puzzle game
- **Candy Crush Soda Saga** — Match-three candy puzzles with soda-themed levels and game modes
- **LinkedIn** — LinkedIn professional networking app
- **March of Empires** — Strategy game
- **Netflix** — Netflix streaming service app
- **NYT Crossword** — New York Times crossword puzzle app
- **One Calendar** — View and manage calendars from multiple accounts in one place
- **Pandora** — Pandora music streaming app
- **Phototastic Collage** — Photo collage creation app
- **Picsart - Photo Studio** — Photo editing and creative app
- **Polarr Pro Photo Editor** — Edit photos with filters, color adjustments, and selective masks
- **Royal Revolt! / Royal Revolt 2** — Lead troops and cast spells to conquer castles in action strategy battles
- **Samsung Live Wallpaper** — Static and animated wallpapers for Samsung Galaxy Books
- **Sling TV** — Live TV streaming service app
- **Spotify** — Stream music and podcasts and manage playlists
- **TikTok** — TikTok short-form video app
- **TuneIn Radio** — Stream live radio, sports, news, and podcasts
- **WinZip Universal** — File compression and extraction utility (Universal Windows Platform version)
- **People** — Stores and organizes contacts for Mail and Calendar (discontinued)
- **Mail and Calendar** — Mail and Calendar app suite (discontinued)

### OEM Software (HP, Samsung, ASUS, Dell, Lenovo, Acer, MSI, LG) (47)

- **HP OMEN Gaming Hub** *[HP]* — HP gaming hub for performance monitoring and device settings
- **Acer Care Center** *[Acer]* — Acer device information, diagnostics, and maintenance tools
- **MyASUS** *[ASUS]* — ASUS device settings, diagnostics, and support, including battery and fan controls on supported models
- **ASUS GlideX** *[ASUS]* — ASUS app for screen sharing and file transfer between devices
- **Samsung Quick Share** *[Samsung]* — Samsung app for file sharing between nearby devices
- **MSI Center** *[MSI]* — MSI device settings and performance monitoring
- **Samsung Gallery** *[Samsung]* — Samsung photo and video gallery
- **Samsung Flow** *[Samsung]* — Samsung phone-to-PC connectivity, file sharing, and notification syncing
- **Samsung Notes** *[Samsung]* — Notes, handwriting, and PDF annotation on supported Galaxy Books
- **ASUS ScreenXpert** *[ASUS]* — ASUS window management and ScreenPad controls on supported models
- **Samsung Studio** *[Samsung]* — Samsung video editing app
- **Samsung Screen recorder** *[Samsung]* — Record the screen and webcam on supported Galaxy Books
- **Samsung Bixby** *[Samsung]* — Voice commands for apps, files, and settings on supported Galaxy Books
- **Samsung Galaxy Book Experience** *[Samsung]* — Samsung app launcher and feature guides for Galaxy Book
- **Samsung SmartThings** *[Samsung]* — Samsung app for connecting, monitoring, and controlling smart home devices
- **Samsung Multi control** *[Samsung]* — Samsung keyboard and mouse sharing across compatible Galaxy devices
- **Samsung Second screen** *[Samsung]* — Samsung app for using a compatible Galaxy tablet as an additional PC display
- **Samsung PENUP** *[Samsung]* — Samsung drawing and coloring app
- **MSI Center Pro** *[MSI]* — MSI device settings, diagnostics, and performance optimization
- **Acer Product Registration** *[Acer]* — Acer product registration app
- **Lenovo Smart Appearance** *[Lenovo]* — Lenovo camera effects and video call enhancements
- **LG Monitor App Installer** *[LG]* — Installs compatible LG monitor utilities. Windows Update may reinstall it when an LG monitor is connected
- **HP AI Experience Center** *[HP]* — HP app preinstalled on select HP AI PCs
- **HP Connected Music** *[HP]* — Legacy HP app for local music, iTunes libraries, and streaming services
- **HP Connected Photo** *[HP]* — Legacy HP app for photo syncing, Snapfish sharing, and print orders
- **HP Desktop Support Utilities** *[HP]* — Displays the HP PC model, serial number, and BIOS information
- **HP Easy Clean** *[HP]* — Temporarily disables input devices for cleaning
- **HP File Viewer** *[HP]* — HP file viewer; supported formats are unverified
- **HP JumpStarts** *[HP]* — HP PC setup, product registration, and app recommendations
- **HP PC Hardware Diagnostics Windows** *[HP]* — Tests PC hardware, such as memory and storage, to help diagnose faults
- **HP Power Manager** *[HP]* — Monitor battery health and manage charging settings on supported HP laptops
- **HP Smart** *[HP]* — Print, scan, and manage supported HP printers
- **HP PC Privacy Settings** *[HP]* — Manage privacy and data-sharing preferences for HP apps
- **HP QuickDrop** *[HP]* — HP OEM software for quick file transfer between devices (discontinued)
- **HP QuickTouch** *[HP]* — HP QuickTouch component; exact functionality is unverified
- **HP Registration** *[HP]* — HP OEM software for product registration
- **HP Support Assistant** *[HP]* — HP OEM software for support, updates, and troubleshooting
- **HP Sure Shield AI** *[HP]* — HP utility; exact functionality is unverified
- **HP System Information** *[HP]* — Displays the HP PC model, serial number, and BIOS information
- **HP Welcome** *[HP]* — HP welcome and support app
- **HP WorkWell** *[HP]* — Break reminders, stretching exercises, and tips for healthier PC use (discontinued)
- **HP** *[HP]* — HP device settings, support, and printer features on supported devices
- **Lenovo Vantage** *[Lenovo]* — Lenovo OEM hub app for device settings, updates, and support
- **Lenovo Vantage Service** *[Lenovo]* — Background service component for Lenovo Vantage
- **Dell SupportAssist** *[Dell]* — Dell OEM support, diagnostic, and update tool
- **Dell Digital Delivery** *[Dell]* — Dell OEM software for delivering pre-purchased software (discontinued)
- **Dell Mobile Connect** *[Dell]* — Connect Android phones and iPhones to a Dell PC (discontinued)

### Xbox & Gaming Overlay Apps (3)

- **XBOX** — Xbox gaming app for Windows, required to install some PC games
- **Xbox Game Overlay** — Game overlay that's part of Xbox Game Bar. This app is required for certain games. Warning: Uninstalling this app may reduce game performance on PCs with certain modern processors.
- **Game Bar** — This app provides an in-game overlay and integration with Xbox services. This app is required for certain games. Warning: Uninstalling this app may reduce game performance on PCs with certain modern processors.

### Optional Built-In Windows Apps (Unchecked by Default) (21)

- **Microsoft Bing** — This app integrates Web Search from Microsoft Bing into Windows Search
- **Microsoft 365 Companions** — Taskbar companions for Microsoft 365 calendars, people, and files (retiring)
- **Paint 3D** — 3D drawing app (discontinued)
- **OneDrive** — Sync and back up files with OneDrive cloud storage
- **Outlook** — Email and calendar app for Microsoft and other supported accounts
- **Paint** — Draw, crop, resize, and edit images
- **Windows App** — Remote desktop and cloud PC client (replaces the Remote Desktop app)
- **Remote Desktop** — Remote Desktop client app (Microsoft Store version; discontinued)
- **Snipping Tool** — Capture, annotate, save, and share screenshots
- **Start Experiences App** — This app powers Windows Widgets (My Feed)
- **Surface** — Surface device settings and support, including smart charging controls on supported models
- **Microsoft Whiteboard** — Digital collaborative whiteboard app
- **Photos** — View and organize photos and videos, and edit pictures
- **Calculator** — Basic, scientific, and graphing calculations, plus unit conversions
- **Camera** — Take photos and record videos with a built-in or connected camera
- **Notepad** — Create and edit plain-text files, notes, and scripts
- **Phone Link** — Connect an Android phone or iPhone to receive notifications, view messages, and make calls on your PC
- **Media Player** — Play local audio and video files and organize your music library
- **Mobile devices** — Mobile device integration with File Explorer and camera features
- **Windows Widgets** — Helps deliver and update certain features, like Widgets, through the Microsoft Store
- **Widgets Platform Runtime** — Runtime required for Windows Widgets to function

### System & Caution Apps (Protected in Auto Optimize, Manual-Only in Clear Bloatware) (7)

- **Microsoft Edge** — Windows' default browser, WARNING: Removing this app also removes the only browser from Windows Sandbox and could affect other apps
- **Get Help** — Required for some Windows 11 Troubleshooters and support interactions
- **Microsoft Store** — Install and update Windows apps and games. Warning: Removing the Store can make app installation and recovery more difficult
- **Terminal** — Default terminal app in windows 11 (Command Prompt, PowerShell, WSL), WARNING: Do not remove if you launched Win11Debloat from Windows Terminal, as this will cause the script to fail.
- **Xbox Live (TCUI)** — Provides Xbox profile cards, invitations, and other in-game Xbox interfaces
- **Xbox Identity Provider** — Xbox sign-in framework, required for some games and Xbox services
- **Game Speech Window** — Speech-to-text and text-to-speech for chat in supported games. Warning: This Windows component can be difficult to reinstall after removal

