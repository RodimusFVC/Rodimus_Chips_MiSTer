# sega_315_5195 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT).
#   make ref        regenerate ref_5195.h from verify/mame (MAME's own code)
#   make selftest   reference vs hand-derived MAME values
#   make lint       RTL + 16B helper + tb_top + fleet wrapper (against the master chip_pool_pkg.sv, which has the types)
#   make build      Verilator model + C++ bench
#   make quick      directed + 2 M random clocks
#   make full       run_full.py: directed, every size / base, overlaps, random traffic
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/sega16b_chips/sega_315_5195
RTL    ?= $(abspath ../rtl/sega_315_5195.sv)
S16B   ?= $(abspath ../rtl/sega_315_5195_s16b.sv)
FLEET  ?= $(abspath ../rtl/sega_315_5195_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_5195.cpp)
REFH   := $(abspath ref_5195.h)
JOBS   ?= 16
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref selftest lint build quick full mutants
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH) ref_board.h
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module sega_315_5195 $(RTL)
	verilator --lint-only -Wall --top-module sega_315_5195_s16b $(S16B)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL) $(S16B)
	verilator --lint-only -Wall --top-module sega_315_5195_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: sega_315_5195 + sega_315_5195_s16b + tb_top + sega_315_5195_fleet (master package)"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(S16B) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(S16B)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH) ref_board.h
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top rand 2000000 1

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS) $(OUT)

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
