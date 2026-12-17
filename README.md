# Hackintosh: Ryzen AI 5 330 on a Lenovo IdeaPad Slim 5 14AKP10

[![Conventional Commits](https://img.shields.io/badge/Conventional_Commits-1.0.0-fe5196?logo=conventionalcommits&logoColor=white)](https://www.conventionalcommits.org) [![Built with Nix](https://img.shields.io/badge/built_with-Nix-5277C3?logo=nixos&logoColor=white)](https://nixos.org) ![License](https://img.shields.io/badge/license-MIT%20OR%20Apache--2.0-blue)

These are notes and scripts from trying to install **macOS Tahoe (26)** on a Lenovo IdeaPad Slim 5 14AKP10, a Zen 5 AMD laptop. Everything here was built and tested from Linux (Kali), without access to a Mac.

> **Status: boots into macOS Tahoe Recovery.** Getting there took `DevirtualiseMmio`, a small UEFI driver of our own ([FlashRuntimeMap](drivers/FlashRuntimeMap)) and the standard recovery DMG. macOS itself is not installed yet. See [Status and next steps](docs/12-status-and-next-steps.md).

**Drivers:** a Bluetooth firmware loader for the Realtek RTL8922A, ported from Linux. Its parser matches Linux byte for byte on the host, and it builds into a proper kext from Linux. Audio uses SimpleHDA in generic mode, downloaded at build time. Neither is hardware-tested yet. See [Porting drivers](docs/08-porting-drivers.md).

## The machine at a glance

| | |
|---|---|
| Laptop | Lenovo IdeaPad Slim 5 14AKP10, machine type 83HX |
| CPU | AMD Ryzen AI 5 330 (Krackan Point 2, Zen 5 + Zen 5c), 4 cores / 8 threads, x86_64 |
| GPU | AMD Radeon 820M (RDNA 3.5 iGPU, PCI `1002:1902`) |
| RAM | 16 GB DDR5-5600 (2 × 8 GB SO-DIMM) |
| Wi-Fi / BT | Realtek RTL8922AE (Wi-Fi 7) + Realtek Bluetooth |
| Target OS | macOS Tahoe 26.6.x (Darwin 25.6.0), the last macOS for Intel/x86 |
| Bootloader | OpenCore 1.0.8 |

Full details are in [Hardware specs](docs/03-hardware-specs.md).

## Should you try this?

Only for fun. Even if it boots, this laptop will run macOS **without**:

- Wi-Fi (no macOS driver for the Realtek RTL8922AE)
- graphics acceleration (no driver for the Radeon 820M yet)
- sleep

Bluetooth (our own firmware loader kext) and audio (SimpleHDA, generic mode) are in the EFI but untested until macOS boots.

The touchpad and battery reading are uncertain. See [Compatibility and limitations](docs/04-compatibility-and-limitations.md) for the full list.

## Documentation

1. [Getting started](docs/01-getting-started.md): what you need and the quick version
2. [Host requirements](docs/02-host-requirements.md): Linux packages, disk space, network access
3. [Hardware specs](docs/03-hardware-specs.md): every component, with PCI/USB IDs
4. [Compatibility and limitations](docs/04-compatibility-and-limitations.md): what works, what can't
5. [Community projects](docs/05-community-projects.md): other AMD hackintosh work worth knowing about
6. [ACPI](docs/06-acpi.md): what the DSDT looks like and the two SSDTs we add
7. [OpenCore config](docs/07-opencore-config.md): kexts, quirks, AMD patches, SMBIOS
8. [Porting drivers](docs/08-porting-drivers.md): bringing Linux drivers to macOS, starting with Bluetooth
9. [Downloading the recovery image](docs/09-downloading-recovery.md): Apple's CDN, AssetToken, aria2
10. [Building the USB](docs/10-building-the-usb.md): partition layout and why it's not the usual one
11. [Booting and troubleshooting](docs/11-booting-and-troubleshooting.md): reading the logs, errors seen so far
12. [Status and next steps](docs/12-status-and-next-steps.md): what happened so far, what's left
13. [References](docs/13-references.md)
14. [GPU and Wi-Fi feasibility](docs/14-gpu-and-wifi-feasibility.md): how far the Radeon 820M and RTL8922AE are from a macOS driver

## Quick start

```bash
make deps-check              # what's missing on this host (see docs/02-host-requirements.md)
make image                   # toolchain, firmware, kexts, EFI, macOS recovery; touches no disks
make usb DEV=/dev/sdX        # erases /dev/sdX (asks for your password via $PRIV_CMD, default pkexec)
```

`make help` lists every target.

## Repository layout

```
.
├── Makefile                one entry point: make image, make usb DEV=/dev/sdX
├── README.md
├── docs/                   documentation, one chapter per file
├── scripts/
│   ├── build-usb.sh        efi / recovery / flash steps
│   ├── download-recovery.sh  macOS recovery download (aria2c / wget / curl, resumable)
│   ├── fetch-firmware.sh   Realtek Bluetooth firmware from linux-firmware, pinned SHA-256
│   ├── setup-toolchain.sh  MacKernelSDK + ld64 (cctools-port) for building kexts on Linux
│   ├── gen_config.py       generates config.plist from OpenCore's Sample.plist
│   └── recovery_info.py    gets URL + token from Apple, verifies the image
├── drivers/
│   └── FlashRuntimeMap/    UEFI driver: keeps the SPI flash window runtime-mapped (MIT OR Apache-2.0)
├── kexts/
│   └── RealtekBTFirmware/  Bluetooth firmware loader, ported from Linux btrtl (GPL-2.0-or-later)
├── acpi/                   source of the generated SSDTs, for reference
├── LICENSES/, REUSE.toml   per-file licensing (REUSE)
└── build/                  created by the build, ignored by git
```

`build/smbios.txt` holds the generated serial number. It is git-ignored on purpose. Don't publish it.

## Disclaimer

macOS is licensed by Apple to run on Apple hardware. This repo is a personal experiment and documentation of the process. Nothing here is affiliated with Apple, Lenovo, AMD or the OpenCore project.

## License

This repository is dual-licensed under [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option.

The exception is `kexts/RealtekBTFirmware/` (sources, tests and `Info.plist.in`). It ports code from Linux `drivers/bluetooth/btrtl.c` and stays under [GPL-2.0-or-later](LICENSES/GPL-2.0-or-later.txt). Its build files (`Makefile`, `tools/bin2c.py`) are MIT OR Apache-2.0.

Per-file licensing follows the [REUSE](https://reuse.software) spec. Run `reuse lint` to check it.

No firmware is stored in this repo. The Realtek Bluetooth firmware is downloaded from linux-firmware at build time under `LICENCE.rtlwifi_firmware.txt`, and only ends up inside the built kext, together with that licence. The macOS kernel headers come from acidanthera/MacKernelSDK (APSL) and are also downloaded at build time.
