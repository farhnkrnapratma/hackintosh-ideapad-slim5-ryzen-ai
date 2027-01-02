#!/usr/bin/env bash
# =============================================================================
#  download-recovery.sh - download the macOS recovery image (BaseSystem.dmg and
#  BaseSystem.chunklist) from Apple, separately from build-usb.sh.
#
#  macrecovery.py (OpenCorePkg) is only used to ask Apple for the URL and the
#  AssetToken cookie. The actual download is done by aria2c (parallel connections,
#  default), wget or curl. Stop it any time; running it again resumes.
#
#  Usage:
#    ./download-recovery.sh                     aria2c, latest Tahoe
#    DL=wget ./download-recovery.sh             force a downloader (aria2|wget|curl)
#    CONN=8 ./download-recovery.sh              aria2 connections (default 16)
#    MACOS_BOARD=Mac-7BA5B2D9E42DDD94 MACOS_OS=default ./download-recovery.sh   # Sequoia
# =============================================================================
set -Eeuo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
WORK="$ROOT/build/work"
REC="${REC_DIR:-$ROOT/build/out/com.apple.recovery.boot}"
MACOS_BOARD="${MACOS_BOARD:-Mac-CFF7D910A743CAAF}"
MACOS_OS="${MACOS_OS:-latest}"
CONN="${CONN:-16}"
UA="InternetRecovery/1.0"

log()  { printf '\e[32;1m==>\e[0m %s\n' "$*"; }
warn() { printf '\e[33;1m[!]\e[0m %s\n' "$*" >&2; }
die()  { printf '\e[31;1m[x]\e[0m %s\n' "$*" >&2; exit 1; }

if [[ -z "${DL:-}" ]]; then
  for d in aria2c wget curl; do command -v "$d" >/dev/null && { DL="$d"; break; }; done
fi
[[ "$DL" == aria2 ]] && DL=aria2c
command -v "$DL" >/dev/null || die "Downloader '$DL' not found (sudo apt install aria2)"

MR="$(find "$WORK/OpenCore" -name macrecovery.py 2>/dev/null | head -1)"
[[ -n "$MR" ]] || die "macrecovery.py not found. Run ./build-usb.sh build first."

mkdir -p "$REC"
if [[ -f "$REC/.complete" ]]; then log "Recovery image already downloaded and verified ($REC)"; exit 0; fi

log "Asking Apple for the image URL and AssetToken (board $MACOS_BOARD, os=$MACOS_OS)..."
python3 -I "$HERE/recovery_info.py" "$MR" "$MACOS_BOARD" "$MACOS_OS" > "$WORK/rec.tsv"
log "Product: $(awk -F'\t' '$1=="product"{print $2}' "$WORK/rec.tsv")  |  downloader: $DL"

fetch() {  # fetch URL TOKEN OUTFILE
  local url="$1" tok="$2" out="$3" dir name
  dir="$(dirname "$out")"; name="$(basename "$out")"
  case "$DL" in
    aria2c)
      # aria2 gives up on the whole download when the total speed drops below
      # --lowest-speed-limit, so keep restarting it; it resumes from the .aria2 file.
      local n=0
      until aria2c -c -x "$CONN" -s "$CONN" -k 1M --file-allocation=none \
              --max-tries=0 --retry-wait=3 --timeout=30 --connect-timeout=20 \
              --lowest-speed-limit=5K --max-file-not-found=5 \
              --user-agent="$UA" --header="Cookie: AssetToken=$tok" \
              --summary-interval=60 --console-log-level=error \
              -d "$dir" -o "$name" "$url"; do
        n=$((n + 1)); ((n < 500)) || return 1
        warn "aria2c stopped (#$n), resuming in 5 seconds..."; sleep 5
      done ;;
    wget)
      wget -c --tries=0 --waitretry=3 --read-timeout=45 --timeout=30 \
        --user-agent="$UA" --header="Cookie: AssetToken=$tok" \
        --progress=dot:giga -O "$out" "$url" ;;
    curl)
      until curl -fL -C - --connect-timeout 20 --speed-limit 10000 --speed-time 45 \
              -A "$UA" -H "Cookie: AssetToken=$tok" --progress-bar -o "$out" "$url"; do
        warn "curl dropped, resuming..."; sleep 3
      done ;;
  esac
}

while IFS=$'\t' read -r kind url tok; do
  [[ "$kind" == chunklist || "$kind" == dmg ]] || continue
  out="$REC/BaseSystem.$kind"
  # A partial file from another downloader has no .aria2 control file: start clean.
  if [[ "$DL" == aria2c && -f "$out" && ! -f "$out.aria2" ]]; then rm -f "$out"; fi
  log "Downloading BaseSystem.$kind"
  fetch "$url" "$tok" "$out"
done < "$WORK/rec.tsv"

log "Checking BaseSystem.dmg against the chunklist (SHA-256 per chunk)..."
if python3 -I "$HERE/recovery_info.py" "$MR" --verify "$REC/BaseSystem.dmg" "$REC/BaseSystem.chunklist"; then
  touch "$REC/.complete"
  ls -lh "$REC"
  log "Done. Next: ./build-usb.sh build && ./build-usb.sh flash /dev/sdX"
else
  rm -f "$REC/BaseSystem.dmg" "$REC/BaseSystem.dmg.aria2"
  die "Verification failed; the image was deleted. Run this script again."
fi
