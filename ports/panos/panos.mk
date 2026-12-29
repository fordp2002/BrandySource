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
PANOS_PORT := filing machine running start
PANOS_OBJS := $(patsubst $(PANOS)/%.c, $(B)/panos/%.o, $(wildcard $(PANOS)/panos/*.c)) \
	$(PANOS_SYSTEM:%=$(B)/panos/system/%.o) $(PANOS_DISC:%=$(B)/panos/disc/%.o) $(PANOS_PORT:%=$(B)/panos/port/%.o)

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

test-panos: panos $(if $(ROM_CPU), rom) master
	$(PYTHON) tools/test_panos.py $(TESTS)

$(PANOS)/.git:
	git clone https://github.com/drdpj/panos $(PANOS)
	git -C $(PANOS) checkout --quiet --detach $(PANOS_COMMIT)

$(B)/panos/PANOS: $(B)/arch/crt0.o $(PANOS_OBJS) $(B)/libc/string.o $(B)/libc/divide.o $(RUNTIME_OBJS) $(DIV0_OBJ)
	$(call link_program,$(PROGRAM_BASE))

# filing.c and others have procedures with the names of some in the C library
PANOS_FLAGS := -std=gnu11 -fno-builtin -Ilibc/include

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
