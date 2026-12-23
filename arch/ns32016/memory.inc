# memory.inc - where things are on the 32016 board, for this directory's assembler files
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0

	.set	DISPATCH, 0xC00		# Our table of trap and interrupt handlers
	.set	MODULE, 0xC40		# The module descriptor that they all have
	.set	SUPERVISOR, 0x1000	# Where the supervisor goes. It must end below the programs, at 0x8000

	.set	PSR_USER, 0x100
	.set	PSR_STACK, 0x200	# Set for the program's stack, clear for that of interrupts
	.set	PSR_INTERRUPTS, 0x800

# Of Pandora, which is in Acorn's ROM. These are all the calls to it.
	.set	OS_BYTE, 6
	.set	OS_EXIT, 17
	.set	OS_SVR, 32		# Leaves user mode
	.set	READ_HIGH_WATER, 132	# OSBYTE: the end of the free memory
