# 15. Repository layout

[← Previous: GPU and Wi-Fi feasibility](14-gpu-and-wifi-feasibility.md) · [Index](README.md)

```
.
├── Makefile                one entry point: make image, make usb DEV=/dev/sdX
├── README.md
├── docs/                   documentation, one chapter per file
├── scripts/
│   ├── build-usb.sh        efi / recovery / flash steps
│   ├── download-recovery.sh  macOS recovery download (aria2c / wget / curl, resumable)
│   ├── fetch-firmware.sh   Realtek Bluetooth firmware from linux-firmware, pinned SHA-256
│   ├── setup-toolchain.sh  MacKernelSDK + ld64 (cctools-port) for building kexts on Linux
│   ├── gen_config.py       generates config.plist from OpenCore's Sample.plist
│   └── recovery_info.py    gets URL + token from Apple, verifies the image
├── drivers/
│   └── FlashRuntimeMap/    UEFI driver: keeps the SPI flash window runtime-mapped (MIT OR Apache-2.0)
├── kexts/
│   └── RealtekBTFirmware/  Bluetooth firmware loader, ported from Linux btrtl (GPL-2.0-or-later)
├── acpi/                   source of the generated SSDTs, for reference
├── LICENSES/, REUSE.toml   per-file licensing (REUSE)
└── build/                  created by the build, ignored by git
```

`build/smbios.txt` holds the generated serial number. It is git-ignored on purpose. Don't publish it.
