# Makefile - BrandySource: builds the CoPro ROM, the C library and Matrix Brandy for a co-processor
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
#   make fetch      once, first: gets the compiler, Matrix Brandy and Beebium's source
#   make            everything for the ARM2. CPU=... with any of these chooses another directory in
#                   arch: CPU=m68k is for the 68000, and needs the compiler that
#                   tools/build_gcc_m68k.sh builds. Adding MODEL=68010, MODEL=68020 or MODEL=68030
#                   tests or runs the same programs on one of those, and CLOCK=20 chooses the speed in
#                   MHz: 8, 10, 12.5, 16, 16.67, 20, 25, 33.33, 40 or 50, up to the CPU's fastest.
#                   CPU=m68kfpu is for a 68030 with a 68882 floating point unit. CPU=amd64 is for
#                   the PC's own CPU, and needs only the PC's GCC. CPU=pinative is for
#                   PiTubeDirect's Native ARM, a real co-processor on a Raspberry Pi. It has no
#                   CoPro ROM. CPU=pico2 is for a Raspberry Pi Pico 2, so far only in the emulator.
#                   CPU=ns32016 is for Acorn's 32016, and has the C library and Panos, but no BASIC.
#                   CPU=ns32016soft is the same for one without a floating point unit, such as an FPGA's.
#                   They need the compiler that tools/build_gcc_ns32k.sh builds
#   make rom        build/arm2/copro.rom, 16 KB
#   make brandy     build/arm2/BRANDY, to be loaded and entered at &8000, and build/arm2/BHELP, the
#                   text of BASIC's HELP command, for the same disc
#   make disc       build/arm2/brandy.dat, an ADFS hard disc with Brandy on it; keeps your own files
#   make setup      once, before the next ones: our plug-ins for Beebium, and its Python package
#   make test       runs the tests in Beebium, or some of them: make test TESTS="maths files"
#   make test-68000 tests the 68000 plug-in for Beebium. This needs the 68000 compiler, which
#                   tools/build_gcc_m68k.sh builds
#   make test-amd64 tests what is special about the co-processor that is the PC's own CPU
#   make test-pico2 compares the Pico 2's Tube chip, which is software, with Beebium's, and tries BREAK
#   make compare    compares Brandy on each CPU with Acorn's BASIC IV and ARM BASIC. See
#                   docs/COMPARISON.md. This too needs the 68000 compiler
#   make program SOURCE=file.c   a program of your own in C or assembler, or SOURCE="one.c two.c". It is put
#                   on the disc with the name of its first file, or with NAME=...
#   make code SOURCE=file.s   the same for machine code for BASIC's CALL. docs/USER-GUIDE.md explains both
#   make cambz      gets CambZ, which plays Infocom's and other text adventures, and puts it on the disc with
#                   its games, in the directory GAMES. ports/cambz/README.md says how to play
#   make panos      gets Panos, Acorn's operating system for the 32016 written again in C, and puts it on the disc.
#                   ports/panos/README.md says more
#   make panos-program SOURCE=file.c    compiles a C program for Panos's prompt, and puts it on the disc
#   make panos-cambz puts CambZ on the disc as a program for Panos
#   make test-panos types commands at Panos in Beebium, and checks what they print
#   make guide      docs/USER-GUIDE.pdf and docs/C-LIBRARY.pdf, the user guide and the C library's manual to
#                   print. This needs Chrome or Chromium
#   make run        a Master 128 to use, in Beebium; make run HOST=b for a Model B with the
#                   Graphics Extension ROM
#   make patch      after changing Matrix Brandy: brings patches/MatrixBrandy.patch up to date

CPU ?= arm2
WORKING ?= ../working
BRANDY_SRC ?= $(WORKING)/MatrixBrandy/src
# The version of the installed Beebium
BEEBIUM_VERSION ?= 0.27.0
HOST ?= master
# With CPU=m68k, which of the family to emulate. The same programs run on them all. With CPU=pinative, which
# Raspberry Pi: 1 or 2.
ifeq ($(CPU),m68kfpu)
MODEL ?= 68030
else ifeq ($(CPU),pinative)
MODEL ?= 1
else
MODEL ?= 68000
endif
# With CPU=m68k or m68kfpu, the CPU's speed in MHz. If empty, 8, but 16 for a 68020 and 50 for a 68030.
CLOCK ?=
ifneq ($(CLOCK),)
ifeq ($(filter m68k m68kfpu, $(CPU)),)
$(error CLOCK is only for CPU=m68k and CPU=m68kfpu)
endif
endif

