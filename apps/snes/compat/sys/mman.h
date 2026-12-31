// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// The recompilers' memory for code: machine/px_exec.c's on the Pi, the system's on the PC (host/exec_host.c)
#ifndef SNES_COMPAT_MMAN_H
#define SNES_COMPAT_MMAN_H
#include <stddef.h>
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
#define MAP_PRIVATE 2
#define MAP_ANONYMOUS 32
#define MAP_FAILED ((void *)-1)
void *px_mmap(size_t size, int prot);
#define mmap(a, n, p, f, d, o) px_mmap(n, p)
#endif
