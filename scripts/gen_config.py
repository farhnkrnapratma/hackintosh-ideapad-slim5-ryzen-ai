#!/usr/bin/env python3
"""
Build an OpenCore config.plist for the Lenovo IdeaPad Slim 5 14AKP10 (Ryzen AI 5 330, Zen 5)
from OpenCore's own Sample.plist plus the AMD_Vanilla kernel patches.

Called by build-usb.sh:
  gen_config.py SAMPLE PATCHES EFI_OC_DIR OUT_PLIST CORES SERIAL MLB UUID ROMHEX BOOTARGS
"""
import os
import plistlib
import sys
from pathlib import Path

(sample, patches, oc_dir, out_plist, cores, serial, mlb, uuid, rom_hex,
 boot_args) = sys.argv[1:11]
cores = int(cores)
oc = Path(oc_dir)

with open(sample, "rb") as f:
    cfg = plistlib.load(f)

# ---------------------------------------------------------------- ACPI
cfg["ACPI"]["Add"] = [
    {"Comment": p.stem, "Enabled": True, "Path": p.name}
    for p in sorted((oc / "ACPI").glob("*.aml"))
]
cfg["ACPI"]["Delete"] = []
cfg["ACPI"]["Patch"] = []
cfg["ACPI"]["Quirks"].update({
    "FadtEnableReset": False, "NormalizeHeaders": False, "RebaseRegions": False,
    "ResetHwSig": False, "ResetLogoStatus": True, "SyncTableIds": False,
})

# ---------------------------------------------------------------- Booter (AMD Zen, modern firmware)
cfg["Booter"]["MmioWhitelist"] = []
cfg["Booter"]["Patch"] = []
cfg["Booter"]["Quirks"].update({
    "AvoidRuntimeDefrag": True,
    # Required on this laptop. The firmware marks two big MMIO windows as runtime
    # (2 GiB at 0x80000000, 514 MiB at 0x480000000). boot.efi maps runtime
    # regions into the kernel area, so it asked for ~2.7 GiB of contiguous low
    # memory (711967 pages) and stopped with STOP 0x15 / 0x16. Devirtualising
    # them shrinks the kernel area to a few hundred MiB. If NVRAM writes from
    # macOS panic later, whitelist the region that holds the SPI flash.
    "DevirtualiseMmio": True,
    "EnableSafeModeSlide": True,
    "EnableWriteUnprotector": False,
    "ProvideCustomSlide": True,
    "RebuildAppleMemoryMap": True,
    "ResizeAppleGpuBars": -1,
    # Most 2020+ firmware (Zen 5 laptops included) hangs with this set to True.
    # If boot stops at "EB|#LOG:EXITBS:START", try True.
    "SetupVirtualMap": False,
    "SyncRuntimePermissions": True,
})

# ---------------------------------------------------------------- DeviceProperties
# The sample ships Intel iGPU properties; useless for the Radeon 820M (no driver).
cfg["DeviceProperties"]["Add"] = {}
cfg["DeviceProperties"]["Delete"] = {}

# ---------------------------------------------------------------- Kernel -> Add
def read_info(kext: Path):
    with open(kext / "Contents" / "Info.plist", "rb") as f:
        return plistlib.load(f)

entries = []          # dict(bundle_id, deps, entry)
def add_kext(kext: Path, rel: str):
    info = read_info(kext)
    exe = info.get("CFBundleExecutable")
    exe_path = f"Contents/MacOS/{exe}" if exe and (kext / "Contents/MacOS" / exe).exists() else ""
    entries.append({
        "id": info.get("CFBundleIdentifier", rel),
        "deps": [d for d in info.get("OSBundleLibraries", {}) if not d.startswith("com.apple.")],
        "entry": {
            "Arch": "x86_64", "BundlePath": rel, "Comment": kext.name,
            "Enabled": True, "ExecutablePath": exe_path,
            "MaxKernel": "", "MinKernel": "", "PlistPath": "Contents/Info.plist",
        },
    })
    plugdir = kext / "Contents" / "PlugIns"
    if plugdir.is_dir():
        for p in sorted(plugdir.glob("*.kext")):
            add_kext(p, f"{rel}/Contents/PlugIns/{p.name}")

