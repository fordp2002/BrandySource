# callcode.s - enters machine code for CALL and USR
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0

	.globl	enter_code

	.text
# int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result)
#
# Calls the code with EAX, EBX, ECX, EDX, ESI, EDI and R8 to R13 as given, the upper half of each 0, and the
# overflow flag clear. Sets *result to its EAX, and returns 1 if it came back with overflow set, otherwise 0.
# The code may change any register but RSP. It ends with RET.
enter_code:
	pushq	%rbx
	pushq	%rbp
	pushq	%r12
	pushq	%r13
	pushq	%r14
	pushq	%r15
	pushq	%rdx
	movl	%edi, %r15d
	movl	%esi, %r14d
	movl	(%r15), %eax
	movl	4(%r15), %ebx
	movl	8(%r15), %ecx
	movl	12(%r15), %edx
	movl	16(%r15), %esi
	movl	20(%r15), %edi
	movl	24(%r15), %r8d
	movl	28(%r15), %r9d
	movl	32(%r15), %r10d
	movl	36(%r15), %r11d
	movl	40(%r15), %r12d
	movl	44(%r15), %r13d
	testl	%r14d, %r14d		# Clears overflow
	call	*%r14
	seto	%cl
	cld
	popq	%rdx
	movl	%eax, (%rdx)
	movzbl	%cl, %eax
	popq	%r15
	popq	%r14
	popq	%r13
	popq	%r12
	popq	%rbp
	popq	%rbx
	ret
