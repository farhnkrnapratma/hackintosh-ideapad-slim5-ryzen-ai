# 1. Getting started

[← Back to index](../README.md) · [Next: Hardware specs →](02-hardware-specs.md)

## What you need

- **This exact laptop** (Lenovo IdeaPad Slim 5 14AKP10 / 83HX), or something very close. The SSDTs and config are made for its firmware.
- **A Linux machine.** The scripts were written on Kali Rolling, and any Debian-based distro should work. They install missing packages with `apt`.
- **A USB stick, 8 GB or more.** It gets wiped completely.
- **A USB Ethernet adapter.** macOS recovery downloads the actual OS from Apple during install, and the built-in Wi-Fi does not work in macOS. Adapters based on the Realtek RTL8153 are usually picked up by macOS without extra drivers.
- **An internet connection** for about 1 GB of downloads.
- **A spare drive or partition** to install macOS on. In my case that was the second NVMe (the Intel 760p), not the drive Linux runs from.

## Packages

`build-usb.sh` checks for these and installs whatever is missing:

| Package | Used for |
|---|---|
| `curl`, `unzip` | downloading OpenCore and kexts from GitHub |
| `python3` | generating `config.plist`, talking to Apple's recovery server |
| `acpica-tools` (`iasl`) | compiling the SSDTs, decompiling the DSDT |
| `gdisk` (`sgdisk`), `dosfstools`, `util-linux` | partitioning and formatting the USB |
| `uuid-runtime` | SMBIOS UUID |
| `aria2` | downloading the recovery image over parallel connections |
| `dmg2img` | turning `BaseSystem.dmg` into a raw HFS+ partition image |

Anything that needs root (installing packages, reading the DSDT, writing the USB) asks for your password with **pkexec**. `sudo` is only a fallback when pkexec is missing.

## Quick version

```bash
git clone https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai.git
cd hackintosh-ideapad-slim5-ryzen-ai/scripts

./build-usb.sh build              # downloads OpenCore, kexts and macOS recovery into ../build
./build-usb.sh flash /dev/sdX     # erases the USB stick and writes it
```

`build` never touches a disk. It caches downloads, so running it again is quick.

`flash` refuses to write to anything that isn't a USB disk, and you have to type the device name a second time before it erases anything.

If the macOS download is slow or keeps dying, you can run it on its own and resume it as often as you like:

```bash
./download-recovery.sh            # aria2c with 16 connections
DL=wget ./download-recovery.sh    # or wget / curl
```

## BIOS settings

Press **F2** at power-on.

- **Secure Boot: Disabled.** Required.
- Nothing else had to change on this model. The IdeaPad BIOS hides most options anyway (no CSM, IOMMU or Above 4G settings to toggle).

## Booting the USB

1. Plug in the USB stick and the USB Ethernet adapter.
2. Power on and press **F12** for the boot menu. Pick the USB drive.
3. In the OpenCore menu, choose **macOS Base System**.

Every boot writes an `opencore-*.txt` log to the USB's `OPENCORE` partition. If something goes wrong, that log is the first thing to read. See [Booting and troubleshooting](09-booting-and-troubleshooting.md).
