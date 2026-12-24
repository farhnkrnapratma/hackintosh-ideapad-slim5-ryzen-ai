# Read the boot logs

Read what OpenCore and Apple's `boot.efi` logged during a boot, and collect diagnostics from Recovery. Use this whenever a boot fails.

## Prerequisites

- A USB stick written by `make usb` and booted at least once. The DEBUG build of OpenCore with `Target = 67` writes a log on every boot.

## Read the OpenCore log from Linux

Every boot leaves a file like `opencore-2026-12-10-080704.txt` in the root of the `OPENCORE` partition. With `AppleDebug` on, `boot.efi`'s own log is in it too, prefixed with `AAPL:`. The files are padded with NUL bytes, so strip them. This reads the newest log (`ls -t` sorts by time):

```bash
sudo mount -o ro /dev/sdX1 /mnt
tr -d '\000' < "$(ls -t /mnt/opencore-*.txt | head -n 1)" > opencore.log
sudo umount /mnt
```

Search `opencore.log` for these patterns:

| Pattern | Tells you |
| --- | --- |
| `OCB: Registering entry` | what shows up in the picker and where it points |
| `OCB: Should boot from` | what you picked |
| `OCABC:` | memory map and KASLR slide analysis, `MMIO devirt` lines |
| `OCAK:` / `Kernel patcher` | whether the AMD_Vanilla patches applied |
| `Prelinked injection` | whether each kext was injected |
| `AAPL: #[EB` | `boot.efi` progress; errors show as `Err(0x..)` |
| `#[EB|STOP]` | where `boot.efi` gave up |

Log files are capped at 256 KB, so a long boot can be cut off. If the interesting part is missing, read the previous log too: `ls -t /mnt/opencore-*.txt` lists them, newest first.

## Collect diagnostics from Recovery

Once Recovery boots, `collect-diag.sh` on the `OPENCORE` partition saves `diskutil`, `ioreg`, loaded kexts, `sysctl` and the kernel log of this boot next to itself. Open **Terminal** in Recovery and run:

```bash
diskutil list                      # find the USB stick, for example disk2
diskutil mount disk2s1             # its OPENCORE partition, mounted at /Volumes/OPENCORE
sh /Volumes/OPENCORE/collect-diag.sh
```

It prints one line per file and ends with `Done. Shut down, boot Linux, and read … from the OPENCORE partition.` Read the `diag-<date>` folder from Linux as above.

## The entries in the OpenCore menu

| Entry | What it is |
| --- | --- |
| OPENCORE (dmg) | the recovery image; pick this |
| macOS Base System (external) | the HFS+ copy of the recovery; stops after `launchd` |
| NO NAME, BOOT-EFI | Linux EFI partitions on the internal drives |
| Reset NVRAM | clears the firmware's stored variables and reboots |

Booting Linux through OpenCore works, but OpenCore injects its SMBIOS and ACPI tables into it. Use the laptop's own F12 menu for Linux.

**Reset NVRAM** is rarely needed, because this config rewrites `boot-args` on every boot. Use it when a change to `config.plist` seems to have no effect, or when the laptop's boot order gets mixed up. It may also reset the firmware boot order, so you may have to pick the drive with F12 again.

## Troubleshooting

- **`ambiguous redirect`:** `< /mnt/opencore-*.txt` matched more than one log. Every boot adds a file, so pick one, as in the command above.
- **No `opencore-*.txt` on the partition:** only the DEBUG build of OpenCore writes logs. A USB built with `OC_BUILD=RELEASE` writes none; replace its `EFI/` with the default DEBUG build: `make usb-efi DEV=/dev/sdX` (keeps the recovery image). If the stick is a DEBUG build, the laptop did not start OpenCore at all: pick the USB stick in the F12 menu.
- **`mount: /mnt: special device /dev/sdX1 does not exist`:** replace `sdX1` with the USB stick's first partition. `lsblk -o NAME,LABEL` shows it with the label `OPENCORE`.

## See also

- [Troubleshoot the boot](05-troubleshoot-the-boot.md): what the log lines mean and how to fix them.

---

← [Write the USB](03-write-the-usb.md) · [Index](../README.md) · [Troubleshoot the boot](05-troubleshoot-the-boot.md) →
