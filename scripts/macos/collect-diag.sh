#!/bin/sh
# SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
# SPDX-License-Identifier: MIT OR Apache-2.0
#
# collect-diag.sh - run this from the Terminal in macOS Recovery (or macOS).
# It saves diagnostics next to itself, on the USB stick's OPENCORE partition,
# so they can be read back from Linux.
#
#   diskutil list                    # find the SanDisk USB, e.g. disk2
#   diskutil mount disk2s1           # its OPENCORE partition -> /Volumes/OPENCORE
#   sh /Volumes/OPENCORE/collect-diag.sh
#
# Plain /bin/sh on purpose: Recovery only has bash 3.2 and few tools.

HERE=$(cd "$(dirname "$0")" && pwd)
OUT="$HERE/diag-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$OUT" || { echo "Cannot write to $HERE"; exit 1; }

run() { # run NAME COMMAND... -> $OUT/NAME, never stops on errors
  name=$1; shift
  printf '  %-22s ' "$name"
  "$@" > "$OUT/$name" 2>&1
  echo "done ($(wc -c < "$OUT/$name" | tr -d ' ') bytes)"
}

echo "Saving diagnostics to $OUT"
run diskutil.txt        diskutil list
run ioreg.txt           ioreg -l -w0
run ioreg-acpi.txt      ioreg -p IOACPIPlane -l -w0
run kexts-loaded.txt    kmutil showloaded
run sw_vers.txt         sw_vers
run sysctl-hw.txt       sysctl hw machdep.cpu kern.osversion kern.version

# Touchpad (VoodooI2C / ELAN06FA) and NVMe / PCI messages from this boot.
run diag-log.txt log show --last boot --style compact --predicate \
  'eventMessage CONTAINS[c] "VoodooI2C" OR eventMessage CONTAINS[c] "ELAN" OR eventMessage CONTAINS[c] "I2C" OR eventMessage CONTAINS[c] "GPIO" OR eventMessage CONTAINS[c] "nvme" OR eventMessage CONTAINS[c] "IOPCI" OR eventMessage CONTAINS[c] "IONVMe"'

# Every kernel message from this boot (can be a few MB).
run kernel-log.txt log show --last boot --style compact --predicate 'process == "kernel"'

sync
echo "Done. Shut down, boot Linux, and read $OUT from the OPENCORE partition."
