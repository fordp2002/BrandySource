# arch.mk - how to build for the 68000 family: its compiler, linker and arithmetic routines
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. tools/build_gcc_m68k.sh builds the compiler.

TOOLS ?= $(WORKING)/gcc-m68k/install/bin
CC := $(TOOLS)/m68k-elf-gcc
LINK := $(TOOLS)/m68k-elf-ld --gc-sections --no-warn-rwx-segments
OBJCOPY := $(TOOLS)/m68k-elf-objcopy

ARCH := -m68000 -msoft-float
ROM_SIZE := 16384
API_BASE := 0x100000

# GCC's own library has all the arithmetic
RUNTIME_OBJS := $(shell $(CC) $(ARCH) -print-libgcc-file-name)
DIV0_OBJ :=

# The calls by TRAP #12, and their test, which is all in machine code
ROM_EXTRA_OBJS := $(B)/arch/trap.o
EXTRA_TESTS := $(B)/tests/trap

# There is no Brandy for this CPU yet
BRANDY_READY := no
TESTS ?= api model_b_api floppy_api arith trap

define compile
$(CC) $(FLAGS) -std=gnu99 -ffunction-sections -fdata-sections $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

define link_rom
$(LINK) -T arch/m68k/rom.ld -Map $@.map -o $@.elf $(filter %.o %.a, $^) $(RUNTIME_OBJS)
$(OBJCOPY) -O binary $@.elf $@
endef

define link_program
$(LINK) -T arch/m68k/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.elf $(filter %.o %.a, $^)
$(OBJCOPY) -O binary $@.elf $@
endef

$(B)/rom/linked: arch/m68k/rom.ld
$(B)/tests/arith $(B)/tests/api $(B)/tests/trap: arch/m68k/program.ld

$(B)/tests/trap: $(B)/tests/trap.o
	$(call link_program,0x8000)

$(B)/tests/%.o: tests/%.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@
