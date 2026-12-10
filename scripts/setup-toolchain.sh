#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# setup-toolchain.sh - get what's needed to build macOS kexts on Linux:
#   - acidanthera/MacKernelSDK  (kernel headers + libkmod sources)
#   - libdispatch + BlocksRuntime from tpoechtrager/apple-libdispatch
#     (cctools-port needs them; most distros, Kali included, don't package them)
#   - ld64 from tpoechtrager/cctools-port (lld can't link kexts)
# Everything goes into build/toolchain. No root needed; if host packages are
# missing it prints the install command and stops.
set -Eeuo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
T="$ROOT/build/toolchain"
LD64="$T/bin/x86_64-apple-darwin-ld"

log()  { printf '\e[32;1m==>\e[0m %s\n' "$*"; }
die()  { printf '\e[31;1m[x]\e[0m %s\n' "$*" >&2; exit 1; }

# command -> Debian package
declare -A need=(
  [clang]=clang [clang++]=clang [ld64.lld]=lld [llvm-ar]=llvm [make]=make [git]=git
  [cmake]=cmake
)
# headers/libs -> Debian package
declare -A need_files=(
  [/usr/include/uuid/uuid.h]=uuid-dev
  [/usr/include/openssl/sha.h]=libssl-dev
)
missing=()
for c in "${!need[@]}"; do command -v "$c" >/dev/null || missing+=("${need[$c]}"); done
for f in "${!need_files[@]}"; do [[ -e "$f" ]] || missing+=("${need_files[$f]}"); done
if ((${#missing[@]})); then
  mapfile -t missing < <(printf '%s\n' "${missing[@]}" | sort -u)
  die "Missing host packages. Install them with:
    ${PRIV_CMD:-pkexec} apt-get install -y ${missing[*]}"
fi

mkdir -p "$T/src"

if [[ -f "$T/MacKernelSDK/Headers/Availability.h" ]]; then
  log "MacKernelSDK: present"
else
  log "Cloning MacKernelSDK"
  rm -rf "$T/MacKernelSDK"
  git clone -q --depth 1 https://github.com/acidanthera/MacKernelSDK.git "$T/MacKernelSDK"
fi

DISPATCH="$T/libdispatch"
if [[ -f "$DISPATCH/lib/libdispatch.so" && -f "$DISPATCH/lib/libBlocksRuntime.so" ]]; then
  log "libdispatch: present"
else
  if [[ ! -d "$T/src/apple-libdispatch" ]]; then
    log "Cloning apple-libdispatch"
    git clone -q --depth 1 https://github.com/tpoechtrager/apple-libdispatch.git "$T/src/apple-libdispatch"
  fi
  log "Building libdispatch + BlocksRuntime"
  cmake -S "$T/src/apple-libdispatch" -B "$T/src/apple-libdispatch/build" \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$DISPATCH" \
    > "$T/src/libdispatch-cmake.log" 2>&1 ||
    die "libdispatch cmake failed, see $T/src/libdispatch-cmake.log"
  cmake --build "$T/src/apple-libdispatch/build" -j"$(nproc)" > "$T/src/libdispatch-build.log" 2>&1 ||
    die "libdispatch build failed, see $T/src/libdispatch-build.log"
  cmake --install "$T/src/apple-libdispatch/build" > "$T/src/libdispatch-install.log" 2>&1 ||
    die "libdispatch install failed, see $T/src/libdispatch-install.log"
fi

if [[ -x "$LD64" ]]; then
  log "ld64: present ($LD64)"
  exit 0
fi

if [[ ! -d "$T/src/cctools-port" ]]; then
  log "Cloning cctools-port"
  git clone -q --depth 1 https://github.com/tpoechtrager/cctools-port.git "$T/src/cctools-port"
fi

log "Building ld64 (cctools-port), this takes a few minutes"
cd "$T/src/cctools-port/cctools"
CC=clang CXX=clang++ ./configure --prefix="$T" --target=x86_64-apple-darwin \
  --with-libdispatch="$DISPATCH" --with-libblocksruntime="$DISPATCH" \
  > "$T/src/cctools-configure.log" 2>&1 ||
  die "configure failed, see $T/src/cctools-configure.log"
make -j"$(nproc)" > "$T/src/cctools-make.log" 2>&1 ||
  die "build failed, see $T/src/cctools-make.log"
make install > "$T/src/cctools-install.log" 2>&1 ||
  die "install failed, see $T/src/cctools-install.log"

[[ -x "$LD64" ]] || die "ld64 was not installed at $LD64"
log "ld64 ready: $LD64"
