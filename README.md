# Hackintosh: Ryzen AI 5 330 on a Lenovo IdeaPad Slim 5 14AKP10

These are notes and scripts from trying to install **macOS Tahoe (26)** on a Lenovo IdeaPad Slim 5 14AKP10, a Zen 5 AMD laptop. Everything here was built and tested from Linux (Kali), without access to a Mac.

> **Status: experimental, not working yet.** The USB boots into OpenCore and the macOS boot loader starts. The first boot failed with a memory allocation error. A fix (booting from a real HFS+ partition instead of the DMG) has been written to the USB but has not been tested on hardware yet. See [Status and next steps](docs/10-status-and-next-steps.md).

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

Full details are in [Hardware specs](docs/02-hardware-specs.md).

## Should you try this?

Only for fun. Even if it boots, this laptop will run macOS **without**:

- Wi-Fi (no macOS driver for the Realtek RTL8922AE)
- Bluetooth
- graphics acceleration (no driver for the Radeon 820M yet)
- sleep

Audio, the touchpad and battery reading are uncertain. See [Compatibility and limitations](docs/03-compatibility-and-limitations.md) for the full list.

## Documentation

1. [Getting started](docs/01-getting-started.md): what you need and the quick version
2. [Hardware specs](docs/02-hardware-specs.md): every component, with PCI/USB IDs
3. [Compatibility and limitations](docs/03-compatibility-and-limitations.md): what works, what can't
4. [Community projects](docs/04-community-projects.md): other AMD hackintosh work worth knowing about
5. [ACPI](docs/05-acpi.md): what the DSDT looks like and the two SSDTs we add
6. [OpenCore config](docs/06-opencore-config.md): kexts, quirks, AMD patches, SMBIOS
7. [Downloading the recovery image](docs/07-downloading-recovery.md): Apple's CDN, AssetToken, aria2
8. [Building the USB](docs/08-building-the-usb.md): partition layout and why it's not the usual one
9. [Booting and troubleshooting](docs/09-booting-and-troubleshooting.md): reading the logs, errors seen so far
10. [Status and next steps](docs/10-status-and-next-steps.md): what happened so far, what's left
11. [References](docs/11-references.md)

## Quick start

```bash
cd scripts
./build-usb.sh build              # downloads everything into ../build, touches no disks
./build-usb.sh flash /dev/sdX     # erases /dev/sdX (asks for your password via pkexec)
```

## Repository layout

```
.
├── README.md
├── docs/                   documentation, one chapter per file
├── scripts/
│   ├── build-usb.sh        main script: download, build EFI, flash USB
│   ├── download-recovery.sh  macOS recovery download (aria2c / wget / curl, resumable)
│   ├── gen_config.py       generates config.plist from OpenCore's Sample.plist
│   └── recovery_info.py    gets URL + token from Apple, verifies the image
├── acpi/                   source of the generated SSDTs, for reference
└── build/                  created by the scripts, ignored by git
```

`build/smbios.txt` holds the generated serial number. It is git-ignored on purpose. Don't publish it.

## Disclaimer

macOS is licensed by Apple to run on Apple hardware. This repo is a personal experiment and documentation of the process. Nothing here is affiliated with Apple, Lenovo, AMD or the OpenCore project.
