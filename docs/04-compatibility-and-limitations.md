# 4. Compatibility and limitations

[← Previous: Hardware specs](03-hardware-specs.md) · [Index](../README.md) · [Next: Community projects →](05-community-projects.md)

Short version: this laptop is a poor hackintosh candidate. It might boot macOS, but several basic parts of a laptop will not work. Read this page before spending a weekend on it.

## Why it's hard

- **AMD laptops are not supported by the Dortania guide.** Its CPU section says plainly: AMD "Laptop CPUs are not supported". Desktop Ryzen works through the AMD_Vanilla kernel patches. On laptops you are on your own.
- **Every driver has to come from the community.** Apple never shipped an AMD CPU or an AMD integrated GPU in a Mac.
- **Tahoe is the end of the road.** According to hackintosh.com, macOS 26 is the last version that supports any Intel Mac, and therefore the last one a hackintosh can run. macOS 27 is Apple Silicon only. Security updates for 26 should still install.
- **Tahoe removed things hackintoshes relied on.** AppleHDA is gone, so AppleALC-based audio is broken. Broadcom Wi-Fi was already removed in Sonoma. WhateverGreen has AMD connector patching issues.

## Component status

Legend: ✅ expected to work · ⚠️ unknown or partial · ❌ does not work

| Component | Status | Notes |
|---|---|---|
| CPU (Zen 5, Ryzen AI 5 330) | ⚠️ | AMD_Vanilla covers Tahoe (kernel 25.x). Zen 5 isn't in its official list, but another Zen 5 laptop runs Tahoe with it (see [Community projects](05-community-projects.md)). In our first boot, all patches applied cleanly. |
| CPU power management | ⚠️ | No native AMD power management. `DummyPowerManagement` keeps macOS from panicking, but clocks and battery life will be worse than on Linux. |
| GPU (Radeon 820M) | ❌ no acceleration | No driver. macOS falls back to the firmware framebuffer: one fixed resolution, no Metal, slow UI, no brightness control. There's an early RDNA 3.5 driver project for Strix Point and a Krackan fork, but neither lists this GPU (`1002:1902`). |
| External display (HDMI) | ❌ | Needs a GPU driver. |
| Wi-Fi (Realtek RTL8922AE) | ❌ | **No macOS driver exists** for Realtek Wi-Fi 7 PCIe cards. The only drivers out there are for Linux (`rtw89`). Options: swap the M.2 card for a MediaTek MT7925 (supported on Tahoe by the community WTLWireless kext, which also gives Bluetooth), or use a USB Wi-Fi/Ethernet adapter. Intel cards with AirportItlwm are another option, but its official releases stop at Sonoma 14.4. See [GPU and Wi-Fi feasibility](14-gpu-and-wifi-feasibility.md). |
| Bluetooth (Realtek) | ❌ | Same story as Wi-Fi. A card swap to MediaTek or Intel fixes both. |
| Ethernet | n/a | None built in. Use a USB adapter (RTL8153 based ones are usually plug and play). |
| Audio, speakers and headphones (Conexant SN6140) | ⚠️ untested | Tahoe dropped AppleHDA, and AppleALC has no layout for this codec (`0x14f11f87`). The EFI now carries SimpleHDA in its generic VoodooHDA mode (`-shdavd`), which needs no layout. Expect it to work at best with lower quality than native AppleHDA. |
| Audio, HDMI | ❌ | Needs the GPU driver. |
| Internal microphones (AMD ACP 7.x PDM) | ⚠️ untested | Our own `AMDACP70Mic.kext` (ported from acp6x-pdm-macos to the ACP 7.x register map in Linux `sound/soc/amd/acp`) is in the EFI. It also needs a CoreAudio HAL plugin that can only be built on macOS, after install (`kexts/AMDACP70Mic/hal/build-hal-plugin.sh`). |
| Keyboard | ✅ | VoodooPS2Controller. |
| Touchpad (ELAN06FA, I²C) | ⚠️ | VoodooI2C + VoodooI2CHID in polling mode (`-vi2c-force-polling`), because GPIO interrupts on AMD aren't supported. Expect it to work but feel a bit laggy. Bring a USB mouse for the install. |
| NVMe drives | ✅ | Both SSDs should work natively. NVMeFix helps with power management. The WD SN5000S is DRAM-less, which is fine. |
| USB | ✅ / ⚠️ | Works without a USB map, but some ports may be missing (15-port limit per controller). A proper map can be made after install. |
| Battery status | ⚠️ | SMCBatteryManager is included. The EC on this laptop may need extra ACPI patches before the percentage shows up correctly. |
| Sleep | ❌ | The firmware only offers Modern Standby (S0ix). macOS needs classic S3 sleep. Shutdown and restart should still work. |
| Brightness keys / backlight | ❌ | Needs the GPU driver. |
| Webcam (Chicony USB) | ⚠️ | Generic USB video class cameras often work, untested. |
| SD card reader (O2 Micro) | ❌ | No driver known. |
| NPU (XDNA) | ❌ | Not a thing on macOS. |
| iCloud / iMessage | ⚠️ | Possible with a valid generated SMBIOS. Don't bother until everything else works. |

## Limits of the install method

- **The recovery needs internet.** The USB only carries the recovery environment (about 1 GB). macOS itself downloads during installation, which is why a USB Ethernet adapter is listed as required.
- **"26.6.2" can't be picked exactly.** Apple's recovery server hands out whatever its current Tahoe release is. When this was written, that was Darwin 25.6.0 (Tahoe 26.6.x). Updating later goes through Software Update.
- **The DMG can't be booted directly on this laptop.** See [Building the USB](10-building-the-usb.md) for why the USB carries a raw HFS+ partition instead.
- **Debug build.** The USB uses OpenCore's DEBUG build with verbose boot, which is slower but writes logs. Switch to `OC_BUILD=RELEASE` once things work.

## Realistic alternatives

If you just need macOS on this hardware:

1. **A macOS VM under Linux (QEMU/KVM, e.g. OSX-KVM).** AMD-V works, the install is far easier, and you get networking for free. Still no GPU acceleration, and 12 GB of usable RAM is tight.
2. **A different machine.** An Intel 8th to 10th gen desktop with an AMD RX 5000/6000 card is still the smoothest Tahoe hackintosh.
3. **A used Apple Silicon Mac.** The only option for macOS 27 and later.
