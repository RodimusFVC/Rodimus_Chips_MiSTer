# snkwave lockstep rig (Verilator 4.204, g++ >= 11). Build output goes outside the chip folder (OUT); nice 19.
#   make ref      regenerate ref_snkwave.h from verify/mame (MAME's own code)
#   make lint     RTL + fleet wrapper (master chip_pool_pkg.sv)
#   make quick    2 M clocks per-clock lockstep + 20 k MAME samples + the 0xFFF hold test
#   make full     5 seeds x 50 M clocks + 5 seeds x 200 k samples
#   make mutants  run_mutants.py: single-point RTL bugs, each must be caught
OUT    ?= /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/snkwave
RTL    ?= $(abspath ../rtl/snkwave.sv)
FLEET  ?= $(abspath ../rtl/snkwave_fleet.sv)
MASTER ?= /Work/Projects/RodimusCoresMaster_MiSTer/rtl/chip_pool_pkg.sv
TB     := $(abspath tb_snkwave.cpp)
NICE   := nice -n 19

.PHONY: all ref lint build quick full mutants
all: lint build quick
ref:
	python3 -B -I gen_ref.py $(abspath mame) $(abspath ref_snkwave.h)
lint:
	verilator --lint-only -Wall --top-module snkwave $(RTL)
	verilator --lint-only -Wall --top-module snkwave_fleet $(MASTER) $(FLEET) $(RTL)
	@echo "lint clean: snkwave + snkwave_fleet (master chip_pool_pkg.sv)"
build: $(OUT)/obj/Vsnkwave
$(OUT)/obj/Vsnkwave: $(RTL) $(TB) ref_snkwave.h
	@mkdir -p $(OUT)/obj
	$(NICE) verilator --cc --exe --build -j 2 -O3 -Wall -Wno-fatal --public-flat-rw -CFLAGS "-std=c++17 -I$(abspath .)" -Mdir $(OUT)/obj --top-module snkwave $(RTL) $(TB) -o Vsnkwave
quick: build
	$(NICE) $(OUT)/obj/Vsnkwave rand 2000000 1
	$(NICE) $(OUT)/obj/Vsnkwave rand8 20000 1
	$(NICE) $(OUT)/obj/Vsnkwave fff
full: build
	for s in 1 2 3 4 5; do $(NICE) $(OUT)/obj/Vsnkwave rand 50000000 $$s || exit 1; done
	for s in 1 2 3 4 5; do $(NICE) $(OUT)/obj/Vsnkwave rand8 200000 $$s || exit 1; done
	$(NICE) $(OUT)/obj/Vsnkwave fff
mutants: build
	$(NICE) python3 -B -I run_mutants.py $(abspath ..) $(OUT)
