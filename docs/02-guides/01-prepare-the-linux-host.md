# Prepare the Linux host

Install everything the build needs on a Linux host, and tell the scripts how to get root. Use this before your first `make image`, or when `make deps-check` reports missing packages.

## Prerequisites

- A Debian, Ubuntu or Kali system. The build was tested on Kali Rolling with clang 21 and Python 3.14. Other distributions work if you install the same tools under their names.

## Steps

1. **Install the packages** (Debian, Ubuntu, Kali):

   ```bash
   sudo apt install git curl wget unzip make python3 acpica-tools aria2 dmg2img \
     gdisk dosfstools util-linux uuid-runtime policykit-1 \
     clang lld llvm cmake uuid-dev libssl-dev
   ```

   On newer releases `policykit-1` is split into `polkitd` and `pkexec`; install those instead if apt complains.

2. **Install the license checker** (optional, used by `make check`):

   ```bash
   curl -LsSf https://astral.sh/uv/install.sh | sh    # if uv is not installed yet
   uv tool install reuse
   ```

3. **Check the host:**

   ```bash
   make deps-check
   ```

   It prints `All host dependencies are installed.`, or the missing packages and the command that installs them. `make toolchain` runs the same check first and stops with that command instead of installing anything itself.

## Root access

Only three steps need root: installing missing packages, reading the live DSDT from `/sys/firmware/acpi/tables`, and writing the USB stick. They ask for your password through `PRIV_CMD`, which defaults to `pkexec`. Set it to any tool that runs a command as root:

```bash
make usb DEV=/dev/sdb PRIV_CMD=sudo     # one command
export PRIV_CMD=doas                    # the whole shell session
PRIV_CMD="sudo -E" make image           # with options
```

If the tool is not installed, the scripts stop with a clear message instead of falling back to another.

## Disk space and network

Plan for about 5 GB free in `build/`: the recovery image (~1 GB), the extracted HFS+ image (~2.5 GB), the toolchain (~500 MB), and OpenCore, kexts and firmware (~50 MB).

The build downloads from these hosts:

| Host | For |
| --- | --- |
| `github.com` | OpenCore, kexts, MacKernelSDK, cctools-port, AMD_Vanilla |
| `raw.githubusercontent.com` | AMD_Vanilla `patches.plist` |
| `osrecovery.apple.com` | the recovery image URL and token |
| `oscdn.apple.com` | the recovery image itself |
| `git.kernel.org` | Realtek Bluetooth firmware from linux-firmware |

## Troubleshooting

- **`PRIV_CMD='pkexec' not found`:** install `pkexec`, or set `PRIV_CMD` to a tool you have.
- **`SHA-256 mismatch` or `is not at commit`:** a pinned download or clone changed upstream. The build keeps nothing it cannot verify; check the new file, then update the pin in `scripts/build-usb.sh` or `scripts/setup-toolchain.sh`.

## See also

- [Host tools](../03-reference/02-host-tools.md): what each package is for.
- [Build the kexts on Linux](06-build-the-kexts-on-linux.md): the cross-build toolchain.

---

← [Build and boot the installer](../01-getting-started/02-build-and-boot-the-installer.md) · [Index](../README.md) · [Download the recovery image](02-download-the-recovery-image.md) →
