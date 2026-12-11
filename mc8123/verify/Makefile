# mc8123 lockstep rig (Verilator 4.204, g++).  Build output outside the chip folder (scratch; OUT= moves it).
#   make gencheck   RTL blocks = fresh translation of verify/mame/mc8123.cpp; mc8123_ref.h = MAME's text
#   make selftest   reference vs hand-derived values (g++ only)
#   make lint       RTL (STAGES 1 and 2), tb_top, fleet wrapper vs the scratch master package; fwdref.py
#   make quick      both latencies: decode + keyaddr + passthru + hold + 1-key partial sweep + bus traffic
#   make full       both latencies: every job, every key (run_full.py, parallel)
#   make z80        t80sv runs a program from an encrypted ROM through the chip (both latencies, 3 hookups)
#   make z80margin  smallest Z80 clock-enable period per hookup and latency
#   make mutants    run_mutants.py (every single-point bug must be caught)
#   make ref        regenerate mc8123_ref.h;  make rtl  regenerate the RTL blocks
OUT    ?= /Work/Projects/verilator_local_files/mc8123
RTL    ?= $(abspath ../rtl/mc8123.sv)
FLEET  ?= $(abspath ../rtl/mc8123_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
T80SV  ?= /Work/Projects/Rodimus_Chips_MiSTer/t80sv/rtl/t80sv_all.sv     # read only (z80 job)
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_mc8123.cpp)
REFH   := $(abspath mc8123_ref.h)
STAGES ?= 1
JOBS   ?= 20
VFLAGS  = --cc --exe --build -j 8 -O3 -Wall -Wno-fatal --top-module tb_top -GSTAGES=$(STAGES) \
          -CFLAGS "-std=c++17 -O2 -DLAT=$(STAGES) -I$(abspath .)"

.PHONY: all gencheck selftest lint build build1 build2 quick full mutants ref rtl z80 z80build z80margin
all: gencheck selftest lint quick

ref:
	python3 -B -I gen_mc8123.py --write-ref
rtl:
	python3 -B -I gen_mc8123.py --write

gencheck:
	python3 -B -I gen_mc8123.py --check
	python3 -B -I gen_mc8123.py --check-ref

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

$(OUT)/scratch/chip_pool_pkg.sv: pool_type_proposal.sv make_scratch_pkg.py $(MASTER)
	@mkdir -p $(OUT)/scratch
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $@

lint: $(OUT)/scratch/chip_pool_pkg.sv
	verilator --lint-only -Wall --top-module mc8123 $(RTL)
	verilator --lint-only -Wall -GSTAGES=2 --top-module mc8123 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module mc8123_fleet $(OUT)/scratch/chip_pool_pkg.sv $(FLEET) $(RTL)
	verilator --lint-only -Wall -GSTAGES=2 --top-module mc8123_fleet $(OUT)/scratch/chip_pool_pkg.sv $(FLEET) $(RTL)
	@out=$$(python3 -B -I $(FWDREF) $(RTL) $(FLEET)); if [ -n "$$out" ]; then echo "$$out"; exit 1; fi
	@echo "lint clean: mc8123 (STAGES 1, 2), tb_top, mc8123_fleet (scratch master package + proposal); fwdref.py silent"

build: $(OUT)/s$(STAGES)/obj/Vtb_top
build1:
	$(MAKE) -s build STAGES=1
build2:
	$(MAKE) -s build STAGES=2

$(OUT)/s$(STAGES)/obj/Vtb_top: $(RTL) $(TOP) $(TB) $(REFH) keys.h
	@mkdir -p $(OUT)/s$(STAGES)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/s$(STAGES)/obj $(TOP) $(RTL) $(TB) > $(OUT)/s$(STAGES)/build.log 2>&1 || (tail -30 $(OUT)/s$(STAGES)/build.log; exit 1)

quick: build1 build2
	$(OUT)/s1/obj/Vtb_top quick
	$(OUT)/s2/obj/Vtb_top quick

full: build1 build2
	python3 -B -I run_full.py $(OUT) $(JOBS)

mutants:
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)/mut

z80build: $(OUT)/z$(STAGES)/obj/Vtb_z80

$(OUT)/z$(STAGES)/obj/Vtb_z80: $(RTL) tb_z80.sv tb_z80.cpp $(REFH) keys.h $(T80SV)
	@mkdir -p $(OUT)/z$(STAGES)/obj
	verilator --cc --exe --build -j 8 -O3 -Wno-fatal -Wno-lint -Wno-style --top-module tb_z80 -GSTAGES=$(STAGES) \
	  -CFLAGS "-std=c++17 -O2 -DLAT=$(STAGES) -I$(abspath .)" -Mdir $(OUT)/z$(STAGES)/obj \
	  $(abspath tb_z80.sv) $(RTL) $(T80SV) $(abspath tb_z80.cpp) > $(OUT)/z$(STAGES)/build.log 2>&1 || (tail -30 $(OUT)/z$(STAGES)/build.log; exit 1)

z80:
	$(MAKE) -s z80build STAGES=1
	$(MAKE) -s z80build STAGES=2
	$(OUT)/z1/obj/Vtb_z80 3000000 7 8 9 2
	$(OUT)/z2/obj/Vtb_z80 3000000 7 8 9 2

# CPU clock-enable margin: the smallest Z80 clock-enable period each hookup survives (key 7)
z80margin:
	$(MAKE) -s z80build STAGES=1
	$(MAKE) -s z80build STAGES=2
	python3 -B -I z80_margin.py $(OUT)
