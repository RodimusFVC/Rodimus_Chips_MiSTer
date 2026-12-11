# sega_315_5250 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT).
#   make ref        regenerate ref_5250.h from verify/mame (MAME's own code)
#   make selftest   reference vs hand-derived MAME values
#   make lint       RTL + fleet wrapper (against a scratch copy of the master package + the proposal) + tb_top
#   make build      Verilator model + C++ bench
#   make quick      directed + 2 M random clocks
#   make full       run_full.py: directed, random traffic, long timer runs
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/sega16b_chips/sega_315_5250
RTL    ?= $(abspath ../rtl/sega_315_5250.sv)
FLEET  ?= $(abspath ../rtl/sega_315_5250_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_5250.cpp)
REFH   := $(abspath ref_5250.h)
JOBS   ?= 16
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref selftest lint build quick full mutants
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) sega_315_5250_compare_timer_device $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

scratch/chip_pool_pkg.sv: pool_type_proposal.sv make_scratch_pkg.py $(MASTER)
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $@

lint: scratch/chip_pool_pkg.sv
	verilator --lint-only -Wall --top-module sega_315_5250 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module sega_315_5250_fleet $(abspath scratch/chip_pool_pkg.sv) $(FLEET) $(RTL)
	@echo "lint clean: sega_315_5250 + tb_top + sega_315_5250_fleet (scratch master package + proposal)"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top rand 2000000 1
	$(OUT)/obj/Vtb_top timer 2000000 1

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS) $(OUT)

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
