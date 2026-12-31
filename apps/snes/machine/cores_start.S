/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * A core's first instructions (cores.c; from apps/metaldrive/machine/svp_core_start.S), from the firmware's spin table: EL2, caches and MMU off. To EL1 as Circle's
 * startup64.S leaves core 0, then core 0's translation registers, the caches on, a stack, cores_main.
 */
#ifdef SNES_CORES

	.text
	.globl	cores_entry
cores_entry:
	msr	daifset, #15
	mrs	x0, CurrentEL
	cmp	x0, #8
	b.ne	1f

	mrs	x0, cnthctl_el2
	orr	x0, x0, #3
	msr	cnthctl_el2, x0
	msr	cntvoff_el2, xzr
	mrs	x0, midr_el1
	msr	vpidr_el2, x0
	mrs	x0, mpidr_el1
	msr	vmpidr_el2, x0
	mov	x0, #0x33ff
	msr	cptr_el2, x0
	msr	hstr_el2, xzr
	mov	x0, #(1 << 31)
	msr	hcr_el2, x0
	mov	x0, #0x0800
	movk	x0, #0x30d0, lsl #16
	msr	sctlr_el1, x0
	mov	x0, #0x3c4			/* EL1 with SP_EL0, every interrupt masked */
	msr	spsr_el2, x0
	adr	x0, 1f
	msr	elr_el2, x0
	eret

1:	msr	spsel, #0
	adrp	x0, cores_registers
	add	x0, x0, :lo12:cores_registers
	ldp	x1, x2, [x0]			/* ttbr0, tcr */
	ldp	x3, x4, [x0, #16]		/* mair, cpacr */
	ldp	x5, x6, [x0, #32]		/* sctlr, the stacks */
	mrs	x8, mpidr_el1
	and	x8, x8, #3
	add	x8, x8, #1
	add	x6, x6, x8, lsl #16		/* 64 KB each: the end of this core's */
	msr	mair_el1, x3
	msr	tcr_el1, x2
	msr	ttbr0_el1, x1
	msr	cpacr_el1, x4
	adrp	x7, cores_vectors
	add	x7, x7, :lo12:cores_vectors
	msr	vbar_el1, x7
	isb
	tlbi	vmalle1
	ic	iallu
	dsb	nsh
	isb
	msr	sctlr_el1, x5
	isb
	mov	sp, x6
	mov	x29, xzr
	mov	x30, xzr
	b	cores_main

/* An exception here: the core stays */
	.balign	2048
cores_vectors:
	.rept	16
	.balign	128
	wfe
	b	.-4
	.endr

#endif
