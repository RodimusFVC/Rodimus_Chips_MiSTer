# namco_cus4xtmap lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT).
#   make lint       RTL + tb_top
#   make build      Verilator model + C++ bench
#   make quick      20 frames, ROM latency 6-60
#   make full       8 x 60 frames (seeds 1-8, latency 6-60 / 30-120 / 6-200), 4 at a time
#   make mutants    run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/namcos86_chips/namco_cus4xtmap
RTL    ?= $(abspath ../rtl/namco_cus4xtmap.sv)
PKG    ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_cus4x.cpp)
VROOT  ?= /usr/local/share/verilator
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all lint build quick full mutants
all: lint build quick

lint:
	verilator --lint-only -Wall --top-module namco_cus4xtmap $(PKG) $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(PKG) $(TOP) $(RTL)
	@echo "lint clean: namco_cus4xtmap + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP) $(PKG)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(PKG) $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top frames 20 1

full: build
	for s in 1 2 3 4 5 6 7 8; do lo=6; hi=60; [ $$s -gt 5 ] && { lo=30; hi=120; }; [ $$s -gt 7 ] && { lo=6; hi=200; }; \
	  echo "$$s $$lo $$hi"; done | xargs -P 4 -n 3 sh -c 'nice -n 19 $(OUT)/obj/Vtb_top frames 60 $$0 $$1 $$2 > $(OUT)/full_$$0.txt'; \
	  cat $(OUT)/full_*.txt; ! grep -L "^PASS" $(OUT)/full_*.txt | grep -q .

mutants: build
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
