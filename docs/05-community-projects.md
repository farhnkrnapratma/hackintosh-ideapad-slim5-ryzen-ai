# 5. Community projects

[← Previous: Compatibility and limitations](04-compatibility-and-limitations.md) · [Index](../README.md) · [Next: ACPI →](06-acpi.md)

A list of what turned up while researching AMD laptop hackintoshes (December 2026). Most of this is very new and tested on one or two machines. Check commit dates and the exact hardware before trusting any of it.

## Where it started

[hackintosh.com](https://hackintosh.com/) links the usual install guides. The useful facts from it:

- macOS 26 Tahoe is the last macOS that can run on a hackintosh.
- Guides on the site cover Tahoe updates up to 26.6.2.
- Tahoe's hardware support is "significantly more limited" than Sequoia's, with "significant roadblocks for audio, graphics, Wi-Fi, and Bluetooth".

From there, [Dortania's OpenCore guide](https://dortania.github.io/OpenCore-Install-Guide/) is the reference for config values, and its [Tahoe page](https://dortania.github.io/OpenCore-Install-Guide/extras/tahoe.html) lists what changed.

## GPU drivers for RDNA 3.5 iGPUs

| Project | What it is | Relevance here |
|---|---|---|
| [Shrewdzl/strix-point-radeon-macos](https://github.com/Shrewdzl/strix-point-radeon-macos) | Open-source Tahoe driver stack for the Radeon 880M/890M (Strix Point): Metal, video decode/encode, HDMI | Same GPU family as the 820M, but a different chip. Preview release verified on one laptop. Code is AI-generated per its README, with a noncommercial license on parts. |
| [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos) | Fork of the above for Krackan Point (840M/860M, GC 11.5.2) | Closest match, but it doesn't mention the 820M or PCI ID `1002:1902`, and it was days old with no test reports when checked. |
| [NootedRed](https://chefkiss.dev/applehax/nootedred/) | The well-known AMD iGPU kext | Vega-based APUs only. Its docs say RDNA APUs are not supported. |

## A Zen 5 laptop that runs Tahoe

[Game-5040/hackintosh-hp-8f06-macos26](https://github.com/Game-5040/hackintosh-hp-8f06-macos26) is an HP OMEN 16 with a Ryzen 9 9955HX. It runs Tahoe 26.7.x with Wi-Fi, Bluetooth, audio, an internal mic, battery and AirDrop working, but no sleep. It's in Chinese and very detailed.

Why it matters:

- It proves a **Zen 5 CPU can boot Tahoe** with the usual AMD approach.
- Its graphics come from an NVIDIA dGPU with a community driver, so it says nothing about AMD iGPUs.
- The author wrote a driver for the **AMD ACP microphone** block: [acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos). This laptop has the same kind of ACP (`1022:15e2`).
- It uses VoodooI2C with `-vi2c-force-polling` on AMD, which is where the same boot-arg in this config comes from.
- Its SMBIOS is MacBookPro16,2, same as here.

## Wi-Fi and Bluetooth

| Project | Hardware |
|---|---|
| [watchthelight-labs/WTLWireless](https://github.com/watchthelight-labs/WTLWireless) | MediaTek MT7925 (Wi-Fi 7 + BT), with the native Wi-Fi menu on Tahoe |
| [jigyanshu-codes/WTLWireless](https://github.com/jigyanshu-codes/WTLWireless) | Fork that claims MediaTek MT7902 / MT7921 / MT7922 support. Upstream WTLWireless says those cards are not supported, so treat this as unverified. |

Nothing exists for Realtek RTL8922AE, so swapping the M.2 card is the only way to get built-in wireless.

## Other Ryzen laptop EFIs (older chips, useful as config references)

- [kalkmann/Legion-5600H-Hackintosh](https://github.com/kalkmann/Legion-5600H-Hackintosh): Lenovo Legion 5, Ryzen 5600H + RX 6600M, Tahoe
- [mikigal/ryzen-hackintosh](https://github.com/mikigal/ryzen-hackintosh): generic Ryzen EFI
- GitHub topics: [hackintosh-tahoe](https://github.com/topics/hackintosh-tahoe), [ryzentosh](https://github.com/topics/ryzentosh?o=desc&s=updated)
- Forum: [AMD OS X](https://forum.amd-osx.com/), the main Ryzentosh community

## Core pieces used by this repo

- [OpenCorePkg](https://github.com/acidanthera/OpenCorePkg): bootloader, `macrecovery.py`, `macserial`, `ocvalidate`
- [AMD_Vanilla](https://github.com/AMD-OSX/AMD_Vanilla): kernel patches for AMD CPUs
- acidanthera kexts: Lilu, VirtualSMC, RestrictEvents, NVMeFix, VoodooPS2
- [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C): I²C touchpads
