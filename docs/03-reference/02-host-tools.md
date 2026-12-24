# Host tools

What each package on the Linux host is used for.

| Tool | Package | Used for |
| --- | --- | --- |
| `git` | git | cloning MacKernelSDK and cctools-port |
| `curl` | curl | downloading OpenCore, kexts, firmware; GitHub API calls |
| `unzip` | unzip | unpacking release zips |
| `make` | make | the build entry point |
| `python3` ≥ 3.10 | python3 | `gen_config.py`, `recovery_info.py`, `bin2c.py`, OpenCore's `macrecovery.py` |
| `iasl` | acpica-tools | decompiling the laptop's DSDT, compiling the SSDTs |
| `aria2c` | aria2 | downloading `BaseSystem.dmg` over 16 connections with resume |
| `wget` | wget | optional fallback downloader (`DL=wget`) |
| `dmg2img` | dmg2img | extracting the HFS+ partition from `BaseSystem.dmg` |
| `sgdisk` | gdisk | GPT partitions on the USB |
| `mkfs.vfat` | dosfstools | the FAT32 EFI partition |
| `lsblk`, `wipefs`, `blockdev`, `mount` | util-linux | finding and preparing the USB disk |
| `uuidgen` | uuid-runtime | the SMBIOS UUID |
| `pkexec` (default) | policykit-1, or polkitd + pkexec | root steps, through `PRIV_CMD` |
| `clang`, `clang++` | clang | compiling kexts and the UEFI driver |
| `ld64.lld`, `lld-link` | lld | linking the UEFI driver; not used for kexts |
| `llvm-nm`, `llvm-objdump` | llvm | checking undefined symbols and Mach-O headers |
| `cmake` | cmake | building apple-libdispatch for cctools-port |
| `uuid.h`, OpenSSL headers | uuid-dev, libssl-dev | cctools-port build dependencies |
| `reuse` | `uv tool install reuse` | checking license headers (`make check`) |

MacKernelSDK (the kernel and IOKit headers) is cloned into `build/toolchain/` by the build, not installed system-wide. Debian and Kali do not package libdispatch or BlocksRuntime, so apple-libdispatch is built locally.

## See also

- [Prepare the Linux host](../02-guides/01-prepare-the-linux-host.md)

---

← [Make targets and settings](01-make-targets-and-settings.md) · [Index](../README.md) · [Compatibility](03-compatibility.md) →
