# Hackintosh: Ryzen AI 5 330 on a Lenovo IdeaPad Slim 5 14AKP10

[![Conventional Commits](https://img.shields.io/badge/Conventional_Commits-1.0.0-fe5196?logo=conventionalcommits&logoColor=white)](https://www.conventionalcommits.org) [![Built with Nix](https://img.shields.io/badge/built_with-Nix-5277C3?logo=nixos&logoColor=white)](https://nixos.org) ![License](https://img.shields.io/badge/license-MIT%20OR%20Apache--2.0-blue)

These are notes and scripts from trying to install **macOS Tahoe (26)** on a Lenovo IdeaPad Slim 5 14AKP10, a Zen 5 AMD laptop. Everything here was built and tested from Linux (Kali), without access to a Mac.

> **Status: boots into macOS Tahoe Recovery.** Getting there took `DevirtualiseMmio`, a small UEFI driver of our own ([FlashRuntimeMap](drivers/FlashRuntimeMap)) and the standard recovery DMG. macOS itself is not installed yet. See [Status and next steps](docs/12-status-and-next-steps.md).

**Drivers:** a Bluetooth firmware loader for the Realtek RTL8922A, ported from Linux. Its parser matches Linux byte for byte on the host, and it builds into a proper kext from Linux. Audio uses SimpleHDA in generic mode, downloaded at build time. Neither is hardware-tested yet. See [Porting drivers](docs/08-porting-drivers.md).

## Should you try this?

Only for fun. Even if it boots, macOS runs without Wi-Fi, graphics acceleration or sleep on this laptop; Bluetooth and audio are untested. See [compatibility and limitations](docs/04-compatibility-and-limitations.md) and the [hardware specs](docs/03-hardware-specs.md).

## Quick start

```bash
make deps-check              # what's missing on this host (see docs/02-host-requirements.md)
make image                   # toolchain, firmware, kexts, EFI, macOS recovery; touches no disks
make usb DEV=/dev/sdX        # erases /dev/sdX (asks for your password via $PRIV_CMD, default pkexec)
```

`make help` lists every target.

## Documentation

Start with [getting started](docs/01-getting-started.md); every chapter is listed in [`docs/`](docs/README.md).

## Disclaimer

macOS is licensed by Apple to run on Apple hardware. This repo is a personal experiment and documentation of the process. Nothing here is affiliated with Apple, Lenovo, AMD or the OpenCore project.

## License

This repository is dual-licensed under [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), at your option.

The exception is `kexts/RealtekBTFirmware/` (sources, tests and `Info.plist.in`). It ports code from Linux `drivers/bluetooth/btrtl.c` and stays under [GPL-2.0-or-later](LICENSES/GPL-2.0-or-later.txt). Its build files (`Makefile`, `tools/bin2c.py`) are MIT OR Apache-2.0.

Per-file licensing follows the [REUSE](https://reuse.software) spec. Run `reuse lint` to check it.

No firmware is stored in this repo. The Realtek Bluetooth firmware is downloaded from linux-firmware at build time under `LICENCE.rtlwifi_firmware.txt`, and only ends up inside the built kext, together with that licence. The macOS kernel headers come from acidanthera/MacKernelSDK (APSL) and are also downloaded at build time.
