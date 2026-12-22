# setjmp.s - setjmp and longjmp for a PC's CPU
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0

	.globl	setjmp, longjmp

	.text
setjmp:
	movl	%edi, %edi
	popq	%rcx			# The stack as it will be after the return
	movq	%rbx, (%rdi)
	movq	%rbp, 8(%rdi)
	movq	%r12, 16(%rdi)
	movq	%r13, 24(%rdi)
	movq	%r14, 32(%rdi)
	movq	%r15, 40(%rdi)
	movq	%rsp, 48(%rdi)
	movq	%rcx, 56(%rdi)
	xorl	%eax, %eax
	jmp	*%rcx

longjmp:
	movl	%edi, %edi
	movl	%esi, %eax
	testl	%eax, %eax
	jnz	1f
	incl	%eax			# setjmp() must not seem to return for the first time
1:
	movq	(%rdi), %rbx
	movq	8(%rdi), %rbp
	movq	16(%rdi), %r12
	movq	24(%rdi), %r13
	movq	32(%rdi), %r14
	movq	40(%rdi), %r15
	movq	48(%rdi), %rsp
	jmp	*56(%rdi)
