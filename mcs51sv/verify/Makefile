# mcs51sv lockstep rig (Verilator 4.204, g++ >= 11). Build output stays inside verify/build (not part of the chip).
#   make selftest   reference vs hand-derived MAME values (g++ only)
#   make lint       RTL + fleet wrapper + tb_top, verilator --lint-only -Wall
#   make build      Verilator model + C++ bench
#   make quick      directed + 256 opcodes x 2000 + 1 M random steps
#   make full       directed + 256 opcodes x 110000 + 120 M random steps, 16 processes
#   make mutants    run_mutants.py (>= 15 single-point bugs, every one must be caught)
OUT    ?= $(abspath build)
RTL    ?= $(abspath ../rtl/mcs51sv.sv)
FLEET  ?= $(abspath ../rtl/mcs51sv_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv     # read only
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_mcs51.cpp)
REFH   := $(abspath mcs51_ref.h)
JOBS   ?= 16
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all selftest lint build quick full mutants ref
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module mcs51sv $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module mcs51sv_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: mcs51sv + tb_top + mcs51sv_fleet (against the master package)"

build: $(OUT)/obj/Vtb_top

# the Verilator model is built as a library (its makefile forces -std=gnu++14); the bench is plain C++20
$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o $(OUT)/obj/verilated_dpi.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top ops 0 255 2000 1
	$(OUT)/obj/Vtb_top rand 1000000 1

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS)

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
