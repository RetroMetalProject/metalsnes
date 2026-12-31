// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// snes: the Super Nintendo and Super Famicom through arqSNES, on components/emu_platform. The machine is
// machine/snes.c.
#include <circle/startup.h>

#include "emu_platform.h"

extern "C" const emu_machine_t SNES_MACHINE;

int main (void)
{
	if (emu_platform_run (&SNES_MACHINE) == 1)
	{
		reboot ();
		return EXIT_REBOOT;
	}
	halt ();
	return EXIT_HALT;
}
