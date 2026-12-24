# Why this laptop is hard

Why a Zen 5 AMD laptop is a poor hackintosh candidate, and what the alternatives are.

## Nobody supports it

- **The Dortania guide does not cover AMD laptops.** Its CPU section says plainly that laptop CPUs are not supported. Desktop Ryzen works through the AMD_Vanilla kernel patches; on laptops you are on your own.
- **Every driver comes from the community.** Apple never shipped an AMD CPU or an AMD integrated GPU in a Mac, so there is no Apple driver to fall back on for the graphics, the power management or the audio coprocessor.

## Tahoe is the end of the road

- **macOS 26 is the last version for Intel Macs**, and so the last one a hackintosh can run; macOS 27 is Apple Silicon only. Security updates for 26 should still install.
- **Tahoe removed things hackintoshes relied on.** AppleHDA is gone, so AppleALC-based audio is broken. Broadcom Wi-Fi was already removed in Sonoma. WhateverGreen has AMD connector patching problems.

## This laptop's parts

- **GPU:** the Radeon 820M is RDNA 3.5. The only macOS work for that family targets sibling chips and is days or weeks old ([GPU and Wi-Fi feasibility](04-gpu-and-wifi-feasibility.md)).
- **Wi-Fi:** no macOS driver exists for any Realtek Wi-Fi 7 card. Porting the Linux driver is many months of work.
- **Sleep:** the firmware only offers Modern Standby (S0ix). macOS needs classic S3, and no driver can add it.
- **Firmware memory map:** the firmware marks large MMIO windows as runtime memory, which stopped Apple's boot loader until this repository added a UEFI driver ([How the boot was fixed](02-how-the-boot-was-fixed.md)).

## Realistic alternatives

If you just need macOS on this hardware:

1. **A macOS VM under Linux** (QEMU/KVM, for example OSX-KVM). AMD-V works, the install is far easier, and networking works. There is still no GPU acceleration, and 12 GB of usable RAM is tight.
2. **A different machine.** An Intel 8th to 10th gen desktop with an AMD RX 5000/6000 card is still the smoothest Tahoe hackintosh.
3. **A used Apple Silicon Mac.** The only option for macOS 27 and later.

## See also

- [Compatibility](../03-reference/03-compatibility.md)

---

← [References](../03-reference/08-references.md) · [Index](../README.md) · [How the boot was fixed](02-how-the-boot-was-fixed.md) →
