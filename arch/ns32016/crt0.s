# crt0.s - the start of a program for a bare 32016
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0
#
# Acorn's ROM loads a program and enters it at its execution address. The program then takes over the machine: it
# puts the supervisor, which it has inside it, in low memory, and that enters the program again, as our CoPro ROMs
# do on the other CPUs: as a C function with a pointer to the calls. If this program was started by another, the
# supervisor is there already. The first five double words are the header that it checks (program_header in mosapi.h).

	.include "arch/ns32016/memory.inc"
	.set	MEMORY_LIMIT, 8		# Offset of memory_limit in mos_api
	.set	EXIT, 20
	.set	OSWRCH, 24
	.set	FEATURES, 88
	.set	FEATURE_FPU, 0		# Its bit
	.set	UNDERFLOW_TRAPS, 8	# In the FSR: then float.c gives the small numbers that the 32081 does not have

	.globl	entry

	.text
entry:
	br	start
	.org	4
	.long	0x72506F43		# "CoPr"
	.long	3			# The version of the interface needed
	.long	97			# For the 32000 family
	.long	0			# with its usual calling convention

start:
	svc
	.byte	OS_SVR			# Our supervisor has this one too
	sprd	intbase,r0
	cmpd	r0,DISPATCH
	beq	ready

	movd	READ_HIGH_WATER,r1
	movqd	0,r2
	movqd	0,r3
	svc
	.byte	OS_BYTE
	movd	r2,r7
	movd	(supervisor_end-supervisor)/4,r0
	addr	supervisor(pc),r1
	movd	SUPERVISOR,r2
	movsd
	addr	entry(pc),r0
	movd	r7,r1
	jump	@SUPERVISOR

ready:
	movd	4(sp),r4
	movd	MEMORY_LIMIT(r4),r0
	lprd	sp,r0
	.if	FPU
	tbitb	FEATURE_FPU,FEATURES(r4)
	bfc	unsuitable
	.endif
	addr	bss_start(pc),r1
	addr	bss_end(pc),r2
1:
	cmpd	r1,r2
	beq	2f
	movqd	0,0(r1)
	addqd	4,r1
	br	1b
2:
	.if	FPU
	lfsr	UNDERFLOW_TRAPS
	.endif
	movqd	0,r0			# No caller's stack frame
	lprd	fp,r0
	movd	r2,tos			# The program's end
	movd	r4,tos
	bsr	_copro_main		# Never returns

	.if	FPU
unsuitable:
	addr	message(pc),r5
1:
	movzbd	0(r5),r0
	cmpqd	0,r0
	beq	2f
	movd	r0,tos
	movd	OSWRCH(r4),r1
	jsr	0(r1)
	cmpqd	0,tos
	addqd	1,r5
	br	1b
2:
	movd	EXIT(r4),r1
	jump	0(r1)

message:
	.ascii	"Needs a 32081, or to be compiled with CPU=ns32016soft\n\r\0"
	.endif

	.align	2
supervisor:
	.incbin	"SUPERVISOR_FILE"
	.align	2
supervisor_end:
