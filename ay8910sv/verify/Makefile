# ay8910sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes to $(OUT), outside the chip folder.
#   make ref        regenerate ay8910_ref.h from verify/mame (gen_ref.py)
#   make tables     regenerate the RTL default tables and the bench top (gen_tables.py rtl / tb)
#   make selftest   reference vs hand-derived MAME values
#   make lint       RTL (every bench configuration) + fleet wrapper, verilator --lint-only -Wall
#   make build      Verilator model + C++ bench
#   make quick      directed suite + 2 M random steps
#   make full       directed suite + >= 100 M random steps over $(JOBS) processes (run_full.py)
#   make mutants    run_mutants.py (single-point RTL bugs, every one must be caught)
OUT    ?= /Work/Projects/verilator_local_files/ay8910sv
RTL    ?= $(abspath ../rtl/ay8910sv.sv)
FLEET  ?= $(abspath ../rtl/ay8910sv_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv     # read only
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ay.cpp)
HDRS   := $(abspath ay8910_ref.h) $(abspath ay_bench.h) $(abspath tb_cfg.h)
JOBS   ?= 20
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --top-module tb_top
CXXREF := -std=c++20 -O2 -Wall -Wno-sign-compare -Wno-unused-parameter -Wno-unused-function

.PHONY: all ref tables selftest lint build quick full mutants
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(abspath ay8910_ref.h)

tables:
	python3 -B -I gen_tables.py rtl
	python3 -B -I gen_tables.py tb

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(HDRS)
	@mkdir -p $(OUT)
	g++ $(CXXREF) -I$(abspath .) -o $@ ref_selftest.cpp

scratch/chip_pool_pkg.sv: pool_type_proposal.sv make_scratch_pkg.py $(MASTER)
	@mkdir -p scratch
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $@

lint: scratch/chip_pool_pkg.sv
	verilator --lint-only -Wall --top-module ay8910sv $(RTL)
	verilator --lint-only -Wall --top-module ay8910sv -GTYPE=4 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module ay8910sv_fleet $(abspath scratch/chip_pool_pkg.sv) $(FLEET) $(RTL)
	verilator --lint-only -Wall --top-module ay8910sv_fleet -GTYPE=4 $(abspath scratch/chip_pool_pkg.sv) $(FLEET) $(RTL)
	verilator --lint-only -Wall --top-module ay8910sv_fleet $(MASTER) $(FLEET) $(RTL)
	@! verilator --lint-only --top-module ay8910sv -GTYPE=4 "-GENV_TAB=1536'd1" $(RTL) >/dev/null 2>&1 || (echo "TYPE 4 + ENV_TAB was accepted"; exit 1)
	@! verilator --lint-only --top-module ay8910sv -GTYPE=4 "-GVOL_TAB=768'd1" $(RTL) >/dev/null 2>&1 || (echo "TYPE 4 + VOL_TAB was accepted"; exit 1)
	@echo "lint clean: ay8910sv (TYPE 0 / 4) + the 12 bench configurations + ay8910sv_fleet (TYPE 0 / 4, scratch package + proposal; the master package); TYPE 4 + VOL_TAB / ENV_TAB refused"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(HDRS)
	g++ $(CXXREF) -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top rand 2000000 1

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS) $(OUT)

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)

# information only (not part of the chip): side-by-side run with jotego's jt49_bus. The jt49 sources are copied into
# $(OUT) first (read only at their origin). jt49cmp = the fleet's copy (Konami82), jt49cmp_new = the newer upstream copy
# probed earlier (JT49_NEW).
JT49     ?= /Work/Projects/Arcade-Konami82_MiSTer/rtl/sound/jt49/hdl
JT49_NEW ?= /Work/Projects/verilator_local_files/jt49/probe/new
define jt49run
	@mkdir -p $(OUT)/$(1)_scratch $(OUT)/$(1)_obj
	cp $(2)/*.v $(OUT)/$(1)_scratch/
	verilator --cc --build -j 8 -O2 -Wno-fatal -Wno-lint -Wno-style --top-module tb_cmp -Mdir $(OUT)/$(1)_obj \
	    $(abspath jt49cmp/tb_cmp.sv) $(RTL) $(OUT)/$(1)_scratch/*.v
	$(MAKE) -s -C $(OUT)/$(1)_obj -f Vtb_cmp.mk verilated.o
	g++ -std=c++20 -O2 -w -I$(OUT)/$(1)_obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -faligned-new -o $(OUT)/$(1) \
	    $(abspath jt49cmp/cmp.cpp) $(OUT)/$(1)_obj/Vtb_cmp__ALL.a $(OUT)/$(1)_obj/verilated.o
	$(OUT)/$(1) | tee $(OUT)/$(1)_results.txt
endef
.PHONY: jt49cmp jt49cmp_new
jt49cmp:
	$(call jt49run,jt49cmp,$(JT49))
jt49cmp_new:
	$(call jt49run,jt49cmp_new,$(JT49_NEW))
