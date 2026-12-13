# z80pio lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT). Heavy steps run
# under nice 19, one at a time. The daisy-chain runs use the CTC too (../../z80ctc/rtl/z80ctc.sv).
#   make ref        regenerate ref_z80.h from verify/mame (MAME's own z80daisy + z80ctc + z80pio code)
#   make lint       RTL + tb_top
#   make build      Verilator model + C++ bench
#   make quick      ab / mame / daisyA / daisyB, 2 M clocks each
#   make full       run_full.py: every mode, seeds 1-5, 20 M clocks each
#   make mutants    run_mutants.py: single-point RTL bugs (PIO and the CTC's daisy pins), each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/z80pio
RTL    ?= $(abspath ../rtl/z80pio.sv)
CTC    ?= $(abspath ../../z80ctc/rtl/z80ctc.sv)
OLDSRC := $(abspath ab/z80pio_2026-10-29.sv.orig)
OLD    := $(OUT)/z80pio_old.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_z80pio.cpp)
REFH   := $(abspath ref_z80.h)
VROOT  ?= /usr/local/share/verilator
NICE   := nice -n 19
VFLAGS := --cc --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref lint build quick full mutants
all: lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH) z80ctc z80pio

$(OLD): $(OLDSRC)
	@mkdir -p $(OUT)
	sed 's/^module z80pio #(/module z80pio_old #(/' $(OLDSRC) > $@
	@test "$$(grep -c '^module z80pio_old #(' $@)" = 1

lint: $(OLD)
	verilator --lint-only -Wall --top-module z80pio $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL) $(OLD) $(CTC)
	@echo "lint clean: z80pio + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(OLD) $(CTC) $(TOP)
	@mkdir -p $(OUT)/obj
	$(NICE) verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(OLD) $(CTC)
	$(NICE) $(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	$(NICE) g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(NICE) $(OUT)/obj/Vtb_top ab 2000000 1
	$(NICE) $(OUT)/obj/Vtb_top mame 2000000 1
	$(NICE) $(OUT)/obj/Vtb_top daisyA 2000000 1
	$(NICE) $(OUT)/obj/Vtb_top daisyB 2000000 1

full: build
	$(NICE) python3 -B -I run_full.py $(OUT)/obj/Vtb_top

mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(abspath ../../z80ctc) $(OUT)
