# References

Guides, software and community projects this work relies on.

## Guides and docs

- [hackintosh.com](https://hackintosh.com/): index of hackintosh guides, Tahoe notes
- [Dortania OpenCore Install Guide](https://dortania.github.io/OpenCore-Install-Guide/): [AMD Zen config](https://dortania.github.io/OpenCore-Install-Guide/AMD/zen.html), [macOS 26 Tahoe](https://dortania.github.io/OpenCore-Install-Guide/extras/tahoe.html), [hardware limitations](https://dortania.github.io/OpenCore-Install-Guide/macos-limits.html)
- [OpenCore Configuration.pdf](https://github.com/acidanthera/OpenCorePkg/blob/master/Docs/Configuration.pdf): every quirk, `.contentVisibility`, slide options
- [OpenCorePkg recovery_urls.txt](https://github.com/acidanthera/OpenCorePkg/blob/master/Utilities/macrecovery/recovery_urls.txt): board IDs per macOS version

## Software used

| Project | Used for |
| --- | --- |
| [OpenCorePkg](https://github.com/acidanthera/OpenCorePkg) | bootloader, `macrecovery.py`, `macserial`, `ocvalidate` |
| [AMD_Vanilla](https://github.com/AMD-OSX/AMD_Vanilla) | kernel patches for AMD CPUs |
| [Lilu](https://github.com/acidanthera/Lilu), [VirtualSMC](https://github.com/acidanthera/VirtualSMC), [RestrictEvents](https://github.com/acidanthera/RestrictEvents), [NVMeFix](https://github.com/acidanthera/NVMeFix), [VoodooPS2](https://github.com/acidanthera/VoodooPS2) | acidanthera kexts |
| [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C) | I²C touchpad |
| [BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM) | BlueToolFixup |
| [SimpleHDA](https://github.com/laobamac/SimpleHDA) | audio on Tahoe |
| [MacKernelSDK](https://github.com/acidanthera/MacKernelSDK), [cctools-port](https://github.com/tpoechtrager/cctools-port), [apple-libdispatch](https://github.com/tpoechtrager/apple-libdispatch) | building kexts on Linux |
| [dmg2img](https://github.com/Lekensteyn/dmg2img), [aria2](https://aria2.github.io/), [ACPICA](https://www.intel.com/content/www/us/en/developer/topic-technology/open/acpica/overview.html) | host tools |

## Community projects

Most of these are very new and tested on one or two machines (checked December 2026). Check commit dates and the exact hardware before trusting any of it.

| Project | What it is | Relevance here |
| --- | --- | --- |
| [Shrewdzl/strix-point-radeon-macos](https://github.com/Shrewdzl/strix-point-radeon-macos) | Tahoe driver stack for the Radeon 880M/890M (Strix Point) | same GPU family, different chip; one verified laptop |
| [m7hta/krackan-radeon-macos](https://github.com/m7hta/krackan-radeon-macos) | fork for Krackan Point (840M/860M) | closest match, but does not list the 820M (`1002:1902`) |
| [NootedRed](https://chefkiss.dev/applehax/nootedred/) | AMD iGPU kext | Vega APUs only, not RDNA |
| [Game-5040/hackintosh-hp-8f06-macos26](https://github.com/Game-5040/hackintosh-hp-8f06-macos26) | HP OMEN 16 with a Zen 5 Ryzen 9 9955HX running Tahoe | proves Zen 5 boots Tahoe; source of `-vi2c-force-polling` and MacBookPro16,2 |
| [Game-5040/acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos) | AMD ACP 6.x microphone driver | the base of `AMDACP70Mic` |
| [watchthelight-labs/WTLWireless](https://github.com/watchthelight-labs/WTLWireless) | MediaTek MT7925 Wi-Fi and Bluetooth on Tahoe | the realistic Wi-Fi option: swap the card |
| [jigyanshu-codes/WTLWireless](https://github.com/jigyanshu-codes/WTLWireless) | fork claiming MT7902/7921/7922 | unverified; upstream says those are not supported |
| [kalkmann/Legion-5600H-Hackintosh](https://github.com/kalkmann/Legion-5600H-Hackintosh), [mikigal/ryzen-hackintosh](https://github.com/mikigal/ryzen-hackintosh) | older Ryzen laptop EFIs | config references |
| [lwfinger/rtw89](https://github.com/lwfinger/rtw89) | Linux driver for the Realtek Wi-Fi | for comparison |
| [AMD OS X forum](https://forum.amd-osx.com/) | the main Ryzentosh community | |

## See also

- [Index](../README.md)

---

← [Repository layout](07-repository-layout.md) · [Index](../README.md) · [Why this laptop is hard](../04-explanation/01-why-this-laptop-is-hard.md) →
