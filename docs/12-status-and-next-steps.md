# 12. Status and next steps

[← Previous: Booting and troubleshooting](11-booting-and-troubleshooting.md) · [Index](../README.md) · [Next: References →](13-references.md)

## Where things stand (December 10, 2026)

| Step | Result |
|---|---|
| Hardware review against hackintosh.com / Dortania | Done. Officially unsupported (AMD laptop, AMD iGPU, Realtek Wi-Fi). |
| Community research | Done. A Zen 5 laptop runs Tahoe elsewhere, and an RDNA 3.5 driver exists for a sibling GPU. |
| ACPI analysis and SSDTs | Done (EC/USBX, CPUR) |
| `config.plist` | Generated, passes `ocvalidate` with no issues |
| Recovery download | Done, verified against the chunklist |
| First USB (DMG layout) | Boots into OpenCore. Kernel loads and is patched, then `boot.efi` fails with STOP 0x16. |
| Second USB (HFS+ partition layout) | Written and verified byte for byte. **Not boot-tested yet.** |
| Build system | Root `Makefile`: `make image` builds everything, `make usb DEV=...` writes it. `make check` passes (parser test, REUSE, ocvalidate). |
| Kext toolchain on Linux | Working: MacKernelSDK + apple-libdispatch + ld64 from cctools-port, needs only `cmake` from the distro. |
| Bluetooth (RealtekBTFirmware) | Built and linked as a proper kext, in the EFI with BlueToolFixup. Untested on hardware. |
| Audio (SimpleHDA, generic mode) | In the EFI (downloaded at build time). Untested on hardware. |
| Microphones (AMDACP70Mic) | Ported to ACP 7.x, built and linked, in the EFI. Needs the HAL plugin built on macOS. Untested on hardware. |
| GPU, Wi-Fi | Not ported. See [GPU and Wi-Fi feasibility](14-gpu-and-wifi-feasibility.md). |
| Third/fourth USB | Boot-tested: still the crossed circle. boot.efi wanted ~2.7 GiB of contiguous low memory because the firmware marks big MMIO windows as runtime ([problem 3](11-booting-and-troubleshooting.md#problem-3-macos-base-system-still-shows-the-crossed-circle)). |
| Fifth/sixth USB | `DevirtualiseMmio = true`. Boot-tested: boot.efi now works and the **kernel starts**, then panics after ~0.4 s on a firmware NVRAM read ([problem 4](11-booting-and-troubleshooting.md#problem-4-kernel-panic-about-04-s-after-start)). |
| Seventh USB | Minimal EFI + emulated NVRAM: OpenCore hangs loading `OpenVariableRuntimeDxe.efi`. |
| Eighth USB | Minimal EFI + `DevirtualiseMmio` + `FlashRuntimeMap.efi`. Boot-tested: kernel boots fully and starts launchd from the HFS+ partition, then crossed circle in userspace ([problem 5](11-booting-and-troubleshooting.md#problem-5-crossed-circle-after-launchd-hfs-partition)). |
| Ninth USB | Same EFI, plus the recovery DMG on a 2 GiB ESP. **Boots into macOS Tahoe Recovery.** Touchpad off (minimal EFI). |
| Current USB | Ninth USB with an updated EFI: VoodooI2C back on for the touchpad. Touchpad **not tested yet**. |
| macOS installed | No |

## How we got here

1. Checked the specs with `lsblk`, `lscpu`, `lspci` and DMI, and reviewed hackintosh.com. The first verdict was "not realistically supported".
2. Searched for community work on AMD laptops and found the RDNA 3.5 driver projects and a Zen 5 HP OMEN running Tahoe. The verdict changed to "maybe, as an experiment".
3. Wrote `build-usb.sh`: downloads OpenCore and kexts, writes SSDTs from the real DSDT, generates and validates the config.
4. Fought Apple's CDN. `macrecovery.py` stalled every time, so the download became a separate resumable aria2 script.
5. First flash: one FAT32 partition with the DMG.
6. First boot: two failures. The "Already started" entry turned out to be OpenCore itself. The DMG boot failed on kernel memory allocation.
7. Read the OpenCore/boot.efi logs from the USB and found the cause.
8. Second flash: ESP + HFS+ partition, OpenCore's self-entry hidden.
9. While writing these docs, found that the generated SMBIOS had an empty MLB (a parsing bug in the script). Fixed, regenerated, and updated `config.plist` on the USB.
10. Ported the Realtek Bluetooth firmware loader from Linux `btrtl`. The parser matches Linux byte for byte on the host.
11. Got a kext toolchain running on Kali: ld64 from cctools-port, plus apple-libdispatch built locally because Kali doesn't package libdispatch or BlocksRuntime. Worked around upstream LLVM's `__cxa_atexit` destructors with a small shim.
12. Added a root `Makefile`, REUSE licensing (MIT OR Apache-2.0, GPL-2.0-or-later for the ported kext), BlueToolFixup, and SimpleHDA in generic mode for audio.
13. Third flash with all of that.
14. Ported the ACP microphone driver (acp6x-pdm-macos) to the ACP 7.x register map from AMD's Linux code, added it to the EFI, and wrote a feasibility study for the GPU and Wi-Fi.
15. Fourth flash. Boot test: still the crossed circle (`STOP 0x15`). The log showed boot.efi asking for 711967 pages; traced it to runtime-flagged MMIO windows.
16. Fifth flash with `DevirtualiseMmio` enabled. Boot test: the memory problem is gone (2.5 GiB of MMIO devirtualised, slides 80-255 usable) and the macOS kernel starts, then panics at ~0.4 s uptime.
17. Sixth flash with `OC_MINIMAL=1`: same panic, so the experimental kexts are not the cause. Filmed the panic: page fault on `0xFFD0C04C` from firmware runtime code (NVRAM read from the now-unmapped SPI flash).
18. Seventh flash: emulated NVRAM (`OpenVariableRuntimeDxe`, `LoadEarly`). Boot test: OpenCore hangs while loading that driver.
19. Wrote `FlashRuntimeMap.efi`, a UEFI driver that splits the 2 GiB MMIO descriptor so only the flash window stays runtime. Eighth flash with it (minimal EFI, no emulated NVRAM).
20. Boot test: no more page fault. The kernel mounts the HFS+ root and starts launchd, then the crossed circle appears in userspace.
21. Ninth flash: `com.apple.recovery.boot` back on a 2 GiB ESP (standard DMG boot) next to the HFS+ partition.
22. **Boot test: macOS Tahoe Recovery comes up** from the DMG entry. The touchpad didn't work because the minimal EFI had VoodooI2C turned off.
23. Minimal EFI now keeps VoodooI2C; added `make usb-efi` to replace only `EFI/` on the stick.

## Next steps

- [x] Boot the USB into macOS Tahoe Recovery (DMG entry).
- [ ] Check the I2C touchpad in recovery.
- [ ] If the memory error is still there: try `ProvideMaxSlide` / `AllowRelocationBlock` ([details](11-booting-and-troubleshooting.md#problem-2-opencore-external-dmg-shows-a-crossed-circle-then-back-to-the-picker)).
- [ ] Get to the recovery UI. Check that the touchpad or a USB mouse works.
- [ ] Check the Bluetooth kext log (`log show --predicate 'eventMessage CONTAINS "RealtekBTFirmware"'`) and whether Bluetooth shows up.
- [ ] Check audio output with SimpleHDA in generic mode.
- [ ] After install: build the mic HAL plugin on macOS (`kexts/AMDACP70Mic/hal/build-hal-plugin.sh`) and check the internal mic.
- [ ] Get network through a USB Ethernet adapter.
- [ ] Install to the Intel 760p (back up the Fedora install on it first).
- [ ] Copy the EFI to the internal ESP once macOS boots from the SSD.
- [ ] Switch to `OC_BUILD=RELEASE`, drop `-v`/debug args.
- [ ] USB port map (USBToolBox) for this laptop.
- [ ] Battery reading: check if the EC needs ECEnabler-style patches.
- [ ] Try porting the Krackan RDNA 3.5 driver to the 820M (`1002:1902`).
- [ ] Consider swapping the Wi-Fi card for a MediaTek MT7925 (WTLWireless: Wi-Fi, native menu and Bluetooth on Tahoe). Check first that the card is socketed, not soldered.

## Known issues in this repo

- The SSDT paths are checked against the live DSDT at build time. Building on a different machine falls back to the built-in paths and `nproc`, which only fits this laptop.
- `make efi` needs the GitHub API for the first download of each kext. Without `GITHUB_TOKEN` you can hit the 60 requests/hour limit if you build many times from scratch.
- Only tested on Kali Rolling with Python 3.14.
