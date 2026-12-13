# ym2608sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time. Adapted from ../../ym2203sv/verify/Makefile (ours).
#   make selftest   reference vs hand-derived MAME / ymfm values
#   make lint       RTL (QLOG2 4 / 3) + fleet wrapper (master chip_pool_pkg.sv + the proposal) + tb_top; fwdref; patkey;
#                   q17_check
#   make build      Verilator model + C++ bench + reference objects
#   make quick      a short run of every stimulus mode
#   make full       run_full.py: every mode x clock ratios / memory latencies, coverage holes
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2608sv/main
RTLDIR ?= $(abspath ../rtl)
RTL    ?= $(RTLDIR)/ym2608sv.sv
# the OPN / OPNA core (Rodimus_Chips_MiSTer/ym2203sv) and the shared FM engine (Rodimus_Chips_MiSTer/fmsv)
OPND   ?= $(abspath ../../ym2203sv/rtl)
FMSVD  ?= $(abspath ../../fmsv/rtl)
SUBS   := $(FMSVD)/fmsv_tables.sv $(FMSVD)/fmsv_rate.sv $(FMSVD)/fmsv_eg.sv $(FMSVD)/fmsv_op.sv $(FMSVD)/fmsv_fp.sv \
          $(OPND)/ym2203sv_tables.sv $(OPND)/ym2203sv.sv $(RTLDIR)/ym2608sv_adpcma.sv $(RTLDIR)/ym2608sv_adpcmb.sv
FLEET  := $(RTLDIR)/ym2608sv_fleet.sv
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
SCRPKG := $(OUT)/scratch/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ym2608.cpp)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
TOOLS  := /Work/Projects/RodimusCoresMaster_MiSTer/tools
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top
REFCXX := g++ -std=c++20 -O2 -include $(abspath shim/opn_access.h) -I$(abspath shim) -I$(abspath mame/src/devices/sound) -I$(abspath mame/3rdparty)
REFSRC := $(abspath ref_api.cpp) $(abspath mame/src/devices/sound/ymopn.cpp) $(abspath mame/3rdparty/ymfm/src/ymfm_opn.cpp) \
          $(abspath mame/3rdparty/ymfm/src/ymfm_ssg.cpp) $(abspath mame/3rdparty/ymfm/src/ymfm_adpcm.cpp)
REFOUT ?= $(OUT)/ref
REFOBJ := $(REFOUT)/ref_api.o $(REFOUT)/ymopn.o $(REFOUT)/ymfm_opn.o $(REFOUT)/ymfm_ssg.o $(REFOUT)/ymfm_adpcm.o

.PHONY: all selftest lint build quick full mutants refobj
all: selftest lint build quick

$(REFOUT)/%.o: $(abspath ref_api.h) $(abspath shim/emu.h) $(abspath shim/dirom.h)
	@mkdir -p $(REFOUT)
	$(NICE) $(REFCXX) -c -o $@ $(filter %/$*.cpp,$(REFSRC))

$(REFOUT)/ref_api.o: $(abspath ref_api.cpp)

refobj: $(REFOBJ)

selftest: $(REFOBJ) ref_selftest.cpp ref_api.h
	g++ -std=c++20 -O2 -Wall -o $(OUT)/ref_selftest ref_selftest.cpp $(REFOBJ)
	$(OUT)/ref_selftest

lint:
	@mkdir -p $(OUT)/scratch
	cat $(MASTER) > $(SCRPKG).tmp
	python3 -B -I add_proposal.py $(SCRPKG).tmp pool_type_proposal.sv $(SCRPKG)
	verilator --lint-only -Wall --top-module ym2608sv $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module ym2608sv -GQLOG2=3 $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL) $(SUBS)
	verilator --lint-only -Wall --top-module ym2608sv_fleet $(SCRPKG) $(FLEET) $(RTL) $(SUBS)
	python3 -B -I $(TOOLS)/fwdref.py $(RTL) $(RTLDIR)/ym2608sv_adpcma.sv $(RTLDIR)/ym2608sv_adpcmb.sv $(FLEET) $(OPND)/ym2203sv.sv
	python3 -B -I $(TOOLS)/patkey.py $(RTL) $(RTLDIR)/ym2608sv_adpcma.sv $(RTLDIR)/ym2608sv_adpcmb.sv $(FLEET) $(OPND)/ym2203sv.sv
	python3 -B -I ../../t48sv/verify/lint/q17_check.py $(RTL) $(RTLDIR)/ym2608sv_adpcma.sv $(RTLDIR)/ym2608sv_adpcmb.sv $(FLEET) $(OPND)/ym2203sv.sv
	@echo "lint clean: ym2608sv (QLOG2 4 / 3) + tb_top + ym2608sv_fleet (master chip_pool_pkg.sv + proposal); fwdref; patkey; q17_check"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(SUBS) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(SUBS)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) ref_api.h $(REFOBJ)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o $(REFOBJ) -lpthread

quick: build
	for m in music chaos timers ssg rhythm adpcmb lfo edge; do $(NICE) $(OUT)/obj/Vtb_top $$m 20000 1 || exit 1; done

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
