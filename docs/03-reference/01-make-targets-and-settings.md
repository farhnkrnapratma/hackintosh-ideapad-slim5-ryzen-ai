# Make targets and settings

Every `make` target and every variable the scripts read.

## Prerequisites

- A Linux host with the build tools ([Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md)). `make deps-check` lists the ones that are missing.

## Targets

`make help` lists them:

```bash
make help
```

Output:

```text
Targets:
  deps-check        list missing host packages and the command to install them
  toolchain         MacKernelSDK + ld64 (cctools-port) in build/toolchain
  firmware          Realtek RTL8922A Bluetooth firmware, SHA-256 checked
  kexts             build and test our kexts into build/kexts
  drivers           build our UEFI drivers (FlashRuntimeMap.efi) into build/drivers
  efi               OpenCore EFI + config.plist (adds build/kexts if present)
  recovery          macOS Tahoe recovery download + HFS+ image
  image             everything above, in order; ready to flash
  usb DEV=/dev/sdX  ERASE DEV and write the USB (asks for your password)
  usb-efi DEV=...    replace only EFI/ on an already flashed USB (keeps the recovery image and logs)
  check             kext host tests, reuse lint, ocvalidate
  clean             remove build outputs, keep downloads and the toolchain
  distclean         remove everything in build/ except smbios.txt

Root steps ask for a password through PRIV_CMD (default pkexec).
Pick another one with e.g. PRIV_CMD=sudo, PRIV_CMD=doas, PRIV_CMD=please, PRIV_CMD=run0.
```

| Target | Does | Needs root |
| --- | --- | --- |
| `deps-check` | lists missing host packages and the install command | no |
| `toolchain` | MacKernelSDK, apple-libdispatch and ld64 in `build/toolchain` | only to install packages |
| `firmware` | Realtek Bluetooth firmware from linux-firmware, checked against pinned SHA-256 | no |
| `kexts` | runs the host tests, then builds the kexts into `build/kexts` | no |
| `drivers` | builds `FlashRuntimeMap.efi` into `build/drivers` | no |
| `efi` | OpenCore, kexts, SSDTs, `config.plist`, `ocvalidate` | to read the DSDT |
| `recovery` | downloads macOS recovery and extracts the HFS+ image | no |
| `image` | all of the above, in order | as above |
| `usb DEV=/dev/sdX` | erases the stick and writes everything | yes |
| `usb-efi DEV=/dev/sdX` | replaces only `EFI/` on a written stick | yes |
| `check` | host tests, `reuse lint`, `ocvalidate` | no |
| `clean` | removes build outputs, keeps downloads and the toolchain | no |
| `distclean` | removes everything in `build/` except `smbios.txt` | no |

The scripts in `scripts/` also run on their own (`scripts/build-usb.sh build`, `scripts/build-usb.sh flash /dev/sdX`).

## Variables

Set them on the command line (`make efi OC_MINIMAL=1`) or in the environment.

| Variable | Default | Used by | Effect |
| --- | --- | --- | --- |
| `DEV` | none | `usb`, `usb-efi` | the USB disk to write, for example `/dev/sdb` |
| `PRIV_CMD` | `pkexec` | every root step | how to get root: `sudo`, `doas`, `please`, `run0`, `"sudo -E"`, … |
| `OC_BUILD` | `DEBUG` | `efi` | OpenCore build; `RELEASE` once things work (no logs) |
| `OC_MINIMAL` | unset | `efi` | `1` turns off Bluetooth, microphone and audio kexts for an installer-only EFI |
| `EXTRA_BOOTARGS` | empty | `efi` | appended to the boot-args, for example `npci=0x3000` |
| `MACOS_BOARD` | `Mac-CFF7D910A743CAAF` (Tahoe) | `recovery` | board ID sent to Apple; decides the macOS version |
| `MACOS_OS` | `latest` | `recovery` | `latest` or `default`, as in `recovery_urls.txt` |
| `DL` | `aria2c` if installed | `download-recovery.sh` | downloader: `aria2c`, `wget` or `curl` |
| `CONN` | `16` | `download-recovery.sh` | aria2c connections |
| `REC_DIR` | `build/out/com.apple.recovery.boot` | `download-recovery.sh` | where the recovery files go |
| `GITHUB_TOKEN` | unset | `efi`, `toolchain` | raises the GitHub API limit of 60 requests per hour |

## Files in `build/`

| Path | Is |
| --- | --- |
| `build/out/EFI/` | the EFI folder written to the USB |
| `build/out/com.apple.recovery.boot/` | `BaseSystem.dmg`, `BaseSystem.chunklist`, `.complete` |
| `build/out/BaseSystem.hfs` | the HFS+ partition extracted from the DMG |
| `build/smbios.txt` | the generated serial, MLB and UUID (mode 600); keep it private |
| `build/toolchain/` | MacKernelSDK, libdispatch, ld64 |
| `build/work/` | raw downloads |

## See also

- [Write the USB](../02-guides/03-write-the-usb.md)

---

← [Build the kexts on Linux](../02-guides/06-build-the-kexts-on-linux.md) · [Index](../README.md) · [Host tools](02-host-tools.md) →