# What is made for every CPU, and for this one
SHARED := build
B := $(SHARED)/$(CPU)
PYTHON := CPU=$(CPU) MODEL=$(MODEL) CLOCK=$(CLOCK) $(SHARED)/venv/bin/python

ifeq ($(wildcard arch/$(CPU)/arch.mk),)
$(error CPU must be one of: $(patsubst arch/%/arch.mk, %, $(wildcard arch/*/arch.mk)))
endif

.PHONY: FORCE all rom brandy disc fetch patch plugin plugin-68000 plugin-amd64 plugin-pi plugin-pico2 setup test test-68000 test-amd64 test-pi test-pico2 compare program code cambz guide run master
.SECONDARY:
.DEFAULT_GOAL := all

# The test programs in C
C_TESTS := $(addprefix $(B)/tests/, arith api clib clibmath cstandard)

# One CPU's ROM and header files can do for another
ROM_CPU := $(CPU)
ARCH_INCLUDES := -Iarch/$(CPU)

# Where programs go in memory, and the same in hexadecimal as their files on a disc have it
PROGRAM_BASE := 0x8000
DISC_ADDRESS := 8000

include arch/$(CPU)/arch.mk

# Empty for a CPU that has only the C library
HAS_BRANDY ?= yes

C_TESTS += $(if $(ROM_CPU), $(B)/tests/small)

all: $(if $(ROM_CPU), rom) $(if $(HAS_BRANDY), brandy)

FLAGS := $(ARCH) -Os -Wall -nostdinc -fno-strict-aliasing -MMD -MP

ROM_OBJS := $(B)/arch/start.o $(B)/rom/tube.o $(B)/rom/main.o $(B)/arch/machine.o $(ROM_EXTRA_OBJS)

LIBC_OBJS := $(B)/arch/setjmp.o $(addprefix $(B)/libc/, assert.o atexit.o crt.o divide.o format.o keyboard.o math.o \
	scan.o scankeys.o signal.o stdio.o stdlib.o streams.o string.o strtod.o temporary.o time.o words.o)
FDLIBM_OBJS := $(filter-out $(FDLIBM_REPLACED:%=$(B)/fdlibm/%.o), \
	$(patsubst third_party/fdlibm/%.c, $(B)/fdlibm/%.o, $(wildcard third_party/fdlibm/*.c)))
LIB_OBJS := $(LIBC_OBJS) $(FDLIBM_OBJS) $(RUNTIME_OBJS)

BRANDY_PARTS := assign brandy commands convert editor errors evaluate fileio functions heap iostate \
	keyboard lvalue mainstate miscprocs mos mos_sys riscos stack statement strings tokens variables
BRANDY_OBJS := $(patsubst %, $(B)/brandy/%.o, $(BRANDY_PARTS) kernel call) $(B)/arch/callcode.o

# For BASIC's banner: the date of the last change to what Brandy is made from, or today if there are changes
# that have not been committed
BRANDY_FROM := Makefile arch brandy include libc patches/MatrixBrandy.patch third_party
BRANDY_DATE := $(shell test -z "$$(git status --porcelain -- $(BRANDY_FROM) 2>&1)" && \
	git log -1 --format=%cd --date=format:'%-d %b %Y' -- $(BRANDY_FROM) || LC_ALL=C date '+%-d %b %Y')
BRANDY_FLAGS := -DBRANDYSOURCE_CPU='"$(CPU_NAME)"' -DBRANDYSOURCE_DATE='"$(BRANDY_DATE)"' \
	-DTARGET_TUBE -DNONET -DBRANDY_NOVERCHECK -DDEFAULT_IGNORE -DBRANDY_RELEASE \
	-Wno-unused -Ibrandy $(ARCH_INCLUDES) -I$(BRANDY_SRC) -Ilibc -Iinclude -Ilibc/include

ifeq ($(ROM_CPU),)
rom:
	$(error CPU=$(CPU) has no CoPro ROM)
else
rom: $(B)/copro.rom
endif

ifeq ($(HAS_BRANDY),)
brandy:
	$(error CPU=$(CPU) has no BASIC)
else
brandy: $(B)/BRANDY $(B)/BHELP
endif

ifeq ($(ROM_CPU),$(CPU))
$(B)/rom/linked: $(ROM_OBJS)
	$(link_rom)

$(B)/copro.rom: $(B)/rom/linked
	test $$(stat -c %s $<) -le $(ROM_SIZE)
	cp $< $@
	truncate -s $(ROM_SIZE) $@
else ifneq ($(ROM_CPU),)
$(B)/copro.rom: FORCE
	$(MAKE) CPU=$(ROM_CPU) rom
	@mkdir -p $(@D)
	cmp -s $(SHARED)/$(ROM_CPU)/copro.rom $@ || cp $(SHARED)/$(ROM_CPU)/copro.rom $@
endif

$(B)/BRANDY: $(B)/arch/crt0.o $(BRANDY_OBJS) $(LIB_OBJS)
	$(call link_program,$(PROGRAM_BASE))

$(B)/BHELP: $(BRANDY_SRC)/commands.c tools/make_help.py
	@mkdir -p $(@D)
	python3 tools/make_help.py $< $@

# A hard disc with Brandy, its text for HELP, the BASIC test programs and ClockSp, a well-known test of BASIC's speed
# that comes with Matrix Brandy
CLOCKSP := $(BRANDY_SRC)/../tests/ClockSp

disc: $(B)/brandy.dat $(if $(filter pinative, $(CPU)), $(B)/brandy.adl)

# The second is a floppy disc, for a real BBC
ifneq ($(HAS_BRANDY),)
$(B)/brandy.dat $(B)/brandy.adl: $(B)/BRANDY $(B)/BHELP tools/make_adfs.py $(wildcard tests/*.bas) $(CLOCKSP) Makefile
	python3 tools/make_adfs.py $@ $<,BRANDY,$(DISC_ADDRESS),$(DISC_ADDRESS) $(B)/BHELP \
		$(foreach file, $(wildcard tests/*.bas), $(file),$(shell basename $(file) .bas | tr a-z A-Z)) \
		$(CLOCKSP),CLOCKSP,FFFF0E00,FFFF802B
else
$(B)/brandy.dat: tools/make_adfs.py
	@mkdir -p $(@D)
	python3 tools/make_adfs.py $@
endif

fetch:
	tools/fetch.sh $(WORKING) $(BEEBIUM_VERSION)

patch:
	git -C $(WORKING)/MatrixBrandy add --intent-to-add src	# Or new files would be left out
	git -C $(WORKING)/MatrixBrandy diff $$(sed -n 's/^BRANDY_COMMIT=//p' tools/fetch.sh) \
		--output=$(CURDIR)/patches/MatrixBrandy.patch -- src

# What "make test" and "make run" need: the emulator's ARM with multiply, a 68000, a Raspberry
# Pi, a Pico 2, the PC's own CPU if it is of the right kind, and Beebium's Python package
setup: plugin plugin-68000 plugin-pi plugin-pico2 $(if $(filter x86_64, $(shell uname -m)), plugin-amd64) $(SHARED)/venv/.done

plugin:
	tools/build_plugin.sh $(BEEBIUM_VERSION) $(WORKING) $(SHARED)/plugin

# It uses the copy of Beebium's source that the other one makes
PLUGIN_68000 := $(MAKE) -C beebium/tube-68000 SOURCE=$(CURDIR)/$(SHARED)/plugin/beebium-$(BEEBIUM_VERSION) \
	WORKING=$(abspath $(WORKING)) B=$(CURDIR)/$(SHARED)/plugin/tube-68000 OUTPUT=$(abspath $(WORKING))/beebium-extensions

plugin-68000: plugin
	$(PLUGIN_68000)

plugin-amd64: plugin
	$(MAKE) -C beebium/tube-amd64 SOURCE=$(CURDIR)/$(SHARED)/plugin/beebium-$(BEEBIUM_VERSION) \
		B=$(CURDIR)/$(SHARED)/plugin/tube-amd64 OUTPUT=$(abspath $(WORKING))/beebium-extensions

plugin-pi: plugin
	$(MAKE) -C beebium/tube-pi SOURCE=$(CURDIR)/$(SHARED)/plugin/beebium-$(BEEBIUM_VERSION) \
		UNICORN=$(abspath $(WORKING))/unicorn/unicorn \
		B=$(CURDIR)/$(SHARED)/plugin/tube-pi OUTPUT=$(abspath $(WORKING))/beebium-extensions

PLUGIN_PICO2 := $(MAKE) -C beebium/tube-pico2 SOURCE=$(CURDIR)/$(SHARED)/plugin/beebium-$(BEEBIUM_VERSION) \
	UNICORN=$(abspath $(WORKING))/unicorn/unicorn ULA=$(CURDIR)/arch/pico2 \
	B=$(CURDIR)/$(SHARED)/plugin/tube-pico2 OUTPUT=$(abspath $(WORKING))/beebium-extensions

plugin-pico2: plugin
	$(PLUGIN_PICO2)

$(SHARED)/venv/.done:
	python3 -m venv $(SHARED)/venv
	$(SHARED)/venv/bin/pip install --quiet beebium==$(BEEBIUM_VERSION)
	touch $@

# A saved Master 128 that starts with its hard disc
master: $(SHARED)/master.made

$(SHARED)/master.made: tools/make_master.py
	$(PYTHON) tools/make_master.py $(SHARED)/master.beebium-machine
	touch $@

test: all master $(C_TESTS) $(EXTRA_TESTS)
	$(PYTHON) tools/run_tests.py $(TESTS)

test-68000: plugin-68000
	$(MAKE) CPU=m68k rom
	$(PLUGIN_68000) test ROM=$(CURDIR)/$(SHARED)/m68k/copro.rom
	$(PYTHON) tools/test_68000.py $(SHARED)/plugin/tube-68000/test.rom $(SHARED)/plugin/tube-68000/test.log

test-amd64: plugin-amd64 master
	$(MAKE) CPU=amd64 all
	CPU=amd64 $(SHARED)/venv/bin/python tools/test_amd64.py

test-pi: plugin-pi master
	$(MAKE) CPU=pinative all
	CPU=pinative MODEL=1 $(SHARED)/venv/bin/python tools/test_pi.py
	CPU=pinative MODEL=2 $(SHARED)/venv/bin/python tools/test_pi.py

test-pico2: plugin-pico2 master
	$(PLUGIN_PICO2) test
	$(MAKE) CPU=pico2 all $(foreach test, arith api clib clibmath small, $(SHARED)/pico2/tests/$(test))
	CPU=pico2 $(SHARED)/venv/bin/python tools/test_pico2.py

compare: master
	$(MAKE) CPU=arm2 all
	$(MAKE) CPU=m68k all
	$(MAKE) CPU=m68kfpu all
	$(PYTHON) tools/compare.py

run: all disc master
	$(PYTHON) tools/run.py $(B)/brandy.dat --machine $(SHARED)/master.beebium-machine --host $(HOST)

# The user's own programs. They are always compiled again, as another file can have the same name.
ifneq ($(SOURCE),)
NAME ?= $(shell basename $(basename $(firstword $(SOURCE))) | tr a-z A-Z)
OWN := $(B)/programs
OWN_OBJS := $(foreach file, $(SOURCE), $(OWN)/$(basename $(notdir $(file))).o)

define own_object
$(OWN)/$(basename $(notdir $(1))).o: $(1) FORCE
endef
$(foreach file, $(SOURCE), $(eval $(call own_object,$(file))))

$(OWN_OBJS):
	@mkdir -p $(@D)
	$(if $(filter %.s, $<),$(CC) $(ARCH) -c $< -o $@,$(call compile,-Iinclude $(ARCH_INCLUDES) -Ilibc/include))

$(OWN)/$(NAME): $(B)/arch/crt0.o $(OWN_OBJS) $(LIB_OBJS) $(DIV0_OBJ)
	$(call link_program,$(PROGRAM_BASE))

program: $(OWN)/$(NAME) | disc
	python3 tools/make_adfs.py $(B)/brandy.dat $<,$(NAME),$(DISC_ADDRESS),$(DISC_ADDRESS)

# Only its instructions, without a header or a library
code: $(OWN_OBJS) | disc
	$(if $(OBJCOPY),$(OBJCOPY) -O binary -j .text $< $(OWN)/$(NAME),$(LINK) -bin -base 0x8000 -o $(OWN)/$(NAME) $<)
	python3 tools/make_adfs.py $(B)/brandy.dat $(OWN)/$(NAME),$(NAME)
else
program code:
	$(error Give the file: make $@ SOURCE=file)
endif

# CambZ, Robert Smallshire's Z-machine interpreter. Its source is not changed: ports/cambz/panos.c stands in for
# Panos, the operating system it was written for.
CAMBZ := $(WORKING)/cambz
CAMBZ_COMMIT := 211bba9e22a30e690324e6374ed37d8fbb1dd14e
CAMBZ_PARTS := cambz czfile czio enhance fns globals init input interp jump message object options page plusfns \
	print prop status support vars
CAMBZ_OBJS := $(patsubst %, $(B)/cambz/%.o, $(CAMBZ_PARTS) panos)

cambz: $(B)/cambz/CAMBZ $(SHARED)/venv/.pillow | disc
	$(SHARED)/venv/bin/python ports/cambz/make_games.py $(B)/brandy.dat $<,GAMES.CAMBZ,$(DISC_ADDRESS),$(DISC_ADDRESS) \
		$(CAMBZ) $(B)/cambz/pictures

$(B)/cambz/CAMBZ: $(B)/arch/crt0.o $(CAMBZ_OBJS) $(LIB_OBJS) $(DIV0_OBJ)
	$(call link_program,$(PROGRAM_BASE))

$(CAMBZ)/.git:
	git clone https://github.com/rob-smallshire/cambz $(CAMBZ)
	git -C $(CAMBZ) checkout --quiet --detach $(CAMBZ_COMMIT)

$(CAMBZ_PARTS:%=$(CAMBZ)/src/%.c): | $(CAMBZ)/.git

$(B)/cambz/panos.o: ports/cambz/panos.c
	@mkdir -p $(@D)
	$(call compile,-Iinclude -Ilibc/include)

$(CAMBZ_PARTS:%=$(B)/cambz/%.o): $(B)/cambz/%.o: $(CAMBZ)/src/%.c
	@mkdir -p $(@D)
	$(call compile,-include ports/cambz/panos.h -Ilibc/include -std=gnu89 -funsigned-char -w $(BYTE_STRUCTURES))

# For the pictures
$(SHARED)/venv/.pillow: | $(SHARED)/venv/.done
	$(SHARED)/venv/bin/python -m pip install --quiet --disable-pip-version-check pillow
	touch $@

include ports/panos/panos.mk

guide: docs/USER-GUIDE.pdf docs/C-LIBRARY.pdf

docs/%.pdf: docs/%.md tools/make_guide_pdf.py | $(SHARED)/venv/.markdown
	$(SHARED)/venv/bin/python tools/make_guide_pdf.py $< $@

$(SHARED)/venv/.markdown: | $(SHARED)/venv/.done
	$(SHARED)/venv/bin/python -m pip install --quiet --disable-pip-version-check markdown-it-py
	touch $@

# Test programs in C. The one for the ROM's calls is loaded higher in memory than the others.
$(C_TESTS): BASE := $(PROGRAM_BASE)
$(B)/tests/api: BASE := $(API_BASE)
$(C_TESTS): $(B)/tests/%: $(B)/arch/crt0.o $(B)/tests/%.o $(LIB_OBJS) $(DIV0_OBJ)
	$(call link_program,$(BASE))

# This changes what the library keeps to itself
$(B)/tests/small.o: FLAGS += -Ilibc

# These call the library even for what the compiler could do itself
$(B)/tests/clib.o $(B)/tests/clibmath.o: FLAGS += -fno-builtin

$(B)/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(call compile,-Iinclude $(ARCH_INCLUDES) -Ilibc/include)

$(B)/rom/%.o: rom/%.c
	@mkdir -p $(@D)
	$(call compile,-fno-builtin -Iinclude $(ARCH_INCLUDES))

$(B)/arch/%.o: arch/$(CPU)/%.c
	@mkdir -p $(@D)
	$(call compile,-fno-builtin -Iinclude $(ARCH_INCLUDES) -Irom)

$(B)/arch/%.o: arch/$(CPU)/%.s
	@mkdir -p $(@D)
	$(CC) $(ARCH) -c $< -o $@

$(B)/libc/%.o: libc/%.c
	@mkdir -p $(@D)
	$(call compile,-fno-builtin -Iinclude -Ilibc/include)

# Each CPU has its own square root, which leaves unusual numbers to this one
$(B)/fdlibm/e_sqrt.o: FLAGS += -D__ieee754_sqrt=__ieee754_sqrt_any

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

# What runs most of the time, which each CPU can have different options for
$(patsubst %, $(B)/brandy/%.o, assign evaluate lvalue mainstate stack statement): FLAGS += $(FAST_FLAGS)

$(B)/brandy/%.o: $(BRANDY_SRC)/%.c
	@mkdir -p $(@D)
	$(call compile,$(BRANDY_FLAGS))

# The options for the compiler are there
$(ROM_OBJS) $(LIB_OBJS) $(BRANDY_OBJS) $(C_TESTS:=.o) $(B)/arch/crt0.o: arch/$(CPU)/arch.mk $(OWN_COMPILER)
$(CAMBZ_OBJS): $(OWN_COMPILER)

-include $(wildcard $(B)/*/*.d)
