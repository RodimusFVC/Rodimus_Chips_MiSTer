# ym2151sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes to /Work/Projects/verilator_local_files/ym2151sv.
# Adapted from ym3526sv/verify/Makefile (ours).
#   make tables     rewrite the RTL's generated tables from verify/mame (gen_tables.py); `make lint` checks them
#   make selftest   reference vs hand-derived values (g++ only)
#   make lint       RTL (2 queue depths) + tb_top + fleet wrapper (against the master chip_pool_pkg.sv):
#                   verilator --lint-only -Wall; fwdref; q17_check; generated tables (ours + fmsv) == MAME's source
#   make build      Verilator model + C++ bench + reference objects
#   make quick      directed + 3 short random runs
#   make full       run_full.py: directed + random runs, $(JOBS) processes
#   make mutants    run_mutants.py (every single-point bug must be caught), $(JOBS) processes
OUT    ?= /Work/Projects/verilator_local_files/ym2151sv/build
RTLD   := $(abspath ../rtl)
FMSVD  := $(abspath ../../fmsv/rtl)
FMSVV  := $(abspath ../../fmsv/verify)
# the shared FM engine (Rodimus_Chips_MiSTer/fmsv) first, then the OPM files
RTLS   := $(FMSVD)/fmsv_tables.sv $(FMSVD)/fmsv_rate.sv $(FMSVD)/fmsv_eg.sv $(FMSVD)/fmsv_op.sv $(FMSVD)/fmsv_fp.sv \
          $(RTLD)/ym2151sv_tables.sv $(RTLD)/ym2151sv_lfo.sv $(RTLD)/ym2151sv_pg.sv $(RTLD)/ym2151sv.sv
FLEET  ?= $(RTLD)/ym2151sv_fleet.sv
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
Q17    ?= /Work/Projects/Rodimus_Chips_MiSTer/t48sv/verify/lint/q17_check.py
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ym2151.cpp)
JOBS   ?= 2
NICE   ?= nice -n 19
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

# the reference: MAME's files compiled unmodified, every TU with the same forced include
MAMED  := $(abspath mame)
REFCXX := $(NICE) g++ -std=c++20 -O2 -include $(abspath shim/opm_access.h) -I$(abspath shim) -I$(MAMED)/src/devices/sound -I$(MAMED)/3rdparty
REFSRC := $(MAMED)/src/devices/sound/ymopm.cpp $(MAMED)/3rdparty/ymfm/src/ymfm_opm.cpp $(abspath ref_api.cpp)
REFDEP := $(wildcard $(MAMED)/src/devices/sound/*.h $(MAMED)/3rdparty/ymfm/src/*.h $(MAMED)/3rdparty/ymfm/src/*.ipp shim/*.h) ref_api.h
REFOBJ := $(addprefix $(OUT)/ref/,$(notdir $(REFSRC:.cpp=.o)))

.PHONY: all tables selftest lint build quick full mutants
all: selftest lint build quick

tables:
	python3 -B -I gen_tables.py $(MAMED) $(RTLD)/ym2151sv_tables.sv

$(OUT)/ref/%.o: $(MAMED)/src/devices/sound/%.cpp $(REFDEP)
	@mkdir -p $(OUT)/ref
	$(REFCXX) -c $< -o $@
$(OUT)/ref/%.o: $(MAMED)/3rdparty/ymfm/src/%.cpp $(REFDEP)
	@mkdir -p $(OUT)/ref
	$(REFCXX) -c $< -o $@
$(OUT)/ref/ref_api.o: ref_api.cpp $(REFDEP)
	@mkdir -p $(OUT)/ref
	$(REFCXX) -c $< -o $@

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp ref_api.h $(REFOBJ)
	$(NICE) g++ -std=c++20 -O2 -Wall -Wextra -o $@ ref_selftest.cpp $(REFOBJ)

lint:
	verilator --lint-only -Wall --top-module ym2151sv $(RTLS)
	verilator --lint-only -Wall --top-module ym2151sv -GQLOG2=3 $(RTLS)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTLS)
	verilator --lint-only -Wall --top-module ym2151sv_fleet $(MASTER) $(FLEET) $(RTLS)
	@out=$$(python3 -B -I $(FWDREF) $(RTLS) $(FLEET)); if [ -n "$$out" ]; then echo "$$out"; exit 1; fi
	python3 -B -I $(Q17) $(RTLS) $(FLEET)
	python3 -B -I gen_tables.py $(MAMED) $(RTLD)/ym2151sv_tables.sv --check
	python3 -B -I $(FMSVV)/gen_tables.py $(FMSVV)/mame $(FMSVD)/fmsv_tables.sv --check
	@echo "lint clean: ym2151sv (2 queue depths) + tb_top + ym2151sv_fleet (master chip_pool_pkg.sv); fwdref silent"

build: $(OUT)/obj/Vtb_top

# the Verilator model is built as a library (its makefile forces -std=gnu++14); the bench is plain C++20
$(OUT)/obj/Vtb_top__ALL.a: $(RTLS) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTLS)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) ref_api.h $(REFOBJ)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 \
	    -DVM_TRACE=0 -faligned-new -Wno-attributes -Wno-unused-parameter -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o \
	    $(OUT)/obj/verilated_dpi.o $(REFOBJ) -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3
	$(OUT)/obj/Vtb_top rand 100000 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3
	$(OUT)/obj/Vtb_top rand 100000 2 4 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3
	$(OUT)/obj/Vtb_top rand 100000 3 12 5 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3

full: build
	$(NICE) python3 -B -I run_full.py $(OUT) $(JOBS)

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT) $(JOBS)
