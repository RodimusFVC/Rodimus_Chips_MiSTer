# rp5h01 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time.
#   make ref        regenerate ref_rp5h01.h from verify/mame (MAME's own code)
#   make selftest   reference vs hand-derived MAME values
#   make lint       RTL + tb_top + fleet wrapper (scratch copy of the master chip_pool_pkg.sv + the proposal)
#   make build      Verilator model + C++ bench
#   make quick      exhaustive state x pin sweep + 2 M random clocks
#   make full       run_full.py: exhaustive sweep + random traffic over 8 seeds
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/rp5h01
RTL    ?= $(abspath ../rtl/rp5h01.sv)
FLEET  ?= $(abspath ../rtl/rp5h01_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_rp5h01.cpp)
REFH   := $(abspath ref_rp5h01.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref selftest lint build quick full mutants
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)/pkg
	g++ -std=c++20 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	@mkdir -p $(OUT)/pkg
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $(OUT)/pkg/chip_pool_pkg.sv
	verilator --lint-only -Wall --top-module rp5h01 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module rp5h01_fleet $(OUT)/pkg/chip_pool_pkg.sv $(FLEET) $(RTL)
	@echo "lint clean: rp5h01 + tb_top + rp5h01_fleet (master chip_pool_pkg.sv + proposal)"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(NICE) $(OUT)/obj/Vtb_top exh
	$(NICE) $(OUT)/obj/Vtb_top rand 2000000 1

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(OUT)

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