PRIORITY = ["Lilu.kext", "VirtualSMC.kext"]
tops = sorted((oc / "Kexts").glob("*.kext"),
              key=lambda p: (PRIORITY.index(p.name) if p.name in PRIORITY else 99, p.name.lower()))
for k in tops:
    add_kext(k, k.name)

# The touchpad is ELAN06FA on I2C (VoodooI2C). Disable the PS/2 parts that would clash.
DISABLE = {
    "VoodooPS2Controller.kext/Contents/PlugIns/VoodooInput.kext",
    "VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Trackpad.kext",
    "VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Mouse.kext",
}
# OC_MINIMAL=1: installer-only EFI. Turns off the experimental drivers that
# aren't needed to install macOS (Bluetooth, mic, audio), which also keeps the
# kext list on a panic screen short enough to read.
if os.environ.get("OC_MINIMAL") == "1":
    # The I2C touchpad (VoodooI2C) stays on: it was ruled out as the cause of
    # the early panic, and recovery is hard to use without a pointer.
    for name in ("RealtekBTFirmware.kext", "AMDACP70Mic.kext", "SimpleHDA.kext",
                 "BlueToolFixup.kext"):
        for e in entries:
            if e["entry"]["BundlePath"] == name or e["entry"]["BundlePath"].startswith(name + "/"):
                DISABLE.add(e["entry"]["BundlePath"])
    boot_args = boot_args.replace(" -shdavd", "").replace(" shda-lang=en", "")
for e in entries:
    if e["entry"]["BundlePath"] in DISABLE:
        e["entry"]["Enabled"] = False

# Order: dependencies first (stable topological sort).
ordered, placed = [], set()
def provided(bid):  # bundle id already placed and enabled
    return bid in placed
remaining = entries[:]
while remaining:
    progressed = False
    for e in remaining[:]:
        known = [d for d in e["deps"] if any(x["id"] == d for x in entries)]
        if all(provided(d) for d in known):
            ordered.append(e)
            if e["entry"]["Enabled"]:
                placed.add(e["id"])
            remaining.remove(e)
            progressed = True
    if not progressed:      # circular/missing dependency: append as-is
        ordered.extend(remaining)
        break
cfg["Kernel"]["Add"] = [e["entry"] for e in ordered]

# ---------------------------------------------------------------- Kernel -> Patch (AMD_Vanilla)
with open(patches, "rb") as f:
    amd = plistlib.load(f)["Kernel"]["Patch"]
for p in amd:
    if "cpuid_cores_per_package" in p.get("Comment", ""):
        r = bytearray(p["Replace"])
        r[1] = cores            # BA <cores> 00 00 00 ...
        p["Replace"] = bytes(r)
cfg["Kernel"]["Patch"] = amd
cfg["Kernel"]["Block"] = []
cfg["Kernel"]["Force"] = []

cfg["Kernel"]["Emulate"].update({
    "Cpuid1Data": b"", "Cpuid1Mask": b"", "DummyPowerManagement": True,
})
cfg["Kernel"]["Quirks"].update({
    "AppleCpuPmCfgLock": False, "AppleXcpmCfgLock": False, "AppleXcpmExtraMsrs": False,
    "CustomSMBIOSGuid": False, "DisableIoMapper": False, "DisableLinkeditJettison": True,
    "LapicKernelPanic": False, "PanicNoKextDump": True, "PowerTimeoutKernelPanic": True,
    "ProvideCurrentCpuInfo": True,     # required by AMD_Vanilla
    "XhciPortLimit": False,            # does nothing on 11.3+
})
cfg["Kernel"]["Scheme"].update({"FuzzyMatch": True, "KernelArch": "x86_64", "KernelCache": "Auto"})

# ---------------------------------------------------------------- Misc
cfg["Misc"]["Boot"].update({
    "HideAuxiliary": False, "LauncherOption": "Disabled", "PickerMode": "Builtin",
    "PollAppleHotKeys": True, "ShowPicker": True, "Timeout": 10,
})
cfg["Misc"]["Debug"].update({
    "AppleDebug": True, "ApplePanic": True, "DisableWatchDog": True, "Target": 67,
})
cfg["Misc"]["Security"].update({
    "AllowSetDefault": True, "BlacklistAppleUpdate": True, "ExposeSensitiveData": 7,
    "ScanPolicy": 0, "SecureBootModel": "Disabled", "Vault": "Optional",
})
cfg["Misc"]["Entries"] = []
# Keep only the tools whose files are actually present
tools_dir = oc / "Tools"
cfg["Misc"]["Tools"] = [t for t in cfg["Misc"]["Tools"]
                        if (tools_dir / t["Path"]).exists()]

