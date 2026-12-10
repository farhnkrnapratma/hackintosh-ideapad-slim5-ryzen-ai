#!/usr/bin/env bash
# =============================================================================
#  build-usb.sh - build an OpenCore + macOS Tahoe recovery USB from Linux
#
#  Target : Lenovo IdeaPad Slim 5 14AKP10 (83HX), Ryzen AI 5 330, Radeon 820M
#  Status : EXPERIMENTAL. AMD laptops are not officially supported by Dortania.
#
#  Usually driven by the top-level Makefile (`make image`, `make usb`).
#
#  Usage:
#    ./build-usb.sh efi                OpenCore, kexts, SSDTs, config.plist (+ ocvalidate)
#    ./build-usb.sh recovery           macOS recovery download + HFS+ image
#    ./build-usb.sh build              efi + recovery (touches no disk)
#    ./build-usb.sh flash /dev/sdX     WIPE /dev/sdX and write the USB
#                                      (asks for your password through $PRIV_CMD)
#    ./build-usb.sh all                build, then pick the USB interactively
#
#  Our own kexts (build/kexts/*.kext, from `make kexts`) are added to the EFI
#  automatically when present.
#
#  Optional environment variables:
#    OC_BUILD=DEBUG|RELEASE   default DEBUG (writes boot logs to the USB)
#    MACOS_BOARD / MACOS_OS   default Tahoe: Mac-CFF7D910A743CAAF / latest
#    EXTRA_BOOTARGS="npci=0x3000 ..."
#    GITHUB_TOKEN             avoids GitHub API rate limits
#    PRIV_CMD="sudo"          how to get root (default pkexec; also doas, please,
#                             run0, "sudo -E", ...)
# =============================================================================
set -Eeuo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
WORK="$ROOT/build/work"    # raw downloads (untrusted data, kept away from the scripts)
OUT="$ROOT/build/out"      # results: EFI/, com.apple.recovery.boot/, BaseSystem.hfs
OC_BUILD="${OC_BUILD:-DEBUG}"
MACOS_BOARD="${MACOS_BOARD:-Mac-CFF7D910A743CAAF}"   # Tahoe (OpenCorePkg recovery_urls.txt)
MACOS_OS="${MACOS_OS:-latest}"
# -shdavd: SimpleHDA generic (VoodooHDA) backend. AppleALC has no layout for this
# laptop's Conexant SN6140 (codec 0x14f11f87), so the native AppleHDA mode is out.
BASE_BOOTARGS="-v keepsyms=1 debug=0x100 -lilubetaall -vi2c-force-polling revpatch=sbvmm -shdavd shda-lang=en"
BOOTARGS="$BASE_BOOTARGS ${EXTRA_BOOTARGS:-}"

c_b=$'\e[1m'; c_r=$'\e[31m'; c_g=$'\e[32m'; c_y=$'\e[33m'; c_0=$'\e[0m'
log()  { printf '%s==>%s %s\n' "$c_g$c_b" "$c_0" "$*"; }
warn() { printf '%s[!]%s %s\n' "$c_y$c_b" "$c_0" "$*" >&2; }
die()  { printf '%s[x]%s %s\n' "$c_r$c_b" "$c_0" "$*" >&2; exit 1; }
trap 'die "Failed at line $LINENO: $BASH_COMMAND"' ERR

# How to get root: pkexec by default, override with PRIV_CMD (sudo, doas,
# please, run0, "sudo -E", ...). Split into words so options work too.
PRIV_CMD="${PRIV_CMD:-pkexec}"
read -r -a PRIV <<< "$PRIV_CMD"

need_priv() {
  command -v "${PRIV[0]}" >/dev/null ||
    die "PRIV_CMD='$PRIV_CMD' not found. Install it or set PRIV_CMD to sudo, doas, please, ..."
}

priv() {  # run a command as root
  if [[ $EUID -eq 0 ]]; then "$@"
  else need_priv; "${PRIV[@]}" "$@"; fi
}

