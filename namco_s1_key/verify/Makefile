# namco_s1_key lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT).
#   make ref        regenerate ref_key.h from verify/mame (MAME's own code)
#   make lint       RTL + tb_top
#   make build      Verilator model + C++ bench
#   make quick      every game config x 20 k accesses
#   make full       every game config x 1 M accesses, 8 seeds in parallel
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/namcos1_chips/namco_s1_key
RTL    ?= $(abspath ../rtl/namco_s1_key.sv)
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_key.cpp)
REFH   := $(abspath ref_key.h)
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref lint build quick full mutants
all: lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

lint:
	verilator --lint-only -Wall --top-module namco_s1_key $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	@echo "lint clean: namco_s1_key + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top all 20000 1

full: build
	for s in 1 2 3 4 5 6 7 8; do nice -n 19 $(OUT)/obj/Vtb_top all 1000000 $$s > $(OUT)/full_$$s.txt & done; wait; \
	  cat $(OUT)/full_*.txt; ! grep -L "^PASS" $(OUT)/full_*.txt | grep -q .

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
