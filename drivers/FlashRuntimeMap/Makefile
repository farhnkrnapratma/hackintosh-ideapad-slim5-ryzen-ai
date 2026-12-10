# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# Builds FlashRuntimeMap.efi on Linux with clang + lld-link (no EDK2).
#   make        build ../../build/drivers/FlashRuntimeMap.efi
#   make test   host tests of the memory map split

ROOT ?= $(abspath ../..)
OUT  ?= $(ROOT)/build/drivers
OBJ  := $(ROOT)/build/obj/FlashRuntimeMap
EFI  := $(OUT)/FlashRuntimeMap.efi

CFLAGS := -target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone \
          -fno-stack-protector -fno-builtin -nostdlib -O2 -std=c11 -Wall -Wextra -Werror

.PHONY: all test clean
all: $(EFI)

$(OBJ) $(OUT):
	mkdir -p $@

$(OBJ)/FlashRuntimeMap.o: src/FlashRuntimeMap.c src/split.h | $(OBJ)
	clang $(CFLAGS) -c $< -o $@

$(EFI): $(OBJ)/FlashRuntimeMap.o | $(OUT)
	lld-link /nologo /subsystem:efi_boot_service_driver /entry:efi_main /nodefaultlib \
	    /machine:x64 /out:$@ $<
	@echo "built $@"

test: | $(OBJ)
	cc -std=c11 -Wall -Wextra -Werror -O2 -o $(OBJ)/test_split tests/test_split.c
	$(OBJ)/test_split

clean:
	rm -rf $(OBJ) $(EFI)
