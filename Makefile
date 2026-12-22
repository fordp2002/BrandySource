# Makefile - BrandySource: builds the CoPro ROM, the C library and Matrix Brandy for the ARM2
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   make fetch      once, first: gets the compiler, Matrix Brandy and Beebium's source
#   make            everything
#   make rom        build/copro.rom, 16 KB
#   make brandy     build/BRANDY, to be loaded and entered at &8000
#                   HELP=no with any of these leaves out the text of BASIC's HELP command
#   make disc       build/brandy.dat, an ADFS hard disc with Brandy on it; keeps your own files on it
#   make setup      once, before the next two: Beebium's ARM with multiply, and its Python package
#   make test       runs the tests in Beebium, or some of them: make test TESTS="maths files"
#   make run        a Master 128 to use, in Beebium; make run HOST=b for a Model B with the
#                   Graphics Extension ROM
#   make patch      after changing Matrix Brandy: brings patches/MatrixBrandy.patch up to date

WORKING ?= ../working
TOOLS ?= $(WORKING)/gcc-apcs26/install/bin
BRANDY_SRC ?= $(WORKING)/MatrixBrandy/src
# The version of the installed Beebium
BEEBIUM_VERSION ?= 0.27.0
HOST ?= master
HELP ?= yes

CC := $(TOOLS)/gcc
LINK := $(TOOLS)/drlink
B := build

ARCH := -mcpu=arm2 -mapcs-26 -msoft-float -mno-apcs-stack-check
FLAGS := $(ARCH) -Os -Wall -nostdinc -fno-strict-aliasing -MMD -MP

ROM_OBJS := $(addprefix $(B)/rom/, start.o tube.o main.o)

