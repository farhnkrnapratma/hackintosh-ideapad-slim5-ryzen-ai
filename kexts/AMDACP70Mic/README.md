<!--
SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
SPDX-License-Identifier: MIT OR Apache-2.0
-->
# AMDACP70Mic

Internal digital microphones on AMD Audio Coprocessor 7.x (PCI `1022:15e2`,
revision `0x70`-`0x72`), as found on Ryzen AI 300 "Krackan" laptops. On this
IdeaPad the ACP is revision `0x72`, subsystem `17aa:38c6`, BAR0 256 KiB, and
Linux drives it with `snd_acp70` + `snd_acp_pdm`.

Status: builds and links, not tested on hardware (needs a running macOS).

## How it works

The design comes from [Game-5040/acp6x-pdm-macos](https://github.com/Game-5040/acp6x-pdm-macos)
(MIT), which does this for ACP 6.x. What changed for ACP 7.x, taken from Linux
`sound/soc/amd/acp/` (BSD-3-Clause side of AMD's dual license):

| | ACP 6.x port | ACP 7.x (this kext) |
|---|---|---|
| Init | none | PGFSM power-on, `ACP_CONTROL=1`, soft reset, `ACP_ZSC_DSP_CTRL=0` |
| Ring window | `0x4000000` | `0x4C00000` |
| DMIC page table | scratch `0x10000` + `0x0` | scratch `0x10000` + `0x6000` |
| ATU groups | 1 | 1, 2 and 5, like `config_pte_for_stream()` |
| PDM registers | `0x2C04`-`0x2C68` | unchanged |

Nothing touches the hardware at boot. A client drives it through the user
client: Init (map BAR, ACP init, allocate) -> Arm (page table) -> Ring ->
Start. A 10 ms timer copies new samples from the 32 KiB DMA ring into a 4 MiB
ring that user space maps. Format: S32_LE, 2 channels, 48 kHz.

## Getting sound into CoreAudio

The kext alone doesn't create an input device. That needs a HAL plugin, which
has to be built with the macOS SDK, so it's a post-install step:
`hal/build-hal-plugin.sh` (run on macOS) fetches the MIT-licensed ACPMicPlugin
from acp6x-pdm-macos at a pinned commit, points it at the `AMDACP70Mic`
service, builds and installs it. The user-client ABI is the same as ACPCapture.

## Open questions

- Linux also sets an MCLK divider over SMN (`acp70.c:150-151`). That's for
  I2S; the PDM clock may not need it. Not done here.
- The BIOS may not advertise PDM (`ACP_PIN_CONFIG`); the kext logs the value
  and tries anyway, like the ACP 6.x port.

## Build

`make test` (host tests), `make` (kext into `build/kexts/`). From the repo
root, `make kexts` builds it with the other kexts.
