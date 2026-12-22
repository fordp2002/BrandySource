# arch.mk - how to build for PiTubeDirect's Native ARM co-processor: its compiler and linker
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. The compiler is Ubuntu's gcc-arm-none-eabi, which
# tools/fetch.sh unpacks without installing it. The code is for the ARMv6 and VFPv2 of the first Raspberry Pi
# and the Zero, as every later one can run that too.
#
# There is no CoPro ROM. PiTubeDirect has its own supervisor, with Acorn's SWIs, and native.c is a layer in each
# program that turns the calls in include/mosapi.h into those.

TOOLS ?= $(WORKING)/gcc-arm-none-eabi/install/usr/bin/arm-none-eabi-
CC := $(TOOLS)gcc
LINK := $(TOOLS)ld --gc-sections --no-warn-rwx-segments --no-enum-size-warning
OBJCOPY := $(TOOLS)objcopy

# The other CPUs' compilers give every enum 32 bits
ARCH := -marm -march=armv6zk -mfpu=vfpv2 -mfloat-abi=hard -fno-short-enums -fno-exceptions
FAST_FLAGS := -O2
ROM_CPU :=
API_BASE := 0x100000

RUNTIME_OBJS := $(B)/arch/native.o $(B)/arch/calls.o $(B)/arch/sqrt.o
DIV0_OBJ :=
EXTRA_TESTS :=

$(B)/fdlibm/%.o: FLAGS += -D__LITTLE_ENDIAN
$(B)/arch/native.o: FLAGS += -Ilibc/include

define compile
$(CC) $(FLAGS) -std=gnu99 -ffunction-sections -fdata-sections $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

# GCC's own library has the division that the CPU does not
define link_program
$(LINK) -T arch/pinative/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.elf $(filter %.o, $^) \
	$$($(CC) $(ARCH) -print-libgcc-file-name)
$(OBJCOPY) -O binary $@.elf $@
endef

$(B)/BRANDY $(C_TESTS): arch/pinative/program.ld
