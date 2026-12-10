# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# Cross-builds AMDACP70Mic.kext on Linux, same toolchain as RealtekBTFirmware.
#   make          build the kext
#   make objects  compile only
#   make test     host tests of the pure logic (acp70_logic.h)

ROOT     ?= $(abspath ../..)
TOOLS    ?= $(ROOT)/build/toolchain
SDK      ?= $(TOOLS)/MacKernelSDK
LD64     ?= $(TOOLS)/bin/x86_64-apple-darwin-ld
OUT      ?= $(ROOT)/build/kexts
OBJ      := $(ROOT)/build/obj/AMDACP70Mic

NAME      := AMDACP70Mic
BUNDLE_ID := io.github.farhnkrnapratma.AMDACP70Mic
VERSION   := 0.1.0
MIN_OS    := 12.0

CC  := clang
CXX := clang++
KFLAGS := -target x86_64-apple-macos$(MIN_OS) -mkernel -nostdinc -I$(SDK)/Headers \
          -Isrc -Iregs -DKERNEL -DKEXT_BUNDLE_ID=$(BUNDLE_ID) -DKEXT_VERSION='"$(VERSION)"' \
          -D__APPLE_CC__=6000 -O2 -Wall -Wextra -Wno-unused-parameter \
          -fno-stack-protector -ffreestanding -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0
CFLAGS   := $(KFLAGS) -std=gnu11
CXXFLAGS := $(KFLAGS) -std=gnu++17 -fapple-kext -fno-rtti -fno-exceptions \
            -fno-builtin -Wno-inconsistent-missing-override

OBJS := $(OBJ)/AMDACP70Mic.o $(OBJ)/kmod_info.o $(OBJ)/cxa_atexit.o \
        $(OBJ)/c_start.o $(OBJ)/c_stop.o
KEXT := $(OUT)/$(NAME).kext

.PHONY: all objects test clean
all: $(KEXT)
objects: $(OBJS)

$(OBJ):
	mkdir -p $@

$(OBJ)/AMDACP70Mic.o: src/AMDACP70Mic.cpp src/*.h regs/*.h | $(OBJ)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OBJ)/%.o: src/%.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ)/%.o: $(SDK)/Library/kmod/%.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

$(KEXT): $(OBJS) Info.plist.in
	@test -x "$(LD64)" || { echo "ld64 not found at $(LD64). Run: make toolchain"; exit 1; }
	rm -rf $@ && mkdir -p $@/Contents/MacOS
	$(LD64) -kext -arch x86_64 -platform_version macos $(MIN_OS) $(MIN_OS) \
	    -o $@/Contents/MacOS/$(NAME) $(OBJS)
	sed -e 's/@BUNDLE_ID@/$(BUNDLE_ID)/g' -e 's/@VERSION@/$(VERSION)/g' Info.plist.in > $@/Contents/Info.plist
	@echo "built $@"

test:
	mkdir -p $(OBJ)
	cc -std=c11 -Wall -Wextra -Werror -O2 -Isrc -Iregs -o $(OBJ)/test_logic tests/test_logic.c
	$(OBJ)/test_logic

clean:
	rm -rf $(OBJ) $(KEXT)
