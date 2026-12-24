# Porting drivers

How this repository brings Linux drivers to macOS, what each of its drivers does, and what is left.

## The approach

- **The drivers already exist, just not for macOS.** Linux supports every chip in this laptop with open source drivers that show exactly how to talk to the hardware, so nothing has to be reverse engineered.
- **Firmware blobs are used as they are.** Files like `rtl8922au_fw.bin` run inside the chip; the OS driver only uploads them. They come from [linux-firmware](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git) with a pinned SHA-256 and are never committed.
- **The hard part is the macOS side.** Each driver plugs into Apple's frameworks. Some are public (IOKit, IOUSBHost); others are private (IO80211/Skywalk for Wi-Fi, IOAccelerator/Metal for graphics, CoreAudio for audio), so headers that other projects have already reverse engineered are reused.

Code ported from Linux keeps its license (GPL-2.0-or-later) and its copyright lines; everything else is MIT OR Apache-2.0.

## RealtekBTFirmware: Bluetooth

Source: [`kexts/RealtekBTFirmware`](../../kexts/RealtekBTFirmware).

The Bluetooth controller (USB `0bda:d922`) needs a patch uploaded before it works. On Linux, `btusb` and `btrtl` do that on every boot. The kext does the same:

1. **HCI Read Local Version.** `lmp_subver 0x8922` with `hci_rev 0x000a` means unpatched.
2. **Read the ROM version** and **the security key id** (vendor commands `0xfc6d`, `0xfc61`).
3. **Parse the firmware** (Realtek's v2 epatch format), picking the sections for this ROM version and key id. Ported from Linux's `rtlbt_parse_firmware_v2()`, including a quirk where same-priority sections end up in reverse order.
4. **Upload** in 252-byte fragments (vendor command `0xfc20`), then read the version again to confirm.

`start()` always returns false on purpose, so IOKit offers the device to the normal Bluetooth stack next, which finds a patched controller. macOS still needs BlueToolFixup and two NVRAM keys to accept a non-Apple controller.

The Linux log on this laptop gives the values to match (`cfg_sz 6, total sz 71307`), and the host test produces the same: `patch 71301 bytes + config 6 bytes = 71307` in 283 fragments. The kext links into a ~109 KB `MH_KEXT_BUNDLE` with the same layout as acidanthera's kexts. **Untested on hardware.**

## AMDACP70Mic: microphones

Source: [`kexts/AMDACP70Mic`](../../kexts/AMDACP70Mic).

The internal microphones are PDM mics on the AMD Audio Coprocessor, ACP 7.x (`1022:15e2` rev 0x72). [acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos) (MIT) already handles ACP 6.x: a kext maps BAR0, sets up a DMA ring and copies samples on a 10 ms timer, and a CoreAudio HAL plugin presents them as a 2-channel 48 kHz input. This kext keeps that design and moves it to the ACP 7.x register map from AMD's Linux code (`sound/soc/amd/acp/`, used under its BSD-3-Clause option):

| What | ACP 6.x | ACP 7.x |
| --- | --- | --- |
| Init | none | power on, `ACP_CONTROL=1`, soft reset, `ACP_ZSC_DSP_CTRL=0` |
| DMIC ring window | `0x4000000` | `0x4C00000` |
| DMIC page-table slot | scratch + 0 | scratch + `0x6000` |
| Address translation | group 1 | groups 1, 2, 5 at 4K pages, then `ATU_CTRL=1` |

The kext refuses revisions outside 0x70–0x72, and its 14 host tests pass ([Build the kexts on Linux](../02-guides/06-build-the-kexts-on-linux.md)). After macOS is installed, `kexts/AMDACP70Mic/hal/build-hal-plugin.sh` builds the HAL plugin on the Mac. **Untested on hardware.** If DMA runs but the samples are silent, the SMN clock divider Linux sets in `acp70.c` is the first thing to add.

## Audio: SimpleHDA

The Conexant SN6140 (`0x14f11f87`) has no AppleALC layout, and Tahoe dropped AppleHDA. [SimpleHDA](https://github.com/laobamac/SimpleHDA) restores HDA audio with a generic VoodooHDA backend (`-shdavd`) that needs no layout. It is "all rights reserved" and bundles Apple code, so it is downloaded at build time and never stored here. **Untested on hardware.**

## Roadmap, easiest first

| # | Driver | Linux source | Status |
| --- | --- | --- | --- |
| 1 | Bluetooth firmware (RTL8922A) | `btrtl`, `btusb` | built, in the EFI, untested; unnecessary if the Wi-Fi card is swapped |
| 2 | Microphones (ACP 7.x) | `snd_acp70`, `snd_acp_pdm` | built, in the EFI, untested; needs the HAL plugin |
| 3 | Audio (Conexant over HDA) | `snd_hda_intel` | SimpleHDA in the EFI, untested; fallback VoodooHDA |
| 4 | GPU (Radeon 820M) | `amdgpu` | not started; display first, months of work |
| 5 | Wi-Fi (RTL8922AE) | `rtw89` | not started; swapping the card is far cheaper |
| – | Sleep | – | skipped: the firmware has no S3 |

## Reusable reverse-engineered interfaces

| Project | Interface | License |
| --- | --- | --- |
| [acidanthera/MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) | kernel, IOKit, IOUSBHost headers | APSL-2.0 |
| [OpenIntelWireless/itlwm](https://github.com/OpenIntelWireless/itlwm) | IO80211 headers (`include/Airport/`) | GPL-2.0 |
| [watchthelight-labs/WTLWireless](https://github.com/watchthelight-labs/WTLWireless) | IO80211 ABI headers per Tahoe build | none detected; ask before reusing |
| [CloverHackyColor/VoodooHDA](https://github.com/CloverHackyColor/VoodooHDA) | generic HDA driver | BSD-2-Clause |
| [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos) | RDNA 3.5 GPU stack | MIT / GPL-2.0, PolyForm Noncommercial on some parts |

Prior art for the Bluetooth loader: [gevuz/RTL8761BTFirmware](https://github.com/gevuz/RTL8761BTFirmware), [acidanthera/BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM) and [OpenIntelWireless/IntelBluetoothFirmware](https://github.com/OpenIntelWireless/IntelBluetoothFirmware).

## See also

- [GPU and Wi-Fi feasibility](04-gpu-and-wifi-feasibility.md)

---

← [How the boot was fixed](02-how-the-boot-was-fixed.md) · [Index](../README.md) · [GPU and Wi-Fi feasibility](04-gpu-and-wifi-feasibility.md) →
