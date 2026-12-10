#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# Run this ON MACOS after install (needs the macOS SDK / Command Line Tools).
#
# The kext only captures audio into a shared ring buffer. To show up as an
# input device in System Settings, CoreAudio needs a HAL plugin. The one from
# Game-5040/acp6x-pdm-macos (MIT) speaks the same user-client ABI; it just
# looks for the service "ACPCapture". This script fetches it at a pinned
# commit, points it at "AMDACP70Mic", builds and installs it.
set -euo pipefail
[[ "$(uname -s)" == Darwin ]] || { echo "Run this on macOS." >&2; exit 1; }

COMMIT=da94791c1d90b285e0039b9a03b4d96e93e38a14
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

git clone -q https://github.com/Game-5040/acp6x-pdm-macos.git "$WORK/src"
git -C "$WORK/src" checkout -q "$COMMIT"
cd "$WORK/src/plugin"
grep -q 'IOServiceMatching("ACPCapture")' ACPMicPlugin.c ||
  { echo "Upstream changed; the service name patch no longer applies." >&2; exit 1; }
sed -i '' 's/IOServiceMatching("ACPCapture")/IOServiceMatching("AMDACP70Mic")/' ACPMicPlugin.c
./build.sh
sudo ./install.sh
echo "Done. Pick 'AMD ACP PDM Microphone' under System Settings > Sound > Input."
