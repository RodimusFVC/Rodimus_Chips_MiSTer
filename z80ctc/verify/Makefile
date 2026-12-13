# z80ctc lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time.
#   make ref        regenerate ref_z80ctc.h from verify/mame (MAME's own z80daisy + z80ctc code)
#   make lint       RTL + tb_top
#   make build      Verilator model + C++ bench
#   make quick      ab 2 M (old vs new, iei 1, no inta / reti) + mame 2 M (new vs MAME, daisy of one)
#   make full       run_full.py: ab / mame, 5 seeds x 20 M; mameold (2026-10-31 version vs MAME) must FAIL
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/z80ctc
RTL    ?= $(abspath ../rtl/z80ctc.sv)
OLDSRC := $(abspath ab/z80ctc_2026-10-31.sv.orig)
OLD    := $(OUT)/z80ctc_old.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_z80ctc.cpp)
REFH   := $(abspath ref_z80ctc.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref lint build quick full mutants
all: lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH) z80ctc

$(OLD): $(OLDSRC)
	@mkdir -p $(OUT)
	sed 's/^module z80ctc (/module z80ctc_old (/' $(OLDSRC) > $@
	@test "$$(grep -c '^module z80ctc_old (' $@)" = 1

lint: $(OLD)
	verilator --lint-only -Wall --top-module z80ctc $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL) $(OLD)
	@echo "lint clean: z80ctc + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(OLD) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(OLD)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(NICE) $(OUT)/obj/Vtb_top ab 2000000 1
	$(NICE) $(OUT)/obj/Vtb_top mame 2000000 1

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)/obj/Vtb_top

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
