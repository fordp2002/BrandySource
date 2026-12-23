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
	addr	bss_start(pc),r1
	addr	bss_end(pc),r2
1:
	cmpd	r1,r2
	beq	2f
	movqd	0,0(r1)
	addqd	4,r1
	br	1b
2:
	lfsr	UNDERFLOW_TRAPS
	movqd	0,r0			# No caller's stack frame
	lprd	fp,r0
	movd	r2,tos			# The program's end
	movd	r4,tos
	bsr	_copro_main		# Never returns

	.align	2
supervisor:
	.incbin	"SUPERVISOR_FILE"
	.align	2
supervisor_end:
