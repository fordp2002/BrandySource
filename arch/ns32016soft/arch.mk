# arch.mk - how to build for a 32016 without a floating point unit
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
# Licence: GPL-3.0
#
# This is for the 32016 in the FPGA co-processor, which had no room for the arithmetic of a 32081. The software for it
# is in GCC's own library. All else is the same, and is in arch/ns32016.

FPU := 0

include arch/ns32016/arch.mk

CPU_NAME := 32016 without 32081
ARCH_INCLUDES := -Iarch/ns32016

$(B)/arch/%.o: arch/ns32016/%.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@
