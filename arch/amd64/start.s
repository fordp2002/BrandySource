# start.s - the CoPro ROM's start-up, exception and context code for a PC's CPU
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# The CPU starts as every PC does, 16 bytes below the top of the first 4 GB, in the 8086's 16-bit mode. The
# code there goes through 32-bit mode to 64-bit mode, and copies the rest of the ROM to &3000.
#
# Everything runs with the highest privilege. Each address is itself: the page tables only say so. The Tube's
# IRQ is interrupt &20, and its NMI is the CPU's own. Interrupts and exceptions have stacks of their own, so a
# program can use what is below its stack pointer.
#
# C code keeps RBX, RBP and R12 to R15, takes RDI, RSI, RDX... and gives a result in EAX.

	.set	TUBE_DATA_3, 0xFFFE0005
	.set	PAGE_TABLES, 0x1000
	.set	STACK, 0x8000
	.set	IRQ, 0x20
	.set	CODE_32, 0x08		# Offsets in the descriptor table
	.set	DATA, 0x10
	.set	CODE_64, 0x18
	.set	TASK, 0x20
	.set	EFER, 0xC0000080

	.globl	save_context, restart, enter_program, set_transfer, interrupts_on, new_code, reset

	.section .reset, "ax"
	.code16
reset:
	jmp	start_16
	.balign	16, 0xF4

	.section .boot, "ax"
start_16:
	cli
	lgdtl	%cs:(boot_table_pointer - start_16)
	movl	%cr0, %eax
	orl	$1, %eax		# Protected mode
	movl	%eax, %cr0
	ljmpl	$CODE_32, $start_32

	.balign	8
boot_table:
	.quad	0
	.quad	0x00CF9B000000FFFF	# 32-bit code
	.quad	0x00CF93000000FFFF	# Data
	.quad	0x00AF9B000000FFFF	# 64-bit code
boot_table_pointer:
	.word	. - boot_table - 1
	.long	boot_table

	.code32
start_32:
	movl	$DATA, %eax
	movl	%eax, %ds
	movl	%eax, %es
	movl	%eax, %ss
	cld
	movl	$image_start, %esi
	movl	$copy_start, %edi
	movl	$copy_end, %ecx
	subl	%edi, %ecx
	rep movsb

	movl	$PAGE_TABLES, %edi	# 4 pages of 1 GB each
	xorl	%eax, %eax
	movl	$0x2000 / 4, %ecx
	rep stosl
	movl	$PAGE_TABLES + 0x1000 + 3, PAGE_TABLES
	movl	$0x00000083, PAGE_TABLES + 0x1000
	movl	$0x40000083, PAGE_TABLES + 0x1008
	movl	$0x80000083, PAGE_TABLES + 0x1010
	movl	$0xC0000083, PAGE_TABLES + 0x1018
	movl	$PAGE_TABLES, %eax
	movl	%eax, %cr3
	movl	$0x620, %eax		# Large addresses in the page tables, and SSE with its exceptions
	movl	%eax, %cr4
	movl	$EFER, %ecx
	rdmsr
	orl	$0x100, %eax		# 64-bit mode, when there are pages
	wrmsr
	movl	$0x80000023, %eax	# Pages, floating point errors as exceptions, and protected mode
	movl	%eax, %cr0
	ljmpl	$CODE_64, $restart

	.text
	.code64
# Starts, or starts again after a program has ended, with nothing on the stack
restart:
	cli
	cld
	movl	$STACK, %esp
	movl	$bss_start, %edi
	movl	$bss_end, %ecx
	subl	%edi, %ecx
	xorl	%eax, %eax
	rep stosb

	movl	$interrupt_table, %edi	# A gate for each of the first 33 interrupts
	movl	$entries, %esi
	xorl	%ecx, %ecx
1:
	movw	%si, (%rdi)
	movw	$CODE_64, 2(%rdi)
	movw	$0x8E03, 4(%rdi)	# On stack 3, with interrupts off
	addl	$16, %edi
	addl	$ENTRY_SIZE, %esi
	incl	%ecx
	cmpl	$IRQ, %ecx
	jne	1b
	movw	$irq_entry, (%rdi)
	movw	$CODE_64, 2(%rdi)
	movw	$0x8E01, 4(%rdi)
	movl	$nmi_entry, %eax
	movw	%ax, interrupt_table + 2 * 16
	movw	$0x8E02, interrupt_table + 2 * 16 + 4

	movl	$irq_stack_end, task + 36
	movl	$nmi_stack_end, task + 44
	movl	$exception_stack_end, task + 52
	lgdt	table_pointer
	movb	$0x89, table + TASK + 5	# Not in use yet, or LTR refuses it
	movl	$TASK, %eax
	ltr	%ax
	lidt	interrupt_table_pointer
	fninit
	ldmxcsr	sse_control
	movq	$nmi_ignore, nmi_routine
	xorl	%ebp, %ebp
	xorl	%edi, %edi
	call	rom_main

# Each exception puts its number on the stack, above 0 if the CPU itself has not put an error code
	.set	ENTRY_SIZE, 16
	.balign	16
