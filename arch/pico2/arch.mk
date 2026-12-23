# arch.mk - how to build for the Raspberry Pi Pico 2's Cortex-M33: its compiler, linker and arithmetic
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. The compiler is Ubuntu's gcc-arm-none-eabi, which
# tools/fetch.sh unpacks without installing it, as for the Pi.
#
# The CPU has only Thumb code. Its floating point unit has no doubles, which are all that BASIC uses, so it is left
# off, and interrupts then have fewer registers to keep. The Pico's own coprocessor does the arithmetic: see double.S.

CPU_NAME := Pico 2
TOOLS ?= $(WORKING)/gcc-arm-none-eabi/install/usr/bin/arm-none-eabi-
CC := $(TOOLS)gcc
LINK := $(TOOLS)ld --gc-sections --no-warn-rwx-segments --no-enum-size-warning
OBJCOPY := $(TOOLS)objcopy

# The other CPUs' compilers give every enum 32 bits
ARCH := -mthumb -mcpu=cortex-m33 -mfloat-abi=soft -fno-short-enums -fno-exceptions
FAST_FLAGS :=
ROM_SIZE := 8192

# The RAM is at &20000000, and the ROM has the first 16 KB of it. A disc has addresses without the 2: see
# HOST_ADDRESS in machine.h
PROGRAM_BASE := 0x20004000
DISC_ADDRESS := 4000
API_BASE := 0x20040000

RUNTIME_OBJS := $(B)/arch/double.o $(B)/arch/single.o
DIV0_OBJ :=
ROM_EXTRA_OBJS := $(B)/arch/ula.o
EXTRA_TESTS :=

LIBGCC := $(shell $(CC) $(ARCH) -print-libgcc-file-name)

$(B)/fdlibm/%.o: FLAGS += -D__LITTLE_ENDIAN

define compile
$(CC) $(FLAGS) -std=gnu99 -ffunction-sections -fdata-sections $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

define link_rom
$(LINK) -T arch/pico2/rom.ld -Map $@.map -o $@.elf $(filter %.o, $^) $(LIBGCC)
$(OBJCOPY) -O binary $@.elf $@
endef

define link_program
$(LINK) -T arch/pico2/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.elf $(filter %.o, $^) $(LIBGCC)
$(OBJCOPY) -O binary $@.elf $@
endef

$(B)/arch/double.o: arch/pico2/double.S $(wildcard third_party/pico-sdk/*.S)
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@

$(B)/rom/linked: arch/pico2/rom.ld
$(B)/BRANDY $(C_TESTS): arch/pico2/program.ld
