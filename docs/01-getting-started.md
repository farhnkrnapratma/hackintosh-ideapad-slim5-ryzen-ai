# 1. Getting started

[← Back to index](../README.md) · [Next: Host requirements →](02-host-requirements.md)

## What you need

- **This exact laptop** (Lenovo IdeaPad Slim 5 14AKP10 / 83HX), or something very close. The SSDTs and config are made for its firmware.
- **A Linux machine.** The scripts were written on Kali Rolling, and any Debian-based distro should work. They install missing packages with `apt`.
- **A USB stick, 8 GB or more.** It gets wiped completely.
- **A USB Ethernet adapter.** macOS recovery downloads the actual OS from Apple during install, and the built-in Wi-Fi does not work in macOS. Adapters based on the Realtek RTL8153 are usually picked up by macOS without extra drivers.
- **An internet connection** for about 1 GB of downloads.
- **A spare drive or partition** to install macOS on. In my case that was the second NVMe (the Intel 760p), not the drive Linux runs from.

## Packages

The full list of Linux host dependencies, with a one-line `apt install`, is in [Host requirements](02-host-requirements.md). `build-usb.sh` also checks for the basics and installs whatever is missing.

Anything that needs root (installing packages, reading the DSDT, writing the USB) asks for your password through **`PRIV_CMD`**, which defaults to `pkexec`. Set it to whatever you use: `PRIV_CMD=sudo`, `PRIV_CMD=doas`, `PRIV_CMD=please`, `PRIV_CMD=run0`, or with options, `PRIV_CMD="sudo -E"`. It works as a make variable (`make usb DEV=/dev/sdb PRIV_CMD=sudo`) or an exported environment variable.

## Quick version

```bash
git clone https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai.git
cd hackintosh-ideapad-slim5-ryzen-ai

make deps-check                   # what's missing on this host
make image                        # toolchain, firmware, kexts, EFI and macOS recovery, all into build/
make usb DEV=/dev/sdX             # erases the USB stick and writes it
```

`make image` never touches a disk. It caches downloads and skips finished steps, so running it again is quick. `make help` lists every target:

| Target | Does |
|---|---|
| `deps-check` | lists missing host packages and the install command |
| `toolchain` | MacKernelSDK, libdispatch and ld64 in `build/toolchain` |
| `firmware` | Realtek Bluetooth firmware from linux-firmware, checked against pinned SHA-256 |
| `kexts` | runs the parser test, then builds `RealtekBTFirmware.kext` |
| `efi` | OpenCore, kexts, SSDTs, `config.plist`, `ocvalidate` |
| `recovery` | downloads macOS recovery and extracts the HFS+ image |
| `image` | all of the above |
| `usb DEV=/dev/sdX` | writes the USB |
| `check` | parser test, `reuse lint`, `ocvalidate` |
| `clean` / `distclean` | remove build output / everything in `build/` except `smbios.txt` |

`make usb` refuses to write to anything that isn't a USB disk, and you have to type the device name a second time before it erases anything.

The scripts in `scripts/` still work on their own (`./build-usb.sh build`, `./build-usb.sh flash /dev/sdX`) if you'd rather skip Make.

If the macOS download is slow or keeps dying, you can run it on its own and resume it as often as you like:

```bash
./download-recovery.sh            # aria2c with 16 connections
DL=wget ./download-recovery.sh    # or wget / curl
```

### Minimal installer

`OC_MINIMAL=1 make efi` builds an installer-only EFI: just the kexts needed to boot and install, without the experimental drivers (Bluetooth, mic, audio, I²C touchpad). Use it with a USB mouse while bringing the installer up, then switch back to the full EFI after macOS is installed.

## BIOS settings

Press **F2** at power-on.

- **Secure Boot: Disabled.** Required.
- Nothing else had to change on this model. The IdeaPad BIOS hides most options anyway (no CSM, IOMMU or Above 4G settings to toggle).

## Booting the USB

1. Plug in the USB stick and the USB Ethernet adapter.
2. Power on and press **F12** for the boot menu. Pick the USB drive.
3. In the OpenCore menu, choose **macOS Base System**.

Every boot writes an `opencore-*.txt` log to the USB's `OPENCORE` partition. If something goes wrong, that log is the first thing to read. See [Booting and troubleshooting](11-booting-and-troubleshooting.md).
