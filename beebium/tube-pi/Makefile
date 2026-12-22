# Makefile - builds the plug-in for Beebium that has a Raspberry Pi with PiTubeDirect as a co-processor
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0
#
# The Makefile two directories up runs this one, and says where these are:
#
#   SOURCE    Beebium's source, of the same version as the Beebium that is installed
#   UNICORN   the CPU emulator Unicorn, as its Python package has it: include and lib
#   B         where to build
#   OUTPUT    where the plug-in goes, for Beebium's --extension-dir

NAME := brandysource-pi-coprocessor
BEEBIUM_LIB ?= /opt/beebium/lib
CORE := $(SOURCE)/src/core

CXXFLAGS := -std=c++20 -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -MMD -MP
INCLUDES := -I$(CORE)/include -I$(CORE)/extension-api/include -I$(UNICORN)/include
OBJS := $(patsubst %, $(B)/%.o, Pi Tube Extension PluginAbiVersion)
LINK := -L$(BEEBIUM_LIB) -Wl,-rpath,$(BEEBIUM_LIB) -Wl,--no-as-needed -lbeebium_extension_api -Wl,--as-needed

.PHONY: all

all: $(OUTPUT)/$(NAME)/$(NAME).so $(OUTPUT)/$(NAME)/manifest.json

$(OUTPUT)/$(NAME)/$(NAME).so: $(OBJS)
	@mkdir -p $(@D)
	$(CXX) -shared -pthread -Wl,--no-undefined -o $@.new $^ $(UNICORN)/lib/libunicorn.a $(LINK)
	mv $@.new $@

$(OUTPUT)/$(NAME)/manifest.json: manifest.json
	@mkdir -p $(@D)
	cp $< $@

$(B)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -pthread -Wall -Wextra $(INCLUDES) -c $< -o $@

$(B)/PluginAbiVersion.o: $(CORE)/extension-api/PluginAbiVersion.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

-include $(wildcard $(B)/*.d)
