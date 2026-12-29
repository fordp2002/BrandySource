# panos.mk - builds Panos, Acorn's operating system for the 32016 written again in C, for a co-processor
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
# Licence: GPL-3.0
#
# The Makefile includes this. Panos's source comes from its owner's repository and is not changed. What stands in for
# its imitation of a BBC, its disc drivers and its interpreter is in ports/panos, and README.md there says more.

PANOS := $(WORKING)/panos
PANOS_COMMIT := b3ff676cc4273505b4897769a29479d22c8e3a0a

# All of panos, and those of the others that are for any machine. compiler.c is not wanted, as our own library has the
# same procedures.
PANOS_SYSTEM := argument_commands commands disc_commands error_commands pc_device program_events program_module \
	programs prompt run_commands
PANOS_DISC := bytes filing_device filing_driver filing_error filing_file filing_name filing_open filing_place
# What programs can call.
PANOS_LINKS := link_arguments link_directory link_file link_io link_program link_store link_system link_text link_time
# The linkers of these two do not leave out what is never called, so they want what that calls
PANOS_PORT := filing machine programs running start $(if $(filter arm2 ns32016%, $(CPU)),unused)
PANOS_OBJS := $(patsubst $(PANOS)/%.c, $(B)/panos/%.o, $(wildcard $(PANOS)/panos/*.c)) \
	$(PANOS_SYSTEM:%=$(B)/panos/system/%.o) $(PANOS_DISC:%=$(B)/panos/disc/%.o) \
	$(PANOS_LINKS:%=$(B)/panos/programs/%.o) $(PANOS_PORT:%=$(B)/panos/port/%.o)

.PHONY: panos test-panos

# Which files there are in panos is not known until it has been fetched, so make starts again for the rest
panos: | $(PANOS)/.git
	$(MAKE) $(B)/panos/PANOS $(B)/panos/PERROR disc
	python3 tools/make_adfs.py $(B)/brandy.dat $(B)/panos/PANOS,PANOS,$(DISC_ADDRESS),$(DISC_ADDRESS) \
		'$(B)/panos/PERROR,!PError'

# Its error messages, which it reads when it starts
$(B)/panos/PERROR: $(PANOS)/tests/error_file.h ports/panos/make_error_file.py
	@mkdir -p $(@D)
	python3 ports/panos/make_error_file.py $< $@

# Small programs, each of which needs a little more than the one before
PANOS_STEPS := $(patsubst %.c, $(B)/%.rif, $(wildcard tests/steps/*.c))

test-panos: panos $(B)/tests/panos.rif $(PANOS_STEPS) $(if $(ROM_CPU), rom) master
	$(PYTHON) tools/test_panos.py $(TESTS)

$(PANOS)/.git:
	git clone https://github.com/drdpj/panos $(PANOS)
	git -C $(PANOS) checkout --quiet --detach $(PANOS_COMMIT)

$(B)/panos/PANOS: $(B)/arch/crt0.o $(PANOS_OBJS) $(B)/libc/string.o $(B)/libc/divide.o $(B)/arch/setjmp.o \
	$(RUNTIME_OBJS) $(DIV0_OBJ)
	$(call link_program,$(PROGRAM_BASE))

# The 32016's linker makes a library of all these, and takes from it what is needed
$(if $(filter ns32016%, $(CPU)),$(B)/panos/PANOS: $(LIB_OBJS))

# filing.c and others have procedures with the names of some in the C library
PANOS_FLAGS := -fno-builtin -Ilibc/include

# GCC 3.4.6 is older than the C that Panos is written in, but has nearly all that it uses
PANOS_FLAGS += $(if $(filter arm2 ns32016%, $(CPU)),-std=gnu99 -D_Noreturn=,-std=gnu11)

# Panos takes only addresses of 24 bits from programs, and the Pico 2 has no memory there
ifeq ($(CPU),pico2)
$(PANOS_LINKS:%=$(B)/panos/programs/%.o) $(B)/panos/port/start.o: FLAGS += -I$(PANOS) -include ports/panos/addresses.h
endif

# ADFS has drives 0 to 7, and with a hard disc a floppy is drive 4, but Panos has only 4 of them. This is its header with 8,
# which takes the place of its own by being the first to be included.
PANOS_DRIVES := $(B)/panos/drives.h
PANOS_DRIVES_OBJS := $(B)/panos/port/filing.o $(filter $(B)/panos/disc/filing_%, $(PANOS_OBJS))

$(PANOS_DRIVES): $(PANOS)/disc/filing_device.h ports/panos/panos.mk
	@mkdir -p $(@D)
	grep -q 'FILING_MOST_DRIVES = 4,' $<
	sed 's/FILING_MOST_DRIVES = 4,/FILING_MOST_DRIVES = 8,/' $< >$@

$(PANOS_DRIVES_OBJS): $(PANOS_DRIVES)
$(PANOS_DRIVES_OBJS): FLAGS += -I$(PANOS)/disc -include $(PANOS_DRIVES)

# Ours has the name of this, and calls it for the errors that the host has no message for
$(B)/panos/disc/filing_error.o: FLAGS += -Dfiling_error_text=panos_filing_error_text

$(B)/panos/port/%.o: ports/panos/%.c
	@mkdir -p $(@D)
	$(call compile,$(PANOS_FLAGS) -Iinclude -I$(PANOS) -DCPU_NAME='"$(CPU_NAME)"')

$(B)/panos/%.o: $(PANOS)/%.c
	@mkdir -p $(@D)
	$(call compile,$(PANOS_FLAGS))

$(PANOS_OBJS): $(OWN_COMPILER) arch/$(CPU)/arch.mk ports/panos/panos.mk

-include $(wildcard $(B)/panos/*/*.d)

# Programs that Panos can run. Each is linked for two addresses, so that make_relocatable.py can find what depends on
# the address. The result also runs without Panos, but then the procedures in panos.h only say that they are missing.
.PHONY: panos-program panos-cambz

$(B)/panos/library/panos.o: ports/panos/library/panos.c ports/panos/library/panosapi.h
	@mkdir -p $(@D)
	$(call compile,-Iinclude -Ilibc/include)

PANOS_BASES := $(if $(filter pico2, $(CPU)),0x20004000 0x20016300,0x8000 0x1A300)
PANOS_LIB_OBJS := $(B)/arch/crt0.o $(B)/panos/library/panos.o $(LIB_OBJS) $(DIV0_OBJ)

%.low: $(PANOS_LIB_OBJS)
	$(call link_program,$(word 1, $(PANOS_BASES)))

%.high: $(PANOS_LIB_OBJS)
	$(call link_program,$(word 2, $(PANOS_BASES)))

%.rif: %.low %.high tools/make_relocatable.py
	python3 tools/make_relocatable.py $*.low $*.high $(PANOS_BASES) $@

.PRECIOUS: %.low %.high

# Programs for Acorn's compiler include <stdio-h>, not <stdio.h>
PANOS_HEADERS := $(patsubst libc/include/%.h, $(B)/panos/include/%-h, $(wildcard libc/include/*.h))

$(PANOS_HEADERS): $(B)/panos/include/%-h:
	@mkdir -p $(@D)
	echo '#include <$*.h>' >$@

$(B)/tests/panos.o: ARCH_INCLUDES += -Iports/panos/library
$(B)/tests/panos.low $(B)/tests/panos.high: $(B)/tests/panos.o

$(PANOS_STEPS:.rif=.o): ARCH_INCLUDES += -Iports/panos/library
$(PANOS_STEPS:.rif=.low): %.low: %.o
$(PANOS_STEPS:.rif=.high): %.high: %.o

ifneq ($(SOURCE),)
$(OWN_OBJS): $(PANOS_HEADERS)
$(OWN_OBJS): ARCH_INCLUDES += -Iports/panos/library -I$(B)/panos/include $(OPTIONS)
$(OWN)/$(NAME).low $(OWN)/$(NAME).high: $(OWN_OBJS)

panos-program: $(OWN)/$(NAME).rif | disc
	python3 tools/make_adfs.py $(B)/brandy.dat $<,_rif.$(NAME),$(DISC_ADDRESS),$(DISC_ADDRESS)
else
panos-program:
	$(error Give the file: make $@ SOURCE=file)
endif

# CambZ as its author wrote it, for Panos. Only the two names need help, as in ports/cambz/panos.h.
PANOS_CAMBZ_OBJS := $(CAMBZ_PARTS:%=$(B)/panos/cambz/%.o)

$(PANOS_CAMBZ_OBJS): $(B)/panos/cambz/%.o: $(CAMBZ)/src/%.c
	@mkdir -p $(@D)
	$(call compile,-DPANOS_CHECK= -Dstack_base=cz_stack_base -Ilibc/include -std=gnu89 -funsigned-char -w $(BYTE_STRUCTURES))

$(B)/panos/cambz/CAMBZ.low $(B)/panos/cambz/CAMBZ.high: $(PANOS_CAMBZ_OBJS)

panos-cambz: $(B)/panos/cambz/CAMBZ.rif $(SHARED)/venv/.pillow | disc
	$(SHARED)/venv/bin/python ports/cambz/make_games.py $(B)/brandy.dat $<,GAMES._rif.CAMBZ,$(DISC_ADDRESS),$(DISC_ADDRESS) \
		$(CAMBZ) $(B)/cambz/pictures
