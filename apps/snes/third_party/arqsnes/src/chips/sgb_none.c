// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: no Game Boy for the Super Game Boy (arqSNES's sgb.c needs arqGB): never one in its slot
#include "sgb.h"

bool sgbLoad(const unsigned char* rom, size_t size, const unsigned char* boot, size_t bootSize) { (void) rom; (void) size; (void) boot; (void) bootSize; return false; }
void sgbUnload(void) { }
bool sgbLoaded(void) { return false; }
void sgbReset(void) { }
void sgbSetRecompiler(bool on) { (void) on; }
bool sgbHasRecompiler(void) { return false; }
unsigned sgbRun(unsigned dots, unsigned* samples, const int16_t** audio) { (void) audio; *samples = 0; return dots; }
unsigned char* sgbSaveRam(unsigned* size) { *size = 0; return NULL; }
unsigned char* sgbRtc(size_t* size) { *size = 0; return NULL; }
void sgbRtcRead(void) { }
void sgbRtcWrite(void) { }
size_t sgbStateSize(void) { return 0; }
void sgbStateSave(void* data) { (void) data; }
bool sgbStateLoad(const void* data, size_t size) { (void) data; (void) size; return true; }
size_t sgbNarrowShortfall(void) { return 0; }
