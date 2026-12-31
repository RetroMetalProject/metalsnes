// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// See pthread.h
#ifdef SNES_THREADS
#include_next <sched.h>
#else
#ifndef SNES_COMPAT_SCHED_H
#define SNES_COMPAT_SCHED_H
typedef int cpu_set_t;
#ifdef SNES_CORES
#define sched_yield() __asm__ volatile("yield" : : : "memory")
#else
#define sched_yield() ((void)0)
#endif
#define sched_getaffinity(p, n, s) ((void)(s), 1)
#define CPU_COUNT(s) (*(s) ? 1 : 1)
#endif
#endif
