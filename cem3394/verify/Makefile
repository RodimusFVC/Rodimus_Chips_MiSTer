# cem3394 lockstep rig. Build output goes outside the repo.
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/cem3394
VOICES ?= 6
RTL    := $(abspath ../rtl/cem3394.sv) $(abspath ../rtl/cem3394_gen.sv)
TB     := $(abspath tb_cem3394.cpp)
HDRS   := $(abspath cem_fix.h) $(abspath cem_prims.h) $(abspath cem_prog.h)
VFLAGS := --cc --exe --build -j 4 -O3 -Wall -Wno-fatal -public-flat-rw --top-module cem3394 \
          -CFLAGS "-std=c++17 -O2 -DVOICES=$(VOICES) -I$(abspath .)"

.PHONY: all lint build run mutants
all: lint build run

lint:
	verilator --lint-only -Wall --top-module cem3394 -GVOICES=$(VOICES) $(RTL)

build: $(OUT)/obj_v$(VOICES)/Vcem3394

$(OUT)/obj_v$(VOICES)/Vcem3394: $(RTL) $(TB) $(HDRS)
	verilator $(VFLAGS) -GVOICES=$(VOICES) -Mdir $(OUT)/obj_v$(VOICES) $(RTL) $(TB)

# exhaustive control (every code x every register) + random control / ext / calibration runs
run: build
	$(OUT)/obj_v$(VOICES)/Vcem3394 all

mutants:
	python3 -B -I run_mutants.py

# audio accuracy of the fixed model vs the double-precision MAME transcription (cem_ref.h), and control-path accuracy
snr:
	g++ -O2 -std=c++17 -I. -o $(OUT)/snr_cem snr_cem.cpp
	g++ -O2 -std=c++17 -I. -o $(OUT)/ctrl_acc ctrl_acc.cpp
	$(OUT)/ctrl_acc
	for s in music wide; do $(OUT)/snr_cem $$s 8 6 | tail -1; done
