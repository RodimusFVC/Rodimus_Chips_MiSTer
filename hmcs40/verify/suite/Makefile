# HMCS40 differential test suite.
# Oracle = MAME's cpu/hmcs40, compiled UNMODIFIED from ../mame (MAME layout: cpu/hmcs40/ + alpha8201.*).
# Moved here from the ChampionBaseball core's verilator/hmcs40_testsuite (2026-12-08).
MAME      := ../mame/cpu/hmcs40
MAME_TOP  := ../mame
SHIM      := mame_shim
OBJ       := obj

CXX       ?= g++
CXXFLAGS  := -std=c++17 -O2 -g -I$(SHIM) -I$(MAME) -I. -Wall -Wno-unused-variable -Wno-unused-but-set-variable

MAME_OBJS := $(OBJ)/hmcs40.o $(OBJ)/hmcs40op.o $(OBJ)/hmcs40d.o
HDRS      := $(SHIM)/emu.h oracle.h

all: bootstrap

bootstrap: $(OBJ)/bootstrap_main.o $(OBJ)/oracle.o $(MAME_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ)/%.o: $(MAME)/%.cpp $(HDRS) | $(OBJ)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OBJ)/%.o: %.cpp $(HDRS) | $(OBJ)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OBJ):
	mkdir -p $(OBJ)
clean:
	rm -rf $(OBJ) bootstrap obj_dir
.PHONY: all clean

# ---------------------------------------------------------------- suite (RTL)
VERILATOR ?= verilator
TOP        = hmcs40_suite_tb
RTL        = ../../rtl
V_SRC      = hmcs40_suite_tb.sv $(RTL)/alpha8201.sv $(RTL)/hmcs40.sv $(RTL)/hmcs40_decoder.sv
C_SRC      = suite_main.cpp oracle.cpp $(MAME)/hmcs40.cpp $(MAME)/hmcs40op.cpp $(MAME)/hmcs40d.cpp
VFLAGS = --cc --exe --build -O3 --top-module $(TOP) -o V$(TOP) -Mdir obj_dir --public-flat-rw \
         -Wall -Wno-fatal -Wno-UNUSED -Wno-DECLFILENAME -Wno-UNOPTFLAT -Wno-MULTIDRIVEN \
         -Wno-PINMISSING -Wno-PINNOTFOUND -Wno-WIDTH -Wno-CASEINCOMPLETE -Wno-SYNCASYNCNET \
         -CFLAGS "-O2 -std=c++17 -I$(CURDIR)/$(SHIM) -I$(CURDIR)/$(MAME) -I$(CURDIR)"
suite:
	$(VERILATOR) $(VFLAGS) $(V_SRC) $(C_SRC)
.PHONY: suite

# ------------------------------------------------------- wrapper differential
WTOP   = wrap_tb
WV_SRC = wrap_tb.sv $(RTL)/alpha8201.sv $(RTL)/hmcs40.sv $(RTL)/hmcs40_decoder.sv
WC_SRC = wrap_main.cpp wrap_oracle.cpp oracle.cpp $(MAME)/hmcs40.cpp $(MAME)/hmcs40op.cpp \
         $(MAME)/hmcs40d.cpp $(MAME_TOP)/alpha8201.cpp
WFLAGS = --cc --exe --build -O3 --top-module $(WTOP) -o V$(WTOP) -Mdir obj_wrap --public-flat-rw \
         -Wall -Wno-fatal -Wno-UNUSED -Wno-DECLFILENAME -Wno-UNOPTFLAT -Wno-MULTIDRIVEN \
         -Wno-PINMISSING -Wno-PINNOTFOUND -Wno-WIDTH -Wno-CASEINCOMPLETE -Wno-SYNCASYNCNET \
         -CFLAGS "-O2 -std=c++17 -I$(CURDIR)/$(SHIM) -I$(CURDIR)/$(MAME) -I$(CURDIR)/$(MAME_TOP) -I$(CURDIR)"
wrap:
	$(VERILATOR) $(WFLAGS) $(WV_SRC) $(WC_SRC)
# MCU ROM hex lives outside the tree (see ../decode/Makefile); by hand: ./obj_wrap/Vwrap_tb --rom <LOCAL>/rom/alpha8201_mcu.hex
CHIPS_DIR := $(abspath $(realpath $(CURDIR))/../../..)
LOCAL ?= $(dir $(CHIPS_DIR))verilator_local_files/Arcade-ChampionBaseball_MiSTer/hmcs40
run_wrap: wrap
	./obj_wrap/Vwrap_tb --rom $(LOCAL)/rom/alpha8201_mcu.hex
.PHONY: wrap run_wrap
