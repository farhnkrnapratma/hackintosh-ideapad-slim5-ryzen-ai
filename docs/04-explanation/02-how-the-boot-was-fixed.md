# How the boot was fixed

Why Apple's boot loader refused to start on this laptop, and the three changes that got it to Recovery: `DevirtualiseMmio`, the `FlashRuntimeMap` driver, and the standard DMG boot.

## Prerequisites

- None to read this page. The log lines it quotes are explained in [Read the boot logs](../02-guides/04-read-the-boot-logs.md), and the hardware background is in [Why this laptop is hard](01-why-this-laptop-is-hard.md).

## The usual Linux method

Dortania's Linux instructions use one FAT32 partition with `EFI/` and `com.apple.recovery.boot/BaseSystem.dmg`. OpenCore boots the DMG directly; since macOS 11 this is also how Apple's own installers boot: `boot.efi` loads `BaseSystem.dmg` as a ramdisk and checks it against the chunklist.

On this laptop, that first USB showed a crossed-out circle and went back to the menu.

## Step 1: the kernel area did not fit

The log showed that OpenCore had done its part (kernel patched, kexts injected), and that `boot.efi` then failed to reserve its kernel area (`EB.MM.AKM … Err(0xE)`, `STOP 0x16`). OpenCore had warned that no KASLR slide had enough free memory.

At first this looked like the ~1 GB ramdisk not fitting below 4 GiB, so the USB moved to a raw HFS+ partition without a ramdisk. That failed the same way, and its log was clearer: `boot.efi` asked for 711967 pages (~2.7 GiB) of contiguous memory, while the largest free block below 4 GiB is ~1.6 GiB.

The size comes from the memory map. `boot.efi` maps every **runtime** region into the kernel area, and this firmware flags two large MMIO windows as runtime: 2 GiB at `0x80000000` and 514 MiB at `0x480000000`. Those two alone account for most of the 2.7 GiB.

**Fix:** `DevirtualiseMmio`, which marks MMIO regions as non-runtime. The next log showed `MMIO devirt end, saved 2623488 KB` and `Valid slides - 80-255`, and the kernel started.

## Step 2: the firmware's NVRAM code faulted

About 0.4 seconds later the kernel panicked: a page fault reading `0xFFD0C04C`, from code with no `mach_kernel` symbol. That address is in the SPI flash window at the top of the 2 GiB region just devirtualised. The firmware's variable service reads NVRAM straight from flash, and once the region lost its runtime flag, macOS no longer mapped it for runtime services. The panic also happened with `OC_MINIMAL=1`, so the experimental kexts were not the cause.

Two obvious fixes did not work. Whitelisting the region (`MmioWhitelist`) would bring the whole 2 GiB back and undo step 1. Emulated NVRAM (`OpenVariableRuntimeDxe.efi`) hangs while loading on this laptop.

The real problem is granularity: the firmware describes `0x80000000`–`0xFFFFFFFF` as one descriptor, and `DevirtualiseMmio` works per descriptor, all or nothing. Only the top of it is used at runtime.

**Fix:** [`FlashRuntimeMap.efi`](../../drivers/FlashRuntimeMap), a small UEFI driver (plain C, built with clang and lld-link, no EDK2). It wraps `gBS->GetMemoryMap`, sees the map after `DevirtualiseMmio`, and splits the descriptor: `0x80000000`–`0xFDFFFFFF` stays non-runtime, and `0xFE000000`–`0xFFFFFFFF` (32 MiB) gets its runtime flag back. The kernel area stays small, and the NVRAM code finds its flash mapped. On non-Apple boots OpenCore devirtualises nothing, so the driver changes nothing.

## Step 3: the HFS+ partition was the wrong way to boot

With both fixes, the HFS+ boot got the kernel all the way to `launchd`, then showed the crossed circle in userspace. Since macOS 11, Apple boots recovery only as the authenticated `BaseSystem.dmg` ramdisk, and a raw copy of its volume is not a supported way to start Tahoe's recovery.

**Fix:** put `com.apple.recovery.boot/` back on a larger (2 GiB) EFI partition and boot the standard DMG entry. With the memory fixes in place the kernel area is ~1.2 GiB even with the ramdisk, which fits. **The laptop boots into macOS Tahoe Recovery.** The HFS+ partition stays on the stick for experiments.

## What it shows

Each failure looked like the previous one on screen (a crossed circle), and only the logs told them apart. That is why the USB uses OpenCore's DEBUG build with `AppleDebug`, and why [Read the boot logs](../02-guides/04-read-the-boot-logs.md) is the first thing to do after a failed boot.

## See also

- [Troubleshoot the boot](../02-guides/05-troubleshoot-the-boot.md)
- [`drivers/FlashRuntimeMap`](../../drivers/FlashRuntimeMap)

---

← [Why this laptop is hard](01-why-this-laptop-is-hard.md) · [Index](../README.md) · [Porting drivers](03-porting-drivers.md) →
