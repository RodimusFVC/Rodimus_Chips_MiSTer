# ta7630 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time. Three configurations: CFG a = CH 4 / W 18 (fleet wrapper), b = CH 1 / W 16,
# c = CH 3 / W 19 (widest supported sample).
#   make ref        regenerate ref_ta7630.h from verify/mame (MAME's own code)
#   make tables     rewrite the RTL gain table from MAME's code; make tables-check = compare only
#   make selftest   reference vs hand-derived MAME values
#   make lint       RTL (several CH / W) + fleet wrapper (master chip_pool_pkg.sv) + tb_top
#   make build      the three Verilator models + C++ bench
#   make quick      2 M random clocks per configuration
#   make full       run_full.py: exhaustive (volume, input) pairs + random traffic, every configuration
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ta7630
RTL    ?= $(abspath ../rtl/ta7630.sv)
FLEET  ?= $(abspath ../rtl/ta7630_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ta7630.cpp)
REFH   := $(abspath ref_ta7630.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top
CH_a := 4
W_a  := 18
CH_b := 1
W_b  := 16
CH_c := 3
W_c  := 19

.PHONY: all ref tables tables-check selftest lint build quick full mutants
all: selftest tables-check lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

tables:
	python3 -B -I gen_tables.py $(abspath .) $(RTL) $(OUT)
tables-check:
	python3 -B -I gen_tables.py $(abspath .) $(RTL) $(OUT) --check

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -Wextra -o $@ ref_selftest.cpp


lint:
	verilator --lint-only -Wall --top-module ta7630 $(RTL)
	verilator --lint-only -Wall --top-module ta7630 -GCH=1 -GW=16 $(RTL)
	verilator --lint-only -Wall --top-module ta7630 -GCH=3 -GW=19 $(RTL)
	verilator --lint-only -Wall --top-module ta7630 -GCH=16 -GW=2 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module ta7630_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: ta7630 (CH/W 4/18, 1/16, 3/19, 16/2) + tb_top + ta7630_fleet (master chip_pool_pkg.sv)"

build: $(OUT)/obj_a/Vtb_top $(OUT)/obj_b/Vtb_top $(OUT)/obj_c/Vtb_top

$(OUT)/obj_%/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj_$*
	$(NICE) verilator $(VFLAGS) -GCH=$(CH_$*) -GW=$(W_$*) -Mdir $(OUT)/obj_$* $(TOP) $(RTL)
	$(NICE) $(MAKE) -C $(OUT)/obj_$* -f Vtb_top.mk verilated.o

$(OUT)/obj_%/Vtb_top: $(OUT)/obj_%/Vtb_top__ALL.a $(TB) $(REFH)
	$(NICE) g++ -std=c++20 -O2 -DCH=$(CH_$*) -DW=$(W_$*) -I$(abspath .) -I$(OUT)/obj_$* -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj_$*/Vtb_top__ALL.a $(OUT)/obj_$*/verilated.o -lpthread

quick: build
	for c in a b c; do $(NICE) $(OUT)/obj_$$c/Vtb_top rand 2000000 1 || exit 1; done

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
