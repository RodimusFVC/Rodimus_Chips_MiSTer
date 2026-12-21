# acia6850 lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/acia6850
RTL   := $(abspath ../rtl/acia6850.sv)
TB    := $(abspath tb_acia6850.cpp)
REFH  := $(abspath acia_ref.h)
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal -public-flat-rw --top-module acia6850 \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all lint build run
all: lint build run

lint:
	verilator --lint-only -Wall --top-module acia6850 $(RTL)

build: $(OUT)/obj/Vacia6850

$(OUT)/obj/Vacia6850: $(RTL) $(TB) $(REFH)
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(RTL) $(TB)

# directed + loopback + 8 seeds x 25 M random clocks
run: build
	$(OUT)/obj/Vacia6850 all
