# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# Cross-builds RealtekBTFirmware.kext on Linux.
#   clang  -> Mach-O x86_64 objects, headers from acidanthera/MacKernelSDK
#   ld64   -> from tpoechtrager/cctools-port (lld can't produce kexts)
#
#   make          build the kext (needs LD64 and the firmware files)
#   make objects  compile only, useful without ld64
#   make test     host test of the ported firmware parser

ROOT     ?= $(abspath ../..)
TOOLS    ?= $(ROOT)/build/toolchain
SDK      ?= $(TOOLS)/MacKernelSDK
LD64     ?= $(TOOLS)/bin/x86_64-apple-darwin-ld
FW_DIR   ?= $(ROOT)/build/firmware/rtl_bt
OUT      ?= $(ROOT)/build/kexts
OBJ      := $(ROOT)/build/obj/RealtekBTFirmware

NAME      := RealtekBTFirmware
BUNDLE_ID := io.github.farhnkrnapratma.RealtekBTFirmware
VERSION   := 1.0.0
MIN_OS    := 12.0

CC  := clang
CXX := clang++
TARGET := -target x86_64-apple-macos$(MIN_OS)
KFLAGS := $(TARGET) -mkernel -nostdinc -I$(SDK)/Headers -Isrc -I$(OBJ) \
          -DKERNEL -DKEXT_BUNDLE_ID=$(BUNDLE_ID) -DKEXT_VERSION='"$(VERSION)"' \
          -D__APPLE_CC__=6000 -O2 -Wall -Wextra -Wno-unused-parameter \
          -fno-stack-protector -ffreestanding -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
CFLAGS   := $(KFLAGS) -std=gnu11
CXXFLAGS := $(KFLAGS) -std=gnu++17 -fapple-kext -fno-rtti -fno-exceptions \
            -fno-builtin -Wno-inconsistent-missing-override

SRCS_CXX := src/RealtekBTFirmware.cpp
SRCS_C   := src/rtl_fw.c src/kmod_info.c src/cxa_atexit.c
KMOD_C   := $(SDK)/Library/kmod/c_start.c $(SDK)/Library/kmod/c_stop.c

OBJS := $(OBJ)/RealtekBTFirmware.o $(OBJ)/rtl_fw.o $(OBJ)/kmod_info.o $(OBJ)/cxa_atexit.o \
        $(OBJ)/c_start.o $(OBJ)/c_stop.o $(OBJ)/fw_data.o

KEXT := $(OUT)/$(NAME).kext

.PHONY: all objects test clean
all: $(KEXT)
objects: $(OBJS)

$(OBJ):
	mkdir -p $@

$(OBJ)/fw_data.c: tools/bin2c.py $(FW_DIR)/rtl8922au_fw.bin $(FW_DIR)/rtl8922au_config.bin | $(OBJ)
	python3 -I tools/bin2c.py $@ rtl8922au_fw=$(FW_DIR)/rtl8922au_fw.bin \
	    rtl8922au_config=$(FW_DIR)/rtl8922au_config.bin

$(OBJ)/RealtekBTFirmware.o: src/RealtekBTFirmware.cpp src/*.h | $(OBJ)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OBJ)/%.o: src/%.c src/*.h | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ)/fw_data.o: $(OBJ)/fw_data.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ)/%.o: $(SDK)/Library/kmod/%.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

$(KEXT): $(OBJS) Info.plist.in
	@test -x "$(LD64)" || { echo "ld64 not found at $(LD64). Run scripts/setup-toolchain.sh"; exit 1; }
	rm -rf $@ && mkdir -p $@/Contents/MacOS $@/Contents/Resources
	$(LD64) -kext -arch x86_64 -platform_version macos $(MIN_OS) $(MIN_OS) \
	    -o $@/Contents/MacOS/$(NAME) $(OBJS)
	sed -e 's/@BUNDLE_ID@/$(BUNDLE_ID)/g' -e 's/@VERSION@/$(VERSION)/g' Info.plist.in > $@/Contents/Info.plist
	cp $(FW_DIR)/LICENCE.rtlwifi_firmware.txt $@/Contents/Resources/
	@echo "built $@"

test:
	mkdir -p $(OBJ)
	cc -std=c11 -Wall -Wextra -Werror -O2 -o $(OBJ)/test_rtl_fw tests/test_rtl_fw.c src/rtl_fw.c
	$(OBJ)/test_rtl_fw $(FW_DIR)/rtl8922au_fw.bin $(FW_DIR)/rtl8922au_config.bin

clean:
	rm -rf $(OBJ) $(KEXT)
