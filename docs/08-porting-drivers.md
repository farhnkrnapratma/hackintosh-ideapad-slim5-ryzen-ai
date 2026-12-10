# 8. Porting drivers

[← Previous: OpenCore config](07-opencore-config.md) · [Index](../README.md) · [Next: Downloading the recovery image →](09-downloading-recovery.md)

Several parts of this laptop have no macOS driver at all (see [Compatibility and limitations](04-compatibility-and-limitations.md)). This chapter is about writing those drivers ourselves.

## The approach

**The drivers already exist, just not for macOS.** Linux supports every chip in this laptop, and its drivers are open source. They show exactly how to talk to the hardware, so there's no need to reverse engineer the chips.

**Firmware blobs are used as-is.** Files like `rtl8922au_fw.bin` are programs that run *inside* the chip. The OS driver only uploads them. We take them from [linux-firmware](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git) with a pinned SHA-256 and embed them unchanged.

**The hard part is the macOS side.** Each driver has to plug into Apple's frameworks. Some of those are public (IOKit, IOUSBHost). Others are private and undocumented: IO80211/Skywalk for Wi-Fi, IOAccelerator/Metal for graphics, and the AppleHDA/CoreAudio plumbing for audio. For those, we reuse headers that other projects have already reverse engineered (see the table below) instead of starting from scratch.

## Licensing

- Code ported from Linux stays under its original license, **GPL-2.0-or-later**, with the original copyright lines kept.
- Everything else in this repo (docs, scripts, build files) is **MIT OR Apache-2.0**.
- Every file carries an SPDX header, or is covered by `REUSE.toml`. `reuse lint` checks this.
- Firmware blobs aren't committed. They're downloaded at build time and shipped inside the kext with their license (`LICENCE.rtlwifi_firmware.txt`).

## Building kexts on Linux

There's no Xcode, so the kexts are cross-built:

