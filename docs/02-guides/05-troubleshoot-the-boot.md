# Troubleshoot the boot

Match what you see on screen and in the log to a known problem and its fix. Each heading is a symptom. The fixes for problems 1 to 5 are already in the current config; they are here so you can recognise them if a change brings one back.

## Prerequisites

- The boot log from the USB ([Read the boot logs](04-read-the-boot-logs.md)).

## Problem 1: the entry named after the USB gives a critical error

**Log:**

```text
BS: Booter path - \EFI\BOOT\BOOTX64.EFI
OC: Found previous image, aborting
OCM: Failed to start image - Already started
```

**Cause:** that entry is OpenCore's own bootstrap file; starting it from inside OpenCore loads OpenCore twice.

**Fix:** none needed. The entry is hidden with `EFI/BOOT/.contentVisibility`, which `make usb` writes.

## Problem 2: crossed circle, then back to the menu, with no verbose text

**Log:**

```text
OCABC: No slide values are usable! Falling back to 80 with 0x5887F000 bytes!
...
AAPL: #[EB.MM.AKM|!] Err(0xE) <- EB.MM.MKP
AAPL: #[EB|STOP] 0x16
```

or, with `Err(0xE) <- EB.M.BAPr2 2 2 711967` and `STOP 0x15`.

**Cause:** `boot.efi` could not reserve its kernel area. It asked for about 2.7 GiB of contiguous memory below 4 GiB, because the firmware marks two large MMIO windows as runtime memory ([How the boot was fixed](../04-explanation/02-how-the-boot-was-fixed.md)).

**Fix:** `Booter → Quirks → DevirtualiseMmio = true`. The next log shows `OCABC: MMIO devirt …` lines and `Valid slides - 80-255`. If it still fails, try `ProvideMaxSlide`, `AllowRelocationBlock`, or `slide=N` in the boot-args.

## Problem 3: kernel panic about 0.4 seconds after start

**Screen:** a panic with `type = 14=page fault` and `Fault CR2: 0x00000000ffd0c04c`.

**Cause:** with `DevirtualiseMmio`, the firmware's NVRAM code faults reading the SPI flash, which is no longer mapped for runtime services.

**Fix:** `FlashRuntimeMap.efi`, this repository's UEFI driver, keeps the top 32 MiB of that window runtime-mapped. It must load after `OpenRuntime.efi`. Emulated NVRAM (`OpenVariableRuntimeDxe.efi`) is not an alternative on this laptop: OpenCore hangs while loading it.

## Problem 4: crossed circle after `launchd`

**Screen:** verbose text gets as far as `load_init_program: attempting to load /sbin/launchd`, then the crossed circle is drawn over it.

**Cause:** you booted **macOS Base System (external)**, the raw HFS+ copy. Tahoe's recovery only starts as the authenticated `BaseSystem.dmg` ramdisk.

**Fix:** pick **OPENCORE (dmg)**.

ACPI errors around it (`\_SB.ALIB`, `\_SB.ACAD._PSR`, `AE_AML_NO_RETURN_VALUE`) are common on AMD laptops and not fatal.

## Later stages

If the kernel starts but stops somewhere else, these are the usual AMD causes:

| Last line or symptom | Usual cause | Try |
| --- | --- | --- |
| stops at `EB|#LOG:EXITBS:START` | memory map / virtual map | `SetupVirtualMap = true` |
| stops around `PCI configuration begin` | PCI enumeration | `EXTRA_BOOTARGS="npci=0x3000"` |
| panic mentioning CPU, `cpuid` or topology | AMD_Vanilla core count | check the core count patch is `04` |
| `Waiting for root device` | the USB controller or port is not seen | another port, USB 2.0 if available |
| black screen after the kernel starts | no GPU driver, framebuffer handoff | wait; try another UMA setting in BIOS if offered |

Add boot arguments and rewrite only the EFI:

```bash
EXTRA_BOOTARGS="npci=0x3000" make efi
make usb-efi DEV=/dev/sdX
```

## See also

- [OpenCore config](../03-reference/04-opencore-config.md): every quirk and boot argument.
- [How the boot was fixed](../04-explanation/02-how-the-boot-was-fixed.md): the full story behind problems 2 to 4.

---

← [Read the boot logs](04-read-the-boot-logs.md) · [Index](../README.md) · [Build the kexts on Linux](06-build-the-kexts-on-linux.md) →
