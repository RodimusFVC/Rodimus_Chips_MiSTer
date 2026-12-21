# ym3526sv lockstep rig (Verilator 4.204, g++ >= 11). Build output goes to /Work/Projects/verilator_local_files/ym3526sv.
# Adapted from ym2413sv/verify/Makefile (ours). One Verilator model + bench per configuration: obj0 = TYPE 0 vs YM3526,
# obj1 = TYPE 1 vs YM3812, obj2 = TYPE 2 with opl2 = 0 vs YM3526, obj3 = TYPE 2 with opl2 = 1 vs YM3812; controls
# (must fail): obj4 = TYPE 2 with opl2 = 1 vs YM3526, obj5 = TYPE 2 with opl2 = 0 vs YM3812. obj6 = TYPE 3 vs Y8950
# (2026-12-13); controls (must fail): obj7 = TYPE 3 vs Y8950 read through MAME's own data-port map (TB_MAMEMAP), obj8 =
# TYPE 3 vs YM3526 (stimulus + reference), obj9 = TYPE 3 vs Y8950 with MAME's timer-only /IRQ (TB_MAMEIRQ).
#   make tables     rewrite the RTL's generated tables from verify/mame (gen_tables.py); `make lint` checks them
#   make selftest   reference vs hand-derived values (g++ only)
#   make lint       RTL (both TYPEs, 2 queue depths) + tb_top + fleet wrapper (against the master chip_pool_pkg.sv):
#                   verilator --lint-only -Wall; fwdref; q17_check; generated tables (ours + fmsv) == MAME's source
#   make build      Verilator models + C++ benches + reference objects
#   make quick      directed + 3 short random runs per configuration 0-3 (quick6: configuration 6)
#   make full       run_full.py: directed + random runs per configuration 0-3, $(JOBS) processes (full6: 6)
#   make controls   obj4 / obj5 (TYPE 2 with the wrong opl2): each must report a mismatch (controls6: obj7 / obj8)
#   make mutants    run_mutants.py (every single-point bug must be caught), $(JOBS) processes
OUT    ?= /Work/Projects/verilator_local_files/ym3526sv/build
RTL    ?= $(abspath ../rtl/ym3526sv.sv)
FMSVD  := $(abspath ../../fmsv/rtl)
FMSVV  := $(abspath ../../fmsv/verify)
# the shared FM engine (Rodimus_Chips_MiSTer/fmsv) first, then the OPL file
RTLS   := $(FMSVD)/fmsv_tables.sv $(FMSVD)/fmsv_rate.sv $(FMSVD)/fmsv_eg.sv $(FMSVD)/fmsv_op.sv $(FMSVD)/fmsv_fp.sv $(RTL)
FLEET  ?= $(abspath ../rtl/ym3526sv_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
SCRATCH = $(OUT)/scratch/chip_pool_pkg.sv
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
Q17    ?= /Work/Projects/Rodimus_Chips_MiSTer/t48sv/verify/lint/q17_check.py
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_ym3526.cpp)
JOBS   ?= 2
NICE   ?= nice -n 19
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top
# per configuration: RTL TYPE, reference / stimulus chip, extra bench flags
VT_0 := 0
VT_1 := 1
VT_2 := 2
VT_3 := 2
VT_4 := 2
VT_5 := 2
VT_6 := 3
VT_7 := 3
VT_8 := 3
VT_9 := 3
CHIP_0 := 0
CHIP_1 := 1
CHIP_2 := 0
CHIP_3 := 1
CHIP_4 := 0
CHIP_5 := 1
CHIP_6 := 2
CHIP_7 := 2
CHIP_8 := 0
CHIP_9 := 2
XF_4 := -DTB_SEL=1
XF_5 := -DTB_SEL=0
XF_7 := -DTB_MAMEMAP=1
XF_9 := -DTB_MAMEIRQ=1

