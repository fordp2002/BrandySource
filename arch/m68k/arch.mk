# arch.mk - how to build for the 68000 family: its compiler, linker and arithmetic routines
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. tools/build_gcc_m68k.sh builds the compiler.

CPU_NAME := 68000
TOOLS ?= $(WORKING)/gcc-m68k/install/bin
CC := $(TOOLS)/m68k-elf-gcc
LINK := $(TOOLS)/m68k-elf-ld --gc-sections --no-warn-rwx-segments
OBJCOPY := $(TOOLS)/m68k-elf-objcopy

# GCC 15 can make a loop that copies bytes write each one a place too far: "move.b (%a1)+,(%a1,%d0.l)" uses A1 after
# moving it on. This turns off the step that does so: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=123853
GCC_FAULTS := -fno-late-combine-instructions
ARCH := -m68000 -msoft-float $(GCC_FAULTS)
FAST_FLAGS :=			# -O2 is no faster than the usual -Os, and Brandy is 47 KB larger
ROM_SIZE := 16384
API_BASE := 0x100000

# GCC's own library has all the arithmetic, but some of its floating point is wrong. Our corrected copy of
# that comes first, so it is used instead. Before that comes double.s, which does the usual cases of
# doubles much faster and leaves the rest to the copy, whose routines are renamed for it. The ROM needs
# only whole numbers.
LIBGCC := $(shell $(CC) $(ARCH) -print-libgcc-file-name)
RUNTIME_OBJS := $(B)/arch/double.o $(B)/runtime/double.o $(B)/runtime/float.o $(B)/runtime/libgcc.a
RENAMED := $(foreach name, add sub mul div, -D__$(name)df3=__$(name)df3_any) \
	$(foreach name, eq ne gt ge lt le, -D__$(name)df2=__$(name)df2_any)
DIV0_OBJ :=

# The calls by TRAP #12, and their test, which is all in machine code
ROM_EXTRA_OBJS := $(B)/arch/trap.o
EXTRA_TESTS := $(B)/tests/trap

define compile
$(CC) $(FLAGS) -std=gnu99 -ffunction-sections -fdata-sections $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

define link_rom
$(LINK) -T arch/m68k/rom.ld -Map $@.map -o $@.elf $(filter %.o %.a, $^) $(LIBGCC)
$(OBJCOPY) -O binary $@.elf $@
endef

# The linker takes from a library only what the files before it need
define link_program
$(LINK) -T arch/m68k/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.elf $(filter %.o, $^) $(filter %.a, $^)
$(OBJCOPY) -O binary $@.elf $@
endef

$(B)/runtime/%.o: third_party/libgcc/lb1sf68.S
	@mkdir -p $(@D)
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* $(RENAMED) -c $< -o $@

# These three share an object file with others that are needed, so ours must be able to replace them
$(B)/runtime/libgcc.a: $(LIBGCC)
	@mkdir -p $(@D)
	$(OBJCOPY) $(addprefix --weaken-symbol=, __floatsidf __floatunsidf __fixdfsi) $< $@

$(B)/rom/linked: arch/m68k/rom.ld
$(C_TESTS) $(EXTRA_TESTS): arch/m68k/program.ld

$(B)/tests/trap: $(B)/tests/trap.o
	$(call link_program,0x8000)

$(B)/tests/%.o: tests/%.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@
