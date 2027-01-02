# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# One entry point for the whole build, from a clean Linux host to a USB stick.
#
#   make deps-check         what's missing on this host, and how to install it
#   make image              toolchain -> firmware -> kexts -> EFI -> recovery
#   make usb DEV=/dev/sdX   erase the stick and write everything to it
#
# Run `make help` for the full list.

SHELL   := /bin/bash
ROOT    := $(CURDIR)
BUILD   := $(ROOT)/build
SCRIPTS := $(ROOT)/scripts
KEXTS   := kexts/RealtekBTFirmware
LD64    := $(BUILD)/toolchain/bin/x86_64-apple-darwin-ld
OUT     := $(BUILD)/out

# How the scripts get root (password prompt). Default pkexec; for example
#   make usb DEV=/dev/sdb PRIV_CMD=sudo      or      export PRIV_CMD=doas
PRIV_CMD ?= pkexec
export PRIV_CMD

# command:package pairs checked by deps-check
HOST_DEPS := \
  curl:curl unzip:unzip python3:python3 git:git make:make \
  iasl:acpica-tools sgdisk:gdisk mkfs.vfat:dosfstools lsblk:util-linux \
  uuidgen:uuid-runtime aria2c:aria2 dmg2img:dmg2img \
  clang:clang clang++:clang ld64.lld:lld llvm-ar:llvm cmake:cmake
HOST_HEADERS := \
  /usr/include/uuid/uuid.h:uuid-dev \
  /usr/include/openssl/sha.h:libssl-dev

.DEFAULT_GOAL := help
.PHONY: help deps-check toolchain firmware kexts drivers efi recovery image usb usb-efi check clean distclean

help:
	@echo "Targets:"
	@echo "  deps-check        list missing host packages and the command to install them"
	@echo "  toolchain         MacKernelSDK + ld64 (cctools-port) in build/toolchain"
	@echo "  firmware          Realtek RTL8922A Bluetooth firmware, SHA-256 checked"
	@echo "  kexts             build and test our kexts into build/kexts"
	@echo "  drivers           build our UEFI drivers (FlashRuntimeMap.efi) into build/drivers"
	@echo "  efi               OpenCore EFI + config.plist (adds build/kexts if present)"
	@echo "  recovery          macOS Tahoe recovery download + HFS+ image"
	@echo "  image             everything above, in order; ready to flash"
	@echo "  usb DEV=/dev/sdX  ERASE DEV and write the USB (asks for your password)"
	@echo "  usb-efi DEV=...    replace only EFI/ on an already flashed USB (keeps the recovery image and logs)"
	@echo "  check             download checksum self-check, kext host tests, reuse lint, ocvalidate"
	@echo "  clean             remove build outputs, keep downloads and the toolchain"
	@echo "  distclean         remove everything in build/ except smbios.txt"
	@echo ""
	@echo "Root steps ask for a password through PRIV_CMD (default pkexec)."
	@echo "Pick another one with e.g. PRIV_CMD=sudo, PRIV_CMD=doas, PRIV_CMD=please, PRIV_CMD=run0."

deps-check:
	@missing=(); \
	for d in $(HOST_DEPS); do command -v $${d%%:*} >/dev/null || missing+=($${d#*:}); done; \
	for d in $(HOST_HEADERS); do [[ -e $${d%%:*} ]] || missing+=($${d#*:}); done; \
	command -v reuse >/dev/null || echo "note: 'reuse' not found (optional, for make check): uv tool install reuse"; \
	command -v $(firstword $(PRIV_CMD)) >/dev/null || echo "note: PRIV_CMD='$(PRIV_CMD)' not found; install it or pick another (PRIV_CMD=sudo|doas|please|run0)"; \
	if (($${#missing[@]})); then \
	  echo "Missing host packages: $$(printf '%s\n' "$${missing[@]}" | sort -u | tr '\n' ' ')"; \
	  echo "Install with:"; \
	  echo "  $(PRIV_CMD) apt-get install -y $$(printf '%s\n' "$${missing[@]}" | sort -u | tr '\n' ' ')"; \
	  exit 1; \
	else echo "All host dependencies are installed."; fi

$(LD64):
	$(SCRIPTS)/setup-toolchain.sh

toolchain: $(LD64)

firmware:
	$(SCRIPTS)/fetch-firmware.sh

kexts: toolchain firmware
	$(MAKE) -C $(KEXTS) ROOT=$(ROOT) test all
	$(MAKE) -C kexts/AMDACP70Mic ROOT=$(ROOT) test all

drivers:
	$(MAKE) -C drivers/FlashRuntimeMap ROOT=$(ROOT) test all

efi:
	$(SCRIPTS)/build-usb.sh efi

recovery:
	$(SCRIPTS)/build-usb.sh recovery

# Sequential on purpose: efi has to see the freshly built kexts.
image:
	$(MAKE) kexts
	$(MAKE) drivers
	$(MAKE) efi
	$(MAKE) recovery
	@echo "Image ready in $(OUT). Next: make usb DEV=/dev/sdX"

usb-efi:
	@[[ -n "$(DEV)" ]] || { echo "Usage: make usb-efi DEV=/dev/sdX  (replaces EFI/ only)"; exit 1; }
	$(SCRIPTS)/build-usb.sh update-efi $(DEV)

usb:
	@[[ -n "$(DEV)" ]] || { echo "Usage: make usb DEV=/dev/sdX  (this ERASES the device)"; exit 1; }
	$(SCRIPTS)/build-usb.sh flash $(DEV)

check:
	$(SCRIPTS)/test-build-usb.sh
	$(MAKE) -C $(KEXTS) ROOT=$(ROOT) test
	$(MAKE) -C drivers/FlashRuntimeMap ROOT=$(ROOT) test
	$(MAKE) -C kexts/AMDACP70Mic ROOT=$(ROOT) test
	@if command -v reuse >/dev/null; then reuse lint; else echo "reuse not installed, skipping (uv tool install reuse)"; fi
	@ov=$$(find $(BUILD)/work/OpenCore/Utilities/ocvalidate -name ocvalidate.linux 2>/dev/null | head -1); \
	if [[ -n "$$ov" && -f $(OUT)/EFI/OC/config.plist ]]; then chmod +x "$$ov"; "$$ov" $(OUT)/EFI/OC/config.plist; \
	else echo "no built config.plist yet, skipping ocvalidate"; fi

clean:
	rm -rf $(OUT) $(BUILD)/obj $(BUILD)/kexts

distclean:
	find $(BUILD) -mindepth 1 -maxdepth 1 ! -name smbios.txt -exec rm -rf {} +
	@echo "Kept build/smbios.txt so the generated serial number stays the same."
