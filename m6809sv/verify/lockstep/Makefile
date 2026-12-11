# m6809sv lockstep bench (Verilator 4.204): RTL core vs MAME reference (../m6809_ref.h) + datasheet bus check.
#   make run SEED=1 N=100000 GAP=0 IRQ=0 HALT=0
OUT  ?= /Work/Projects/verilator_local_files/m6809sv/lockstep
RTL  := $(abspath ../../rtl/m6809sv_core.sv)
SEED ?= 1
N    ?= 100000
GAP  ?= 0
IRQ  ?= 0
HALT ?= 0
KON  ?= 0
EQ   ?= 0
ifeq ($(KON),1)
OUT  := $(OUT)_konami1
endif
ifeq ($(EQ),1)
OUT  := $(OUT)_eq
endif
.PHONY: build run clean
build: $(OUT)/Vtb_top
$(OUT)/Vtb_top: tb_top.sv tb_m6809.cpp $(RTL) ../m6809_ref.h
	@mkdir -p $(OUT)
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top -GKONAMI=$(KON) -GEXTEQ=$(EQ) -Mdir $(OUT) \
	  -CFLAGS "-std=c++20 -O2 -I$(abspath ..)" tb_top.sv $(RTL) $(abspath tb_m6809.cpp) -o Vtb_top >$(OUT).log 2>&1 \
	  || (tail -30 $(OUT).log; false)
run: build
	$(OUT)/Vtb_top $(SEED) $(N) $(GAP) $(IRQ) $(HALT)
clean:
	rm -rf $(OUT)
