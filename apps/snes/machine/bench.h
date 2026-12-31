// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The bench ("Timing"): a minute of each game played by itself, the buttons by the frame's number, so that two
 * builds, and the PC, do the same work. In the kernel only with SNES_BENCH=1; the PC's runner has it as -A 1.
 */
#ifndef SNES_BENCH_H
#define SNES_BENCH_H
#include "emu_platform.h"
#define BENCH_FRAMES 3600

// Start and A by turns through the titles and menus; then running, jumping and firing, with a pause now and then ended at once
static inline uint16_t bench_pads(int f)
{
    if (f < 120) return 0;
    if (f < 1500) {
        const int k = f / 30 % 4, h = f % 30 < 6;
        return !h ? 0 : k == 0 ? EMU_PAD6_START : k == 2 ? EMU_PAD6_B : EMU_PAD6_C;             // Start, A, B, A
    }
    static const uint16_t WAY[] = { EMU_PAD6_RIGHT, EMU_PAD6_RIGHT, EMU_PAD6_UP, EMU_PAD6_RIGHT, EMU_PAD6_DOWN, EMU_PAD6_LEFT };
    uint16_t b = WAY[f / 120 % 6];
    if (f % 50 < 14) b |= EMU_PAD6_B;
    if (f % 16 < 8) b |= EMU_PAD6_A;                                                            // Y
    if (f % 180 < 6) b |= EMU_PAD6_C;
    if (f % 600 < 5 || (f % 600 >= 30 && f % 600 < 35)) b |= EMU_PAD6_START;
    return b;
}
#endif