# ---------------------------------------------------------------- NVRAM
APPLE = "7C436110-AB2A-4BBB-A880-FE41995C9F82"
LILU = "4D1FDA02-38C7-4A6A-9CC6-4BCCA8B30102"
nv = cfg["NVRAM"]
nv["Add"][APPLE].update({
    "boot-args": boot_args,
    "csr-active-config": bytes.fromhex("00000000"),
    "prev-lang:kbd": "en-US:0",
    # Needed by BlueToolFixup for non-Apple Bluetooth controllers on macOS 12+.
    "bluetoothExternalDongleFailed": bytes(1),
    "bluetoothInternalControllerInfo": bytes(14),
})
# Rewrite boot-args on every boot. This laptop's NVRAM still held old boot-args
# ("agdpmod=vit9696 ...") from an earlier OpenCore 1.0.6 setup.
dele = nv["Delete"].setdefault(APPLE, [])
for k in ("boot-args", "csr-active-config", "prev-lang:kbd",
          "bluetoothExternalDongleFailed", "bluetoothInternalControllerInfo"):
    if k not in dele:
        dele.append(k)
nv["Add"].setdefault(LILU, {})
nv["WriteFlash"] = True

# ---------------------------------------------------------------- PlatformInfo
g = cfg["PlatformInfo"]["Generic"]
g.update({
    "SystemProductName": "MacBookPro16,2",   # laptop SMBIOS still supported by Tahoe
    "SystemSerialNumber": serial, "MLB": mlb, "SystemUUID": uuid,
    "ROM": bytes.fromhex(rom_hex),
})
cfg["PlatformInfo"]["UpdateSMBIOSMode"] = "Create"

# ---------------------------------------------------------------- UEFI
tmpl = dict(cfg["UEFI"]["Drivers"][0]) if cfg["UEFI"]["Drivers"] else {}
drivers = []
# FlashRuntimeMap.efi (ours, drivers/FlashRuntimeMap): DevirtualiseMmio strips
# RUNTIME from the whole 2 GiB MMIO window, but the firmware's variable
# services read the SPI flash at its top after ExitBootServices (macOS
# page-faulted on 0xFFD0C04C). The driver splits the descriptor and gives
# RUNTIME back to 0xFE000000-0xFFFFFFFF only. It must load after OpenRuntime
# (non-early) so its GetMemoryMap hook wraps OpenCore's.
# OpenVariableRuntimeDxe (emulated NVRAM) was tried first and hangs on this
# firmware while loading.
for name, early in (("OpenRuntime.efi", False), ("FlashRuntimeMap.efi", False),
                    ("OpenHfsPlus.efi", False), ("ResetNvramEntry.efi", False)):
    if (oc / "Drivers" / name).exists():
        d = {k: (False if isinstance(v, bool) else "" if isinstance(v, str) else v)
             for k, v in tmpl.items()}
        d.update({"Arguments": "", "Comment": name, "Enabled": True,
                  "LoadEarly": early, "Path": name})
        drivers.append(d)
cfg["UEFI"]["Drivers"] = drivers
cfg["UEFI"]["ConnectDrivers"] = True
cfg["UEFI"]["APFS"].update({"MinDate": -1, "MinVersion": -1})
cfg["UEFI"]["Output"].update({"ProvideConsoleGop": True, "Resolution": "Max"})
cfg["UEFI"]["Quirks"].update({
    "ReleaseUsbOwnership": True, "RequestBootVarRouting": True, "UnblockFsConnect": False,
})

with open(out_plist, "wb") as f:
    plistlib.dump(cfg, f, sort_keys=True)

print(f"config.plist written: {out_plist}")
print(f"  Kernel.Add  : {len(cfg['Kernel']['Add'])} entries")
for e in cfg["Kernel"]["Add"]:
    print(f"    {'+' if e['Enabled'] else '-'} {e['BundlePath']}")
print(f"  Kernel.Patch: {len(amd)} AMD_Vanilla patches (core count = {cores:#04x})")
print(f"  ACPI.Add    : {[a['Path'] for a in cfg['ACPI']['Add']]}")
