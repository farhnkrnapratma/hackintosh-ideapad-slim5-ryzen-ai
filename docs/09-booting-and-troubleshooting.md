# 9. Booting and troubleshooting

[← Previous: Building the USB](08-building-the-usb.md) · [Index](../README.md) · [Next: Status and next steps →](10-status-and-next-steps.md)

## Reading the logs

The USB uses the DEBUG build of OpenCore with `Target = 67`, so every boot leaves a file like `opencore-2026-12-10-080704.txt` in the root of the `OPENCORE` partition. With `AppleDebug` on, Apple's own `boot.efi` log is in there too, prefixed with `AAPL:`.

Read them from Linux:

```bash
sudo mount -o ro /dev/sdX1 /mnt
tr -d '\000' < /mnt/opencore-*.txt > opencore.log    # files are padded with NUL bytes
sudo umount /mnt
```

Useful things to grep for:

| Pattern | Tells you |
|---|---|
| `OCB: Registering entry` | what shows up in the picker and where it points |
| `OCB: Should boot from` | what you picked |
| `OCABC:` | memory map and KASLR slide analysis |
| `OCAK:` / `Kernel patcher` | whether the AMD_Vanilla patches applied |
| `Prelinked injection` | whether each kext was injected |
| `AAPL: #[EB` | `boot.efi` progress, errors show as `Err(0x..)` |
| `#[EB|STOP]` | where `boot.efi` gave up |

Log files are capped at 256 KB, so a long boot can get cut off. If the interesting part is missing, check the previous log too.

## Problem 1: "OPENCORE (external)" gives a critical error

**What you see:** picking the entry named after the USB drive ends in an error.

**Log:**
```
BS: Booter path - \EFI\BOOT\BOOTX64.EFI
OC: Found previous image, aborting
OCM: Failed to start image - Already started
```

**Cause:** that entry is OpenCore's own bootstrap file. Starting it from inside OpenCore tries to load OpenCore twice.

**Fix:** nothing is broken, the entry just shouldn't be there. It's now hidden with `EFI/BOOT/.contentVisibility` (see [Building the USB](08-building-the-usb.md#hiding-opencores-own-entry)).

## Problem 2: "OPENCORE (external, dmg)" shows a crossed circle, then back to the picker

**What you see:** an Apple logo that turns into a circle with a line through it and a `support.apple.com/mac/startup` link. After about 20 seconds it drops back to the OpenCore menu. No verbose text appears, even with `-v`, because the kernel never starts.

**Log, in order:**
```
OCSB: Direct booting for DMG image
OCABC: No slide values are usable! Falling back to 80 with 0x5887F000 bytes!
...
OCAK: Read kernel version 25.6.0 (250600)
OC: Kernel patcher result ... - Success              (all AMD_Vanilla patches)
OC: Prelinked injection Lilu.kext ... - Success       (all kexts)
...
AAPL: #[EB.MM.AKM|!] Err(0xE) <- EB.MM.MKP
AAPL: #[EB.BST.FBS|RT!] 0 <- EB.MM.AKMr2 0xa1c11000 0x0
AAPL: #[EB|STOP] 0x16
AAPL: Displaying boot failure graphic for 10 seconds...
```

**What it means:**

- OpenCore did its part. The kernel loaded, the CPU patches applied, the kexts went in.
- `boot.efi` then failed to allocate the kernel memory area (`EB.MM.AKM`) and stopped with `0x16`. The crossed circle is its generic "can't boot" screen.
- OpenCore had already warned that no KASLR slide had enough free memory. The kernel area has to be one contiguous block in the low 4 GB. With a DMG boot that block also holds the ~1 GB ramdisk, and `boot.efi` asked for up to `0xA1C11000`. That runs straight through the firmware's 2 GB MMIO window at `0x80000000`.

**Fix:** stop booting the DMG. The USB now carries the recovery system on a real HFS+ partition, so there's no ramdisk (see [Building the USB](08-building-the-usb.md)). Pick **macOS Base System** in the menu.

**If it still fails the same way,** these OpenCore options are next in line:

- `Booter → Quirks → ProvideMaxSlide`: stop slide scanning at a value that works.
- `Booter → Quirks → AllowRelocationBlock`: load the kernel through a scratch buffer. OpenCore's docs say it doesn't suit every machine.
- Try `slide=N` in boot-args to test specific slides.

## Other entries in the picker

| Entry | What it is |
|---|---|
| macOS Base System | the installer, pick this |
| NO NAME | the Kali Linux EFI partition on the WD drive |
| BOOT-EFI | the Fedora EFI partition on the Intel drive |
| Reset NVRAM | see below |

Booting Linux through OpenCore works, but OpenCore injects its SMBIOS and ACPI tables into it. Use the laptop's own F12 menu for Linux.

## What "Reset NVRAM" does

It clears the firmware's stored variables: boot-args, boot order, OpenCore leftovers and so on, then reboots. You normally don't need it. This config rewrites `boot-args` on every boot anyway.

Use it if:

- you changed a setting in `config.plist` and it seems to have no effect, or
- the laptop's own boot order gets messed up.

Side effect: on some machines it also resets the firmware boot order, so you may have to pick the drive with F12 again.

## Boot stages to watch for next

If the kernel starts, verbose text replaces the logo. Typical AMD hangs and what they usually mean:

| Last line or symptom | Usual cause | Things to try |
|---|---|---|
| stops at `EB|#LOG:EXITBS:START` | memory map / virtual map | `SetupVirtualMap = true` |
| stops around `PCI configuration begin` | PCI enumeration | `npci=0x3000` via `EXTRA_BOOTARGS` |
| panic mentioning CPU, `cpuid` or topology | AMD_Vanilla core count / Zen 5 | check the core count patch (should be `04`) |
| `Waiting for root device` | USB controller or the HFS+ partition not seen | try another port, USB 2.0 if available |
| black screen after the kernel starts | no GPU driver, framebuffer handoff | wait. Otherwise try a different UMA/framebuffer setting in BIOS if offered |

Rebuild with extra boot args like this:

```bash
EXTRA_BOOTARGS="npci=0x3000" ./build-usb.sh build && ./build-usb.sh flash /dev/sdX
```
