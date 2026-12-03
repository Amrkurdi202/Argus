# Security Policy

## Safety & Transparency

Argus is a **100% open-source, user-mode Windows application** with **zero kernel drivers**, **zero telemetry/analytics**, and **zero outbound network connections**.

- All release binaries (`ArgusSetup.exe` and `Argus-x64-Portable.zip`) are built directly from this repository using `package_release.ps1` and published with SHA-256 checksums (`SHA256SUMS.txt`).
- You can inspect every line of C++ source code and build your own binary locally in under 2 minutes.

## Reporting a Vulnerability

If you discover a security issue (for example, a privilege escalation risk, unsafe remediation target, or installer vulnerability), please open a private security advisory on GitHub (**Security → Advisories → Report a vulnerability**) rather than a public issue.
