# 3. Hardware specs

[← Previous: Host requirements](02-host-requirements.md) · [Index](../README.md) · [Next: Compatibility and limitations →](04-compatibility-and-limitations.md)

All of this was read from the running Linux system (`lscpu`, `lspci -nn`, `lsusb`, `dmidecode`, `/sys/firmware/acpi`). The IDs are what matters when you look for macOS drivers.

## System

| | |
|---|---|
| Vendor | Lenovo |
| Model | IdeaPad Slim 5 14AKP10 |
| Machine type | 83HX |
| Board | LNVNB161216 |
| BIOS | R0CN26WW |
| Firmware | UEFI (no legacy/CSM option), Secure Boot capable |
| Architecture | x86_64 (AMD64) |

## CPU

| | |
|---|---|
| Model | AMD Ryzen AI 5 330 w/ Radeon 820M |
| Codename | Krackan Point 2 |
| Microarchitecture | Zen 5 (mixed Zen 5 + Zen 5c cores) |
| CPUID family / model | 0x1A (26) / 104 |
| Cores / threads | 4 / 8 |
| Clock | 0.6 to 4.56 GHz |
| Cache | L1d 192 KiB, L1i 128 KiB, L2 4 MiB, L3 8 MiB |
| Notable features | AVX2, AVX-512, SHA, AES, AMD-V (SVM) |
| NPU | AMD XDNA (PCI `1022:17f0`), useless under macOS |

## Graphics and display

| | |
|---|---|
| GPU | AMD Radeon 820M, integrated, RDNA 3.5 ("Krackan2"), PCI `1002:1902` |
| Video memory | Shared (UMA). About 4 GB of the 16 GB is reserved for it, so the OS sees ~12 GB |
| Panel | 14", 1920 × 1200, internal eDP |
| HDMI audio | AMD HDMI/DP audio, PCI `1002:1640` |

## Memory

| | |
|---|---|
| Installed | 16 GB |
| Layout | 2 × 8 GB SO-DIMM, SK Hynix |
| Type / speed | DDR5-5600 |

## Storage

| Device | Model | Interface | PCI ID |
|---|---|---|---|
| `nvme0n1` | WD PC SN5000S 512 GB (M.2 2242, DRAM-less) | NVMe | `15b7:5035` |
| `nvme1n1` | Intel SSD 760p 512 GB (SSDPEKKF512G8L) | NVMe | `8086:f1a6` |
| SD card | O2 Micro OZ711 card reader | PCIe | `1217:8621` |

The laptop shipped with one drive. The second NVMe was added later and is the planned macOS target.

## Networking

| | |
|---|---|
| Wi-Fi | Realtek RTL8922AE, Wi-Fi 7 (802.11be), PCI `10ec:8922` |
| Bluetooth | Realtek, USB `0bda:d922` |
| Ethernet | none built in |

## Audio

| | |
|---|---|
| Codec | Conexant SN6140 (HDA) |
| Controller | AMD "Ryzen HD Audio", PCI `1022:15e3` |
| Microphones | digital mics on the AMD Audio Coprocessor (ACP, PDM), PCI `1022:15e2` |

## Input

| | |
|---|---|
| Keyboard | PS/2 (`PNP0303`) through the embedded controller |
| Touchpad | ELAN06FA, I²C HID (`04F3:327E`), on `\_SB.I2CA` (AMD I²C controller `AMDI0010`) |
| Other I²C | ITE8353 (sensor) |

## Other

| | |
|---|---|
| Webcam | Chicony Integrated Camera, USB `04f2:b829` |
| USB controllers | 4 × AMD xHCI (Krackan2) |
| Battery | 60 Wh Li-polymer (COSMX L24X3PK1) |

## A note about DMI

If you boot Linux through OpenCore, `dmidecode` reports the Mac model OpenCore pretends to be ("Acidanthera", "MacBook Pro") instead of Lenovo. OpenCore injects its SMBIOS into every OS it starts. The values above come from a normal boot.