# -----------------------------------------------------------------------------
need_tools() {
  local missing=()
  for t in curl unzip python3 iasl sgdisk mkfs.vfat lsblk uuidgen aria2c dmg2img; do
    command -v "$t" >/dev/null || missing+=("$t")
  done
  if ((${#missing[@]})); then
    warn "Missing tools: ${missing[*]}"
    log "Installing dependencies with apt..."
    priv apt-get update -qq
    priv apt-get install -y -qq curl unzip python3 acpica-tools gdisk dosfstools \
      util-linux uuid-runtime aria2 dmg2img
  fi
}

gh_asset() {  # gh_asset owner/repo regex -> download URL of the matching latest-release asset
  local auth=()
  [[ -n "${GITHUB_TOKEN:-}" ]] && auth=(-H "Authorization: Bearer $GITHUB_TOKEN")
  curl -fsSL "${auth[@]}" "https://api.github.com/repos/$1/releases/latest" |
    python3 -I -c 'import json,re,sys
d=json.load(sys.stdin); rx=re.compile(sys.argv[1])
u=[a["browser_download_url"] for a in d.get("assets",[]) if rx.search(a["name"])]
print(u[0] if u else "")' "$2"
}

fetch_zip() {  # fetch_zip name (url | gh:owner/repo:regex) -> extracted into $WORK/name/
  local name="$1" url="$2" dir="$WORK/$1"
  if [[ -d "$dir" && -f "$dir/.ok" ]]; then log "$name: cached"; return; fi
  if [[ "$url" == gh:* ]]; then
    local spec="${url#gh:}"
    url="$(gh_asset "${spec%%:*}" "${spec#*:}")" ||
      die "GitHub API request failed (rate limit?). Wait an hour or set GITHUB_TOKEN."
  fi
  [[ -n "$url" ]] || die "No download URL for $name"
  rm -rf "$dir"; mkdir -p "$dir"
  log "$name <- $url"
  curl -fsSL --retry 3 -o "$dir/pkg.zip" "$url"
  unzip -q -o "$dir/pkg.zip" -d "$dir"
  touch "$dir/.ok"
}

# -----------------------------------------------------------------------------
download_all() {
  mkdir -p "$WORK"
  fetch_zip OpenCore       "gh:acidanthera/OpenCorePkg:OpenCore-.*-$OC_BUILD\\.zip$"
  fetch_zip Lilu           "gh:acidanthera/Lilu:RELEASE\.zip$"
  fetch_zip VirtualSMC     "gh:acidanthera/VirtualSMC:RELEASE\.zip$"
  fetch_zip RestrictEvents "gh:acidanthera/RestrictEvents:RELEASE\.zip$"
  fetch_zip NVMeFix        "gh:acidanthera/NVMeFix:RELEASE\.zip$"
  fetch_zip VoodooPS2      "gh:acidanthera/VoodooPS2:RELEASE\.zip$"
  fetch_zip VoodooI2C      "gh:VoodooI2C/VoodooI2C:RELEASE\.zip$"
  fetch_zip BrcmPatchRAM    "gh:acidanthera/BrcmPatchRAM:RELEASE\.zip$"
  # SimpleHDA (laobamac, all rights reserved) is downloaded from its own release
  # at build time and only ends up on the USB. It is never stored in this repo.
  fetch_zip SimpleHDA       "gh:laobamac/SimpleHDA:RELEASE\.zip$"
  fetch_zip AppleMCEReporterDisabler \
    "https://github.com/acidanthera/bugtracker/files/3703498/AppleMCEReporterDisabler.kext.zip"
  if [[ ! -f "$WORK/patches.plist" ]]; then
    log "AMD_Vanilla patches.plist"
    curl -fsSL -o "$WORK/patches.plist" \
      https://raw.githubusercontent.com/AMD-OSX/AMD_Vanilla/master/patches.plist
  fi
}

download_recovery() {  # handled by download-recovery.sh (aria2c / wget / curl)
  REC_DIR="$OUT/com.apple.recovery.boot" "$HERE/download-recovery.sh"
}

# Convert BaseSystem.dmg into a raw HFS+ image. Booting the DMG directly loads the whole
# ~1 GB image as a ramdisk, and on this laptop boot.efi cannot find enough contiguous
# memory below 4 GB for it (STOP 0x16, "No slide values are usable"). Booting from a real
# HFS+ partition avoids the ramdisk entirely.
extract_basesystem() {
  local dmg="$OUT/com.apple.recovery.boot/BaseSystem.dmg" img="$OUT/BaseSystem.hfs"
  if [[ -f "$img" && "$img" -nt "$dmg" ]]; then log "BaseSystem.hfs already exists"; return; fi
  local n
  n="$(dmg2img -l "$dmg" 2>&1 | awk -F'[ :]+' '/Apple_HFS/{print $2; exit}')"
  [[ -n "$n" ]] || die "No Apple_HFS partition found in BaseSystem.dmg"
  log "Extracting HFS+ partition #$n from BaseSystem.dmg -> $img"
  dmg2img -s -p "$n" -i "$dmg" -o "$img.tmp"
  [[ "$(head -c 1026 "$img.tmp" | tail -c 2)" == "H+" ]] || die "Extracted image is not HFS+"
  mv "$img.tmp" "$img"
}

# -----------------------------------------------------------------------------
write_ssdts() {  # SSDTs for this laptop (checked against the 83HX DSDT, BIOS R0CN26WW)
  local acpi="$1" src="$WORK/ssdt-src"; mkdir -p "$src"
  local threads; threads="$(nproc --all)"

  # Sanity-check the ACPI paths against the live DSDT (one password prompt at most).
  if priv cat /sys/firmware/acpi/tables/DSDT > "$src/DSDT.aml" 2>/dev/null &&
     (cd "$src" && iasl -d DSDT.aml >/dev/null 2>&1); then
    grep -q 'Device (LPC0)' "$src/DSDT.dsl" && grep -q 'Device (EC0)' "$src/DSDT.dsl" ||
      warn "DSDT has no \\_SB.PCI0.LPC0.EC0; SSDT-EC-USBX may need changes"
    threads="$(grep -c '"ACPI0007"' "$src/DSDT.dsl" || echo "$threads")"
  else
    warn "Could not read the DSDT; using built-in paths and nproc=$threads"
  fi
  log "SSDTs: EC+USBX (LPC0), CPUR ($threads ACPI0007 devices -> Processor objects)"

  # 1) Fake EC device + USBX power properties. On laptops the real EC0 stays enabled.
  cat > "$src/SSDT-EC-USBX.dsl" <<'EOF'
DefinitionBlock ("", "SSDT", 2, "HACK", "ECUSBX", 0x00001000)
{
    External (_SB_.PCI0.LPC0, DeviceObj)
    External (_SB_.USBX, DeviceObj)
    Scope (\_SB.PCI0.LPC0)
    {
        Device (EC)
        {
            Name (_HID, "ACID0001")
            Method (_STA, 0, NotSerialized)
            {
                If (_OSI ("Darwin")) { Return (0x0F) }
                Return (Zero)
            }
        }
    }
    If (!CondRefOf (\_SB.USBX))
    {
        Scope (\_SB)
        {
            Device (USBX)
            {
                Name (_ADR, Zero)
                Method (_DSM, 4, NotSerialized)
                {
                    If ((Arg2 == Zero)) { Return (Buffer (One) { 0x03 }) }
                    Return (Package (0x08)
                    {
                        "kUSBSleepPowerSupply", 0x13EC,
                        "kUSBSleepPortCurrentLimit", 0x0834,
                        "kUSBWakePowerSupply", 0x13EC,
                        "kUSBWakePortCurrentLimit", 0x0834
                    })
                }
                Method (_STA, 0, NotSerialized)
                {
                    If (_OSI ("Darwin")) { Return (0x0F) }
                    Return (Zero)
                }
            }
        }
    }
}
EOF

  # 2) The firmware declares CPUs as Device(ACPI0007) under \_SB.PLTF, but macOS
  #    expects legacy Processor() objects. Add them, visible to macOS only.
  {
    echo 'DefinitionBlock ("", "SSDT", 2, "HACK", "CPUR", 0x00001000)'
    echo '{'
    echo '    Scope (\_SB)'
    echo '    {'
    for ((i = 0; i < threads; i++)); do
      printf '        Processor (CP%02X, 0x%02X, 0x00000810, 0x06)\n' "$i" "$i"
      echo   '        {'
      echo   '            Name (_HID, "ACPI0007")'
      printf '            Name (_UID, 0x%02X)\n' "$i"
      echo   '            Method (_STA, 0, NotSerialized)'
      echo   '            {'
      echo   '                If (_OSI ("Darwin")) { Return (0x0F) }'
      echo   '                Return (Zero)'
      echo   '            }'
      echo   '        }'
    done
    echo '    }'
    echo '}'
  } > "$src/SSDT-CPUR.dsl"

  for f in SSDT-EC-USBX SSDT-CPUR; do
    iasl -vw 3168 -p "$acpi/$f" "$src/$f.dsl" >/dev/null || die "iasl failed on $f"
  done
}

# -----------------------------------------------------------------------------
assemble_efi() {
  local ocz="$WORK/OpenCore" efi="$OUT/EFI"
  rm -rf "$efi"; mkdir -p "$efi/BOOT" "$efi/OC"/{ACPI,Drivers,Kexts,Tools,Resources}
  cp "$ocz/X64/EFI/BOOT/BOOTx64.efi" "$efi/BOOT/"
  cp "$ocz/X64/EFI/OC/OpenCore.efi"  "$efi/OC/"
  for d in OpenRuntime.efi OpenHfsPlus.efi ResetNvramEntry.efi; do
    cp "$ocz/X64/EFI/OC/Drivers/$d" "$efi/OC/Drivers/"
  done
  cp "$ocz/X64/EFI/OC/Tools/OpenShell.efi" "$efi/OC/Tools/" 2>/dev/null || true

  local K="$efi/OC/Kexts"
  cp -R "$WORK/Lilu/Lilu.kext"                              "$K/"
  cp -R "$WORK/VirtualSMC/Kexts/VirtualSMC.kext"            "$K/"
  cp -R "$WORK/VirtualSMC/Kexts/SMCBatteryManager.kext"     "$K/"
  cp -R "$WORK/RestrictEvents/RestrictEvents.kext"          "$K/"
  cp -R "$WORK/NVMeFix/NVMeFix.kext"                        "$K/"
  cp -R "$WORK/VoodooPS2/VoodooPS2Controller.kext"          "$K/"
  cp -R "$(find "$WORK/VoodooI2C" -maxdepth 2 -name VoodooI2C.kext    | head -1)" "$K/"
  cp -R "$(find "$WORK/VoodooI2C" -maxdepth 2 -name VoodooI2CHID.kext | head -1)" "$K/"
  cp -R "$(find "$WORK/AppleMCEReporterDisabler" -maxdepth 2 -name 'AppleMCEReporterDisabler.kext' | head -1)" "$K/"
  # SimpleHDA brings back HDA audio on Tahoe (Lilu plugin).
  local shda; shda="$(find "$WORK/SimpleHDA" -maxdepth 3 -name SimpleHDA.kext -not -path "*DEBUG*" | head -1)"
  [[ -n "$shda" ]] || die "SimpleHDA.kext not found in the SimpleHDA release"
  cp -R "$shda" "$K/"

  # BlueToolFixup lets macOS 12+ use non-Apple Bluetooth controllers.
  local btf; btf="$(find "$WORK/BrcmPatchRAM" -maxdepth 2 -name BlueToolFixup.kext | head -1)"
  [[ -n "$btf" ]] || die "BlueToolFixup.kext not found in the BrcmPatchRAM release"
  cp -R "$btf" "$K/"
  # Our own kexts, built by `make kexts`.
  local own
  for own in "$ROOT"/build/kexts/*.kext; do
    [[ -d "$own" ]] || continue
    log "Adding $(basename "$own")"
    cp -R "$own" "$K/"
  done
  find "$K" -name '*.dSYM' -prune -exec rm -rf {} +
  # Our own UEFI drivers, built by `make drivers`.
  for own in "$ROOT"/build/drivers/*.efi; do
    [[ -f "$own" ]] || continue
    log "Adding $(basename "$own")"
    cp "$own" "$efi/OC/Drivers/"
  done

  write_ssdts "$efi/OC/ACPI"

  # --- SMBIOS (MacBookPro16,2) generated once with macserial and reused afterwards
  local ms; ms="$(find "$ocz/Utilities/macserial" -name 'macserial.linux' | head -1)"
  [[ -n "$ms" ]] || die "macserial.linux not found"
  chmod +x "$ms"
  local smb="$ROOT/build/smbios.txt" serial mlb uuid rom
  if [[ -f "$smb" ]]; then
    log "Reusing existing SMBIOS ($smb)"
  else
    read -r serial mlb < <("$ms" -m MacBookPro16,2 -g -n 1 | tr -d '|')
    uuid="$(uuidgen | tr a-z A-Z)"
    rom="$(cat /sys/class/net/wl*/address 2>/dev/null | head -1 | tr -d ':' | tr a-z A-Z)"
    [[ ${#rom} -eq 12 ]] || rom="$(od -An -N6 -tx1 /dev/urandom | tr -d ' \n' | tr a-z A-Z)"
    mkdir -p "$(dirname "$smb")"
    printf 'SERIAL=%s\nMLB=%s\nUUID=%s\nROM=%s\n' "$serial" "$mlb" "$uuid" "$rom" > "$smb"
    chmod 600 "$smb"
  fi
  # shellcheck disable=SC1090
  source "$smb"

  local cores
  cores="$(lscpu -p=CORE 2>/dev/null | grep -v '^#' | sort -u | wc -l)"
  log "Physical cores detected: $cores"

  python3 -I "$HERE/gen_config.py" \
    "$ocz/Docs/Sample.plist" "$WORK/patches.plist" "$efi/OC" "$efi/OC/config.plist" \
    "$cores" "$SERIAL" "$MLB" "$UUID" "$ROM" "$BOOTARGS"

  local ov; ov="$(find "$ocz/Utilities/ocvalidate" -name 'ocvalidate.linux' | head -1)"
  if [[ -n "$ov" ]]; then
    chmod +x "$ov"; log "ocvalidate:"
    "$ov" "$efi/OC/config.plist" || die "config.plist failed ocvalidate"
  fi
}

# -----------------------------------------------------------------------------
cmd_efi() {
  need_tools
  mkdir -p "$OUT"
  download_all
  assemble_efi
  log "${c_b}EFI READY${c_0} -> $OUT/EFI"
}

cmd_recovery() {
  need_tools
  mkdir -p "$OUT"
  download_recovery
  extract_basesystem
  log "${c_b}RECOVERY READY${c_0} -> $OUT/BaseSystem.hfs"
}

cmd_build() {
  cmd_efi
  cmd_recovery
  log "${c_b}BUILD DONE${c_0} -> $OUT"
  du -sh "$OUT"/* | sed 's/^/    /'
}

pick_usb() {
  echo; log "USB disks found:"
  lsblk -dpno NAME,SIZE,TRAN,MODEL | awk '$3=="usb"' | sed 's/^/    /'
  read -rp "Target USB device (e.g. /dev/sda): " DEV
}

cmd_flash() {
  if [[ $EUID -ne 0 ]]; then
    need_priv
    log "Writing the USB needs root, asking for your password via $PRIV_CMD..."
    exec "${PRIV[@]}" "$HERE/build-usb.sh" flash "$@"
  fi
  [[ -f "$OUT/EFI/OC/config.plist" ]] || die "Nothing built yet. Run: $0 build"
  [[ -f "$OUT/BaseSystem.hfs" ]] || die "BaseSystem.hfs is missing. Run: $0 build"
  DEV="${1:-}"; [[ -n "$DEV" ]] || pick_usb
  [[ -b "$DEV" ]] || die "$DEV is not a block device"
  [[ "$(lsblk -dno TRAN "$DEV")" == "usb" ]] || die "$DEV is not a USB disk, refusing to touch it"
  local root_disk; root_disk="$(lsblk -no PKNAME "$(findmnt -no SOURCE /)" 2>/dev/null || true)"
  [[ "$(basename "$DEV")" != "$root_disk" ]] || die "$DEV holds the running system"

  echo; lsblk -o NAME,SIZE,FSTYPE,LABEL,MOUNTPOINTS,MODEL "$DEV"; echo
  warn "EVERYTHING on $DEV ($(lsblk -dno MODEL,SIZE "$DEV" | xargs)) WILL BE ERASED."
  read -rp "Type the device name again to confirm ($DEV): " confirm
  [[ "$confirm" == "$DEV" ]] || die "Cancelled."

  log "Unmounting $DEV"
  for p in $(lsblk -lnpo NAME "$DEV" | tail -n +2); do umount "$p" 2>/dev/null || true; done
  wipefs -a "$DEV" >/dev/null
  sgdisk --zap-all "$DEV" >/dev/null

  # p1: 2 GiB FAT32 ESP: OpenCore + com.apple.recovery.boot (the standard DMG boot,
  #     which is how Apple's own installers boot since macOS 11)
  # p2: HFS+ "macOS Base System" sized to the image, as a second boot option
  local img="$OUT/BaseSystem.hfs" mib esp=2048
  mib=$(( ($(stat -c %s "$img") + 1048575) / 1048576 + 1 ))
  local need=$(( esp + mib + 8 )) have=$(( $(blockdev --getsize64 "$DEV") / 1048576 ))
  (( have > need )) || die "USB too small: need ${need} MiB, have ${have} MiB"
  sgdisk -n 1:0:+${esp}M -t 1:EF00 -c 1:OPENCORE \
         -n 2:0:+${mib}M -t 2:AF00 -c "2:macOS Base System" "$DEV" >/dev/null
  partprobe "$DEV" 2>/dev/null || true; udevadm settle; sleep 2
  local p1 p2
  p1="$(lsblk -lnpo NAME "$DEV" | sed -n 2p)"; p2="$(lsblk -lnpo NAME "$DEV" | sed -n 3p)"
  [[ -b "$p1" && -b "$p2" ]] || die "New partitions did not show up"

  log "Formatting $p1 as FAT32 (label OPENCORE)"
  mkfs.vfat -F 32 -n OPENCORE "$p1" >/dev/null
  local mnt; mnt="$(mktemp -d)"
  mount "$p1" "$mnt"
  log "Copying EFI and com.apple.recovery.boot ..."
  cp -R "$OUT/EFI" "$mnt/"
  mkdir -p "$mnt/com.apple.recovery.boot"
  cp "$OUT"/com.apple.recovery.boot/BaseSystem.{dmg,chunklist} "$mnt/com.apple.recovery.boot/"
  # Diagnostics helper to run from the Recovery Terminal (see the script header).
  cp "$HERE/macos/collect-diag.sh" "$mnt/"
  # Hide OpenCore's own entry (\EFI\BOOT\BOOTX64.EFI) from the picker. Picking it just
  # starts OpenCore a second time and fails with "Already started".
  printf 'Disabled' > "$mnt/EFI/BOOT/.contentVisibility"
  sync; umount "$mnt"; rmdir "$mnt"

  log "Writing macOS Base System (HFS+, $mib MiB) to $p2 ..."
  dd if="$img" of="$p2" bs=4M conv=fsync status=progress
  sync
  log "${c_b}USB READY${c_0}: $DEV"
  cat <<EOF

Next steps:
  1. BIOS (F2): turn off Secure Boot.
  2. Plug in the USB and a USB Ethernet adapter (recovery needs internet and the
     built-in RTL8922AE Wi-Fi does not work in macOS).
  3. Power on, press F12 (boot menu), pick the USB drive.
  4. In the OpenCore picker choose "macOS Base System".
  5. OpenCore DEBUG logs land on the OPENCORE partition as opencore-*.txt.
EOF
}

# Replace only EFI/ on an already flashed USB. Keeps com.apple.recovery.boot,
# the HFS+ partition and any opencore-*.txt boot logs.
cmd_update_efi() {
  if [[ $EUID -ne 0 ]]; then
    need_priv
    log "Updating the USB needs root, asking for your password via $PRIV_CMD..."
    exec "${PRIV[@]}" "$HERE/build-usb.sh" update-efi "$@"
  fi
  DEV="${1:-}"
  [[ -b "$DEV" ]] || die "Usage: $0 update-efi /dev/sdX"
  [[ "$(lsblk -dno TRAN "$DEV")" == "usb" ]] || die "$DEV is not a USB disk, refusing to touch it"
  [[ -f "$OUT/EFI/OC/config.plist" ]] || die "Nothing built yet. Run: $0 efi"
  local p1; p1="$(lsblk -lnpo NAME,LABEL "$DEV" | awk '$2=="OPENCORE"{print $1; exit}')"
  [[ -b "$p1" ]] || die "No OPENCORE partition on $DEV. Flash it first: $0 flash $DEV"
  local mnt; mnt="$(mktemp -d)"
  umount "$p1" 2>/dev/null || true
  mount "$p1" "$mnt"
  log "Replacing EFI/ on $p1"
  rm -rf "$mnt/EFI"
  cp -R "$OUT/EFI" "$mnt/"
  printf 'Disabled' > "$mnt/EFI/BOOT/.contentVisibility"
  cp "$HERE/macos/collect-diag.sh" "$mnt/"
  sync
  cmp "$OUT/EFI/OC/config.plist" "$mnt/EFI/OC/config.plist" && log "config.plist on the USB matches the build"
  umount "$mnt"; rmdir "$mnt"
  log "${c_b}EFI UPDATED${c_0}: $p1"
}

case "${1:-}" in
  efi)      cmd_efi ;;
  recovery) cmd_recovery ;;
  build)    cmd_build ;;
  flash) shift; cmd_flash "${1:-}" ;;
  update-efi) shift; cmd_update_efi "${1:-}" ;;
  all)   [[ $EUID -ne 0 ]] || die "Run 'all' as a normal user; \$PRIV_CMD asks for root when flashing"
         cmd_build; cmd_flash ;;
  *) sed -n '3,/^# =====/p' "$0" | sed '$d'; exit 1 ;;
esac
