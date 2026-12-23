# arch.mk - how to build for the ARM2: its compiler, linker and arithmetic routines
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# The Makefile includes the file of this name from the directory in arch for the chosen CPU. It gives:
#
#   CPU_NAME                  what BASIC's banner says that it is for, in at most 14 letters
#   CC, ARCH                  the compiler, and its options for this CPU
#   FAST_FLAGS                more options for the parts of Brandy that run most of the time, if any help
#   BYTE_STRUCTURES           what stops the compiler making the size of every structure a multiple of 4, if it does
#   compile                   compiles $< into $@ with the options $(1)
#   link_rom, link_program    link $^ into $@. A program is made to run at the address $(1), and has
#                             a map, $@.map
#   ROM_SIZE                  in bytes
#   RUNTIME_OBJS              the arithmetic that the CPU does not have
#   DIV0_OBJ                  what division by 0 does in a program that does not say
#   API_BASE                  where the test of the ROM's calls is loaded, away from other programs
#   ROM_EXTRA_OBJS            parts of the ROM that only this CPU has, if any
#   EXTRA_TESTS               test programs that only this CPU has, if any

CPU_NAME := ARM2
TOOLS ?= $(WORKING)/gcc-apcs26/install/bin
CC := $(TOOLS)/gcc
LINK := $(TOOLS)/drlink

# Without -mno-apcs-frame each function would keep a record of its caller, which only a debugger uses
ARCH := -mcpu=arm2 -mapcs-26 -msoft-float -mno-apcs-stack-check -mno-apcs-frame
FAST_FLAGS := -O2
BYTE_STRUCTURES := -mstructure-size-boundary=8
ROM_SIZE := 16384
API_BASE := 0x100000

# double.s does the usual cases of doubles, and leaves the rest to GCC's routines, which are renamed for it
DOUBLE_PARTS := negdf2 addsubdf3 muldivdf3 unorddf2 fixdfsi fixunsdfsi truncdfsf2
SINGLE_PARTS := negsf2 addsubsf3 muldivsf3 cmpsf2 unordsf2 fixsfsi fixunssfsi
DIVIDE_PARTS := udivsi3 umodsi3 divsi3 modsi3
RUNTIME_OBJS := $(patsubst %, $(B)/runtime/%.o, double int64 $(DOUBLE_PARTS) $(SINGLE_PARTS) $(DIVIDE_PARTS))
RENAMED := $(foreach name, add sub mul div, -D__$(name)df3=__$(name)df3_any)
DIV0_OBJ := $(B)/runtime/div0.o

# When it optimises, the compiler does not set up the register it uses to reach the local variables
# of a function that has a variable-length array or calls alloca(), so such functions are refused.
# It marks them in the assembler file.
define compile
$(CC) $(FLAGS) $(1) -MT $@ -MF $(@:.o=.d) -S $< -o $(@:.o=.s)
@if grep -q 'alloca = 1' $(@:.o=.s); then echo '$<: variable-length arrays and alloca() do not work'; exit 1; fi
@$(CC) $(ARCH) -c $(@:.o=.s) -o $@
endef

define link_rom
$(LINK) -bin -base 0x1000 -o $@ $^
endef

define link_program
$(LINK) -bin -nounused -base $(1) -map -s $@.sym -o $@ $^ > $@.map
endef

# GCC's assembler routines, turned from GNU syntax into the assembler's
$(B)/runtime/%.S: third_party/libgcc/%.S third_party/libgcc/aof-convert.pl
	@mkdir -p $(@D)
	perl third_party/libgcc/aof-convert.pl $< $@

$(patsubst %, $(B)/runtime/%.o, $(DOUBLE_PARTS)): $(B)/runtime/%.o: $(B)/runtime/ieee754-df.S
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* $(RENAMED) -c $< -o $@

$(patsubst %, $(B)/runtime/%.o, $(SINGLE_PARTS)): $(B)/runtime/%.o: $(B)/runtime/ieee754-sf.S
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* -c $< -o $@

$(patsubst %, $(B)/runtime/%.o, $(DIVIDE_PARTS)): $(B)/runtime/%.o: third_party/libgcc/lib1funcs-aof.S
	@mkdir -p $(@D)
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* -c $< -o $@

$(B)/runtime/int64.o $(DIV0_OBJ): $(B)/runtime/%.o: arch/arm2/runtime/%.c
	@mkdir -p $(@D)
	$(call compile,)

$(B)/runtime/double.o: arch/arm2/runtime/double.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@
