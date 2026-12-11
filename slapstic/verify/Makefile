# slapstic lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/slapstic
RTL   ?= $(abspath ../rtl/slapstic.sv)
TOP   := $(abspath tb_top.sv)
TB    := $(abspath tb_slapstic.cpp)
REFH  := $(abspath slap_ref.h)
CHIPS := 101 103 104 105 106 107 108 109 110 111 112 113 114 115 116 117 118
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal --top-module tb_top \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all lint build run
all: lint build run

lint:
	@for c in $(CHIPS); do verilator --lint-only -Wall --top-module slapstic -GCHIP=$$c $(RTL) || exit 1; done
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	@echo "lint clean: $(words $(CHIPS)) chips + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top: $(RTL) $(TOP) $(TB) $(REFH)
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(TB)

# directed + 8 seeds x 4 M random clocks, 24 board configurations per clock
run: build
	$(OUT)/obj/Vtb_top all
