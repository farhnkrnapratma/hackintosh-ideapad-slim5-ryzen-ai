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

# Every source is pinned to one commit. To update one, change its commit here.
SDK_COMMIT=3f750085caa17ec3a7880f11c11bf4f48cd6a164
DISPATCH_COMMIT=75d416fbffb9ef05e94559d193917ffb007c6f0d
CCTOOLS_COMMIT=0c93f85c942c8fa8ca52c41fbdd96a04634036af

at_commit() {  # at_commit dir commit -> true when dir is a checkout of exactly that commit
  [[ "$(git -C "$1" rev-parse HEAD 2>/dev/null)" == "$2" ]]
}

clone_at() {  # clone_at url commit dir -> dir holds exactly that commit, or we stop
  rm -rf "$3"; mkdir -p "$3"
  git -C "$3" init -q
  git -C "$3" fetch -q --depth 1 "$1" "$2" || die "could not fetch $2 from $1"
  git -C "$3" checkout -q FETCH_HEAD
  at_commit "$3" "$2" || die "$3 is not at commit $2"
}

mkdir -p "$T/src"

if [[ -f "$T/MacKernelSDK/Headers/Availability.h" ]] && at_commit "$T/MacKernelSDK" "$SDK_COMMIT"; then
  log "MacKernelSDK: present"
else
  log "Cloning MacKernelSDK @ ${SDK_COMMIT:0:7}"
  clone_at https://github.com/acidanthera/MacKernelSDK.git "$SDK_COMMIT" "$T/MacKernelSDK"
fi

# shortcut: a libdispatch or ld64 built before these pins is kept as is; `make distclean` rebuilds
# both at the pinned commits.

DISPATCH="$T/libdispatch"
if [[ -f "$DISPATCH/lib/libdispatch.so" && -f "$DISPATCH/lib/libBlocksRuntime.so" ]]; then
  log "libdispatch: present"
else
  if ! at_commit "$T/src/apple-libdispatch" "$DISPATCH_COMMIT"; then
    log "Cloning apple-libdispatch @ ${DISPATCH_COMMIT:0:7}"
    clone_at https://github.com/tpoechtrager/apple-libdispatch.git "$DISPATCH_COMMIT" "$T/src/apple-libdispatch"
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

if ! at_commit "$T/src/cctools-port" "$CCTOOLS_COMMIT"; then
  log "Cloning cctools-port @ ${CCTOOLS_COMMIT:0:7}"
  clone_at https://github.com/tpoechtrager/cctools-port.git "$CCTOOLS_COMMIT" "$T/src/cctools-port"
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
