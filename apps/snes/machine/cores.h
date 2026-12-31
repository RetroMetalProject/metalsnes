// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The Pi 3's cores 1 to 3 as threads, for arqSNES's drawing and its sound (compat/pthread.h gives it these): from
 * apps/metaldrive/machine/svp_core.c. A core runs one function at a time and sleeps (wfe) without one. What runs there: no Circle, no
 * memory allocated, no interrupts. Without SNES_CORES (the Pi 4 and 5), or if a core doesn't answer: none, all on core 0.
 */
#ifndef SNES_CORES_H
#define SNES_CORES_H
int cores_run(void *(*work)(void *), void *with);       // the core that runs it, or 0: none free
void cores_wait(int core);                              // until its function returns
static inline int cores_self(void)
{
    unsigned long id;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(id));
    return (int)(id & 3);
}
static inline void cores_sleep(void) { __asm__ volatile("wfe" : : : "memory"); }                // until a cores_wake, one missed too
static inline void cores_wake(void) { __asm__ volatile("dsb ish\n sev" : : : "memory"); }
#endif
