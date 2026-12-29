@ crt0.s - the start of a program for PiTubeDirect's Native ARM co-processor
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0
@
@ PiTubeDirect enters a program at its file's execution address, in user mode, with its own stack. The first
@ five words are the header that our CoPro ROMs check (program_header in mosapi.h), so that they refuse a
@ program for this one. PiTubeDirect looks for other headers there, and the branch says that this is not one.

	.set	OS_GetEnv, 0x10
	.set	OS_EnterOS, 0x16
	.set	RESERVED, 64	@ Bytes at the end of memory, for native.c
	.set	USER_MODE, 0x10
	.set	FIQ_MODE, 0x11
	.set	SVC_MODE, 0x13
	.set	ARM1176, 0xB76
	.set	RUN_FAST, 0x03000000	@ In FPSCR: DN and FZ

	.set	PANOS_MAGIC, 0x6F6E6150
	.set	MEMORY_LIMIT, 8	@ Offset of memory_limit in mos_api

	.global	entry

	.section .start, "ax"
entry:
	b	start
	.word	0x72506F43	@ "CoPr"
	.word	3	@ The version of the interface needed
	.word	40	@ For an ARM
	.word	0	@ with the usual calling convention

@ Panos has the calls ready, and gives its magic number to say so
start:
	ldr	r2, =PANOS_MAGIC
	cmp	r1, r2
	beq	under_panos
	svc	OS_GetEnv
	sub	sp, r1, #RESERVED
	ldr	r1, =bss_start
	ldr	r2, =bss_end
	mov	r3, #0
1:
	cmp	r1, r2
	strlo	r3, [r1], #4
	blo	1b
	mov	r8, r0	@ The command

@ An error from the BBC leaves things on the supervisor's stacks, so calls.s needs to know where these are now
	svc	OS_EnterOS
	mov	r4, sp
	cpsid	if, #FIQ_MODE
	mov	r5, sp
	cpsid	if, #SVC_MODE
	mrc	p15, 0, r6, c0, c0, 0	@ Which CPU
	cpsie	if, #USER_MODE
	ldr	r1, =supervisor_stacks
	stmia	r1, {r4, r5}

@ The VFP of the first Pis stops the program at the smallest numbers (denormals) and at NaNs, unless it is told
@ to make them 0, and a plain NaN. The later ones need no such help.
	mov	r3, #0
	mov	r2, r6, lsl #16
	mov	r2, r2, lsr #20
	ldr	r1, =ARM1176
	cmp	r2, r1
	moveq	r3, #RUN_FAST
	vmsr	fpscr, r3

	mov	r0, r8
	add	r1, sp, #0	@ Where the reserved memory is
	mov	r2, r6
	bl	native_start	@ Returns the table of calls
	ldr	r1, =bss_end	@ The program's end
	mov	r11, #0
	bl	copro_main	@ Never returns

under_panos:
	ldr	sp, [r0, #MEMORY_LIMIT]
	ldr	r1, =bss_start
	ldr	r2, =bss_end
	mov	r3, #0
1:
	cmp	r1, r2
	strlo	r3, [r1], #4
	blo	1b
	mov	r11, #0
	bl	copro_main	@ Never returns, with the program's end in R1
	.ltorg
