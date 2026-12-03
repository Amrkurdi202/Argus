## Summary
Brief description of what this PR changes and why.

## Checklist
- [ ] Builds cleanly in `Release | x64` with zero warnings
- [ ] `SysPulse.Tests.exe` passes
- [ ] No kernel drivers added; user-mode Windows APIs only
- [ ] Any new remediation action is safe, guards critical Windows processes/paths, and records an undo entry where applicable
- [ ] Keeps baseline x86-64 SSE2 compatibility (AVX2 code isolated behind runtime CPUID check)
