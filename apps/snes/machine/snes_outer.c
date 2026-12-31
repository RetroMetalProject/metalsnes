/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * The SNES's outer screen (emu_outer.h). Its keys as the guide's CONTROLS.
 */
#include "emu_outer.h"
#include "../version.h"

static const char *const s_Exts[] = {".sfc", ".smc", ".swc", ".fig", 0};

static const emu_control_t s_Keyboard[] = {
	{"Arrows", "the d-pad"}, {"Z, X, C", "Y, B, A"}, {"A, S, D", "L, X, R"}, {"Tab", "SELECT"}, {"Enter", "START"},
	{"Esc, F12", "this menu"}, {"Esc held 2 s", "the launcher"}, {"F11", "the OSD"}, {0, 0}};
static const emu_control_t s_Pads[] = {
	{"D-pad, left stick", "the d-pad"}, {"South, East", "B, A"}, {"West, North", "Y, X"}, {"LB, RB", "L, R"},
	{"Select", "SELECT"}, {"Start", "START"}, {"Third, fourth pad", "with MULTITAP"}, {"Home", "this menu"},
	{"Select + Start held", "the launcher"}, {0, 0}};
static const emu_control_t s_Boot[] = {{"C, H, A", "composite, HDMI, auto"}, {0, 0}};
static const emu_controls_page_t s_Controls[] = {{"KEYBOARD", s_Keyboard}, {"PADS", s_Pads}, {"AT BOOT (TAP)", s_Boot}};

const emu_outer_t snes_outer = {
	SNES_NAME_UPPER,
	{RMLOOK_DECO_VERTICAL, 4, {RMLOOK_RGB (0xD8, 0x2C, 0x2C), RMLOOK_RGB (0xF0, 0xC0, 0x30), RMLOOK_RGB (0x20, 0x98, 0x50),
				   RMLOOK_RGB (0x28, 0x58, 0xB8)}},	/* the Super Famicom's four buttons: A, B, Y, X */
	1, {{"GAMES", s_Exts, "SNES", "No games here."}},
	{"A Super Nintendo and Super Famicom emulator for the Raspberry Pi",
	 "Built on Circle (Rene Stange) and circle-stdlib (Stephan M\xFChlstrasser); arqSNES (Magnominus), from ares (the ares team, "
	 "Near) and Mednafen's snes_faust (the Mednafen Team).",
	 "Put your games in the SNES/ folder. Super NES and Super Famicom are Nintendo's; not affiliated with Nintendo.", 0},
	3, s_Controls,
	SNES_NAME, SNES_VERSION, "https://github.com/RetroMetalProject/metalsnes"};
