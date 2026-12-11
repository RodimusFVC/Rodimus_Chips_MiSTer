# ym2203sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time.
#   make selftest   reference vs hand-derived MAME / ymfm values
#   make tables     rewrite rtl/ym2203sv_tables.sv from ymfm's source; make tables-check = compare only
#   make lint       RTL + fleet wrapper (master chip_pool_pkg.sv) + tb_top; fwdref; q17_check; fmsv tables check
#   make build      Verilator model + C++ bench + reference objects
#   make quick      a short run of every stimulus mode
#   make full       run_full.py: every mode x clock ratios / jitter, coverage holes
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2203sv
RTLDIR ?= $(abspath ../rtl)
RTL    ?= $(RTLDIR)/ym2203sv.sv
# the shared FM engine (Rodimus_Chips_MiSTer/fmsv) + the OPN tables
FMSVD  ?= $(abspath ../../fmsv/rtl)
FMSVV  := $(abspath ../../fmsv/verify)
SUBS   := $(FMSVD)/fmsv_tables.sv $(FMSVD)/fmsv_rate.sv $(FMSVD)/fmsv_eg.sv $(FMSVD)/fmsv_op.sv $(FMSVD)/fmsv_fp.sv \
          $(RTLDIR)/ym2203sv_tables.sv
FLEET  := $(RTLDIR)/ym2203sv_fleet.sv
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ym2203.cpp)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top
REFCXX := g++ -std=c++20 -O2 -include $(abspath shim/opn_access.h) -I$(abspath shim) -I$(abspath mame/src/devices/sound) -I$(abspath mame/3rdparty)
REFSRC := $(abspath ref_api.cpp) $(abspath mame/src/devices/sound/ymopn.cpp) $(abspath mame/3rdparty/ymfm/src/ymfm_opn.cpp) \
          $(abspath mame/3rdparty/ymfm/src/ymfm_ssg.cpp) $(abspath mame/3rdparty/ymfm/src/ymfm_adpcm.cpp)
REFOUT ?= $(OUT)/ref
REFOBJ := $(REFOUT)/ref_api.o $(REFOUT)/ymopn.o $(REFOUT)/ymfm_opn.o $(REFOUT)/ymfm_ssg.o $(REFOUT)/ymfm_adpcm.o

.PHONY: all selftest tables tables-check lint build quick full mutants
all: selftest tables-check lint build quick

$(REFOUT)/%.o:
	@mkdir -p $(REFOUT)
	$(NICE) $(REFCXX) -c -o $@ $(filter %/$*.cpp,$(REFSRC))

refobj: $(REFOBJ)

selftest: $(REFOBJ) ref_selftest.cpp ref_api.h
	g++ -std=c++20 -O2 -Wall -o $(OUT)/ref_selftest ref_selftest.cpp $(REFOBJ)
	$(OUT)/ref_selftest

tables:
	python3 -B -I gen_tables.py $(abspath mame) $(RTLDIR)/ym2203sv_tables.sv
tables-check:
	python3 -B -I gen_tables.py $(abspath mame) $(RTLDIR)/ym2203sv_tables.sv --check

lint:
	verilator --lint-only -Wall --top-module ym2203sv $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module ym2203sv -GQLOG2=3 $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module ym2203sv_fleet $(MASTER) $(FLEET) $(RTL) $(SUBS)
	python3 -B -I /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py $(RTL) $(SUBS) $(FLEET)
	python3 -B -I ../../t48sv/verify/lint/q17_check.py $(RTL) $(SUBS) $(FLEET)
	python3 -B -I $(FMSVV)/gen_tables.py $(FMSVV)/mame $(FMSVD)/fmsv_tables.sv --check
	@echo "lint clean: ym2203sv (QLOG2 4 / 3) + tb_top + ym2203sv_fleet (master chip_pool_pkg.sv); fwdref; q17_check"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(SUBS) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(SUBS)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) ref_api.h $(REFOBJ)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o $(REFOBJ) -lpthread

quick: build
	for m in music chaos timers ssg edge; do $(NICE) $(OUT)/obj/Vtb_top $$m 20000 1 || exit 1; done

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