# the reference: MAME's files compiled unmodified, every TU with the same forced include
MAMED  := $(abspath mame)
REFCXX := $(NICE) g++ -std=c++20 -O2 -include $(abspath shim/opl_access.h) -I$(abspath shim) -I$(MAMED)/src/devices/sound -I$(MAMED)/3rdparty
REFSRC := $(MAMED)/src/devices/sound/ymopl.cpp $(MAMED)/3rdparty/ymfm/src/ymfm_opl.cpp $(MAMED)/3rdparty/ymfm/src/ymfm_adpcm.cpp \
          $(MAMED)/3rdparty/ymfm/src/ymfm_pcm.cpp $(abspath ref_api.cpp)
REFDEP := $(wildcard $(MAMED)/src/devices/sound/*.h $(MAMED)/3rdparty/ymfm/src/*.h $(MAMED)/3rdparty/ymfm/src/*.ipp shim/*.h) ref_api.h
REFOBJ := $(addprefix $(OUT)/ref/,$(notdir $(REFSRC:.cpp=.o)))

.PHONY: all tables selftest lint build build6 quick quick6 full full6 controls controls6 mutants y8950probe
all: selftest lint build quick

tables:
	python3 -B -I gen_tables.py $(MAMED) $(RTL)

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
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=0 $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=1 $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=2 $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=3 $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=3 -GQLOG2=3 $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv -GTYPE=0 -GQLOG2=3 $(RTLS)
	verilator --lint-only -Wall --top-module tb_top -GTYPE=1 $(TOP) $(RTLS)
	verilator --lint-only -Wall --top-module tb_top -GTYPE=2 $(TOP) $(RTLS)
	verilator --lint-only -Wall --top-module tb_top -GTYPE=3 $(TOP) $(RTLS)
	@mkdir -p $(OUT)/scratch
	python3 -B -I make_scratch_pkg.py $(MASTER) pool_type_proposal.sv $(SCRATCH)
	cmp $(SCRATCH) $(MASTER)
	verilator --lint-only -Wall --top-module ym3526sv_fleet -GTYPE=0 $(MASTER) $(FLEET) $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv_fleet -GTYPE=1 $(MASTER) $(FLEET) $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv_fleet -GTYPE=2 $(MASTER) $(FLEET) $(RTLS)
	verilator --lint-only -Wall --top-module ym3526sv_fleet -GTYPE=3 $(MASTER) $(FLEET) $(RTLS)
	@out=$$(python3 -B -I $(FWDREF) $(RTLS) $(FLEET)); if [ -n "$$out" ]; then echo "$$out"; exit 1; fi
	python3 -B -I $(Q17) $(RTLS) $(FLEET)
	python3 -B -I gen_tables.py $(MAMED) $(RTL) --check
	python3 -B -I $(FMSVV)/gen_tables.py $(FMSVV)/mame $(FMSVD)/fmsv_tables.sv --check
	@echo "lint clean: ym3526sv (TYPE 0 / 1 / 2 / 3, 2 queue depths) + tb_top + ym3526sv_fleet (the master chip_pool_pkg.sv; pool_type_proposal.sv == its ym3526 block); fwdref silent"

build: $(OUT)/obj0/Vtb_top $(OUT)/obj1/Vtb_top $(OUT)/obj2/Vtb_top $(OUT)/obj3/Vtb_top
build6: $(OUT)/obj6/Vtb_top

# the Verilator models are built as libraries (their makefile forces -std=gnu++14); the benches are plain C++20
$(OUT)/obj%/Vtb_top__ALL.a: $(RTLS) $(TOP)
	@mkdir -p $(OUT)/obj$*
	$(NICE) verilator $(VFLAGS) -GTYPE=$(VT_$*) -Mdir $(OUT)/obj$* $(TOP) $(RTLS)
	$(NICE) $(MAKE) -C $(OUT)/obj$* -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUT)/obj%/Vtb_top: $(OUT)/obj%/Vtb_top__ALL.a $(TB) ref_api.h $(REFOBJ)
	$(NICE) g++ -std=c++20 -O2 -DTB_TYPE=$(VT_$*) -DTB_CHIP=$(CHIP_$*) $(XF_$*) -I$(abspath .) -I$(OUT)/obj$* -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 \
	    -DVM_TRACE=0 -faligned-new -Wno-attributes -Wno-unused-parameter -o $@ $(TB) $(OUT)/obj$*/Vtb_top__ALL.a $(OUT)/obj$*/verilated.o \
	    $(OUT)/obj$*/verilated_dpi.o $(REFOBJ) -lpthread

quick: build
	for t in 0 1 2 3; do \
	  $(OUT)/obj$$t/Vtb_top directed 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	  $(OUT)/obj$$t/Vtb_top rand 200000 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	  $(OUT)/obj$$t/Vtb_top rand 200000 2 2 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	  $(OUT)/obj$$t/Vtb_top rand 200000 3 10 5 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 || exit 1; done

full: build
	$(NICE) python3 -B -I run_full.py $(OUT) $(JOBS)

quick6: build6
	$(OUT)/obj6/Vtb_top directed 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	$(OUT)/obj6/Vtb_top rand 200000 1 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	$(OUT)/obj6/Vtb_top rand 200000 2 2 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3 && \
	$(OUT)/obj6/Vtb_top rand 200000 3 10 5 | grep -E "^(RESULT|MISMATCH|BENCH)" | head -3

# the Y8950 campaign: run_full.py writes full_results.txt; kept as full_results.y8950.txt
full6: build6
	$(NICE) python3 -B -I run_full.py $(OUT) $(JOBS) 1.0 6; rc=$$?; cp $(OUT)/full_results.txt $(OUT)/full_results.y8950.txt; exit $$rc

# obj7 (the bench reads ADPCM data at 09 as MAME does, the chip at 0F), obj8 (TYPE 3 against the YM3526) and obj9 (the
# bench expects MAME's timer-only /IRQ) must each be caught in every run (exit 1, stopped at the first mismatch)
controls6: $(OUT)/obj7/Vtb_top $(OUT)/obj8/Vtb_top $(OUT)/obj9/Vtb_top
	@for t in 7 8 9; do for a in "directed 1" "rand 200000 1" "rand 200000 2 2" "rand 200000 3 10 5" "rand 200000 4"; do \
	  if YM_STOP1=1 $(NICE) $(OUT)/obj$$t/Vtb_top $$a > $(OUT)/control$$t.txt 2>&1; then echo "CONTROL obj$$t $$a: NOT CAUGHT"; exit 1; \
	  else echo "CONTROL obj$$t $$a: caught: $$(grep -m1 -E '^(MISMATCH|BENCH)' $(OUT)/control$$t.txt)"; fi; done; done; \
	  echo "controls6: every run caught"

# the wrong opl2 on TYPE 2 must be caught (exit 1 = expected; each run stops at its first mismatch). A YM3812 with
# register 01 bit 5 never set sounds exactly as a YM3526, so a run that passes is accepted only if it never set it
# (COV opl2 wse_on_writes=0: n/a); each configuration must be caught at least once.
controls: $(OUT)/obj4/Vtb_top $(OUT)/obj5/Vtb_top
	@for t in 4 5; do n=0; for a in "directed 1" "rand 200000 1" "rand 200000 2 2" "rand 200000 3 10 5" "rand 200000 4"; do \
	  if YM_STOP1=1 $(NICE) $(OUT)/obj$$t/Vtb_top $$a > $(OUT)/control$$t.txt 2>&1; then \
	    if grep -q '^COV opl2 .* wse_on_writes=0 ' $(OUT)/control$$t.txt; then echo "CONTROL obj$$t $$a: n/a (register 01 bit 5 never set)"; \
	    else echo "CONTROL obj$$t $$a: NOT CAUGHT"; exit 1; fi; \
	  else n=$$((n + 1)); echo "CONTROL obj$$t $$a: caught: $$(grep -m1 -E '^(MISMATCH|BENCH)' $(OUT)/control$$t.txt)"; fi; done; \
	  if [ $$n -eq 0 ]; then echo "CONTROL obj$$t: never caught"; exit 1; fi; done; echo "controls: every run that sets WSE caught"

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT) $(JOBS)

# evidence for the Y8950 STOP item (STATUS.md): MAME's data-port reads of ADPCM memory
y8950probe: $(REFOBJ)
	$(NICE) g++ -std=c++20 -O1 -o $(OUT)/y8950_read_probe y8950_read_probe.cpp $(REFOBJ)
	$(OUT)/y8950_read_probe
