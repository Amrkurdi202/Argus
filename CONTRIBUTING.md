# Contributing to Argus

Contributions, bug reports, hardware quirks (like vendor-specific SMART raw attributes), and safe remediation ideas are very welcome!

## Development Setup

1. Install **Visual Studio 2022 or 2026** with **Desktop development with C++** and the **Windows 11 SDK**.
2. Clone the repository and open `SysPulse.sln` (or build from PowerShell):
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\package_release.ps1
   ```
3. Run `build\x64\Release\SysPulse.Tests.exe` to verify core telemetry, SIMD math, SPSC ring buffer, and hardware spot-checks.

## Architecture Guidelines

- **Zero-Churn WinUI 3 UI:** All live tables in `MainWindow` use pre-allocated pooled row widgets updated in-place on the timer tick. Avoid `.Children().Clear()` on live refresh ticks to prevent XAML visual-tree leaks.
- **Baseline x86-64 Compatibility:** Keep global `/arch:AVX2` disabled on `SysPulse.Core`; isolate AVX2 intrinsics in `src/SysPulse.Core/src/simd_avx2.cpp` behind runtime CPUID + OSXSAVE + XGETBV checks.
- **Safety First:** Never allow killing/suspending critical Windows system processes, never exclude `C:\`, `C:\Windows`, or `Downloads` from Defender, and log reversible actions to the persistent Audit & Undo Journal.
- **UTF-8 Source Files:** All projects compile with `/utf-8`.

## Submitting Changes

1. Fork the repository and create a feature branch.
2. Make your changes and verify `package_release.ps1` completes with exit code `0`.
3. Open a Pull Request describing the change and how you tested it.
