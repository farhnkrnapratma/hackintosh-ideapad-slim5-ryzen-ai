# 10. Status and next steps

[← Previous: Booting and troubleshooting](09-booting-and-troubleshooting.md) · [Index](../README.md) · [Next: References →](11-references.md)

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

## Next steps

- [ ] Boot the new USB and pick **macOS Base System**.
- [ ] If the memory error is still there: try `ProvideMaxSlide` / `AllowRelocationBlock` ([details](09-booting-and-troubleshooting.md#problem-2-opencore-external-dmg-shows-a-crossed-circle-then-back-to-the-picker)).
- [ ] Get to the recovery UI. Check that the touchpad or a USB mouse works.
- [ ] Get network through a USB Ethernet adapter.
- [ ] Install to the Intel 760p (back up the Fedora install on it first).
- [ ] Copy the EFI to the internal ESP once macOS boots from the SSD.
- [ ] Switch to `OC_BUILD=RELEASE`, drop `-v`/debug args.
- [ ] USB port map (USBToolBox) for this laptop.
- [ ] Battery reading: check if the EC needs ECEnabler-style patches.
- [ ] Try porting the Krackan RDNA 3.5 driver to the 820M (`1002:1902`).
- [ ] Consider swapping the Wi-Fi card for a MediaTek MT7925/MT7922 (WTLWireless) or an Intel card.

## Known issues in this repo

- The SSDT paths are checked against the live DSDT at build time. Building on a different machine falls back to the built-in paths and `nproc`, which only fits this laptop.
- `build-usb.sh` needs the GitHub API for the first download of each kext. Without `GITHUB_TOKEN` you can hit the 60 requests/hour limit if you build many times from scratch.
- Only tested on Kali Rolling with Python 3.14.
