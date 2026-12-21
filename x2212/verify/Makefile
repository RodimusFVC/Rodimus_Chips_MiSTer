# x2212 lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/x2212
RTL   := $(abspath ../rtl/x2212.sv)
TB    := $(abspath tb_x2212.cpp)
REFH  := $(abspath x2212_ref.h)
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal -public-flat-rw --top-module x2212 \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all lint build run
all: lint build run

lint:
	verilator --lint-only -Wall --top-module x2212 $(RTL)

build: $(OUT)/obj/Vx2212

$(OUT)/obj/Vx2212: $(RTL) $(TB) $(REFH)
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(RTL) $(TB)

# directed + 8 seeds x 25 M random clocks
run: build
	$(OUT)/obj/Vx2212 all
