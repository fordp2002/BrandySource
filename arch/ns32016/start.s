# start.s - the 32016's supervisor: start, end, traps, and the Tube's interrupts
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0
#
# This is what the other CPUs have in the CoPro ROM. Here every program brings it, as Acorn's ROM stays in its socket.
# While a program runs, nothing of that ROM is used. Its memory is left as it was, so that it can go on at the end.
#
# Everything runs in supervisor mode. Programs have the stack SP1. Traps and interrupts have SP0, which the CPU
# chooses by itself. The Tube's IRQ is the CPU's INT, and its NMI the CPU's NMI, which nothing can turn off.
#
# C code keeps R3 to R7, F4 to F7 and FP, and gives a result in R0. FPU is 1 for a 32016 with a 32081, and 0 for one without.

	.include "arch/ns32016/memory.inc"
	.set	TUBE_STATUS_2, 0xFFFFF4
	.set	TUBE_STATUS_3, 0xFFFFF8
	.set	TUBE_DATA_3, 0xFFFFFA
	.set	TUBE_STATUS_4, 0xFFFFFC
	.set	TUBE_DATA_4, 0xFFFFFE
	.set	SLOW_ENTRY, 4		# Where these are, after nmi_address
	.set	FAST_ENTRY, 8
	.set	STARTING, 12
	.set	IDLE, 170000		# About two seconds, in turns of the loops that wait
	.set	STACK, 0x8000		# For interrupts
	.set	EXCEPTION_STACK, 0x7000	# For a program's handler after an exception
	.set	HANDLERS, 16

	.globl	_restart, _enter_program, _save_context, _set_transfer, _send_page, _receive_page, _interrupts_on
	.globl	_nmi_handlers, _nmi_write_1, _room_for_one

	.text
# Entered by crt0.s, in supervisor mode, with the program's address in R0 and the end of the memory in R1
start:
	bicpsrw	PSR_INTERRUPTS
	movd	r0,_program_address(pc)
	movd	r1,_memory_end(pc)
	sprd	intbase,old_intbase(pc)
	sprw	mod,old_module(pc)
	sprd	sp,old_program_stack(pc)
	bicpsrw	PSR_STACK
	sprd	sp,old_stack(pc)
	addr	@STACK,r0
	lprd	sp,r0
	bispsrw	PSR_STACK
	addr	@EXCEPTION_STACK,r0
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
# All the handlers are in one module, which begins at address 0
	addr	nmi_address(pc),@MODULE		# Its SB, which is for nmi_write and the others there
	movqd	0,@MODULE+4
	movqd	0,@MODULE+8
	movqd	0,r1
3:
	movd	handlers(pc)[r1:d],r0
	ashd	16,r0
	ord	MODULE,r0
	movd	r0,@DISPATCH[r1:d]
	addqd	1,r1
	cmpd	r1,HANDLERS
	bne	3b
	addr	@DISPATCH,r0
	lprd	intbase,r0
	addr	@MODULE,r0
	lprw	mod,r0
	.if	FPU
	setcfg	[f]
	.endif
	movqd	0,r0
	lprd	fp,r0
	bsr	_rom_main

# Ends the program, wherever it is: Acorn's ROM goes on with its own handlers and stacks
_restart:
	bicpsrw	PSR_INTERRUPTS
	lprd	intbase,old_intbase(pc)
	lprw	mod,old_module(pc)
	bicpsrw	PSR_STACK
	lprd	sp,old_stack(pc)
	bispsrw	PSR_STACK
	lprd	sp,old_program_stack(pc)
	bispsrw	PSR_INTERRUPTS
	svc
	.byte	OS_EXIT

# void interrupts_on(void)
_interrupts_on:
	bispsrw	PSR_INTERRUPTS
	ret	0

# void enter_program(const mos_api *api, unsigned int address)
_enter_program:
	movd	8(sp),r1
	movd	4(sp),tos
	jsr	0(r1)
	br	_restart

# By vector. The CPU has only the first eleven.
	.align	2
