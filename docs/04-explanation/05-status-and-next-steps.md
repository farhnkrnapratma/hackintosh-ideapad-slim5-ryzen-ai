# Status and next steps

Where the project stands, how it got there, and what is left. Last updated December 2026.

## Where things stand

| Area | Status |
| --- | --- |
| Boot | **Boots into macOS Tahoe Recovery** from the standard DMG entry, with `DevirtualiseMmio` and `FlashRuntimeMap.efi` |
| macOS installed | No |
| Build | `make image` builds everything on Linux; `make check` passes (host tests, REUSE, `ocvalidate`) |
| Kext toolchain on Linux | Working: MacKernelSDK + apple-libdispatch + ld64 from cctools-port |
| Touchpad | VoodooI2C back on in the minimal EFI; not tested yet |
| Bluetooth, microphones, audio | Built and in the EFI; untested on hardware |
| GPU, Wi-Fi | Not ported ([GPU and Wi-Fi feasibility](04-gpu-and-wifi-feasibility.md)) |

## How it got here

Each USB stick was a boot test; the logs from each one decided the next change.

| USB | Change | Result |
| --- | --- | --- |
| 1 | One FAT32 partition with the DMG | OpenCore works, kernel patched; `boot.efi` fails with `STOP 0x16` |
| 2 | ESP + raw HFS+ partition, OpenCore's own entry hidden | Written and verified; boot not tested |
| 3–4 | Bluetooth kext, SimpleHDA, microphone kext added | Still the crossed circle: `boot.efi` wants ~2.7 GiB of low memory |
| 5 | `DevirtualiseMmio = true` | **Kernel starts**, then panics after ~0.4 s on a firmware NVRAM read |
| 6 | Same, `OC_MINIMAL=1` | Same panic, so the experimental kexts are not the cause |
| 7 | Emulated NVRAM (`OpenVariableRuntimeDxe`) | OpenCore hangs while loading it |
| 8 | `FlashRuntimeMap.efi` | No more panic; `launchd` starts from the HFS+ partition, then the crossed circle |
| 9 | Recovery DMG back on a 2 GiB ESP | **Boots into macOS Tahoe Recovery** |
| current | VoodooI2C on in the minimal EFI, `make usb-efi` added | Touchpad not tested yet |

Along the way: the recovery download became its own resumable script after `macrecovery.py` stalled on every attempt; a parsing bug that left the SMBIOS MLB empty was found and fixed; the Bluetooth loader was ported from Linux and matches it byte for byte; and the kext toolchain was made to work on Kali, including a `__cxa_atexit` shim. [How the boot was fixed](02-how-the-boot-was-fixed.md) explains USBs 1 to 9.

## Next steps

- [x] Boot the USB into macOS Tahoe Recovery.
- [ ] Check the I²C touchpad in Recovery.
- [ ] Check the Bluetooth kext log (`log show --predicate 'eventMessage CONTAINS "RealtekBTFirmware"'`) and whether Bluetooth shows up.
- [ ] Check audio output with SimpleHDA.
- [ ] Get network through a USB Ethernet adapter.
- [ ] Install to the Intel 760p (back up the Fedora install on it first).
- [ ] After install: build the microphone HAL plugin on macOS and check the internal mic.
- [ ] Copy the EFI to the internal ESP once macOS boots from the SSD.
- [ ] Switch to `OC_BUILD=RELEASE` and drop the debug boot-args.
- [ ] Make a USB port map (USBToolBox).
- [ ] Check the battery reading; the EC may need ECEnabler-style patches.
- [ ] Try porting the Krackan RDNA 3.5 driver to the 820M (`1002:1902`).
- [ ] Consider swapping the Wi-Fi card for a MediaTek MT7925, after checking it is socketed, not soldered.

## Known issues

- The SSDT paths are checked against the live DSDT at build time. Building on another machine falls back to built-in paths and `nproc`, which only fits this laptop.
- The first `make efi` needs the GitHub API for each kext; without `GITHUB_TOKEN`, frequent clean builds can hit the 60 requests per hour limit.
- Only tested on Kali Rolling with Python 3.14.

## See also

- [Index](../README.md)

---

← [GPU and Wi-Fi feasibility](04-gpu-and-wifi-feasibility.md) · [Index](../README.md)
