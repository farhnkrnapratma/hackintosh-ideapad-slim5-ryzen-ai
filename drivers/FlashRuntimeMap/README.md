<!--
SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
SPDX-License-Identifier: MIT OR Apache-2.0
-->
# FlashRuntimeMap.efi

A tiny UEFI boot service driver, loaded by OpenCore after `OpenRuntime.efi`.

The Lenovo IdeaPad Slim 5 14AKP10 firmware reports `0x80000000`-`0xFFFFFFFF` (2 GiB) as one runtime MMIO descriptor. That makes macOS's boot.efi ask for a ~2.7 GiB kernel area, so `DevirtualiseMmio` has to strip the runtime flag. But the firmware's variable services read the SPI flash at the top of that window at runtime, and macOS then page-faults on `0xFFD0C04C`.

This driver wraps `gBS->GetMemoryMap`. Because OpenCore installs its own override before loading config drivers, this hook runs outside it, sees the devirtualised map and splits the descriptor so only `0xFE000000`-`0xFFFFFFFF` (32 MiB) is runtime again.

- `src/split.h`: the descriptor split, shared with the tests
- `src/FlashRuntimeMap.c`: the driver (no EDK2; the few UEFI types are declared inline)
- `make` builds `build/drivers/FlashRuntimeMap.efi` with clang + lld-link
- `make test` runs the host tests

See [problem 4 in the troubleshooting chapter](../../docs/11-booting-and-troubleshooting.md#problem-4-kernel-panic-about-04-s-after-start).
