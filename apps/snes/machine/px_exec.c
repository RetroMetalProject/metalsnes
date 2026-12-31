/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * From apps/metalstation. Memory the CPU may run, for the recompiler, without a change to Circle: Circle maps everything past the program's code
 * as not executable (translationtable64.cpp: PXN in each 64 KB page's descriptor). Here heap pages of our own, aligned to
 * 64 KB, get that bit cleared in the live table. WXN is off (memory64.cpp), so they stay writable.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sys/mman.h"



#define PAGE 0x10000ul
#define PXN (1ul << 53)

/* Circle's heap aligns to 16 at most (memalign asserts) */
static void *px_aligned(size_t align, size_t size)
{
    char *const raw = malloc(size + align + sizeof(void *));
    if (!raw) return NULL;
    char *const p = (char *)(((uintptr_t)raw + sizeof(void *) + align - 1) & ~(uintptr_t)(align - 1));
    ((void **)p)[-1] = raw;
    return p;
}
static void px_aligned_free(void *p) { if (p) free(((void **)p)[-1]); }

static int set_executable(uintptr_t from, uintptr_t to, int on)
{
    uint64_t ttbr;
    __asm__ volatile("mrs %0, ttbr0_el1" : "=r"(ttbr));
    const uint64_t *const l2 = (const uint64_t *)(ttbr & 0x0000FFFFFFFF0000ul);         // 512 MB an entry
    for (uintptr_t a = from; a < to; a += PAGE) {
        const uint64_t t = l2[a >> 29];
        if ((t & 3) != 3) return 0;
        uint64_t *const d = (uint64_t *)(t & 0x0000FFFFFFFF0000ul) + (a >> 16 & 8191);
        if ((*d & 3) != 3 || (*d & 0x0000FFFFFFFF0000ul) != a) return 0;                // not the table we know
        *d = on ? *d & ~PXN : *d | PXN;
        __asm__ volatile("dc civac, %0" : : "r"(d));
    }
    __asm__ volatile("dsb ish\n tlbi vmalle1is\n dsb ish\n ic ialluis\n dsb ish\n isb" : : : "memory");
    return 1;
}

void *px_mmap(size_t size, int prot)
{
    size = (size + PAGE - 1) & ~(PAGE - 1);
    void *const p = px_aligned(PAGE, size);
    if (!p) return MAP_FAILED;
    memset(p, 0, size);                 // as mmap's: the recompiler takes its table of far calls to be empty
    if ((prot & PROT_EXEC) && !set_executable((uintptr_t)p, (uintptr_t)p + size, 1)) {
        printf("snes: the page table isn't as expected\n");
        px_aligned_free(p);
        return MAP_FAILED;
    }
    return p;
}
