// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * cores.h: the cores started from the firmware's spin table with core 0's own page tables (Circle's, shared between the cores
 * already). Leaving the app resets the whole board.
 */
#include "cores.h"
#include <stdint.h>

#define SPIN_TABLE ((volatile uint64_t *)0xD8)          // a place a core
#define LINE 64
#define CORES 4
#define STACK 65536

typedef struct {                        // read by a core with its caches off: cores_start.S knows the order
    uint64_t ttbr0, tcr, mair, cpacr, sctlr, stacks;
} __attribute__((aligned(LINE))) registers_t;

registers_t cores_registers;
static uint8_t s_stacks[CORES][STACK] __attribute__((aligned(LINE)));   // a core's ends where the next one's starts
static struct {
    void *(*work)(void *);
    void *with;
    uint32_t given;                     // core 0 writes the three
    uint32_t done __attribute__((aligned(LINE)));       // the core writes
} __attribute__((aligned(LINE))) s_core[CORES];
#define HERE 0x80000000u

extern void cores_entry(void);          // cores_start.S

static inline uint64_t ticks(void)      // 19.2 MHz
{
    uint64_t t;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(t));
    return t;
}

static void to_memory(const volatile void *p)           // past the caches, for a core that has them off
{
    __asm__ volatile("dc civac, %0\n dsb sy" : : "r"(p) : "memory");
}

void cores_main(void)                   // a core's, for good
{
    const int me = cores_self();
    uint32_t seen = 0;
    __atomic_store_n(&s_core[me].done, HERE, __ATOMIC_RELEASE);
    for (;;) {
        uint32_t given;
        while ((given = __atomic_load_n(&s_core[me].given, __ATOMIC_ACQUIRE)) == seen) cores_sleep();
        seen = given;
        s_core[me].work(s_core[me].with);
        __atomic_store_n(&s_core[me].done, seen, __ATOMIC_RELEASE);
        cores_wake();
    }
}

static unsigned start(void)             // which cores answer, a bit each
{
    __asm__ volatile("mrs %0, ttbr0_el1" : "=r"(cores_registers.ttbr0));
    __asm__ volatile("mrs %0, tcr_el1" : "=r"(cores_registers.tcr));
    __asm__ volatile("mrs %0, mair_el1" : "=r"(cores_registers.mair));
    __asm__ volatile("mrs %0, cpacr_el1" : "=r"(cores_registers.cpacr));
    __asm__ volatile("mrs %0, sctlr_el1" : "=r"(cores_registers.sctlr));
    cores_registers.stacks = (uint64_t)(uintptr_t)s_stacks;
    to_memory(&cores_registers);
    for (int i = 1; i < CORES; i++) {
        SPIN_TABLE[i] = (uint64_t)(uintptr_t)cores_entry;
        to_memory(&SPIN_TABLE[i]);
    }
    cores_wake();
    unsigned here = 0;
    for (const uint64_t t = ticks(); here != 14 && ticks() - t < 19200000 / 10;) {
        for (int i = 1; i < CORES; i++) if (__atomic_load_n(&s_core[i].done, __ATOMIC_ACQUIRE) == HERE) here |= 1u << i;
    }
    return here;
}

int cores_run(void *(*work)(void *), void *with)
{
    static unsigned here;
    static int tried;
    if (!tried) here = start();
    tried = 1;
    for (int i = 1; i < CORES; i++) {
        if (!(here >> i & 1) || (s_core[i].given && __atomic_load_n(&s_core[i].done, __ATOMIC_ACQUIRE) != s_core[i].given)) continue;
        s_core[i].work = work;
        s_core[i].with = with;
        __atomic_store_n(&s_core[i].given, s_core[i].given % (HERE - 1) + 1, __ATOMIC_RELEASE);
        cores_wake();
        return i;
    }
    return 0;
}

void cores_wait(int core)
{
    while (__atomic_load_n(&s_core[core].done, __ATOMIC_ACQUIRE) != s_core[core].given) cores_sleep();
}
