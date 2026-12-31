// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The DSP-1 and DSP-2 by supafaust's code (third_party/supafaust: what the chips' commands do, GPL-2.0-or-later) for arqSNES's
 * necdsp.c, so that their games need no firmware. The chip is an object in the memory arqSNES gives (its own chip's data RAM), all
 * plain data: a save state has it.
 */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <new>

typedef int8_t int8; typedef int16_t int16; typedef int32_t int32; typedef int64_t int64;
typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32; typedef uint64_t uint64;
#define INLINE inline __attribute__((always_inline))
#define NO_INLINE __attribute__((noinline))
#define MDFN_UNLIKELY(x) __builtin_expect((x) != 0, 0)
#define MDFN_LIKELY(x) __builtin_expect((x) != 0, 1)
#define SNES_DBG(...) ((void)0)
#define MDFN_SNES_FAUST_DSP1CHIP_TEST           // no save states of its own
#define MDFN_SNES_FAUST_DSP2CHIP_TEST
namespace one {
#include "../third_party/supafaust/dsp1chip.h"
}
namespace two {
#include "../third_party/supafaust/dsp2chip.h"
}
static_assert(sizeof(one::DSP1Chip) <= 4096 && sizeof(two::DSP2Chip) <= 4096 && alignof(one::DSP1Chip) <= 8 && alignof(two::DSP2Chip) <= 8, "the chip's data RAM");

template<class T> static uint8 read(void *m, bool status) { return status ? ((T *)m)->ReadStatus() : ((T *)m)->ReadData(); }

extern "C" {
void dspHlePower(int chip, void *m)
{
    memset(m, 0, 4096);
    if (chip == 1) (new(m) one::DSP1Chip)->Reset(true);
    else (new(m) two::DSP2Chip)->Reset(true);
}
void dspHleRun(int chip, void *m, int32 cycles)
{
    if (chip == 1) ((one::DSP1Chip *)m)->Run(cycles);
    else ((two::DSP2Chip *)m)->Run(cycles);
}
uint8 dspHleRead(int chip, void *m, bool status) { return chip == 1 ? read<one::DSP1Chip>(m, status) : read<two::DSP2Chip>(m, status); }
void dspHleWrite(int chip, void *m, uint8 v)
{
    if (chip == 1) ((one::DSP1Chip *)m)->WriteData(v);
    else ((two::DSP2Chip *)m)->WriteData(v);
}
}
