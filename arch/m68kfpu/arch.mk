# arch.mk - how to build for a 68020 or 68030 with a 68881 or 68882 floating point unit
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# Only what is not the same as for the rest of the family. The ROM is theirs, as it finds out for itself
# what it is running on. The programs work only with a floating point unit: crt0.s checks.

include arch/m68k/arch.mk

CPU_NAME := 68020+68882
ROM_CPU := m68k
ARCH := -m68020 -m68881 -mtune=68030 $(GCC_FAULTS)
ARCH_INCLUDES := -Iarch/m68k

# GCC's own library is for programs without a floating point unit, which pass and return doubles
# differently. Only its whole numbers can be used. functions.c has what is needed instead of the rest.
RUNTIME_OBJS := $(B)/arch/functions.o $(LIBGCC)
FDLIBM_REPLACED := e_acos e_asin e_exp e_log e_log10 e_rem_pio2 e_sqrt k_cos k_rem_pio2 k_sin k_tan s_atan \
	s_cos s_fabs s_floor s_sin s_tan