| Step | Tool |
|---|---|
| Compile | `clang -target x86_64-apple-macos12.0 -mkernel -fapple-kext -fno-rtti -fno-exceptions` |
| Kernel/IOKit headers | [acidanthera/MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) |
| Start/stop glue | `c_start.c` / `c_stop.c` from MacKernelSDK's `Library/kmod`. The `cplus_*` variants are i386-only. |
| Link | `ld64` from [tpoechtrager/cctools-port](https://github.com/tpoechtrager/cctools-port). `ld64.lld` has no `-kext` option. |

One gotcha: upstream LLVM always registers C++ static destructors on Mach-O through `__cxa_atexit` (Apple's clang uses `__mod_term_func` for kexts instead), and no compiler flag turns that off. The kernel doesn't export `__cxa_atexit`, so the kext would fail to load. The kext ships its own tiny `__cxa_atexit` ([`src/cxa_atexit.c`](../kexts/RealtekBTFirmware/src/cxa_atexit.c)) that records the destructors and runs them from `_antimain` when the kext stops.

Host packages for all of this are listed in [Host requirements](02-host-requirements.md).

## Driver 1: RealtekBTFirmware (Bluetooth)

Source: [`kexts/RealtekBTFirmware`](../kexts/RealtekBTFirmware).

### What it does

The Bluetooth controller (USB `0bda:d922`) boots from ROM code that isn't usable until a patch is uploaded. On Linux, `btusb` + `btrtl` do this on every boot. The kext does the same on macOS:

1. **HCI Read Local Version** (`0x1001`). `hci_rev 0x000a` / `lmp_subver 0x8922` means the chip is unpatched.
2. **Read ROM version** (vendor command `0xfc6d`).
3. **Read the security key id** (vendor register read `0xfc61` with `RTL_SEC_PROJ`).
4. **Parse the firmware.** The file uses Realtek's v2 epatch format (signature `RTBTCore`). The parser picks the sections that match this chip's ROM version and key id. It's ported from Linux's `rtlbt_parse_firmware_v2()`, including a quirk where sections with the same priority end up in reverse file order.
5. **Append the config file** (6 bytes) when the key id is 0, as Linux does.
6. **Upload** in 252-byte fragments with vendor command `0xfc20`.
7. **Read Local Version again** to confirm the patch is running.

HCI commands go out as USB class requests on the control endpoint. Events come back on interface 0's interrupt endpoint.

`start()` always returns false on purpose. IOKit then offers the device to the next matching driver, which is the normal Bluetooth stack, and that one finds a controller that's already patched.

macOS still has to accept a non-Apple controller. That needs **BlueToolFixup** (from acidanthera's BrcmPatchRAM) and two NVRAM keys, `bluetoothExternalDongleFailed` and `bluetoothInternalControllerInfo`.

### Ground truth from Linux

The Linux kernel log on this laptop gives the values to check against:

```
RTL: examining hci_ver=0c hci_rev=000a lmp_ver=0c lmp_subver=8922
RTL: rom_version status=0 version=1
RTL: btrtl_initialize: key id 0
RTL: cfg_sz 6, total sz 71307
RTL: fw version 0x41c0c905
```

### Host test

`make -C kexts/RealtekBTFirmware test` runs the ported parser on Linux against the real firmware:

```
patch 71301 bytes + config 6 bytes = 71307
283 fragments, last index 0x9c, last param len 244
all tests passed
```

That's byte-for-byte the same size Linux uploads, split the same way.

### Status

- ✅ Parser ported and tested on the host.
- ✅ Kext sources compile to Mach-O x86_64 objects. Only kernel symbols are left undefined.
- ✅ Links with ld64 from cctools-port into a ~109 KB `MH_KEXT_BUNDLE` (flags `NOUNDEFS DYLDLINK TWOLEVEL`, three segments, `LC_SYMTAB`/`LC_DYSYMTAB`/`LC_UUID`, external relocations for kernel symbols). Compared with `llvm-objdump`, that's the same layout as acidanthera's Lilu and VirtualSMC built with Apple's toolchain.
- ✅ Included in the EFI (with BlueToolFixup and the NVRAM keys) and written to the USB.
- ⏳ Untested on hardware until macOS boots on this laptop.

### Prior art

- [gevuz/RTL8761BTFirmware](https://github.com/gevuz/RTL8761BTFirmware) (GPL-2.0): loader for RTL8761B USB dongles. Its IOUSBHost flow was the reference for ours. v1 epatch only.
- [Yangcheng811/RealtekBluetoothFirmware-RTL8821C](https://github.com/Yangcheng811/RealtekBluetoothFirmware-RTL8821C) (GPL-2.0): RTL8821C, v1 epatch only.
- [acidanthera/BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM) (GPL-2.0): the original firmware-uploader pattern, and BlueToolFixup.
- [OpenIntelWireless/IntelBluetoothFirmware](https://github.com/OpenIntelWireless/IntelBluetoothFirmware) (GPL-3.0): the same idea for Intel.

## Reverse-engineered Apple interfaces we can reuse

| Project | Interface | License | Notes |
|---|---|---|---|
| [acidanthera/MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) | Kernel, IOKit, IOUSBHost headers for many XNU versions | APSL-2.0 (Apple's headers) | Used now for the Bluetooth kext. |
| [OpenIntelWireless/itlwm](https://github.com/OpenIntelWireless/itlwm) | `include/Airport/`: IO80211Controller, IO80211SkywalkInterface, IOSkywalkEthernetInterface, Apple80211 | GPL-2.0 | Reverse-engineered IO80211Family headers. The base for any native Wi-Fi driver. Last pushed July 2024, so check them against Tahoe. |
| [watchthelight-labs/WTLWireless](https://github.com/watchthelight-labs/WTLWireless) | `abi/` headers per macOS build (24H32, 25G241, 25G332, 25G416): IO80211Controller, IO80211SkywalkInterface, IO80211InfraInterface | No SPDX license detected by GitHub | Newer IO80211 ABI for Tahoe builds. Ask the author before reusing. |
| [laobamac/SimpleHDA](https://github.com/laobamac/SimpleHDA) | Restores AppleHDA on Tahoe through OpenCore + Lilu, with a generic VoodooHDA backend (`-shdavd`) | All rights reserved. Bundles Apple's AppleHDA binaries. | **In use**, generic mode. Fetched from its GitHub release at build time, not redistributed here. |
| [CloverHackyColor/VoodooHDA](https://github.com/CloverHackyColor/VoodooHDA) | Generic HDA audio driver | BSD-2-Clause | Open alternative for the Conexant codec. |
| [chris1111/VoodooHDA-Tahoe](https://github.com/chris1111/VoodooHDA-Tahoe) | VoodooHDA packaged for Tahoe | MIT | |
| [Game-5040/acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos) | AMD ACP PDM microphone driver + CoreAudio HAL plug-in | MIT | Written for ACP rev 0x62. |
| [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos) | RDNA 3.5 GPU stack (IOAccelerator/Metal side) | Multi-license, PolyForm Noncommercial on some parts | Noncommercial parts can't be relicensed. Keep any port of those parts separate. |
| [acidanthera/AppleALC](https://github.com/acidanthera/AppleALC) | HDA codec layouts | BSD-3-Clause | Codec pin data only. AppleALC itself is broken on Tahoe. |

## Microphones: AMDACP70Mic

The internal microphones are digital (PDM) mics wired to the AMD Audio Coprocessor. On this laptop it's ACP 7.x (`1022:15e2` rev 0x72); Linux drives it with `snd_acp70` and `snd_acp_pdm`.

[Game-5040/acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos) (MIT) already does this on an HP with ACP 6.x (rev 0x62): a kext maps BAR0, sets up a DMA ring and copies samples on a 10 ms timer, and a userspace CoreAudio HAL plugin presents them as a 2-channel 48 kHz input. [`kexts/AMDACP70Mic`](../kexts/AMDACP70Mic) keeps that design and moves it to ACP 7.x, using AMD's Linux ACP code, which is dual-licensed `GPL-2.0-only OR BSD-3-Clause` (we use the BSD side):

| What | ACP 6.x port | ACP 7.x (Linux `sound/soc/amd/acp/`) |
|---|---|---|
| Init | none | power on, `ACP_CONTROL=1`, soft reset, `ACP_ZSC_DSP_CTRL`=0 (`acp-legacy-common.c`) |
| DMIC ring window | `0x4000000` | `0x4C00000` (`amd.h`, `acp-pdm.c`) |
| DMIC page-table slot | scratch + 0 | scratch + `0x6000` (`acp-platform.c`) |
| Address translation | group 1 only | groups 1, 2, 5 at 4K pages, then `ATU_CTRL=1` |
| PDM/WOV registers, interrupts | `0x2C04`-`0x2C68`, `0x1A00`… | unchanged |

Status: builds and links as a `KEXTBUNDLE`, 14 host tests pass (including a check that the `0x6000` slot matches the `0x4C00000` window), and it is in the EFI. The kext matches the PCI ID and refuses revisions outside 0x70-0x72. Not tested on hardware. After macOS is installed, run `kexts/AMDACP70Mic/hal/build-hal-plugin.sh` on the Mac to build and install the HAL plugin (it needs the macOS SDK). If DMA runs but the samples are silent, the SMN clock divider Linux sets in `acp70.c` is the first thing to add.

## Roadmap, easiest first

| # | Driver | Linux source | Starting point | Notes |
|---|---|---|---|---|
| 1 | Bluetooth firmware (RTL8922A) | `btrtl`, `btusb` | written here | **Built, in the EFI, untested.** Unnecessary if the Wi-Fi/BT card is swapped. |
| 2 | Microphones (AMD ACP 7.x PDM, `1022:15e2` rev 0x72) | `snd_acp_pci` + `snd_acp70` + `snd_acp_pdm` | acp6x-pdm-macos (MIT) + AMD's dual-licensed Linux ACP code | **Built (`AMDACP70Mic.kext`), in the EFI, untested.** Needs the HAL plugin built on macOS after install. See below. |
| 3 | Audio (Conexant SN6140 over HDA) | `snd_hda_intel` + Conexant codec | SimpleHDA generic mode (`-shdavd`) | **In the EFI, untested.** No AppleALC layout for codec `0x14f11f87`. Fallbacks: VoodooHDA, or a new AudioDriverKit driver. |
| 4 | GPU (Radeon 820M, GC 11.5.3, MP1 14.0.5) | `amdgpu` | krackan-radeon-macos (targets GC 11.5.2) | Get display and backlight working before Metal. Months of work. |
| 5 | Wi-Fi (RTL8922AE) | `rtw89` | itlwm / WTLWireless IO80211 headers | Biggest job. Swapping in a MediaTek MT7925 (WTLWireless) is far cheaper. See [GPU and Wi-Fi feasibility](14-gpu-and-wifi-feasibility.md). |
| – | Sleep | – | – | **Skipped.** The firmware only offers Modern Standby, and macOS needs S3. No driver can fix that. |

The GPU and mic IP versions come from the running Linux system (`/sys/class/drm/card*/device/ip_discovery`) and `lspci -nn`.
