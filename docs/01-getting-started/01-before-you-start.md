# Before you start

What this project can and cannot do, and what you need before you build anything. Read it before you spend a weekend on this laptop.

## What you get

The scripts build a USB stick that boots a Lenovo IdeaPad Slim 5 14AKP10 into **macOS Tahoe (26) Recovery**. macOS itself is not installed yet, and even when it is, several basic parts of the laptop will not work:

| Works or expected to work | Does not work |
| --- | --- |
| Keyboard, NVMe drives, USB | Wi-Fi (no macOS driver exists for the Realtek RTL8922AE) |
| Booting into Recovery | Graphics acceleration, brightness, HDMI |
| Touchpad, in polling mode (untested) | Sleep (the firmware only offers Modern Standby) |
| Bluetooth, audio, microphones (built, untested) | SD card reader |

The full list is in [Compatibility](../03-reference/03-compatibility.md), and the reasons are in [Why this laptop is hard](../04-explanation/01-why-this-laptop-is-hard.md). In short: try this only for fun.

## What you need

- **This exact laptop** (Lenovo IdeaPad Slim 5 14AKP10, machine type 83HX), or something very close. The SSDTs and `config.plist` are made for its firmware.
- **A Linux machine.** The scripts were written on Kali Rolling; any Debian-based distro should work. Missing packages are listed by `make deps-check` with an `apt-get` command.
- **A USB stick of 8 GB or more.** It is erased completely.
- **A USB Ethernet adapter.** Recovery downloads macOS from Apple during the install, and the built-in Wi-Fi does not work. Adapters based on the Realtek RTL8153 usually work without extra drivers.
- **An internet connection** for about 1 GB of downloads, and about **5 GB** free disk space for `build/`.
- **A spare drive or partition** for macOS. Here that is the second NVMe drive (Intel 760p), not the one Linux runs from.

## BIOS settings

Press **F2** at power-on and set **Secure Boot: Disabled**. Nothing else had to change on this model; the IdeaPad BIOS hides most other options (no CSM, IOMMU or Above 4G settings).

## Next steps

- [Build and boot the installer](02-build-and-boot-the-installer.md): the whole path from a clean checkout to Recovery.
- [Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md), if you want to install the packages first.

---

[Index](../README.md) · [Build and boot the installer](02-build-and-boot-the-installer.md) →
