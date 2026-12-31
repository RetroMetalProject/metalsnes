# Licences

MetalSnes 0.5.0.1 beta, build 3c67d027. Everything here not listed below is MetalSnes's own: **GPL-3.0-or-later**,
Copyright (c) 2026 David Crespo Tascón (`COPYING`).

| Path | Licence | Notes |
|---|---|---|
| `apps/snes/third_party/arqsnes/` | GPL-2.0-or-later (each file's SPDX line; `LICENSE`), Copyright (c) 2026 Magnominus; most of it ported from ares, ISC, Copyright (c) 2004-2025 ares team, Near et al (`LICENSES/ISC-ares.txt`); its line renderer from Mednafen's snes_faust, and `src/chips/pirate.c` from MAME (Fabio Priuli, byuu), both GPL-2.0-or-later | arqSNES's core, from github.com/Arqulation/arqSNES, `dc126e3`, and four headers of its submodule arqulators, `eda984b`; our changes marked `RaspMetal` (`NOTICE`). Not the official version of the emulator. No game and no chip's program is in it |
| `apps/snes/third_party/supafaust/` | GPL-2.0-or-later (`COPYING`), Copyright (c) 2015-2019 Mednafen Team | The DSP-1 and DSP-2 of supafaust, Mednafen's snes_faust (github.com/libretro/supafaust, `642d1d1`), unchanged. `dsp1-datarom-synth.h`, tables of reciprocals, square roots and trigonometry, carries no notice of its own |
| `components/rmui/fonts/` | Public domain | Made by `tools/psf2c.py` from console-setup's Terminus Bold and VGA fonts ("All console fonts are public domain by nature"), and `fixed5x7.h` by `tools/pcf2c.py` from X11's font-misc-misc ("Public domain font.  Share and enjoy."), its zero our own |
| `components/rmnetui/web/*.woff2` | Public domain | The file server's page's web fonts, made from the Terminus fonts above |
| `components/rmnetui/qrcodegen.c`, `qrcodegen.h` | MIT | Project Nayuki's QR Code generator library (github.com/nayuki/QR-Code-generator, `v1.8.0`), unchanged; its notice in each file |
| `components/rmnet/rmnet.cpp`'s `brcmf_*_le` structures | ISC (Broadcom Corporation, 2012; the notice is in the file) | The Wi-Fi chip's scan results, as Circle's `driver_circle.cpp` declares them |
| `patches/circle/` | GPL-3.0-or-later | Our changes to Circle's files (`NOTICE`) |
| `third_party/circle/` | GPL-3.0-or-later | Circle (Rene Stange), github.com/rsta2/circle; its `addon/fatfs` (FatFs by ChaN) has its own BSD-style licence, and its `boot/armstub/armstub8.S` (built into `armstub8-rpi4.bin`; Raspberry Pi (Trading) Ltd and Stephen Warren, modified for Circle) BSD-3-Clause |
| `third_party/circle/addon/wlan/` | Circle's own files GPL-3.0-or-later; the Broadcom Wi-Fi driver ported from Plan 9 (`ether4330.c` and its glue) "GNU General Public License ... version 2" (`addon/wlan/Plan9License`, UC Berkeley's release of Plan 9) | Circle's Wi-Fi add-on, distributed as part of Circle |
| `third_party/circle-stdlib/` | GPL-3.0 | circle-stdlib (Stephan Mühlstrasser), github.com/smuehlst/circle-stdlib |
| `third_party/circle-newlib/` | Its files' own, mostly BSD-style (`COPYING.NEWLIB`) | newlib for Circle, github.com/smuehlst/circle-newlib |
| `third_party/hostap/` | BSD (its `COPYING`) | hostap's WPA supplicant for Circle (github.com/rsta2/hostap), for Wi-Fi |

The commits of the four third-party repositories are in `third_party.txt`; each is an unmodified fork in the
RetroMetalProject organisation.
