# adc0808 lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/adc0808
RTL   ?= $(abspath ../rtl/adc0808.sv)
TOP   := $(abspath tb_top.sv)
TB    := $(abspath tb_adc.cpp)
REFH  := $(abspath adc_ref.h)
DIVS  := 1 2 3 48
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal --top-module tb_top \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all selftest lint build run
all: selftest lint build run

# reference vs hand-derived MAME timings (g++ only)
selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	@for d in $(DIVS); do verilator --lint-only -Wall --top-module adc0808 -GDIV=$$d $(RTL) || exit 1; done
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	@echo "lint clean: $(words $(DIVS)) DIV values + tb_top"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top: $(RTL) $(TOP) $(TB) $(REFH)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL) $(TB)

# directed + 8 seeds x 4 M random clocks, 4 DIV values per clock
run: build
	$(OUT)/obj/Vtb_top all
