# 11. Booting and troubleshooting

[← Previous: Building the USB](10-building-the-usb.md) · [Index](../README.md) · [Next: Status and next steps →](12-status-and-next-steps.md)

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

**Fix:** nothing is broken, the entry just shouldn't be there. It's now hidden with `EFI/BOOT/.contentVisibility` (see [Building the USB](10-building-the-usb.md#hiding-opencores-own-entry)).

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

**Fix:** stop booting the DMG. The USB now carries the recovery system on a real HFS+ partition, so there's no ramdisk (see [Building the USB](10-building-the-usb.md)). Pick **macOS Base System** in the menu.

**If it still fails the same way,** these OpenCore options are next in line:

- `Booter → Quirks → ProvideMaxSlide`: stop slide scanning at a value that works.
- `Booter → Quirks → AllowRelocationBlock`: load the kernel through a scratch buffer. OpenCore's docs say it doesn't suit every machine.
- Try `slide=N` in boot-args to test specific slides.

## Problem 3: "macOS Base System" still shows the crossed circle

**What you see:** with the HFS+ partition layout, picking **macOS Base System** still ends in the crossed circle.

**Log:**
```
OCABC: No slide values are usable! Falling back to 80 with 0x5887F000 bytes!
...
AAPL: #[EB|MBA:NV] <"-v keepsyms=1 ... slide=80 ">
AAPL: #[EB.MM.AKMR|!] Err(0xE) <- EB.M.BAPr2 2 2 711967 0xa100000
AAPL: #[EB.B.MN|!] Err(0xE) <- EB.MM.AKMR
AAPL: #[EB|STOP] 0x15
```

**What it means:** the ramdisk theory from problem 2 was wrong, or at least not the whole story. Right after reading boot-args, boot.efi tries to reserve its kernel area: 711967 pages (~2.7 GiB) starting at slide 80 (`0xA100000`). The largest free block below 4 GiB on this laptop is ~1.6 GiB (`0x9F3C000`-`0x70951000`), so that fails.

The size comes from the memory map. boot.efi maps every **runtime** region into the kernel area, and OpenCore estimates the area the same way (runtime pages + 200 MiB, see `OcAfterBootCompatLib/CustomSlide.c`). This firmware flags two large MMIO windows as runtime: 2 GiB at `0x80000000` and 514 MiB at `0x480000000`. Those two alone account for most of the 2.7 GiB.

**Fix:** `Booter → Quirks → DevirtualiseMmio = true`. OpenCore's own comment for it: "Mark MMIO virtual memory regions as non-runtime to reduce the amount of virtual memory required by boot.efi". The slide analysis uses the same filter, so slides become available again. The next boot log should show `OCABC: MMIO devirt ...` lines for each region and a much smaller kernel area.

**Result (confirmed on hardware):** the next boot log showed

```
OCABC: MMIO devirt 0x80000000 (0x80000 pages, 0x8000000000000001) skip 0
OCABC: MMIO devirt 0x480000000 (0x20200 pages, 0x8000000000000001) skip 0
OCABC: MMIO devirt end, saved 2623488 KB
OCABC: Only 176/256 slide values are usable!
OCABC: Valid slides - 80-255
AAPL: #[EB|LOG:EXITBS:START]
```

boot.efi got its kernel area, handed over to the kernel, and the kernel ran for about 0.4 s before panicking (problem 4).

**Possible side effect:** if the firmware needs one of those regions at runtime for NVRAM (the SPI flash usually sits near `0xFF000000`), writing NVRAM from macOS can panic. If that happens, add the region's base address to `Booter → MmioWhitelist`, or fall back to emulated NVRAM.

## Problem 4: kernel panic about 0.4 s after start

**What you see:** verbose text, then a panic screen ending in "Please go to https://panic.apple.com to report this panic". System uptime in the panic is ~0.4 s. It also happens with `OC_MINIMAL=1` (no experimental kexts), so they are not the cause.

**Panic (filmed with a phone, the header scrolls off quickly):**
```
Security policy loaded: Quarantine policy (Quarantine)
panic(cpu 0 caller 0xffffff801e0d50da): Kernel trap at 0xffffff8022b74986, type = 14=page fault, registers:
CR0: 0x0000000080010033, CR2: 0x00000000ffd0c04c, ...
Fault CR2: 0x00000000ffd0c04c, Error code: 0x0000000000000000, Fault CPU: 0x0, PL: 0, VF: 1
```
The panic was not saved to NVRAM either (`OC: Panic log does not exist` on the next boot).

**What it means:** a read of physical address `0xFFD0C04C` faulted. That address sits in the SPI flash window at the top of the 2 GiB MMIO region that problem 3 devirtualised. The faulting RIP has no `mach_kernel` symbol: it is the firmware's runtime code, almost certainly its variable (NVRAM) service reading the variable store straight from flash. Once the region lost its runtime flag, macOS no longer maps it for runtime services, so the first NVRAM read crashes. This is the side effect problem 3 warned about.

Whitelisting the region (`MmioWhitelist`) would bring the whole 2 GiB back into the kernel area and undo problem 3's fix.

**First attempt: emulated NVRAM.** `OpenVariableRuntimeDxe.efi` (loaded early, before `OpenRuntime.efi`) serves variables from RAM so the firmware's flash code never runs. On this laptop it **hangs while loading**: the screen stops at `OC: Driver OpenVariableRuntimeDxe.efi at 0 (OpenVariableRuntimeDxe.efi) is being loaded...` and OpenCore never reaches the menu. It was removed again.

**Fix: [FlashRuntimeMap.efi](../drivers/FlashRuntimeMap).** The real problem is granularity. The firmware describes the whole `0x80000000`-`0xFFFFFFFF` window as one runtime MMIO descriptor, and `DevirtualiseMmio` works per descriptor: all 2 GiB or nothing. Only the top of it is used at runtime (SPI flash and FCH registers). FlashRuntimeMap is a small UEFI driver (plain C, built with clang + lld-link, no EDK2) that wraps `gBS->GetMemoryMap`. OpenCore installs its own override before loading drivers from `config.plist`, so FlashRuntimeMap sees the map after `DevirtualiseMmio` and splits the descriptor: `0x80000000`-`0xFDFFFFFF` stays non-runtime, `0xFE000000`-`0xFFFFFFFF` (32 MiB) gets `RUNTIME` back. boot.efi's kernel area stays small, and the firmware's NVRAM code finds its flash mapped. On non-Apple boots OpenCore doesn't devirtualise anything, so the driver changes nothing. Its split logic has host tests (`make -C drivers/FlashRuntimeMap test`).

## Problem 5: crossed circle after launchd (HFS+ partition)

**What you see:** with `FlashRuntimeMap.efi`, booting **macOS Base System (external)** gets much further. The verbose log shows the USB found as root (`Got boot device ... SanDisk 3.2Gen1`, `hfs: mounted macOS Base System on device b(1, 5)`), then `load_init_program: attempting to load /sbin/launchd` and `VM Swap Subsystem is ON`. Then the crossed circle and the `support.apple.com/mac/startup` link are drawn over the text.

The ACPI errors around it (`\_SB.ALIB`, `\_SB.ACAD._PSR`, `AE_AML_NO_RETURN_VALUE`) are common on AMD laptops and not fatal by themselves.

**What it means:** the kernel side works now: no page fault, NVRAM is fine, the root volume mounts and launchd starts. The failure is in early userspace. The most likely cause is the boot method itself: since macOS 11, Apple's installers and Internet Recovery always boot `BaseSystem.dmg` as an authenticated ramdisk (with its chunklist), and a raw `dd` copy of its HFS+ volume isn't a supported way to start Tahoe's recovery.

**Next step:** the USB now carries both. `com.apple.recovery.boot/` is back on a 2 GiB ESP, so the standard DMG entry can be tried with the memory fixes in place (see [Building the USB](10-building-the-usb.md#the-layout-used-now)).

## It works: macOS Tahoe Recovery

With `DevirtualiseMmio` + `FlashRuntimeMap.efi` and the standard DMG entry (**OPENCORE (dmg)**), the laptop boots into **macOS Tahoe Recovery**: Reinstall macOS Tahoe, Disk Utility, Terminal and Safari all show up. The boot log:

```
OCB: Should boot from 1. OPENCORE (T:4|F:1|G:0|E:1|DEF:0)
OCSB: Direct booting for DMG image
OCABC: MMIO devirt end, saved 2623488 KB
OCABC: Valid slides - 80-255
AAPL: #[EB|MBA:OUT] <"... slide=235">
OCAK: Read kernel version 25.6.0 (250600)
```

So problem 5 was the HFS+ boot method: the DMG boots fine.

**Touchpad in recovery:** the first successful boot used `OC_MINIMAL=1`, which at that point also disabled VoodooI2C, so only the keyboard worked. VoodooI2C was ruled out as the cause of the earlier panic, so the minimal EFI now keeps it (`-vi2c-force-polling`). Until it's confirmed working, a USB mouse or keyboard navigation (Tab, arrow keys, Space/Return) gets you through recovery.

To change only the EFI on an already flashed stick, without rewriting the recovery image:

```bash
OC_MINIMAL=1 make efi
make usb-efi DEV=/dev/sdX
```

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
EXTRA_BOOTARGS="npci=0x3000" make efi && make usb DEV=/dev/sdX
```