entries:
	.set	vector, 0
	.rept	32
	.balign	ENTRY_SIZE
	.if	vector != 8 && vector != 17 && vector != 21 && vector != 29 && vector != 30 && (vector < 10 || vector > 14)
	pushq	$0
	.endif
	pushq	$vector
	jmp	bad
	.set	vector, vector + 1
	.endr

# Goes back to the ROM's own stack by the return from interrupt, as the CPU takes no other NMI until that
bad:
	movq	(%rsp), %rdi
	movq	16(%rsp), %rsi		# Where it happened
	movl	$STACK, %esp
	pushq	$DATA
	pushq	$STACK
	pushq	$0x202			# Interrupts on
	pushq	$CODE_64
	pushq	$1f
	iretq
1:
	cld
	call	exception
	jmp	restart

# void interrupts_on(void)
interrupts_on:
	sti
	ret

# IRQ: the C handler does the work. If it returns non-zero, the host has reported an error, so the
# operating system call under way will get no answer: go back to where that call began, by the
# context it saved, with interrupts on.
irq_entry:
	pushq	%rax
	pushq	%rcx
	pushq	%rdx
	pushq	%rsi
	pushq	%rdi
	pushq	%r8
	pushq	%r9
	pushq	%r10
	pushq	%r11
	cld
	call	irq_handler
	testl	%eax, %eax
	jnz	1f
	popq	%r11
	popq	%r10
	popq	%r9
	popq	%r8
	popq	%rdi
	popq	%rsi
	popq	%rdx
	popq	%rcx
	popq	%rax
	iretq
1:
	movq	call_context, %rbx
	movq	call_context + 8, %rbp
	movq	call_context + 16, %r12
	movq	call_context + 24, %r13
	movq	call_context + 32, %r14
	movq	call_context + 40, %r15
	movq	call_context + 48, %rsp
	movq	call_context + 56, %rcx
	movl	$1, %eax
	sti
	jmp	*%rcx

# int save_context(void) - returns 0, and then 1 if an error ends the call
save_context:
	popq	%rcx			# The stack as it will be after the return
	movq	%rbx, call_context
	movq	%rbp, call_context + 8
	movq	%r12, call_context + 16
	movq	%r13, call_context + 24
	movq	%r14, call_context + 32
	movq	%r15, call_context + 40
	movq	%rsp, call_context + 48
	movq	%rcx, call_context + 56
	xorl	%eax, %eax
	jmp	*%rcx

# void enter_program(const mos_api *api, unsigned int address) - the program may use any register
enter_program:
	andq	$-16, %rsp
	movl	%esi, %esi
	call	*%rsi
	jmp	restart

# void set_transfer(unsigned int address, int type) - called with interrupts for IRQ masked, with the
# type of transfer, 0 to 3. An NMI does the transfer, one interrupt for each byte or pair.
set_transfer:
	movl	%edi, %edi
	movq	%rdi, nmi_address
	movl	%esi, %esi
	movq	handlers(, %rsi, 8), %rax
	movq	%rax, nmi_routine
	ret

handlers:
	.quad	write_1			# 0: single bytes to the host
	.quad	read_1			# 1: single bytes from the host
	.quad	write_2			# 2: pairs to the host
	.quad	read_2			# 3: pairs from the host

nmi_entry:
	pushq	%rax
	pushq	%rcx
	pushq	%rdx
	movq	nmi_address, %rcx
	movl	$TUBE_DATA_3, %edx
	jmp	*nmi_routine

write_2:
	movb	(%rcx), %al
	incq	%rcx
	movb	%al, (%rdx)
write_1:
	movb	(%rcx), %al
	incq	%rcx
	movb	%al, (%rdx)
	jmp	nmi_end

read_2:
	movb	(%rdx), %al
	movb	%al, (%rcx)
	incq	%rcx
read_1:
	movb	(%rdx), %al
	movb	%al, (%rcx)
	incq	%rcx
nmi_end:
	movq	%rcx, nmi_address
nmi_ignore:
	popq	%rdx
	popq	%rcx
	popq	%rax
	iretq

# void new_code(void *address, unsigned int length) - this CPU sees for itself when code is written
new_code:
	ret

	.data
	.balign	8
table:
	.quad	0
	.quad	0x00CF9B000000FFFF
	.quad	0x00CF93000000FFFF
	.quad	0x00AF9B000000FFFF
	.word	103, task		# The task's state, only for where the stacks are
	.byte	0, 0x89, 0, 0
	.quad	0
table_pointer:
	.word	. - table - 1
	.quad	table
interrupt_table_pointer:
	.word	33 * 16 - 1
	.quad	interrupt_table
	.balign	4
sse_control:
	.long	0x1F80			# No exceptions, and rounding to the nearest

	.bss
	.balign	16
interrupt_table:
	.skip	33 * 16
task:
	.skip	104
nmi_address:
	.quad	0
nmi_routine:
	.quad	0
	.balign	16
	.skip	1024
irq_stack_end:
	.skip	256
nmi_stack_end:
	.skip	256
exception_stack_end:
