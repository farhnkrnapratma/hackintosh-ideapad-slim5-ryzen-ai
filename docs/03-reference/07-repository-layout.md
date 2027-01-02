# Repository layout

Where everything lives.

```text
.
├── Makefile                  one entry point: make image, make usb DEV=/dev/sdX
├── run.toml                  the same targets for `run`
├── docs/                     this documentation
├── scripts/
│   ├── build-usb.sh          efi, recovery and flash steps; every download pinned to a SHA-256
│   ├── test-build-usb.sh     self-check: build-usb.sh rejects a download with the wrong SHA-256
│   ├── download-recovery.sh  macOS recovery download (aria2c, wget or curl, resumable)
│   ├── fetch-firmware.sh     Realtek Bluetooth firmware from linux-firmware, pinned SHA-256
│   ├── setup-toolchain.sh    MacKernelSDK + libdispatch + ld64 for building kexts, pinned commits
│   ├── gen_config.py         generates config.plist from OpenCore's Sample.plist
│   ├── recovery_info.py      gets the recovery URL and token, verifies the image
│   └── macos/collect-diag.sh diagnostics, run from the Recovery Terminal
├── drivers/
│   └── FlashRuntimeMap/      UEFI driver: keeps the SPI flash window runtime-mapped
├── kexts/
│   ├── RealtekBTFirmware/    Bluetooth firmware loader, ported from Linux btrtl (GPL-2.0-or-later)
│   └── AMDACP70Mic/          internal microphones on the AMD ACP 7.x, plus a HAL plugin
├── acpi/                     source of the generated SSDTs
├── flake.nix, shell.nix      Nix development shell
├── LICENSES/, REUSE.toml     per-file licensing (REUSE)
└── build/                    created by the build, ignored by git
```

`build/smbios.txt` holds the generated serial number. It is git-ignored on purpose; do not publish it.

## Licensing

Everything is MIT OR Apache-2.0, except the sources, tests and `Info.plist.in` of `kexts/RealtekBTFirmware/`, which port Linux code and stay GPL-2.0-or-later. No firmware is stored in the repository: the Realtek firmware and SimpleHDA are downloaded at build time. `reuse lint` checks every file.

## See also

- [Make targets and settings](01-make-targets-and-settings.md)

---

← [ACPI](06-acpi.md) · [Index](../README.md) · [References](08-references.md) →
