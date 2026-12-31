# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
# The core's files and flags, for the kernel (Makefile) and the PC (host/Makefile). Not built: arqSNES's GPU renderer and its Super
# Game Boy's Game Boy (chips/sgb_none.c in its place)
ARQ	  = third_party/arqsnes
COREFILES = $(addprefix src/,bus cheat cart cpu dsp input mix ppu fastppu smp state system) \
	    $(addprefix src/chips/,necdsp sa1 sa1fast sa1block gsu cx4 spc7110 rtc st018 bsx sufami icd msu1 competition pirate sgb_none obc1 sdd1)
# upstream's own; its warnings are upstream's. One thread: compat/pthread.h's makes none
COREFLAGS = -O3 -fwrapv -fno-common -w -Icompat -I$(ARQ)/arqulators/common -I$(ARQ)/arqulators/emit -I$(ARQ)/src
