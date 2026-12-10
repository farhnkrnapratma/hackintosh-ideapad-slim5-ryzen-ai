# 2. Host requirements

[← Previous: Getting started](01-getting-started.md) · [Index](../README.md) · [Next: Hardware specs →](03-hardware-specs.md)

Everything here runs on a Linux host. This page lists what that host needs, from a clean install until the USB stick is ready.

Tested on **Kali Rolling** with **clang 21** and **Python 3.14**. Any recent Debian or Ubuntu should work the same way.

## One-line install (Debian, Ubuntu, Kali)

```bash
sudo apt install git curl wget unzip make python3 acpica-tools aria2 dmg2img \
  gdisk dosfstools util-linux uuid-runtime policykit-1 \
  clang lld llvm cmake uuid-dev libssl-dev
```

Then the license checker, which isn't packaged:

```bash
curl -LsSf https://astral.sh/uv/install.sh | sh    # if uv isn't installed yet
uv tool install reuse
```

On newer releases `policykit-1` is split into `polkitd` and `pkexec`. Install those instead if apt complains.

## What each tool is for

### Base

| Tool | Package | Why |
|---|---|---|
| `git` | git | cloning MacKernelSDK and cctools-port |
| `curl` | curl | downloading OpenCore, kexts, firmware, GitHub API calls |
| `unzip` | unzip | unpacking release zips |
| `make` | make | the build entry point |
| `python3` ≥ 3.10 | python3 | `gen_config.py`, `recovery_info.py`, `bin2c.py`, OpenCore's `macrecovery.py` |

### ACPI

| Tool | Package | Why |
|---|---|---|
| `iasl` | acpica-tools | decompiles the laptop's DSDT, compiles our SSDTs |

### macOS recovery

| Tool | Package | Why |
|---|---|---|
| `aria2c` | aria2 | downloads `BaseSystem.dmg` over 16 connections with resume. Apple's CDN stalls on a single connection (see [Downloading the recovery image](09-downloading-recovery.md)). |
| `wget` | wget | optional fallback downloader (`DL=wget`) |
| `dmg2img` | dmg2img | pulls the HFS+ partition out of `BaseSystem.dmg` |

### Writing the USB

| Tool | Package | Why |
|---|---|---|
| `sgdisk` | gdisk | GPT partitions |
| `mkfs.vfat` | dosfstools | the FAT32 EFI partition |
| `lsblk`, `wipefs`, `blockdev`, `mount` | util-linux | finding and preparing the USB disk |
| `uuidgen` | uuid-runtime | SMBIOS UUID |
| `pkexec` (default) | policykit-1 (or pkexec) | every step that needs root asks for your password through `PRIV_CMD`, `pkexec` unless you set it to `sudo`, `doas`, `please`, `run0`, ... (see [Root access](#root-access)) |

### Cross-building kexts

macOS kexts are Mach-O files. clang can compile for macOS from Linux, but the LLVM linker (`ld64.lld`) can't produce a kext (`MH_KEXT_BUNDLE`), so Apple's own `ld64` is built from source.

| Tool | Package | Why |
|---|---|---|
| `clang`, `clang++` | clang | compiles kext sources with `-target x86_64-apple-macos12.0 -mkernel -fapple-kext` |
| `ld64.lld` | lld | not used for kexts, but handy for user-space Mach-O tools |
| `llvm-nm`, `llvm-objdump` | llvm | checks for undefined symbols and Mach-O headers |
| `cmake` | cmake | builds [apple-libdispatch](https://github.com/tpoechtrager/apple-libdispatch) (libdispatch + BlocksRuntime) into `build/toolchain/libdispatch`. [cctools-port](https://github.com/tpoechtrager/cctools-port) needs both, and Kali/Debian don't package them (`libblocksruntime-dev` is gone from Kali). autoconf/automake/libtool are not needed; cctools-port ships a ready-made `configure`. |
| `uuid.h`, OpenSSL headers | uuid-dev, libssl-dev | cctools-port build dependencies |
| MacKernelSDK | git clone | kernel and IOKit headers ([acidanthera/MacKernelSDK](https://github.com/acidanthera/MacKernelSDK)), downloaded by the build, not installed system-wide |

The toolchain lives in `build/toolchain/` inside the repo. Nothing is installed outside it.

`make toolchain` (which runs `scripts/setup-toolchain.sh`) does it in three steps, skipping whatever is already built:

1. clone MacKernelSDK into `build/toolchain/MacKernelSDK`
2. build apple-libdispatch (Apache-2.0) with cmake into `build/toolchain/libdispatch`
3. build cctools-port against it (`--with-libdispatch`, `--with-libblocksruntime`), which gives `build/toolchain/bin/x86_64-apple-darwin-ld`

It takes a few minutes the first time.

### Licensing

| Tool | Install | Why |
|---|---|---|
| `uv` | [astral.sh/uv](https://docs.astral.sh/uv/) | installs Python tools in isolation |
| `reuse` | `uv tool install reuse` | checks that every file has a license and copyright header (`reuse lint`) |

## Disk space

Plan for about **5 GB** free in the repo's `build/` directory:

| What | Size |
|---|---|
| macOS recovery (`BaseSystem.dmg`) | ~1 GB |
| Extracted HFS+ image | ~2.5 GB |
| OpenCore, kexts, firmware | ~50 MB |
| Toolchain (MacKernelSDK + cctools-port build) | ~500 MB |

## Network access

The build talks to these hosts:

| Host | For |
|---|---|
| `github.com`, `api.github.com` | OpenCore, kexts, MacKernelSDK, cctools-port, AMD_Vanilla patches |
| `raw.githubusercontent.com` | AMD_Vanilla `patches.plist` |
| `osrecovery.apple.com` | asking Apple for the recovery image URL and token |
| `oscdn.apple.com` | the recovery image itself |
| `git.kernel.org` | Realtek Bluetooth firmware from linux-firmware |

The GitHub API allows 60 unauthenticated requests per hour. If you rebuild from scratch often, set `GITHUB_TOKEN`.

## Checking a host

```bash
make deps-check
```

lists anything missing and prints the exact `$PRIV_CMD apt-get install ...` line to fix it (it also warns if the `PRIV_CMD` tool itself isn't installed). `make toolchain` runs the same check first and stops with that command instead of installing anything on its own.

## Root access

Root steps go through `PRIV_CMD`, default `pkexec`. Override it with any tool that runs a command as root:

```bash
make usb DEV=/dev/sdb PRIV_CMD=sudo     # one command
export PRIV_CMD=doas                    # whole shell session
PRIV_CMD="sudo -E" make image           # with options
```

If the tool isn't installed, the scripts stop with a clear message instead of falling back silently.

Only these steps need root:

- installing missing packages
- reading the live DSDT from `/sys/firmware/acpi/tables`
- writing the USB stick