handlers:
	.long	irq_entry
	.long	nmi_read_1
	.long	bad_0
	.if	FPU
	.long	float_entry
	.else
	.long	bad_1
	.endif
	.long	bad_2
	.long	svc_entry
	.long	bad_4
	.long	bad_5
	.long	bad_6
	.long	bad_7
	.long	bad_8
	.long	bad_8
	.long	bad_8
	.long	bad_8
	.long	bad_8
	.long	bad_8

# The one call that crt0.s makes before it knows whether we are here
svc_entry:
	movd	r0,tos
	movd	4(sp),r0
	cmpb	1(r0),OS_SVR
	movd	tos,r0
	bne	bad_3
	addqd	2,0(sp)
	rett	0

# Exceptions, each with its place in EXCEPTION_NAMES (machine.h). exception() does not return. It has a stack of its own,
# and is in the same mode as a program, as it may call the program's handler, which can leave by longjmp().
	.macro	bad number
bad_\number:
	movqd	\number,r1
	br	bad
	.endm

	bad	0
	bad	1
	bad	2
	bad	3
	bad	4
	bad	5
	bad	6
	bad	7
bad_8:
	addr	@8,r1
bad:
	movd	0(sp),r2
	addr	@STACK,r0
	lprd	sp,r0
	bispsrw	PSR_STACK+PSR_INTERRUPTS
	addr	@EXCEPTION_STACK,r0
	lprd	sp,r0
	movd	r2,tos
	movd	r1,tos
	bsr	_exception
	br	_restart

# The 32081 has refused an instruction. float.c obeys it instead, with the registers in the order of its structure.
# It gives 0 if that is not an instruction that it knows.
	.if	FPU
float_entry:
	movl	f6,tos
	movl	f4,tos
	movl	f2,tos
	movl	f0,tos
	save	[r0,r1,r2,r3,r4,r5,r6,r7]
	sprd	fp,tos
	bispsrw	PSR_STACK
	sprd	sp,r0
	bicpsrw	PSR_STACK
	movd	r0,tos
	sprd	sp,r0
	movd	r0,tos
	bsr	_float_trap
	cmpqd	0,tos
	movd	tos,r1
	bispsrw	PSR_STACK
	lprd	sp,r1
	bicpsrw	PSR_STACK
	cmpqd	0,tos			# FP has not changed
	cmpqd	0,r0
	restore	[r0,r1,r2,r3,r4,r5,r6,r7]
	movl	tos,f0
	movl	tos,f2
	movl	tos,f4
	movl	tos,f6
	beq	bad_1
	rett	0
	.endif

# The Tube's IRQ: tube.c does the work. If it returns non-zero, the host has reported an error, so the operating system
# call under way will get no answer: go back to where that call began, with interrupts on.
irq_entry:
	save	[r0,r1,r2]
	bsr	_irq_handler
	cmpqd	0,r0
	bne	1f
	restore	[r0,r1,r2]
	rett	0
1:
	addr	@STACK,r0
	lprd	sp,r0
	bispsrw	PSR_STACK
	addr	_call_context(pc),r1
	movd	0(r1),r3
	movd	4(r1),r4
	movd	8(r1),r5
	movd	12(r1),r6
	movd	16(r1),r7
	lprd	fp,20(r1)
	lprd	sp,24(r1)
	movqd	1,r0
	bispsrw	PSR_INTERRUPTS
	movd	28(r1),r1
	jump	0(r1)

# int save_context(void) - returns 0, and then 1 if an error ends the call
_save_context:
	movd	tos,r1
	addr	_call_context(pc),r0
	movd	r3,0(r0)
	movd	r4,4(r0)
	movd	r5,8(r0)
	movd	r6,12(r0)
	movd	r7,16(r0)
	sprd	fp,20(r0)
	sprd	sp,24(r0)
	movd	r1,28(r0)
	movqd	0,r0
	jump	0(r1)

# void set_transfer(unsigned int address, int type) - called with interrupts for IRQ masked, with the type of
# transfer, 0 to 3. NMIs then do the transfer. The first can come before the host's last byte in register 4 has been read.
_set_transfer:
	movd	4(sp),nmi_address(pc)
	movd	8(sp),r0
	movd	_nmi_handlers(pc)[r0:d],r0
	ashd	16,r0
	ord	MODULE,r0
	movd	r0,slow_entry(pc)
	movd	r0,@DISPATCH+4
	addr	nmi_ignore(pc),r0
	tbitb	0,8(sp)
	bfs	1f
	addr	nmi_write_more(pc),r0
