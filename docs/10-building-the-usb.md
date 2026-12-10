# 10. Building the USB

[← Previous: Downloading the recovery image](09-downloading-recovery.md) · [Index](../README.md) · [Next: Booting and troubleshooting →](11-booting-and-troubleshooting.md)

## The usual Linux method, and why it failed here

Dortania's Linux instructions are simple: one FAT32 partition holding `EFI/` and `com.apple.recovery.boot/BaseSystem.dmg`. OpenCore boots the DMG directly.

That was the first version of this USB. On this laptop it fails with a crossed-out circle (details in [Booting and troubleshooting](11-booting-and-troubleshooting.md)). Booting a DMG means the whole ~1 GB image is loaded into RAM as a ramdisk. Apple's `boot.efi` then needs about 2.4 GB of **contiguous** memory below 4 GB for the kernel area. This laptop's firmware splits that low memory with reserved regions and a 2 GB MMIO window at `0x80000000`, so the allocation fails.

## The layout used now

The recovery system goes on its own HFS+ partition, the way a Mac-made installer looks:

| Partition | Size | Type | Label | Contents |
|---|---|---|---|---|
| 1 | 512 MiB | EFI System (`EF00`), FAT32 | `OPENCORE` | `EFI/BOOT`, `EFI/OC`, boot logs |
| 2 | ~2.5 GiB | Apple HFS+ (`AF00`) | `macOS Base System` | the contents of `BaseSystem.dmg` |

The kernel is read from the partition like a normal disk, with no ramdisk.

The rest of the stick is left empty. Any USB of 4 GB or more fits.

## Getting the HFS+ partition out of the DMG

Tahoe's `BaseSystem.dmg` is a GPT disk image with one `Apple_HFS` partition, compressed with zlib. `dmg2img` can unpack a single partition into a raw image:

```bash
dmg2img -l BaseSystem.dmg                          # partition 3: Apple_HFS
dmg2img -s -p 3 -i BaseSystem.dmg -o BaseSystem.hfs
```

The script finds the partition number by name and checks the result starts with the HFS+ signature (`H+` at offset 1024). Then it's written with `dd`:

```bash
dd if=BaseSystem.hfs of=/dev/sdX2 bs=4M conv=fsync status=progress
```

The volume keeps its "blessed" boot folder from the image, so OpenCore (with `OpenHfsPlus.efi`) finds `boot.efi` on its own and shows it as **macOS Base System**.

## Hiding OpenCore's own entry

The picker used to show an entry named after the USB (`OPENCORE`) that was really `\EFI\BOOT\BOOTX64.EFI`, OpenCore itself. Choosing it starts OpenCore inside OpenCore and ends in "Already started" and a critical error.

OpenCore skips any entry with a `.contentVisibility` file next to its bootloader that says `Disabled`, so the script writes one:

```bash
printf 'Disabled' > EFI/BOOT/.contentVisibility
```

## What `flash` does, step by step

```bash
make usb DEV=/dev/sdX            # or: scripts/build-usb.sh flash /dev/sdX
```

Run `make image` first; it builds everything the USB needs.


1. Re-runs itself through **pkexec** if it isn't root.
2. Refuses anything that isn't a USB disk, or that holds the running system.
3. Shows the disk and asks you to type its name again.
4. Unmounts, `wipefs`, `sgdisk --zap-all`.
5. Creates the two partitions above.
6. Formats partition 1 as FAT32, copies `EFI/`, writes `.contentVisibility`.
7. `dd`s `BaseSystem.hfs` to partition 2.

## Checking the result

After flashing, the USB was verified like this:

```bash
lsblk -o NAME,SIZE,FSTYPE,LABEL,PARTTYPENAME /dev/sdX
# sdX1  512M vfat    OPENCORE           EFI System
# sdX2  2.5G hfsplus macOS Base System  Apple HFS/HFS+

# partition 2 matches the image byte for byte
sudo head -c "$(stat -c %s build/out/BaseSystem.hfs)" /dev/sdX2 | sha256sum
sha256sum build/out/BaseSystem.hfs
```
