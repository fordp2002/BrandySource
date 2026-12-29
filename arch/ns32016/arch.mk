# arch.mk - how to build for a bare 32016: its compiler, linker and supervisor
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0
#
# arch/arm2/arch.mk says what each of these is for. tools/build_gcc_ns32k.sh builds the compiler.
#
# There is no CoPro ROM and no BASIC, only the C library. Acorn's ROM on the board loads a program, which then has the
# machine to itself. The supervisor that the other CPUs have in our ROM is inside each program.

CPU_NAME := 32016
TOOLS ?= $(WORKING)/gcc-ns32k/install/bin
CC := $(TOOLS)/ns32k-pc532-netbsd-gcc
OWN_COMPILER := $(wildcard $(CC))	# Everything is compiled again when tools/build_gcc_ns32k.sh has changed it
LINK := $(TOOLS)/ns32k-pc532-netbsd-ld -N
AR := $(TOOLS)/ns32k-pc532-netbsd-ar
OBJCOPY := $(TOOLS)/ns32k-pc532-netbsd-objcopy

# With a 32081 floating point unit. arch/ns32016soft is without, and sets FPU to 0. The assembler files can test it.
FPU ?= 1
ARCH := -m32032 $(if $(filter 1, $(FPU)),-m32081,-msoft-float) -Wa,--defsym,FPU=$(FPU)
FAST_FLAGS :=
ROM_CPU :=
HAS_BRANDY :=
API_BASE := 0x80000

# GCC's own library has arithmetic with 64-bit whole numbers. With a 32081, its floating point is only for the supervisor.
LIBGCC := $(shell $(CC) $(ARCH) -print-libgcc-file-name)
RUNTIME_OBJS := $(B)/arch/sqrt.o
DIV0_OBJ :=
EXTRA_TESTS :=

$(B)/fdlibm/%.o: FLAGS += -D__LITTLE_ENDIAN

define compile
$(CC) $(FLAGS) -std=gnu99 $(1) -MT $@ -MF $(@:.o=.d) -c $< -o $@
endef

# This kind of object file cannot say which function is in which part of it, so the linker takes whole files, and
# only those that are needed, from an archive. The program is made as long as a whole number of a disc's sectors, as
# Acorn's ROM is too slow for the rest of one when most versions of ADFS load it from a hard disc.
define link_program
@$(AR) rcs $@.library $(LIB_OBJS)
$(LINK) -T arch/ns32016/program.ld --defsym=BASE=$(1) -Map $@.map -o $@.out \
	$(filter-out $(LIB_OBJS), $(filter %.o, $^)) $@.library $(LIBGCC)
$(OBJCOPY) -O binary $@.out $@
truncate -s %256 $@
endef

SUPERVISOR := $(B)/supervisor
SUPERVISOR_OBJS := $(addprefix $(B)/supervisor-parts/, start.o tube.o main.o machine.o $(if $(filter 1, $(FPU)),float.o))

$(B)/supervisor-parts/%.o: arch/ns32016/%.s arch/ns32016/memory.inc
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@

$(B)/supervisor-parts/%.o: arch/ns32016/%.c
	@mkdir -p $(@D)
	$(call compile,-Iinclude -Irom -Iarch/ns32016)

$(B)/supervisor-parts/%.o: rom/%.c
	@mkdir -p $(@D)
	$(call compile,-Iinclude -Irom -Iarch/ns32016)

# It must end below its stacks (arch/ns32016/start.s)
$(SUPERVISOR): $(SUPERVISOR_OBJS) arch/ns32016/program.ld
	$(LINK) -T arch/ns32016/program.ld --defsym=BASE=0x1000 -Map $@.map -o $@.out $(SUPERVISOR_OBJS) $(LIBGCC)
	$(OBJCOPY) -O binary $@.out $@
	test $$((0x$$($(TOOLS)/ns32k-pc532-netbsd-nm $@.out | sed -n 's/ . bss_end//p'))) -le $$((0x5800))

$(B)/arch/crt0.o: arch/ns32016/crt0.s arch/ns32016/memory.inc $(SUPERVISOR)
	@mkdir -p $(@D)
	sed 's|SUPERVISOR_FILE|$(SUPERVISOR)|' $< > $(@:.o=.s)
	$(CC) $(ARCH) -c $(@:.o=.s) -o $@

$(C_TESTS): arch/ns32016/program.ld
$(SUPERVISOR_OBJS): $(OWN_COMPILER)
-include $(SUPERVISOR_OBJS:.o=.d)
