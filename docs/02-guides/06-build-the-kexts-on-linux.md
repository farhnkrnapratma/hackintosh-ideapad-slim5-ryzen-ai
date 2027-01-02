# Build the kexts on Linux

Build and test this repository's kexts and UEFI driver on Linux, without Xcode. Use this when you change a driver.

## Prerequisites

- The cross-build packages: clang, lld, llvm, cmake, uuid-dev, libssl-dev ([Prepare the Linux host](01-prepare-the-linux-host.md)).

## Steps

1. **Build the toolchain.** clang can compile for macOS, but the LLVM linker cannot produce a kext (`MH_KEXT_BUNDLE`), so Apple's own `ld64` is built from source. Everything goes into `build/toolchain/`; nothing is installed outside it:

   ```bash
   make toolchain
   ```

   It clones MacKernelSDK, builds apple-libdispatch with cmake, and builds cctools-port against it, which gives `build/toolchain/bin/x86_64-apple-darwin-ld`. It takes a few minutes the first time and skips finished steps later.

2. **Run the host tests.** Each driver keeps its logic in plain C that also compiles on Linux, with tests. The UEFI driver's descriptor split:

   ```bash
   make -C drivers/FlashRuntimeMap test
   ```

   Output:

```text
ok   r == 1
ok   size == 4 * DS
ok   at(m, 1)->phys == 0x80000000 && at(m, 1)->pages == (BASE - 0x80000000) / 4096
ok   !(at(m, 1)->attr & EFI_MEMORY_RUNTIME)
ok   at(m, 2)->phys == BASE && at(m, 2)->pages == (END - BASE) / 4096
ok   at(m, 2)->attr == (EFI_MEMORY_RUNTIME | 0x1) && at(m, 2)->type == 11
ok   at(m, 3)->phys == 0x100000000ULL && at(m, 3)->type == 7
ok   at(m, 0)->phys == 0x100000
ok   at(m, 1)->pages + at(m, 2)->pages == 0x80000
ok   r == 0 && size == 3 * DS
ok   r == -1 && need == 4 * DS && size == 3 * DS && at(m, 1)->pages == 0x80000
ok   r == 0 && size == 4 * DS
all tests passed
```

   The microphone driver's register and ring-buffer arithmetic:

   ```bash
   make -C kexts/AMDACP70Mic test
   ```

   Output:

```text
ok   acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 0) == 0x16000
ok   acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 7) == 0x16038
ok   (ACP7X_DMIC_MEM_WINDOW_START - 0x4000000) / 4096 * 8 == ACP70_DMIC_PTE_SLOT
ok   acp70_pte_lo(0x123456789000ull) == 0x56789000u
ok   acp70_pte_hi(0x123456789000ull) == (0x1234u | 0x80000000u)
ok   acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 8) + 8 <= 0x40000
ok   acp70_new_bytes(1000, 1000, 32768) == 0
ok   acp70_new_bytes(1000, 9192, 32768) == 8192
ok   acp70_new_bytes(0, 100000, 32768) == 32768
ok   acp70_new_bytes(5000, 10, 32768) == 0
ok   acp70_ring_copy(ring, sizeof(ring), cap, sizeof(cap), 32000, 65000, 2000) == 2000
ok   ok
ok   ACP70_PIN_CONFIG_HAS_PDM(4) && ACP70_PIN_CONFIG_HAS_PDM(20)
ok   !ACP70_PIN_CONFIG_HAS_PDM(0) && !ACP70_PIN_CONFIG_HAS_PDM(9) && !ACP70_PIN_CONFIG_HAS_PDM(15)
all tests passed
```

   The Bluetooth parser test (`make -C kexts/RealtekBTFirmware test`) needs the firmware first (`make firmware`). It checks that the parser produces the same upload as Linux: `patch 71301 bytes + config 6 bytes = 71307` in 283 fragments.

3. **Build the kexts and the driver:**

   ```bash
   make kexts drivers
   ```

   The kexts land in `build/kexts/` and `FlashRuntimeMap.efi` in `build/drivers/`. `make efi` picks them up.

4. **Run every check** before committing: the three host tests, `reuse lint` and `ocvalidate`:

   ```bash
   make check
   ```

## How a kext is cross-built

| Step | Tool |
| --- | --- |
| Compile | `clang -target x86_64-apple-macos12.0 -mkernel -fapple-kext -fno-rtti -fno-exceptions` |
| Kernel and IOKit headers | [acidanthera/MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) |
| Start/stop glue | `c_start.c` / `c_stop.c` from MacKernelSDK's `Library/kmod` |
| Link | `ld64` from [tpoechtrager/cctools-port](https://github.com/tpoechtrager/cctools-port) (`ld64.lld` has no `-kext`) |

Upstream LLVM registers C++ static destructors through `__cxa_atexit`, which the kernel does not export. The Bluetooth kext ships a tiny `__cxa_atexit` ([`src/cxa_atexit.c`](../../kexts/RealtekBTFirmware/src/cxa_atexit.c)) that records them and runs them when the kext stops.

## Troubleshooting

- **`make toolchain` stops with an `apt-get install` line:** a build dependency is missing. Run the printed command.
- **Undefined symbols when the kext loads:** check with `llvm-nm -u`; only kernel symbols may be undefined.

## See also

- [Porting drivers](../04-explanation/03-porting-drivers.md): what each driver does and why.

---

← [Troubleshoot the boot](05-troubleshoot-the-boot.md) · [Index](../README.md) · [Make targets and settings](../03-reference/01-make-targets-and-settings.md) →
