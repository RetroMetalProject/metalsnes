// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The bench on the Pi (bench.h; SNES_BENCH=1): the frames run back to back, some 100 ms of them a call, each one timed; the CPU's place
 * 100 times a second (the timer's interrupt: the address it came from). At the end SNES/BENCH/<crc>.txt has it all.
 */
#include <circle/timer.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <stdlib.h>
#include "bench.h"

#define SAMPLES 12000
static uint32_t s_us[BENCH_FRAMES], s_pc[SAMPLES];
static volatile int s_samples;
static volatile bool s_running;
static int s_frame = -1;
static uint32_t s_picture, s_sound, s_steps[BENCH_FRAMES / 60][2];

static void sampled(void)
{
    uint64_t pc;
    asm volatile ("mrs %0, elr_el1" : "=r" (pc));
    if (s_running && s_samples < SAMPLES) s_pc[s_samples++] = (uint32_t)pc;
}

extern "C" void bench_start(void) { s_frame = 0; s_samples = 0; s_picture = s_sound = 0; }

extern "C" void bench_run(void (*one)(uint16_t), const emu_machine_t *m, uint32_t crc)
{
    static bool registered;
    if (!registered) { CTimer::Get()->RegisterPeriodicHandler(sampled); registered = true; }
    const u64 until = CTimer::GetClockTicks64() + 100000;
    while (s_frame >= 0 && s_frame < BENCH_FRAMES && CTimer::GetClockTicks64() < until) {
        const uint16_t b = bench_pads(s_frame);
        const u64 t = CTimer::GetClockTicks64();
        s_running = true;
        one(b);
        s_running = false;
        s_us[s_frame] = (uint32_t)(CTimer::GetClockTicks64() - t);
        int n, w, h;
        const int16_t *const p = m->samples_stereo(&n);
        s_sound = emu_crc32(s_sound, (const uint8_t *)p, (size_t)n * 4);
        if (s_frame % 60 == 59) {
            m->picture_size(&w, &h);
            for (int y = 0; y < h; y++) s_picture = emu_crc32(s_picture, emu_framebuffer() + y * m->pitch, (size_t)w * 4);
            s_steps[s_frame / 60][0] = s_picture;
            s_steps[s_frame / 60][1] = s_sound;
        }
        if (++s_frame < BENCH_FRAMES) continue;
        char path[64];
        mkdir("SNES/BENCH", 0777);
        snprintf(path, sizeof(path), "SNES/BENCH/%08lx.txt", (unsigned long)crc);
        FILE *const f = fopen(path, "wb");
        if (f) {
            fprintf(f, "picture %08lx sound %08lx\nus", (unsigned long)s_picture, (unsigned long)s_sound);
            for (int i = 0; i < BENCH_FRAMES; i++) fprintf(f, " %lu", (unsigned long)s_us[i]);
            fprintf(f, "\npc");
            for (int i = 0; i < s_samples; i++) fprintf(f, " %lx", (unsigned long)s_pc[i]);
            fprintf(f, "\n");
            for (int i = 0; i < BENCH_FRAMES / 60; i++) fprintf(f, "%d %08lx %08lx\n", i * 60 + 59, (unsigned long)s_steps[i][0], (unsigned long)s_steps[i][1]);
            fclose(f);
        }
        s_frame = BENCH_FRAMES + 1;
    }
}

extern "C" int bench_stat(char *out, size_t n)
{
    return snprintf(out, n, "bench_done %d bench_frame %d bench_picture %08lx bench_sound %08lx ", s_frame > BENCH_FRAMES, s_frame,
                    (unsigned long)s_picture, (unsigned long)s_sound);
}