1:
	ashd	16,r0
	ord	MODULE,r0
	movd	r0,fast_entry(pc)
	movqb	1,starting(pc)
2:
	cmpqb	0,starting(pc)			# An NMI has read it if this is 0
	beq	3f
	cmpqb	0,@TUBE_STATUS_4
	ble	2b
	cbitb	0,starting(pc)
	bfc	3f
	movb	@TUBE_DATA_4,r0
3:
	ret	0

	.align	2
_nmi_handlers:
	.long	nmi_write		# 0: single bytes to the host. machine.c may change it to _nmi_write_1
	.long	nmi_read_1		# 1: single bytes from the host
	.long	nmi_write		# 2: pairs to the host
	.long	nmi_read_2		# 3: pairs from the host

# The host allows as little as 26 microseconds a byte, 156 clocks, or 177 when it takes them, and to take an NMI and return
# is about 160 without doing anything. But register 3 holds two bytes. The supervisor's SB is the address of nmi_address,
# so 0(0(sb)) is what that points to.
#
# There is an NMI for the host to take bytes only when it has had them all, so there is room for two. They have to be there
# within the 177 clocks. So the first NMI does not return. It has the next two ready in registers, and waits until the
# host has more to say in register 2 or 4, or has taken nothing for two seconds, which is longer than a disc needs to
# start. The other NMIs come while it does and have only those to write. IRQs wait too.
#
# The status says that there is no room after one, which is wrong. At the end there are up to two too many. The host
# throws those away before its next transfer. This does for pairs too.
nmi_write:
	movb	0(0(sb)),@TUBE_DATA_3
	movb	1(0(sb)),@TUBE_DATA_3
	addqd	2,0(sb)
	save	[r0,r1,r2,r3]
	addr	@TUBE_DATA_3,r1
1:
	movd	0(sb),r0
	movd	r0,tos
	movb	0(r0),r2
	movb	1(r0),r3
	movd	FAST_ENTRY(sb),@DISPATCH+4
	cmpd	tos,0(sb)			# If this NMI was late, there has been another
	bne	1b
	save	[r4,r5]
2:
	movd	r0,r5
	movd	IDLE,r4
3:
	cmpd	r0,r5
	bne	2b
	cmpqb	0,TUBE_STATUS_2 - TUBE_DATA_3(r1)	# Is the top bit, that there is something to read, set?
	bgt	4f
	cmpqb	0,TUBE_STATUS_4 - TUBE_DATA_3(r1)
	bgt	6f
	acbd	-1,r4,3b
4:
	movd	r0,r5
	movd	r0,0(sb)
	movd	SLOW_ENTRY(sb),@DISPATCH+4
	cmpd	r0,r5
	beq	5f
	movd	r0,0(sb)			# There was one just before
5:
	movd	tos,r5				# RESTORE would hold up the next NMI for too long
	movd	tos,r4
	movd	tos,r3
	movd	tos,r2
	movd	tos,r1
	movd	tos,r0
	rett	0
6:
	cbitb	0,STARTING(sb)
	bfc	4b
	cmpqb	0,TUBE_DATA_4 - TUBE_DATA_3(r1)		# This was the start, not the end
	br	3b

nmi_write_more:
	movb	r2,0(r1)
	movb	r3,0(r1)
	addqd	2,r0
	movb	0(r0),r2
	movb	1(r0),r3
	rett	0

# For single bytes when register 3 has room for only one: see machine.c
_nmi_write_1:
	movb	0(0(sb)),@TUBE_DATA_3
	addqd	1,0(sb)
	rett	0

# For bytes from the host the first NMI does not return either. It watches the status, and the others do nothing. While one
# of those is being taken there is room for a second byte, for which there is no NMI.
	.macro	receiver name, count
\name:
	save	[r0,r1,r4]
	addr	@TUBE_DATA_3,r1
1:
	movd	0(sb),r0
	movd	FAST_ENTRY(sb),@DISPATCH+4
	cmpd	r0,0(sb)			# As above
	bne	1b
2:
	movd	IDLE,r4
