#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# fetch-firmware.sh - download the Realtek RTL8922A Bluetooth firmware from
# linux-firmware and check it against pinned SHA-256 sums. The files are not
# kept in git; the kext embeds them at build time.
set -Eeuo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
DEST="$ROOT/build/firmware/rtl_bt"
BASE="https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/plain"

log()  { printf '\e[32;1m==>\e[0m %s\n' "$*"; }
die()  { printf '\e[31;1m[x]\e[0m %s\n' "$*" >&2; exit 1; }

# local name | upstream path | sha256 ("-" = not pinned)
files=(
  "rtl8922au_fw.bin|rtl_bt/rtl8922au_fw.bin|112290ca9dc3985034f572594812f0deb8530dd031686461b55cac43a1c35a79"
  # upstream rtl8922au_config.bin is a symlink to this file
  "rtl8922au_config.bin|rtl_bt/rtl8761bu_config.bin|6c28a3f07c6a30ed208c4b64862a23f02b7d93543ea980edd24df16bab45095f"
  "LICENCE.rtlwifi_firmware.txt|LICENSES/LICENCE.rtlwifi_firmware.txt|-"
)

mkdir -p "$DEST"
for entry in "${files[@]}"; do
  IFS='|' read -r name path sum <<<"$entry"
  out="$DEST/$name"
  if [[ -f "$out" && "$sum" != "-" ]] && echo "$sum  $out" | sha256sum -c --status; then
    log "$name: ok (cached)"
    continue
  fi
  log "$name <- $path"
  curl -fsSL --retry 3 -o "$out.tmp" "$BASE/$path" || die "download failed: $path"
  if [[ "$sum" != "-" ]] && ! echo "$sum  $out.tmp" | sha256sum -c --status; then
    rm -f "$out.tmp"
    die "SHA-256 mismatch for $name. Upstream changed the file; check it and update the pin."
  fi
  mv "$out.tmp" "$out"
done
log "Firmware ready in $DEST"
