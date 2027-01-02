# Build and boot the installer

In this tutorial you build the USB installer on Linux and boot the laptop into macOS Tahoe Recovery. The build takes about an hour, most of it the macOS download.

## Prerequisites

- Everything in [Before you start](01-before-you-start.md): the laptop with Secure Boot disabled, a Linux host, a USB stick and a USB Ethernet adapter.
- A way to get root on the host. The scripts ask through `PRIV_CMD`, which defaults to `pkexec`; set `PRIV_CMD=sudo` (or `doas`, `run0`, …) if you use something else ([Root access](../02-guides/01-prepare-the-linux-host.md#root-access)).

## 1. Get the repository

```bash
git clone https://github.com/farhnkrnapratma/hackintosh-ideapad-slim5-ryzen-ai.git
cd hackintosh-ideapad-slim5-ryzen-ai
```

## 2. Check the host

`make deps-check` lists the packages the build needs and that are missing. It installs nothing:

```bash
make deps-check
```

On a host that lacks the cross-build toolchain, the output looks like this:

Output:

```text
Missing host packages: acpica-tools clang cmake dmg2img gdisk lld llvm uuid-dev 
Install with:
  pkexec apt-get install -y acpica-tools clang cmake dmg2img gdisk lld llvm uuid-dev 
make: *** [Makefile:58: deps-check] Error 1
```

Run the printed command, then `make deps-check` again until it prints `All host dependencies are installed.` [Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md) explains every package.

## 3. Build the image

`make image` builds everything into `build/`: the kext toolchain, the Bluetooth firmware, the kexts, the UEFI driver, the OpenCore EFI with a generated `config.plist`, and the macOS recovery image. It never touches a disk:

```bash
make image
```

The first run takes a while: the toolchain needs a few minutes, and the recovery image is about 1 GB from Apple's CDN. Downloads are cached and finished steps are skipped, so running it again is quick. If the macOS download is slow or keeps dying, see [Download the recovery image](../02-guides/02-download-the-recovery-image.md).

At the end, `ocvalidate` checks `config.plist`, and the build stops if it reports anything.

## 4. Write the USB

Plug in the USB stick, find its device name with `lsblk`, and write it. Replace `/dev/sdX` with your stick:

```bash
make usb DEV=/dev/sdX
```

`make usb` refuses anything that is not a USB disk or that holds the running system, shows you the disk, and asks you to type its name a second time before it erases anything. [Write the USB](../02-guides/03-write-the-usb.md) explains each step.

## 5. Boot the laptop

1. Plug in the USB stick and the USB Ethernet adapter.
2. Power on and press **F12** for the boot menu. Pick the USB drive.
3. In the OpenCore menu, choose **OPENCORE (dmg)**, the standard recovery image.

With verbose boot on, text scrolls past instead of the Apple logo. After a minute or two, **macOS Tahoe Recovery** appears, with Reinstall macOS Tahoe, Disk Utility, Terminal and Safari.

Bring a USB mouse: the touchpad runs in polling mode and is not confirmed yet. Keyboard navigation (Tab, arrow keys, Space, Return) also works.

## What you did

- Built a complete OpenCore EFI and the macOS recovery image on Linux, without a Mac.
- Wrote a USB stick with the recovery image on its EFI partition.
- Booted the laptop into macOS Recovery.

## Troubleshooting

- **A crossed-out circle instead of Recovery, or a panic:** read the boot log the USB wrote ([Read the boot logs](../02-guides/04-read-the-boot-logs.md)), then match it in [Troubleshoot the boot](../02-guides/05-troubleshoot-the-boot.md).
- **`make image` stops at the download:** run the download on its own and resume it ([Download the recovery image](../02-guides/02-download-the-recovery-image.md)).
- **`SHA-256 mismatch` during `make efi`:** an upstream file no longer matches its pin; see [Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md#troubleshooting).

## Next steps

- [Status and next steps](../04-explanation/05-status-and-next-steps.md): what is left before macOS is installed.
- [Make targets and settings](../03-reference/01-make-targets-and-settings.md): every target and variable.

---

← [Before you start](01-before-you-start.md) · [Index](../README.md) · [Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md) →
