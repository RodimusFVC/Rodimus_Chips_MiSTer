# pic8259sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time.
#   make ref        regenerate ref_pic8259.h from verify/mame (MAME's own code)
#   make lint       RTL + fleet wrapper (master chip_pool_pkg.sv) + tb_top
#   make build      Verilator model + C++ bench
#   make quick      2 M random clocks
#   make full       run_full.py: several seeds, long runs
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/pic8259sv
RTL    ?= $(abspath ../rtl/pic8259sv.sv)
FLEET  ?= $(abspath ../rtl/pic8259sv_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_pic8259.cpp)
REFH   := $(abspath ref_pic8259.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref lint build quick full mutants
all: lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

lint:
	verilator --lint-only -Wall --top-module pic8259sv $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module pic8259sv_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: pic8259sv + tb_top + pic8259sv_fleet (master chip_pool_pkg.sv)"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(NICE) $(OUT)/obj/Vtb_top rand 2000000 1

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)/obj/Vtb_top

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
