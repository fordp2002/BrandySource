# Makefile - builds the 68000 plug-in for Beebium, and its test
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
#
# Copyright 2026 Simon Ellwood
#
# This file is part of BrandySource's 68000 co-processor, a plugin for Beebium.
#
# This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
# Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
# option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
# without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
# General Public License for more details. You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.
#
# The Makefile two directories up runs this one, and says where these are:
#
#   SOURCE    Beebium's source, of the same version as the Beebium that is installed
#   WORKING   the directory with the clone of Moira and the 68000 compiler
#   B         where to build
#   OUTPUT    where the plug-in goes, for Beebium's --extension-dir
#   ROM       the 68000's CoPro ROM, for the test

NAME := brandysource-68000-coprocessor
BEEBIUM_LIB ?= /opt/beebium/lib
MOIRA := $(WORKING)/Moira/Moira
CORE := $(SOURCE)/src/core
M68K := $(WORKING)/gcc-m68k/install/bin/m68k-elf-

CXXFLAGS := -std=c++20 -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -MMD -MP
# How Moira is built. Everything that includes Moira.h must have the same.
MOIRA_FLAGS := -DNDEBUG -DMOIRA_PRECISE_TIMING=true -DMOIRA_EMULATE_ADDRESS_ERROR=true \
	-DMOIRA_REPORT_BUS_ACCESS=true -DMOIRA_ENABLE_DASM=false -DMOIRA_WILL_EXECUTE=false -DMOIRA_DID_EXECUTE=false
INCLUDES := -isystem $(MOIRA) -I$(CORE)/include -I$(CORE)/extension-api/include

MOIRA_PARTS := Moira MoiraCore68000 MoiraCore68010 MoiraCore68020 MoiraDebugger Cache/Cache FPU/MFloat80 \
	FPU/FpuEnv FPU/FpuEnvMath FPU/FpuFormats FPU/FPU MMU/MMU030 MMU/MMU040
OBJS := $(patsubst %, $(B)/%.o, Board FpuTime Tube Debug) $(patsubst %, $(B)/moira/%.o, $(MOIRA_PARTS)) $(B)/TubeUla.o
LINK := -L$(BEEBIUM_LIB) -Wl,-rpath,$(BEEBIUM_LIB) -Wl,--no-as-needed -lbeebium_extension_api -Wl,--as-needed

.PHONY: all test

all: $(OUTPUT)/$(NAME)/$(NAME).so $(OUTPUT)/$(NAME)/manifest.json

test: $(B)/test $(B)/test.rom
	$(B)/test $(B)/test.rom $(ROM)

$(OUTPUT)/$(NAME)/$(NAME).so: $(OBJS) $(B)/Extension.o $(B)/PluginAbiVersion.o
	@mkdir -p $(@D)
	$(CXX) -shared -Wl,--no-undefined -o $@.new $^ $(LINK)
	mv $@.new $@

$(OUTPUT)/$(NAME)/manifest.json: manifest.json
	@mkdir -p $(@D)
	cp $< $@

$(B)/test: $(OBJS) $(B)/test.o
	$(CXX) -o $@ $^ $(LINK)

$(B)/test.rom: test_rom.s
	@mkdir -p $(@D)
	$(M68K)as -m68000 -o $(B)/test_rom.o $<
	$(M68K)ld -e 0xFFFF0000 -Ttext=0xFFFF0000 --oformat binary -o $@.new $(B)/test_rom.o
	truncate -s 16384 $@.new
	mv $@.new $@

$(B)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(MOIRA_FLAGS) -Wall -Wextra $(INCLUDES) -c $< -o $@

$(B)/moira/%.o: $(MOIRA)/%.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(MOIRA_FLAGS) -w $(INCLUDES) -c $< -o $@

$(B)/TubeUla.o: $(CORE)/src/TubeUla.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(B)/PluginAbiVersion.o: $(CORE)/extension-api/PluginAbiVersion.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

-include $(wildcard $(B)/*.d $(B)/moira/*.d $(B)/moira/*/*.d)
