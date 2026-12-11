# msm5232 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time. Three board configurations (RTL parameters from gen_tables.py):
#   a = 2 MHz, 1 uF x 8 (the RTL defaults: every Taito user, ladyfrog)
#   b = 6.144 MHz, 0.47 uF x 8 (Alpha Denshi ad_59mc07 at its top clock; NB 10, KW 42)
#   c = 2,000,003 Hz, 1 uF group 1 / 2.2 uF group 2 (clock not a multiple of 16: US 4095; different caps per voice)
#   make selftest   reference vs hand-derived MAME values
#   make tables     rewrite the RTL's GENERATED blocks from MAME's code; make tables-check = compare only
#   make lint       RTL (defaults + b + c parameters) + fleet wrapper (master chip_pool_pkg.sv) + tb_top
#   make build      the three Verilator models + C++ bench
#   make quick      a short run of every mode on configuration a
#   make full       run_full.py: every mode x configurations x clock ratios / jitter
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/msm5232
RTL    ?= $(abspath ../rtl/msm5232.sv)
FLEET  ?= $(abspath ../rtl/msm5232_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_msm5232.cpp)
REFH   := $(abspath ref_msm5232.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --top-module tb_top $(abspath tb.vlt)
GT     := python3 -B -I gen_tables.py $(abspath .) $(OUT)
CLK_a  := 2000000
CAP_a  := 1e-6 1e-6 1e-6 1e-6 1e-6 1e-6 1e-6 1e-6
CLK_b  := 6144000
CAP_b  := 0.47e-6 0.47e-6 0.47e-6 0.47e-6 0.47e-6 0.47e-6 0.47e-6 0.47e-6
CLK_c  := 2000003
CAP_c  := 1e-6 1e-6 1e-6 1e-6 2.2e-6 2.2e-6 2.2e-6 2.2e-6
comma  := ,
REFSRC := $(abspath mame/msm5232.cpp) $(abspath mame/msm5232.h) $(abspath shim/emu.h) $(REFH)

.PHONY: all selftest tables tables-check lint build quick full mutants
all: selftest tables-check lint build quick

tables:
	$(GT) write $(RTL)
tables-check:
	$(GT) check $(RTL)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFSRC)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -include shim/msm_access.h -Ishim -Imame -o $@ ref_selftest.cpp


lint:
	verilator --lint-only -Wall --top-module msm5232 $(RTL)
	verilator --lint-only -Wall --top-module msm5232 $(shell $(GT) vflags $(CLK_b) $(CAP_b)) $(RTL)
	verilator --lint-only -Wall --top-module msm5232 $(shell $(GT) vflags $(CLK_c) $(CAP_c)) -GQLOG2=4 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module msm5232_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: msm5232 (a / b / c parameters, QLOG2 3 / 4) + tb_top + msm5232_fleet (master chip_pool_pkg.sv)"

build: $(OUT)/obj_a/Vtb_top $(OUT)/obj_b/Vtb_top $(OUT)/obj_c/Vtb_top

$(OUT)/obj_%/Vtb_top__ALL.a: $(RTL) $(TOP) tb.vlt
	@mkdir -p $(OUT)/obj_$*
	$(NICE) verilator $(VFLAGS) $(if $(filter a,$*),,$(shell $(GT) vflags $(CLK_$*) $(CAP_$*))) -Mdir $(OUT)/obj_$* $(TOP) $(RTL)
	$(NICE) $(MAKE) -C $(OUT)/obj_$* -f Vtb_top.mk verilated.o

$(OUT)/obj_%/Vtb_top: $(OUT)/obj_%/Vtb_top__ALL.a $(TB) $(REFSRC)
	$(NICE) g++ -std=c++20 -O2 -DCLK_HZ=$(CLK_$*) '-DCAPS=$(subst $() ,$(comma),$(CAP_$*))' -include shim/msm_access.h -Ishim -Imame \
	    -I$(abspath .) -I$(OUT)/obj_$* -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj_$*/Vtb_top__ALL.a $(OUT)/obj_$*/verilated.o -lpthread

quick: $(OUT)/obj_a/Vtb_top
	for m in music chaos env edge; do $(NICE) $(OUT)/obj_a/Vtb_top $$m 20000 1 || exit 1; done

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)

mutants: $(OUT)/obj_a/Vtb_top
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
