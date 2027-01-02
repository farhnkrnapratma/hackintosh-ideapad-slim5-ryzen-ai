#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# Self-check for build-usb.sh: a download is kept only when its SHA-256 matches its pin, and
# exactly one kext is taken from a release, never its __MACOSX copy.
# Run by `make check`. Needs no network and no root.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/build-usb.sh"
trap - ERR
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
fail() { echo "FAIL: $*" >&2; exit 1; }

printf 'pinned\n' > "$tmp/good"
printf 'tampered\n' > "$tmp/bad"
sum="$(sha256sum "$tmp/good" | cut -d' ' -f1)"

sha256_ok "$tmp/good" "$sum" || fail "the pinned file was rejected"
! sha256_ok "$tmp/bad" "$sum" || fail "a file with another SHA-256 was accepted"
! sha256_ok "$tmp/missing" "$sum" || fail "a missing file was accepted"
! sha256_ok "$tmp/good" "" || fail "an empty pin was accepted"

(fetch_pinned "file://$tmp/bad" "$sum" "$tmp/out") 2>/dev/null && fail "fetch_pinned kept a wrong file"
[[ ! -e "$tmp/out" && ! -e "$tmp/out.tmp" ]] || fail "fetch_pinned left a wrong file behind"

fetch_pinned "file://$tmp/good" "$sum" "$tmp/out" >/dev/null
cmp -s "$tmp/good" "$tmp/out" || fail "fetch_pinned did not keep the pinned file"

# A release zip made on macOS carries AppleDouble copies under __MACOSX; only the real kext counts.
mkdir -p "$tmp/zip/Fake.kext/Contents" "$tmp/zip/__MACOSX/Fake.kext/Contents"
printf 'real\n' > "$tmp/zip/Fake.kext/Contents/Info.plist"
printf 'appledouble\n' > "$tmp/zip/__MACOSX/Fake.kext/Contents/._Info.plist"
(cd "$tmp/zip" && zip -qr "$tmp/fake.zip" Fake.kext __MACOSX)
zsum="$(sha256sum "$tmp/fake.zip" | cut -d' ' -f1)"
WORK="$tmp/work"
fetch_zip Fake "file://$tmp/fake.zip" "$zsum" >/dev/null
[[ "$(kext_in "$WORK/Fake" 2 Fake.kext)" == "$WORK/Fake/Fake.kext" ]] || fail "kext_in did not pick the real kext"
mkdir -p "$WORK/Fake/extra/Fake.kext"
(kext_in "$WORK/Fake" 2 Fake.kext) 2>/dev/null && fail "kext_in took one of two candidates"
(kext_in "$WORK/Fake" 2 Missing.kext) 2>/dev/null && fail "kext_in accepted no candidate"

echo "build-usb.sh download self-check: ok"
