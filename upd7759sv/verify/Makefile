# upd7759sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes to /Work/Projects/verilator_local_files/upd7759sv.
#   make ref        regenerate upd7759_ref.h from verify/mame (gen_ref.py)
#   make selftest   reference vs hand-derived values (g++ only)
#   make lint       RTL (both variants) + fleet wrapper + tb_top: verilator --lint-only -Wall; fwdref; q17_check
#   make build      Verilator model + C++ bench
#   make quick      directed + 3 x 300 k random steps per channel
#   make full       run_full.py: directed x 3 + random runs, 16 processes
#   make mutants    run_mutants.py (every single-point bug must be caught)
OUT    ?= /Work/Projects/verilator_local_files/upd7759sv/build
RTL    ?= $(abspath ../rtl/upd7759sv.sv)
FLEET  ?= $(abspath ../rtl/upd7759sv_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
Q17    ?= /Work/Projects/Rodimus_Chips_MiSTer/t48sv/verify/lint/q17_check.py
SCRATCH = $(OUT)/scratch/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_upd7759.cpp)
REFH   := $(abspath upd7759_ref.h)
JOBS   ?= 16
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref selftest lint build quick full mutants
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -I$(abspath .) -o $@ ref_selftest.cpp

$(SCRATCH): pool_type_proposal.sv make_scratch_pkg.py
	@mkdir -p $(OUT)/scratch
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $@

lint: $(SCRATCH)
	verilator --lint-only -Wall --top-module upd7759sv $(RTL)
	verilator --lint-only -Wall --top-module upd7759sv -GUPD7756=1 $(RTL)
	verilator --lint-only -Wall --top-module upd7759sv -GSTART_DELAY=250 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module upd7759sv_fleet $(SCRATCH) $(FLEET) $(RTL)
	@out=$$(python3 -B -I $(FWDREF) $(RTL) $(FLEET)); if [ -n "$$out" ]; then echo "$$out"; exit 1; fi
	python3 -B -I $(Q17) $(RTL) $(FLEET)
	@echo "lint clean: upd7759sv (3 parameter sets) + tb_top + upd7759sv_fleet (scratch master package + proposal); fwdref silent"

build: $(OUT)/obj/Vtb_top

# the Verilator model is built as a library (its makefile forces -std=gnu++14); the bench is plain C++20
$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -Wno-unused-parameter -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o $(OUT)/obj/verilated_dpi.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top rand 300000 1
	$(OUT)/obj/Vtb_top rand 300000 2
	$(OUT)/obj/Vtb_top rand 300000 3

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS) $(OUT)

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
