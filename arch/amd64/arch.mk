# arch.mk - how to build for a PC's own CPU: its compiler, linker and square root
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. The compiler is the PC's own GCC. It makes "x32" code: the
# instructions and registers are the full 64-bit ones, but addresses have 32 bits, as they do in the Tube's
# protocol and in the ROM's table of calls. Nothing of Linux is used, and the names by which GCC tells programs
# that they are for Linux are taken away. Nor may it make one call of sin() and cos() together, sincos(), as only
# Linux's library has that.

CPU_NAME := x86-64
CC := gcc
LINK := ld -m elf32_x86_64 -z noexecstack --gc-sections --no-warn-rwx-segments
OBJCOPY := objcopy

ARCH := -mx32 -march=x86-64 -fno-pic -fno-stack-protector -fcf-protection=none -fno-asynchronous-unwind-tables \
	-U__linux__ -U__linux -Ulinux -U__gnu_linux__ -U__unix__ -U__unix -Uunix -fno-builtin-sin -fno-builtin-cos
FAST_FLAGS := -O2
ROM_SIZE := 16384
API_BASE := 0x100000

RUNTIME_OBJS := $(B)/arch/sqrt.o
DIV0_OBJ :=

ROM_EXTRA_OBJS :=
EXTRA_TESTS :=

# Interrupts keep only the general registers
$(B)/rom/%.o $(B)/arch/machine.o: FLAGS += -mgeneral-regs-only
$(B)/fdlibm/%.o: FLAGS += -D__LITTLE_ENDIAN

define compile
$(CC) $(FLAGS) -std=gnu99 -ffunction-sections -fdata-sections $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

define link_rom
$(LINK) -T arch/amd64/rom.ld -Map $@.map -o $@.elf $(filter %.o, $^)
$(OBJCOPY) -O binary $@.elf $@
endef

define link_program
$(LINK) -T arch/amd64/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.elf $(filter %.o, $^)
$(OBJCOPY) -O binary $@.elf $@
endef

$(B)/rom/linked: arch/amd64/rom.ld
$(C_TESTS): arch/amd64/program.ld
