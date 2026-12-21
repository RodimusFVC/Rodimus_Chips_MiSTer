# mm5837 lockstep rig. Build output goes outside the repo.
OUT   ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/mm5837
RTL   := $(abspath ../rtl/mm5837.sv)
TB    := $(abspath tb_mm5837.cpp)
REFH  := $(abspath mm5837_ref.h)
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal -public-flat-rw --top-module mm5837 \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)"

.PHONY: all lint build run
all: lint build run

lint:
	verilator --lint-only -Wall --top-module mm5837 $(RTL)

build: $(OUT)/obj/Vmm5837

$(OUT)/obj/Vmm5837: $(RTL) $(TB) $(REFH)
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(RTL) $(TB)

# period check + 8 seeds x 25 M random clocks
run: build
	$(OUT)/obj/Vmm5837 all
