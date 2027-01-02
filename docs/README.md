# Documentation

Notes and scripts for installing macOS Tahoe on a Lenovo IdeaPad Slim 5 14AKP10 (AMD Ryzen AI 5 330) from Linux. New here? Read Getting started from the top.

## Getting started

| Page | Use this when |
| --- | --- |
| [Before you start](01-getting-started/01-before-you-start.md) | You want to know what works, what you need, and whether to try at all |
| [Build and boot the installer](01-getting-started/02-build-and-boot-the-installer.md) | You want to go from a clean checkout to macOS Recovery, step by step |

## Guides

| Page | Use this when |
| --- | --- |
| [Prepare the Linux host](02-guides/01-prepare-the-linux-host.md) | You need to install the build dependencies or choose how the scripts get root |
| [Download the recovery image](02-guides/02-download-the-recovery-image.md) | The macOS download is slow or fails, or you want another macOS version |
| [Write the USB](02-guides/03-write-the-usb.md) | You write, check or update the USB stick |
| [Read the boot logs](02-guides/04-read-the-boot-logs.md) | A boot failed and you want to see why, or collect diagnostics from Recovery |
| [Troubleshoot the boot](02-guides/05-troubleshoot-the-boot.md) | You have an error or a log line and want the fix |
| [Build the kexts on Linux](02-guides/06-build-the-kexts-on-linux.md) | You change a driver and want to build and test it |

## Reference

| Page | Use this when |
| --- | --- |
| [Make targets and settings](03-reference/01-make-targets-and-settings.md) | You need a target, a variable or a file in `build/` |
| [Host tools](03-reference/02-host-tools.md) | You want to know why a package is needed |
| [Compatibility](03-reference/03-compatibility.md) | You want the status of a component |
| [OpenCore config](03-reference/04-opencore-config.md) | You need a quirk, kext, boot argument or SMBIOS detail |
| [Hardware specs](03-reference/05-hardware-specs.md) | You need a component's model or PCI/USB ID |
| [ACPI](03-reference/06-acpi.md) | You work on the SSDTs or the DSDT |
| [Repository layout](03-reference/07-repository-layout.md) | You look for a script, driver or kext |
| [References](03-reference/08-references.md) | You want the guides, software and community projects used |

## Explanation

| Page | Use this when |
| --- | --- |
| [Why this laptop is hard](04-explanation/01-why-this-laptop-is-hard.md) | You want to understand the limits, and the alternatives |
| [How the boot was fixed](04-explanation/02-how-the-boot-was-fixed.md) | You want the story behind `DevirtualiseMmio`, `FlashRuntimeMap` and the DMG boot |
| [Porting drivers](04-explanation/03-porting-drivers.md) | You want to know how the Bluetooth, microphone and audio drivers work |
| [GPU and Wi-Fi feasibility](04-explanation/04-gpu-and-wifi-feasibility.md) | You wonder whether the GPU or Wi-Fi can be ported, and at what cost |
| [Status and next steps](04-explanation/05-status-and-next-steps.md) | You want to know where the project stands and what is left |