3:
	cmpqb	0,TUBE_STATUS_3 - TUBE_DATA_3(r1)
	ble	4f
	movb	0(r1),0(r0)
	.if	\count - 1
	movb	0(r1),1(r0)
	.endif
	addqd	\count,r0
	br	2b
4:
	cmpqb	0,TUBE_STATUS_2 - TUBE_DATA_3(r1)
	bgt	5f
	cmpqb	0,TUBE_STATUS_4 - TUBE_DATA_3(r1)
	bgt	6f
	acbd	-1,r4,3b
5:
	movd	r0,0(sb)
	movd	SLOW_ENTRY(sb),@DISPATCH+4
	cmpqb	0,TUBE_STATUS_3 - TUBE_DATA_3(r1)	# In case one came just before
	bgt	1b
	restore	[r0,r1,r4]
	rett	0
6:
	cbitb	0,STARTING(sb)
	bfc	5b
	cmpqb	0,TUBE_DATA_4 - TUBE_DATA_3(r1)		# This was the start, not the end
	br	3b
	.endm

	receiver nmi_read_1, 1
	receiver nmi_read_2, 2

nmi_ignore:
	rett	0

# void send_page(const unsigned char *page), void receive_page(unsigned char *page) - see tube.h. The host allows 10
# microseconds a byte, 60 clocks. As above, two bytes can go at a time, and the first is ready before the host has had the others. To
# branch takes 17 clocks and not to about 8, so the waiting is written out.
_send_page:
	movd	r3,tos
	movd	8(sp),r0
	addr	@TUBE_STATUS_3,r1
	cmpqd	0,_room_for_one(pc)
	bne	send_singly
	movd	16,r2
5:
	cmpqb	0,TUBE_STATUS_4 - TUBE_STATUS_3(r1)
	ble	5b
	movb	0(r0),2(r1)
	movb	1(r0),2(r1)
	movb	TUBE_DATA_4 - TUBE_STATUS_3(r1),r3	# The host starts when this has been read
	br	send_second

1:
	.irp	byte, 0, 2, 4, 6, 8, 10, 12, 14
	.if	\byte == 2
send_second:
	.endif
	movb	\byte(r0),r3
2:
	.rept	8
	cmpqb	0,0(r1)			# Is the top bit, TIME, set?
	bgt	3f
	.endr
	br	2b
3:
	movb	r3,2(r1)
	movb	\byte+1(r0),2(r1)
	.endr
	addr	16(r0),r0
	acbd	-1,r2,1b
send_last:
	cmpqb	0,0(r1)
	ble	send_last
	movb	r0,2(r1)
	movd	tos,r3
	ret	0

send_singly:
	movd	256,r2
1:
	cmpqb	0,TUBE_STATUS_4 - TUBE_STATUS_3(r1)
	ble	1b
	movb	0(r0),2(r1)
	movb	TUBE_DATA_4 - TUBE_STATUS_3(r1),r3
	br	3f
2:
	cmpqb	0,0(r1)
	ble	2b
	movb	0(r0),2(r1)
3:
	addqd	1,r0
	acbd	-1,r2,2b
	br	send_last

_receive_page:
	movd	4(sp),r0
	addr	@TUBE_STATUS_3,r1
	movd	64,r2
3:
	cmpqb	0,TUBE_STATUS_4 - TUBE_STATUS_3(r1)
	ble	3b
	cmpqb	0,TUBE_DATA_4 - TUBE_STATUS_3(r1)	# As above
1:
	.irp	byte, 0, 1, 2, 3
2:
	cmpqb	0,0(r1)
	ble	2b
	movb	2(r1),\byte(r0)
	.endr
	addqd	4,r0
	acbd	-1,r2,1b
	ret	0

	.data
	.align	2
	.globl	_program_address, _memory_end
_program_address:
	.long	0
_memory_end:
	.long	0
old_intbase:
	.long	0
old_stack:
	.long	0
old_program_stack:
	.long	0
old_module:
	.long	0
nmi_address:
	.long	0
slow_entry:				# For the dispatch table, while the first NMI is not waiting
	.long	0
fast_entry:				# And while it is
	.long	0
starting:				# 1 until the byte with which the host starts a transfer has been read
	.long	0
	.align	2
