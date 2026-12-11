# namco_cus30 lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT).
#   make ref        regenerate ref_cus30.h from verify/mame (MAME's own code)
#   make lint       RTL + tb_top
#   make build      Verilator model + C++ bench
#   make quick      directed + 200 k random samples
#   make full       directed + 8 x 3 M random samples (seeds 1-8, 4 at a time)
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/namcos1_chips/namco_cus30
RTL    ?= $(abspath ../rtl/namco_cus30.sv)
PKG    ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_cus30.cpp)
REFH   := $(abspath ref_cus30.h)
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --top-module tb_top

.PHONY: all ref lint build quick full mutants
all: lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

lint:
	verilator --lint-only -Wall --top-module namco_cus30 $(PKG) $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(PKG) $(TOP) $(RTL)
	@echo "lint clean: namco_cus30 + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP) $(PKG)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(PKG) $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top rand 200000 1

full: build
	$(OUT)/obj/Vtb_top directed 1
	for s in 1 2 3 4 5 6 7 8; do echo $$s; done | xargs -P 4 -I{} sh -c 'nice -n 19 $(OUT)/obj/Vtb_top rand 3000000 {} > $(OUT)/full_{}.txt'; \
	  cat $(OUT)/full_*.txt; ! grep -L "^PASS" $(OUT)/full_*.txt | grep -q .

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
