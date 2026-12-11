# m72audio lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT); nice 19.
#   make ref      regenerate ref_m72audio.h from verify/mame (MAME's own code)
#   make lint     RTL + fleet wrapper (master chip_pool_pkg.sv)
#   make quick    2 M random steps
#   make full     5 seeds x 20 M steps
#   make mutants  run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/m72audio
RTL    ?= $(abspath ../rtl/m72audio.sv)
FLEET  ?= $(abspath ../rtl/m72audio_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TB     := $(abspath tb_m72audio.cpp)
NICE   := nice -n 19

.PHONY: all ref lint build quick full mutants
all: lint build quick
ref:
	python3 -B -I gen_ref.py $(abspath mame) $(abspath ref_m72audio.h)
lint:
	verilator --lint-only -Wall --top-module m72audio $(RTL)
	verilator --lint-only -Wall --top-module m72audio_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: m72audio + m72audio_fleet (master chip_pool_pkg.sv)"
build: $(OUT)/obj/Vm72audio
$(OUT)/obj/Vm72audio: $(RTL) $(TB) ref_m72audio.h
	@mkdir -p $(OUT)/obj
	$(NICE) verilator --cc --exe --build -j 2 -O3 -Wall -Wno-fatal -CFLAGS "-std=c++17 -I$(abspath .)" -Mdir $(OUT)/obj --top-module m72audio $(RTL) $(TB) -o Vm72audio
quick: build
	$(NICE) $(OUT)/obj/Vm72audio rand 2000000 1
full: build
	for s in 1 2 3 4 5; do $(NICE) $(OUT)/obj/Vm72audio rand 20000000 $$s || exit 1; done
mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
