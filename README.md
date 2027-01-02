# Hackintosh: Ryzen AI 5 330 on a Lenovo IdeaPad Slim 5 14AKP10

Scripts and notes for installing macOS Tahoe (26) on a Lenovo IdeaPad Slim 5 14AKP10, a Zen 5 AMD laptop, built entirely from Linux without a Mac. For tinkerers who own this laptop and want to experiment.

![License](https://img.shields.io/badge/license-MIT%20OR%20Apache--2.0-blue) [![Conventional Commits](https://img.shields.io/badge/Conventional_Commits-1.0.0-fe5196?logo=conventionalcommits&logoColor=white)](https://www.conventionalcommits.org) [![Built with Nix](https://img.shields.io/badge/built_with-Nix-5277C3?logo=nixos&logoColor=white)](https://nixos.org)

> **Status: boots into macOS Tahoe Recovery.** macOS itself is not installed yet. Wi-Fi, graphics acceleration and sleep will not work on this laptop; Bluetooth, audio and the microphones are built but untested. See [Before you start](docs/01-getting-started/01-before-you-start.md).

## What you get

One command builds everything on Linux, and the stick boots the laptop into Recovery:

```text
make image      →  build/out/EFI/                  OpenCore, kexts, SSDTs, config.plist (ocvalidate clean)
                   build/out/com.apple.recovery.boot/  BaseSystem.dmg, verified against Apple's chunklist
make usb DEV=…  →  USB stick: 2 GiB OPENCORE (EFI + recovery DMG) + HFS+ "macOS Base System"
F12 → OPENCORE (dmg)  →  macOS Tahoe Recovery: Reinstall macOS, Disk Utility, Terminal, Safari
```

## Quick start

```bash
git clone https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai.git
cd hackintosh-ideapad-slim5-ryzen-ai
make deps-check              # lists missing packages and the command to install them
make image                   # builds everything into build/; touches no disks
make usb DEV=/dev/sdX        # ERASES /dev/sdX and writes the stick
```

Then disable Secure Boot, press F12 and pick **OPENCORE (dmg)**. [Build and boot the installer](docs/01-getting-started/02-build-and-boot-the-installer.md) walks through every step.

## Features

- **Built from Linux, no Mac needed.** The kexts are cross-built with Apple's own `ld64`, and the recovery image comes straight from Apple.
- **One command, safe by default.** `make image` never touches a disk; `make usb` refuses anything that is not a USB stick and asks you to confirm.
- **Config made for this laptop.** SSDTs come from its own DSDT, and `config.plist` is generated from OpenCore's sample and validated on every build.
- **Boots where the usual method fails.** A small UEFI driver of our own, FlashRuntimeMap, gets Apple's boot loader past this firmware's memory map.
- **Drivers ported from Linux.** A Bluetooth firmware loader that matches Linux byte for byte, and a microphone driver for the AMD audio coprocessor.
- **Every step documented with its logs.** Each failure and its fix is written down, so you can follow or debug it.

## Documentation

[The documentation](docs/README.md) has:

- [Getting started](docs/01-getting-started/01-before-you-start.md): what works, what you need, and a step-by-step build.
- [Guides](docs/02-guides/01-prepare-the-linux-host.md): prepare the host, download recovery, write the USB, read logs, troubleshoot, build the kexts.
- [Reference](docs/03-reference/01-make-targets-and-settings.md): make targets, compatibility, OpenCore config, hardware, ACPI.
- [Explanation](docs/04-explanation/01-why-this-laptop-is-hard.md): why this laptop is hard, how the boot was fixed, the drivers, status.

## Disclaimer

macOS is licensed by Apple to run on Apple hardware. This repository is a personal experiment and a record of the process. It is not affiliated with Apple, Lenovo, AMD or the OpenCore project.

## Contributing, security and license

- Contributing: [`CONTRIBUTING.md`](CONTRIBUTING.md).
- Code of Conduct: [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) (Contributor Covenant 3.0).
- Security: [`SECURITY.md`](SECURITY.md).
- License: [MIT](LICENSE-MIT) or [Apache-2.0](LICENSE-APACHE), except `kexts/RealtekBTFirmware/` sources, which port Linux code and stay [GPL-2.0-or-later](LICENSES/GPL-2.0-or-later.txt). No firmware is stored here; it is downloaded at build time. See [Repository layout](docs/03-reference/07-repository-layout.md#licensing).
