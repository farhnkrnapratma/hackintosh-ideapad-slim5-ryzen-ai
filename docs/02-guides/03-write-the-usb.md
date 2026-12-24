# Write the USB

Write the built image to a USB stick, check it, and update only the EFI later. Use this after `make image`.

## Prerequisites

- A finished `make image` ([Build and boot the installer](../01-getting-started/02-build-and-boot-the-installer.md)).
- A USB stick of 8 GB or more. Everything on it is erased.

## Steps

1. **Find the stick:**

   ```bash
   lsblk -o NAME,SIZE,TRAN,MODEL
   ```

   Pick the disk whose `TRAN` is `usb`, for example `/dev/sdb`.

2. **Write it:**

   ```bash
   make usb DEV=/dev/sdX
   ```

   The script:

   1. re-runs itself through `PRIV_CMD` if it is not root;
   2. refuses anything that is not a USB disk, or that holds the running system;
   3. shows the disk and asks you to type its name again;
   4. unmounts it and wipes it (`wipefs`, `sgdisk --zap-all`);
   5. creates the two partitions below;
   6. formats partition 1 as FAT32 and copies `EFI/`, the recovery image, and `collect-diag.sh`;
   7. writes `BaseSystem.hfs` to partition 2 with `dd`.

## The layout

| Partition | Size | Type | Label | Contents |
| --- | --- | --- | --- | --- |
| 1 | 2 GiB | EFI System (`EF00`), FAT32 | `OPENCORE` | `EFI/`, `com.apple.recovery.boot/` (BaseSystem.dmg and chunklist), `collect-diag.sh`, boot logs |
| 2 | ~2.5 GiB | Apple HFS+ (`AF00`) | `macOS Base System` | the contents of `BaseSystem.dmg` |

Both appear in the OpenCore menu. **OPENCORE (dmg)** is the one that boots; the HFS+ partition (**macOS Base System (external)**) stops after `launchd` and is kept for experiments ([How the boot was fixed](../04-explanation/02-how-the-boot-was-fixed.md)).

## Check the result

```bash
lsblk -o NAME,SIZE,FSTYPE,LABEL,PARTTYPENAME /dev/sdX
```

Expect a 2 GiB `vfat` partition labelled `OPENCORE` and an `hfsplus` partition labelled `macOS Base System`. To check partition 2 byte for byte against the image:

```bash
sudo head -c "$(stat -c %s build/out/BaseSystem.hfs)" /dev/sdX2 | sha256sum
sha256sum build/out/BaseSystem.hfs
```

The two hashes must match.

## Update only the EFI

After changing the config, replace `EFI/` on an already written stick without rewriting the recovery image or the boot logs:

```bash
make efi
make usb-efi DEV=/dev/sdX
```

## Build an installer-only EFI

`OC_MINIMAL=1` turns off the experimental drivers that the install does not need (Bluetooth, microphones, audio). The touchpad driver stays on. Use it to rule those drivers out, or to keep the kext list on a panic screen short:

```bash
OC_MINIMAL=1 make efi
make usb-efi DEV=/dev/sdX
```

Switch back to the full EFI after macOS is installed.

## Troubleshooting

- **`… is not a USB disk, refusing to touch it`:** you passed an internal drive. Check `lsblk` again.
- **`USB too small`:** the stick needs about 4.6 GB for both partitions.
- **`New partitions did not show up`:** unplug the stick, plug it in again and rerun.

## See also

- [Read the boot logs](04-read-the-boot-logs.md)

---

← [Download the recovery image](02-download-the-recovery-image.md) · [Index](../README.md) · [Read the boot logs](04-read-the-boot-logs.md) →