LIBC_OBJS := $(addprefix $(B)/libc/, setjmp.o crt.o format.o math.o stdio.o stdlib.o string.o)
FDLIBM_OBJS := $(patsubst third_party/fdlibm/%.c, $(B)/fdlibm/%.o, $(wildcard third_party/fdlibm/*.c))
DOUBLE_PARTS := negdf2 addsubdf3 muldivdf3 cmpdf2 unorddf2 fixdfsi fixunsdfsi truncdfsf2
SINGLE_PARTS := negsf2 addsubsf3 muldivsf3 cmpsf2 unordsf2 fixsfsi fixunssfsi
DIVIDE_PARTS := udivsi3 umodsi3 divsi3 modsi3
RUNTIME_OBJS := $(patsubst %, $(B)/runtime/%.o, int64 $(DOUBLE_PARTS) $(SINGLE_PARTS) $(DIVIDE_PARTS))
LIB_OBJS := $(LIBC_OBJS) $(FDLIBM_OBJS) $(RUNTIME_OBJS)

BRANDY_PARTS := assign brandy commands convert editor errors evaluate fileio functions heap iostate \
	keyboard lvalue mainstate miscprocs mos mos_sys riscos stack statement strings tokens variables
BRANDY_OBJS := $(patsubst %, $(B)/brandy/%.o, $(BRANDY_PARTS) kernel call callcode)
BRANDY_FLAGS := -DTARGET_TUBE -DNONET -DBRANDY_NOVERCHECK -DDEFAULT_IGNORE -DBRANDY_RELEASE \
	-Wno-unused -Ibrandy -I$(BRANDY_SRC) -Ilibc -Iinclude -Ilibc/include

# Compiles a C file with the options $(1). When it optimises, the compiler does not set up the
# register it uses to reach the local variables of a function that has a variable-length array or
# calls alloca(), so such functions are refused. It marks them in the assembler file.
define compile
$(CC) $(FLAGS) $(1) -MT $@ -MF $(@:.o=.d) -S $< -o $(@:.o=.s)
@if grep -q 'alloca = 1' $(@:.o=.s); then echo '$<: variable-length arrays and alloca() do not work'; exit 1; fi
@$(CC) $(ARCH) -c $(@:.o=.s) -o $@
endef

ifeq ($(HELP),no)
BRANDY_FLAGS += -DNOINLINEHELP
else ifneq ($(HELP),yes)
$(error HELP must be yes or no)
endif

.PHONY: FORCE all rom brandy disc fetch patch plugin setup test compare run master
.SECONDARY:

all: rom brandy

rom: $(B)/copro.rom

brandy: $(B)/BRANDY

$(B)/copro.rom: $(ROM_OBJS)
	$(LINK) -bin -base 0x1000 -o $@.tmp $^
	test $$(stat -c %s $@.tmp) -le 16384
	truncate -s 16384 $@.tmp
	mv $@.tmp $@

$(B)/BRANDY: $(B)/libc/crt0.o $(BRANDY_OBJS) $(LIB_OBJS)
	$(LINK) -bin -base 0x8000 -map -s $@.sym -o $@ $^ > $@.map

# A hard disc with Brandy, the BASIC test programs and ClockSp, a well-known test of BASIC's speed
# that comes with Matrix Brandy
CLOCKSP := $(BRANDY_SRC)/../tests/ClockSp

disc: $(B)/brandy.dat

$(B)/brandy.dat: $(B)/BRANDY tools/make_adfs.py $(wildcard tests/*.bas) $(CLOCKSP) Makefile
	python3 tools/make_adfs.py $@ $<,BRANDY,8000,8000 \
		$(foreach file, $(wildcard tests/*.bas), $(file),$(shell basename $(file) .bas | tr a-z A-Z)) \
		$(CLOCKSP),CLOCKSP,FFFF0E00,FFFF802B

fetch:
	tools/fetch.sh $(WORKING) $(BEEBIUM_VERSION)

patch:
	git -C $(WORKING)/MatrixBrandy diff $$(sed -n 's/^BRANDY_COMMIT=//p' tools/fetch.sh) \
		--output=$(CURDIR)/patches/MatrixBrandy.patch -- src

# What "make test" and "make run" need: the emulator's ARM with multiply, and its Python package
setup: plugin $(B)/venv/.done

plugin:
	tools/build_plugin.sh $(BEEBIUM_VERSION) $(WORKING) $(B)/plugin

$(B)/venv/.done:
	python3 -m venv $(B)/venv
	$(B)/venv/bin/pip install --quiet beebium==$(BEEBIUM_VERSION)
	touch $@

# A saved Master 128 that starts with its hard disc
master: $(B)/master.made

$(B)/master.made: tools/make_master.py
	$(B)/venv/bin/python tools/make_master.py $(B)/master.beebium-machine
	touch $@

test: all master $(B)/tests/arith $(B)/tests/api
	$(B)/venv/bin/python tools/run_tests.py $(TESTS)

# Compares Brandy with Acorn's BASIC IV and ARM BASIC. See docs/COMPARISON.md
compare: all master
	$(B)/venv/bin/python tools/compare.py

run: rom disc master
	$(B)/venv/bin/python tools/run.py $(B)/brandy.dat --machine $(B)/master.beebium-machine --host $(HOST)

# Test programs in C. The one for the ROM's calls is loaded higher in memory than the others.
$(B)/tests/api: BASE := 0x100000
$(B)/tests/%: BASE ?= 0x8000
$(B)/tests/%: $(B)/libc/crt0.o $(B)/tests/%.o $(LIB_OBJS) $(B)/runtime/div0.o
	$(LINK) -bin -base $(BASE) -o $@ $^

$(B)/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(call compile,-Iinclude -Ilibc/include)

$(B)/rom/%.o: rom/%.c
	@mkdir -p $(@D)
	$(call compile,-fno-builtin -Iinclude)

$(B)/%.o: %.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@

$(B)/libc/%.o: libc/%.c
	@mkdir -p $(@D)
	$(call compile,-fno-builtin -Iinclude -Ilibc/include)

$(B)/fdlibm/%.o: third_party/fdlibm/%.c
	@mkdir -p $(@D)
	$(call compile,-w -Ilibc/include)

$(B)/brandy/kernel.o $(B)/brandy/call.o: $(B)/brandy/%.o: brandy/%.c
	@mkdir -p $(@D)
	$(call compile,$(BRANDY_FLAGS))

# Holds the options Brandy was compiled with, and changes only when they do
$(B)/brandy/options: FORCE
	@mkdir -p $(@D)
	@echo '$(BRANDY_FLAGS)' | cmp -s - $@ || echo '$(BRANDY_FLAGS)' > $@

$(BRANDY_OBJS): $(B)/brandy/options

$(B)/brandy/%.o: $(BRANDY_SRC)/%.c
	@mkdir -p $(@D)
	$(call compile,$(BRANDY_FLAGS))

# GCC's assembler routines, turned from GNU syntax into the assembler's
$(B)/runtime/%.S: third_party/libgcc/%.S third_party/libgcc/aof-convert.pl
	@mkdir -p $(@D)
	perl third_party/libgcc/aof-convert.pl $< $@

$(patsubst %, $(B)/runtime/%.o, $(DOUBLE_PARTS)): $(B)/runtime/%.o: $(B)/runtime/ieee754-df.S
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* -c $< -o $@

$(patsubst %, $(B)/runtime/%.o, $(SINGLE_PARTS)): $(B)/runtime/%.o: $(B)/runtime/ieee754-sf.S
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* -c $< -o $@

$(patsubst %, $(B)/runtime/%.o, $(DIVIDE_PARTS)): $(B)/runtime/%.o: third_party/libgcc/lib1funcs-aof.S
	@mkdir -p $(@D)
	$(CC) $(ARCH) -xassembler-with-cpp -DL_$* -c $< -o $@

$(B)/runtime/int64.o $(B)/runtime/div0.o: $(B)/runtime/%.o: runtime/%.c
	@mkdir -p $(@D)
	$(call compile,)

-include $(wildcard $(B)/*/*.d)
