# GPU and Wi-Fi feasibility

The GPU and the Wi-Fi card are the two hardest drivers on this laptop. This page records what was measured on the machine and found in the source trees, so the "can we port it?" question has numbers behind it. Everything here was checked on December 10, 2026. Anything not verified is marked.

## Short answer

| | GPU (Radeon 820M) | Wi-Fi (RTL8922AE) |
|---|---|---|
| Closest existing work | [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos), a fork of [Shrewdzl/strix-point-radeon-macos](https://github.com/Shrewdzl/strix-point-radeon-macos) | none for Realtek. [WTLWireless](https://github.com/watchthelight-labs/WTLWireless) is the model (Linux mt76 ported to Tahoe) |
| How far this chip is from it | close. Same register bases, same GC register map, DCN 3.6 vs 3.5 is 99% the same at register level | far. A full Linux driver of ~60k relevant lines plus Apple's private 802.11 stack |
| Linux source license | MIT (amdgpu) | GPL-2.0 OR BSD-3-Clause (rtw89) |
| Realistic first milestone | display-only: native resolution + backlight | none soon. Swap the M.2 card instead |
| Effort, honestly | weeks for display-only once macOS boots, months for acceleration | many months for one person, with a high chance of stalling |

## A. GPU: Radeon 820M

### What this GPU is

Read from `/sys/class/drm/card*/device/ip_discovery/die/0/*/0/` on this laptop:

| IP block | Version | Linux driver part |
|---|---|---|
| GC (graphics) | **11.5.3** | `gfx_v11_0.c`, `imu_v11_0.c`, `mes_v11_0.c` |
| DMU (display, DCN) | **3.6.0** | `display/dc/resource/dcn36` |
| MP0 (PSP, security) | 14.0.5 | `psp_v14_0.c` |
| MP1 (SMU, power) | 14.0.5 | `swsmu/smu14/smu_v14_0_0_ppt.c` |
| SDMA0 | 6.1.3 | `sdma_v6_0.c` |
| MMHUB | 3.3.2 | `mmhub_v3_3.c` |
| ATHUB | 3.3.0 | |
| HDP / OSSSYS | 6.1.0 / 6.1.0 | |
| NBIF | 7.11.2 | |
| UVD (VCN video) | 4.0.5 | `vcn_v4_0_5.c` |
| SMUIO / THM / FUSE | 14.0.0 | |
| UMC (memory) | 11.6.1 | |
| DF | 4.18.0 | |
| ACP (audio) | 7.0.0 | not GPU, listed for completeness |

PCI ID `1002:1902`, revision `0xc6`. Firmware versions reported by `/sys/class/drm/card*/device/fw_version/`: IMU `0x0b342500`, RLC `0x1154050a`, ME `0x21`, PFP `0x35`, MEC `0x24`, MES `0x92`, SDMA `0x0b`, SMC `0x0b651100`, DMCUB `0x09005300`, VCN `0x09118022`.

The blobs that match these IPs in `/lib/firmware/amdgpu` (all present on this machine): `gc_11_5_3_{imu,me,mec,mes1,mes_2,pfp,rlc}.bin`, `dcn_3_6_dmcub.bin`, `psp_14_0_5_{ta,toc}.bin`, `sdma_6_1_3.bin`, `vcn_4_0_5.bin`. Which exact files amdgpu loaded at boot could not be read without root (dmesg). This list follows amdgpu's IP-version naming.

### How Linux treats 11.5.3 compared with 11.5.2 (Krackan 1)

Checked in torvalds/linux master:

- `amdgpu/gfx_v11_0.c`: 11.5.3 shares every `case` with 11.5.2 (8 matches each). The only difference is the minimum ME/PFP/MEC firmware versions for the cleaner shader: ≥7/8/8 instead of ≥12/15/15.
- `amdgpu/soc21.c`: separate `case`, same kind of clock/power gating flags, `external_rev_id = rev_id + 0x50` (11.5.2 uses `+ 0x40`).
- `amdgpu/amdgpu_discovery.c`: 11.5.3 is in the same lists as 11.5.2 and is `AMDGPU_FAMILY_GC_11_5_0`. PSP 14.0.5 uses `psp_v14_0`, SMU 14.0.5 uses `smu_v14_0` with the `SMU_V14_0_0` driver interface (same as 14.0.0/14.0.4).
- `include/asic_reg/gc` only has `gc_11_5_0_offset.h`. All GC 11.5.x parts share one register map.
- `amdgpu/mmhub_v3_3.c`: MMHUB 3.3.2 goes down the same path as 3.3.0.

In short, Linux treats this chip as a Krackan/Strix sibling with different firmware files, not as a new design.

### How it lines up with the existing macOS work

Both repos were downloaded and compared:

- `krackan-radeon-macos` is the Strix Point tree plus one new chip entry in [`common/include/rdna3_chip.h`](https://github.com/m7hta/krackan-radeon-macos/blob/main/common/include/rdna3_chip.h). That entry is GC 11.5.2, PCI `1002:1114`, PSP 14.0.4, SMU 14.0.3, SDMA 6.1.2, DCN 3.5.x, marked `verified_on_hardware = 0`. The kexts match on `IOPCIMatch` `0x19001002 0x150E1002 0x11141002` in `kernel/{PhxBringup,StrixAMDFB,PhxAccel}/Info.plist`. `0x1902` appears nowhere.
- The **IP base addresses** in that Krackan entry (GC `0x1260 0xA000 0x2402C00 0x3C02C000`, MMHUB `0x13200 0x1A000 0x2408800 0x3C088000`, OSSSYS `0x10A0 0x240A000 0x3C0A0000`) are **exactly the values this laptop reports** in `ip_discovery/.../base_addr`.
- Display registers: Linux's `dcn_3_5_0_offset.h` has 12,997 register defines and `dcn_3_6_0_offset.h` has 13,214. 12,888 of them have the same name and offset in both, which is 99.2% of the 3.5 set. Spot checks of what the framebuffer kext uses (`OTG0_OTG_CONTROL 0x1b43`, `OTG0_OTG_V_TOTAL 0x1b2f`, `OTG0_OTG_STATUS_POSITION 0x1b4a`, `DMCUB_CNTL 0x1f6`) are unchanged.
- Size: the kernel side is ~15.8k lines (`PhxBringup.cpp` alone is 9.4k), and the userspace side (Metal shim, Mesa patches, video) is ~69k lines.

### Licenses of the GPU stack

From [the repo's LICENSE](https://github.com/m7hta/krackan-radeon-macos/blob/main/LICENSE), verified:

| Part | License |
|---|---|
| `kernel/PhxBringup`, `kernel/StrixAMDFB`, `common/`, most tools | MIT or GPL-2.0-only |
| `kernel/PhxAccel`, `userspace/NVMTLDriver` (from NullMoth) | **PolyForm Noncommercial 1.0.0** |
| `userspace/mesa-patches` | MIT |
| Linux amdgpu headers | MIT |

The display and bring-up parts can be used in this repo (MIT). The acceleration parts are noncommercial-only and would have to be fetched at build time, the same way SimpleHDA is.

### Plan

1. **Display only.** Add a `1002:1902` entry to `rdna3_chip.h`: GC 11.5.3, `gc_11_5_3` firmware prefix, `psp_14_0_5_toc.bin`, `sdma_6_1_3.bin`, MMHUB 3.3.2 (same code path as 3.3.0), the IP bases above. Add `0x19021002` to the Info.plist matches. Then audit the ~100 DCN registers that differ between 3.5 and 3.6 against what `StrixAMDFB` touches. Goal: native 1920×1200, working brightness, no acceleration. This laptop's panel is an IPS with PWM backlight; the reference laptop has an OLED with AUX backlight, so the PWM backend path needs testing.
2. **Power and clocks.** SMU 14.0.5 talks the same driver interface as 14.0.0 in Linux. Mostly a matter of checking `PhxBringup`'s SMU message table against `smu_v14_0_0_ppt.c`.
3. **Acceleration.** Metal through the Strix project's Mesa RADV + NVMTL translation layer. This needs MES/IMU firmware loading for 11.5.3 to work. It is also where the noncommercial license applies, and where the original project has only one verified machine.

**Effort.** Step 1 is a few weeks of work, but only once macOS boots on this laptop, because every attempt is a reboot and a log read. Steps 2–3 are months, and they depend on the upstream project staying alive. Until step 1 works, the laptop runs on the firmware framebuffer: one resolution, no brightness control.

## B. Wi-Fi: Realtek RTL8922AE

### Size of the Linux driver

[`drivers/net/wireless/realtek/rtw89`](https://github.com/torvalds/linux/tree/master/drivers/net/wireless/realtek/rtw89) in torvalds/linux master has 107 files, 315k lines in total. Most of that is register tables for older chips (`rtw8852c_table.c` alone is 57k lines). The RTL8922A doesn't have a table file: its BB/RF/TX-power tables ship inside the firmware file as "elements" (`RTW89_FW_ELEMENT_ID_BB_REG`, `RADIO_A..D`, `TXPWR_*` in `fw.h`).

What a port for this card would actually need:

| Part | Files | Lines |
|---|---|---|
| Chip code | `rtw8922a.c`, `rtw8922a_rfk.c`, `rtw8922ae.c`, `rtw8922a.h` | ~4k |
| Firmware loading and H2C/C2H commands | `fw.c` | 13.6k |
| MAC layer, gen 1 + "BE" (Wi-Fi 7) | `mac.c`, `mac_be.c` | 10.9k |
| PHY/RF | `phy.c`, `phy_be.c` | 11.2k |
| PCIe DMA rings | `pci.c`, `pci_be.c` | 5.9k |
| Core (TX/RX, rates, scan glue) | `core.c` | 7.7k |
| Bluetooth coexistence | `coex.c` | 14.5k |
| mac80211 glue (to be replaced, not ported) | `mac80211.c` | 2.1k |

That is roughly 60–70k lines before efuse, regulatory, power save and channel context code. Source license: `GPL-2.0 OR BSD-3-Clause` on every file, so a port could stay permissive.

### What replaces mac80211 on macOS

Linux's mac80211 handles scanning, joining, WPA and frame conversion. macOS has nothing public for this. The options, verified:

- **[OpenIntelWireless/itlwm](https://github.com/OpenIntelWireless/itlwm)** (GPL-2.0) ported OpenBSD's `net80211` into the kext and ships reverse-engineered Apple headers in `include/Airport/` (IO80211Controller, IO80211SkywalkInterface, IOSkywalkEthernetInterface, apple80211_ioctl.h …). Its newest release is v2.3.0 (2024-06-09), and the AirportItlwm builds stop at **Sonoma 14.4**. There is no Sequoia or Tahoe build, so these headers are not proven on Tahoe.
- **[watchthelight-labs/WTLWireless](https://github.com/watchthelight-labs/WTLWireless)** (ISC, ported from Linux mt76) is the only current example of a Linux Wi-Fi driver brought to Tahoe with macOS's own Wi-Fi menu. Its `abi/` folder has headers **per macOS build**: `24H32` (Sequoia 15.8.1), `25G241`, `25G332` (Tahoe 26.7.1/26.7.2) and `25G416` (26.7.3 beta). The native-menu part only loads on those builds. On any other build the driver falls back to showing up as an Ethernet port.
- **BSD counterparts:** FreeBSD carries rtw89 as-is under LinuxKPI in [`sys/contrib/dev/rtw89`](https://github.com/freebsd/freebsd-src/tree/main/sys/contrib/dev/rtw89), including `rtw8922a.c`. It doesn't replace mac80211; it emulates it. OpenBSD has `rtwn` and `rtw` for older Realtek chips, but no rtw89.

### Plan, if someone really wants it

1. **Ethernet-style bring-up:** PCIe, DMA rings, firmware download with element parsing, MAC/BB/RF init, then scan and join an open network through a small net80211 (itlwm's OpenBSD port) instead of mac80211. macOS sees an Ethernet port. This is how WTLWireless and itlwm both started.
2. **WPA2:** keys to the hardware, EAPOL through net80211.
3. **Native Wi-Fi menu:** IO80211/Skywalk with build-specific ABI headers in the style of WTLWireless. These break with every macOS point release.
4. Coexistence with the Bluetooth side of the same chip.

**Effort.** Step 1 alone is months for one experienced person. WTLWireless lists a long change log for a single chip family. Nothing in this repo can test it until macOS boots, and the Realtek BE MAC has no prior macOS port to learn from.

### The pragmatic alternative: swap the M.2 card

The Wi-Fi card is a removable M.2 2230 module (unverified on this exact model; check the service manual before buying).

| Card | macOS driver | Tahoe status (verified from the repos) |
|---|---|---|
| MediaTek **MT7925** (also AMD RZ717) | WTLWireless (ISC) | Wi-Fi + native menu on 26.7.1–26.7.3, Bluetooth included. Several Ryzen laptops report it working |
| MediaTek MT7922 / RZ616, MT7921 | **not** WTLWireless (its README says "not supported"); SimpleMtkWlan / AirportMtkWlan forks instead | Ethernet-style or experimental menu; Tahoe only claimed by the Arxusion fork (not verified) |
| Intel AX210 | itlwm / AirportItlwm | Official AirportItlwm releases stop at Sonoma 14.4; on Tahoe only the Ethernet-style `itlwm` + HeliPort route remains (not verified on 26) |

The MT7925 is the clear pick today: it is the only one with a maintained Tahoe driver for both Wi-Fi and Bluetooth, and it makes this repo's Realtek Bluetooth loader unnecessary.

## Sources checked

- This laptop: `/sys/class/drm/card1/device/ip_discovery`, `fw_version/`, `/lib/firmware/amdgpu`
- Linux master: `drivers/gpu/drm/amd/amdgpu/{gfx_v11_0,soc21,amdgpu_discovery,mmhub_v3_3}.c`, `pm/swsmu/smu14/smu_v14_0_0_ppt.c`, `display/amdgpu_dm/amdgpu_dm.c`, `include/asic_reg/{gc,dcn,mmhub,mp}`, `drivers/net/wireless/realtek/rtw89/`
- [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos) and [Shrewdzl/strix-point-radeon-macos](https://github.com/Shrewdzl/strix-point-radeon-macos), full trees
- [OpenIntelWireless/itlwm releases](https://github.com/OpenIntelWireless/itlwm/releases), [WTLWireless README and LICENSE](https://github.com/watchthelight-labs/WTLWireless), [FreeBSD rtw89](https://github.com/freebsd/freebsd-src/tree/main/sys/contrib/dev/rtw89)

Not verified: which firmware files amdgpu actually loaded at boot (needs root), whether the itlwm `Airport` headers still match Tahoe, Tahoe support in MT7922/AX210 community drivers, and whether this laptop's Wi-Fi card is socketed rather than soldered.

## See also

- [Porting drivers](03-porting-drivers.md)

---

← [Porting drivers](03-porting-drivers.md) · [Index](../README.md) · [Status and next steps](05-status-and-next-steps.md) →
