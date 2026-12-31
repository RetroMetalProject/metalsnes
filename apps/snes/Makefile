# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# snes (the SNES and Super Famicom): build with `tools/rpi build snes`. A standard-library kernel
# on components/emu_platform: arqSNES (third_party/arqsnes, dc126e3; its files and flags in core.mk) and our glue
# (machine/). host/ runs the same machine on the PC.

COMPONENTS = rmlink rmfiles rmsettings rmapps rmui rmlook rmbrowse rminput rminputui rmvideo rmsound rmnet rmnetui emu_platform filecmd rmboot

include ../../mk/circle-stdlib.mk
include core.mk

COREOBJS = $(addprefix $(ARQ)/,$(addsuffix .o,$(COREFILES) src/chips/gsu_jit/a64/backend src/chips/sa1_jit/a64/backend))
OURS	= machine/snes.o machine/fastppu0.o machine/fastppu1.o machine/px_exec.o

# The drawing and the sound on cores 1 to 3 of the Pi 3 (machine/cores.h); the Pi 4 and 5 have time for all on one
ifeq ($(strip $(RASPPI)),3)
ifndef SNES_ONE_CORE
OURS	+= machine/cores.o machine/cores_start.o
SNESCORES = -DSNES_CORES
machine/cores_start.o: AFLAGS += -DSNES_CORES
endif
endif

# SNES_BENCH=1 (the environment's): each game plays a minute by itself, timed (machine/bench.h); touch machine/snes.c after a change of it
ifdef SNES_BENCH
OURS	+= machine/bench.o
DEFINE	+= -DSNES_BENCH
endif

OBJS	= main.o $(OURS) $(COREOBJS) machine/dsp_hle.o \
	  emu_kernel.o rmfan.o emu_screens.o rmui.o rmlink.o rmsettings.o rmclock.o rmnet.o udpconnection.o rmnetui.o rmnetui_pi.o rmfileserver.o qrcodegen.o rmfiles.o rmapps.o rminput.o rmpadmap.o rmvideo.o \
	  rmsound.o usbdevicefactory.o usbgamepadxboxone.o \
	  emu_outer.o rminputui.o rminputui_pi.o emu_card.o emu_files.o rmlook.o rmlookvideo.o rmbrowse.o rmimage.o rmimagedevice.o fm.o fmscreen.o fmkeys.o fmhost.o machine/snes_outer.o

C_STANDARD = -std=gnu11
# no thread-local storage: cores.h's threads tell themselves apart. All they touch is normal memory: without -mstrict-align small copies
# are inlined (Circle's memcpy goes a byte at a time under 128: 13 % of Kirby's Dream Land 3 on the 3B+)
$(OURS) $(OURS:.o=.d) $(COREOBJS) $(COREOBJS:.o=.d): CFLAGS += -mno-strict-align $(COREFLAGS) -D_Thread_local= -Imachine $(SNESCORES)
# its floating point as the PC's
machine/dsp_hle.o: CPPFLAGS += -mno-strict-align -ffp-contract=off -w
EXTRAINCLUDE += -I$(RASPMETAL)/components/emu_platform/compat

# rmnet and NETWORK, as the other emulators
DEFINE	+= -DEMU_RMNET
EXTRALIBS = $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a \
	    $(CIRCLEHOME)/lib/sound/libsound.a

EXTRACLEAN = machine/*.o machine/*.d $(COREOBJS) $(COREOBJS:.o=.d)

include $(CIRCLEHOME)/Rules.mk
include ../../mk/circle-stdlib-end.mk

-include $(DEPS)
