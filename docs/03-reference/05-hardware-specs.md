# Hardware specs

Every component of the Lenovo IdeaPad Slim 5 14AKP10, with the PCI and USB IDs that matter when you look for macOS drivers. Read from the running Linux system (`lscpu`, `lspci -nn`, `lsusb`, `dmidecode`, `/sys/firmware/acpi`).

## System

| | |
| --- | --- |
| Vendor, model | Lenovo IdeaPad Slim 5 14AKP10 |
| Machine type | 83HX |
| Board | LNVNB161216 |
| BIOS | R0CN26WW |
| Firmware | UEFI (no legacy/CSM option), Secure Boot capable |

## CPU

| | |
| --- | --- |
| Model | AMD Ryzen AI 5 330 w/ Radeon 820M |
| Codename | Krackan Point 2 |
| Microarchitecture | Zen 5 (mixed Zen 5 + Zen 5c cores) |
| CPUID family / model | 0x1A (26) / 104 |
| Cores / threads | 4 / 8 |
| Clock | 0.6 to 4.56 GHz |
| Cache | L1d 192 KiB, L1i 128 KiB, L2 4 MiB, L3 8 MiB |
| Features | AVX2, AVX-512, SHA, AES, AMD-V (SVM) |
| NPU | AMD XDNA, PCI `1022:17f0` |

## Graphics and display

| | |
| --- | --- |
| GPU | AMD Radeon 820M, integrated, RDNA 3.5 (Krackan2), PCI `1002:1902` |
| Video memory | shared; about 4 GB of the 16 GB is reserved, so the OS sees ~12 GB |
| Panel | 14", 1920 × 1200, internal eDP |
| HDMI audio | AMD HDMI/DP audio, PCI `1002:1640` |

## Memory and storage

| | |
| --- | --- |
| Memory | 16 GB, 2 × 8 GB SO-DIMM, SK Hynix, DDR5-5600 |
| `nvme0n1` | WD PC SN5000S 512 GB (M.2 2242, DRAM-less), PCI `15b7:5035` |
| `nvme1n1` | Intel SSD 760p 512 GB, PCI `8086:f1a6`; added later, the planned macOS target |
| SD card | O2 Micro OZ711, PCI `1217:8621` |

## Networking, audio and input

| | |
| --- | --- |
| Wi-Fi | Realtek RTL8922AE, Wi-Fi 7, PCI `10ec:8922` |
| Bluetooth | Realtek, USB `0bda:d922` |
| Ethernet | none built in |
| Audio codec | Conexant SN6140 (HDA) on AMD Ryzen HD Audio, PCI `1022:15e3` |
| Microphones | digital mics on the AMD Audio Coprocessor (ACP 7.x, PDM), PCI `1022:15e2` rev 0x72 |
| Keyboard | PS/2 (`PNP0303`) through the embedded controller |
| Touchpad | ELAN06FA, I²C HID (`04F3:327E`), on `\_SB.I2CA` (AMD I²C `AMDI0010`) |
| Webcam | Chicony Integrated Camera, USB `04f2:b829` |
| USB controllers | 4 × AMD xHCI |
| Battery | 60 Wh Li-polymer |

## A note about DMI

If you boot Linux through OpenCore, `dmidecode` reports the Mac model OpenCore pretends to be instead of Lenovo, because OpenCore injects its SMBIOS into every OS it starts. The values above come from a normal boot.

## See also

- [Compatibility](03-compatibility.md)

---

← [OpenCore config](04-opencore-config.md) · [Index](../README.md) · [ACPI](06-acpi.md) →
