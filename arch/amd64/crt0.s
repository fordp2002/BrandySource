# crt0.s - the start of a program for the CoPro ROM, on a PC's CPU
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# The ROM enters a program at its file's execution address, as a C function with a pointer to the ROM's
# calls. The first five words are the header the ROM checks (program_header in mosapi.h).

	.set	MEMORY_LIMIT, 8		# Offset of memory_limit in mos_api

	.globl	entry

	.section .start, "ax"
entry:
	jmp	start
	.balign	4, 0x90
	.long	0x72506F43		# "CoPr"
	.long	3			# The version of the ROM's interface needed
	.long	62			# For x86-64
	.long	2			# with 32-bit addresses
start:
	movl	%edi, %edx
	movl	MEMORY_LIMIT(%rdx), %esp
	cld
	movl	$bss_start, %edi
	movl	$bss_end, %ecx
	subl	%edi, %ecx
	xorl	%eax, %eax
	rep stosb
	xorl	%ebp, %ebp		# No caller's stack frame
	movl	%edx, %edi
	movl	$bss_end, %esi		# The program's end
	call	copro_main		# Never returns
