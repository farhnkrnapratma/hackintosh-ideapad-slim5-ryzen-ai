# Compatibility

The status of every component under macOS Tahoe on this laptop.

Legend: ✅ expected to work · ⚠️ unknown or partial · ❌ does not work

| Component | Status | Notes |
| --- | --- | --- |
| CPU (Zen 5, Ryzen AI 5 330) | ⚠️ | AMD_Vanilla covers Tahoe (kernel 25.x). Zen 5 is not in its official list, but another Zen 5 laptop runs Tahoe with it. On this laptop all patches applied cleanly. |
| CPU power management | ⚠️ | No native AMD power management. `DummyPowerManagement` prevents a panic; clocks and battery life will be worse than on Linux. |
| GPU (Radeon 820M) | ❌ | No driver. The firmware framebuffer gives one fixed resolution, no Metal, no brightness control ([GPU and Wi-Fi feasibility](../04-explanation/04-gpu-and-wifi-feasibility.md)). |
| External display (HDMI) | ❌ | Needs a GPU driver. |
| Wi-Fi (Realtek RTL8922AE) | ❌ | No macOS driver exists. Swap the M.2 card for a MediaTek MT7925 (WTLWireless), or use a USB adapter. |
| Bluetooth (Realtek) | ⚠️ untested | `RealtekBTFirmware.kext` (this repository) uploads the firmware; BlueToolFixup lets macOS accept the controller. |
| Ethernet | n/a | None built in. Use a USB adapter (RTL8153 based ones usually work). |
| Audio, speakers and headphones (Conexant SN6140) | ⚠️ untested | SimpleHDA in generic VoodooHDA mode (`-shdavd`). AppleALC has no layout for this codec (`0x14f11f87`). |
| Audio, HDMI | ❌ | Needs the GPU driver. |
| Internal microphones (AMD ACP 7.x PDM) | ⚠️ untested | `AMDACP70Mic.kext` (this repository). Also needs a CoreAudio HAL plugin built on macOS after install. |
| Keyboard | ✅ | VoodooPS2Controller. |
| Touchpad (ELAN06FA, I²C) | ⚠️ | VoodooI2C in polling mode (`-vi2c-force-polling`): AMD GPIO interrupts are not supported. Bring a USB mouse. |
| NVMe drives | ✅ | Both drives should work natively; NVMeFix helps power management. |
| USB | ✅ / ⚠️ | Works without a USB map, but some ports may be missing (15-port limit per controller). |
| Battery status | ⚠️ | SMCBatteryManager is included; the EC may need extra ACPI patches. |
| Sleep | ❌ | The firmware only offers Modern Standby (S0ix); macOS needs S3. Shutdown and restart work. |
| Brightness keys, backlight | ❌ | Needs the GPU driver. |
| Webcam (Chicony USB) | ⚠️ | Generic USB video class cameras often work; untested. |
| SD card reader (O2 Micro) | ❌ | No driver known. |
| NPU (XDNA) | ❌ | Not used by macOS. |
| iCloud, iMessage | ⚠️ | Possible with a valid generated SMBIOS. Leave it until everything else works. |

## Limits of the install method

- **Recovery needs internet.** The USB only carries the recovery environment; macOS downloads during the install.
- **You get Apple's current Tahoe.** Recovery returns whatever Tahoe release Apple serves (Darwin 25.6.0, Tahoe 26.6.x, when this was written). Later updates go through Software Update.
- **Debug build.** OpenCore's DEBUG build with verbose boot is slower but writes logs. Switch to `OC_BUILD=RELEASE` once things work.

## See also

- [Hardware specs](05-hardware-specs.md)
- [Why this laptop is hard](../04-explanation/01-why-this-laptop-is-hard.md)

---

← [Host tools](02-host-tools.md) · [Index](../README.md) · [OpenCore config](04-opencore-config.md) →
