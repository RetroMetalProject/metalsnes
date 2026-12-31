// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// arqSNES's threads, its picture's and its sound's: the Pi 3's other cores (machine/cores.h, SNES_CORES), the PC's own (SNES_THREADS, the
// tests'), or none. A lock is nothing: arqSNES's only guard its sleeps, and a core's sleep ends with a wake that came before it too
#ifdef SNES_THREADS
#include_next <pthread.h>
#else
#ifndef SNES_COMPAT_PTHREAD_H
#define SNES_COMPAT_PTHREAD_H
#include <sys/types.h>
#include <time.h>
#ifndef CLOCK_MONOTONIC                 // newlib's needs a define; only its waits would ask
#define CLOCK_MONOTONIC 4
int clock_gettime(clockid_t, struct timespec *);
#endif
#define PTHREAD_MUTEX_INITIALIZER {0}
#define PTHREAD_COND_INITIALIZER {0}
#define pthread_mutex_lock(m) ((void)(m))
#define pthread_mutex_unlock(m) ((void)(m))
#ifdef SNES_CORES
#include "cores.h"
#define pthread_cond_wait(c, m) ((void)(c), (void)(m), cores_sleep())
#define pthread_cond_signal(c) ((void)(c), cores_wake())
#define pthread_cond_broadcast(c) ((void)(c), cores_wake())
#define pthread_create(t, a, f, d) ((*(int *)(t) = cores_run(f, d)) == 0)
#define pthread_join(t, r) cores_wait((int)(t))
#else
#define pthread_cond_wait(c, m) ((void)(c), (void)(m))
#define pthread_cond_signal(c) ((void)(c))
#define pthread_cond_broadcast(c) ((void)(c))
#define pthread_create(t, a, f, d) ((void)(f), 1)
#define pthread_join(t, r) ((void)(t))
#endif
#endif
#endif
