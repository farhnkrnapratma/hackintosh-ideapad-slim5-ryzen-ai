# Changelog

All notable changes to this project are documented in this file. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/spec/v2.0.0.html) with dated pre-releases (`X.Y.Z-alpha.YYYYMMDD.N`, where `YYYYMMDD` is the tag's day in Asia/Jakarta and `N` starts at 1 each day).

## [Unreleased]

## [0.1.0-alpha.20270104.1] - 2027-01-04

The first release: notes, ACPI patches, an OpenCore setup and build scripts for running macOS Tahoe (26) on a Lenovo IdeaPad Slim 5 14AKP10 (Ryzen AI 5 330), built and tested from Linux. It boots into macOS Tahoe Recovery; macOS itself is not installed yet.

### Added

- A Make-based build (`make image`) that fetches the toolchain, firmware, kexts and macOS recovery and assembles the EFI without touching any disk, with every download pinned to a version and its SHA-256 and every clone pinned to a commit, plus `make usb DEV=…` to write the installer USB. The privilege tool is chosen with `PRIV_CMD` (default `pkexec`).
- An OpenCore configuration with `DevirtualiseMmio`, and a minimal installer-only EFI that keeps the touchpad working.
- FlashRuntimeMap, a small UEFI driver of our own that replaces emulated NVRAM and gets past the early kernel panic.
- A Realtek RTL8922A Bluetooth firmware loader kext ported from Linux `btrtl.c`, whose parser matches Linux byte for byte on the host. Not tested on hardware yet.
- Audio through SimpleHDA in generic mode and an ACP 7.x microphone kext, downloaded or built at build time. Not tested on hardware yet.
- `collect-diag.sh`, copied to the USB, to gather diagnostics from the Recovery Terminal.
- Documentation from host requirements through ACPI, OpenCore, driver porting, booting and troubleshooting, plus a GPU and Wi-Fi feasibility study.
- Nix flake development shell, `run.toml` tasks, REUSE licensing (MIT OR Apache-2.0, with the Bluetooth kext sources under GPL-2.0-or-later) and Conventional Commits checks.

[Unreleased]: https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai/compare/v0.1.0-alpha.20270104.1...develop
[0.1.0-alpha.20270104.1]: https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai/releases/tag/v0.1.0-alpha.20270104.1
