# okim6295 lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/okim6295
RTL   ?= $(abspath ../rtl/okim6295.sv)
TOP   := $(abspath tb_top.sv)
TB    := $(abspath tb_oki.cpp)
REFH  := $(abspath oki_ref.h)
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal --top-module tb_top \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all selftest lint build run
all: selftest lint build run

# reference vs hand-derived MAME values (g++ only)
selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module okim6295 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	@echo "lint clean: okim6295 + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top: $(RTL) $(TOP) $(TB) $(REFH)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(TB)

# directed (3 ROM latency pairs) + 8 seeds x 4 M random clocks, 2 instances
run: build
	$(OUT)/obj/Vtb_top all
