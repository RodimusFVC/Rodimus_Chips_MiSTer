# m6800sv lockstep bench (Verilator 4.204): RTL core vs MAME reference (../m6800_ref.h).
#   make run SEED=1 N=100000 GAP=0
OUT  ?= /Work/Projects/verilator_local_files/m6800sv/lockstep
RTL  := $(abspath ../../rtl/m6800sv_core.sv ../../rtl/m6800sv_seq_6800.sv ../../rtl/m6800sv_seq_6801.sv ../../rtl/m6800sv_seq_6301.sv)
SEED ?= 1
N    ?= 100000
GAP  ?= 0
.PHONY: build run clean
build: $(OUT)/Vtb_top
$(OUT)/Vtb_top: tb_top.sv tb_m6800.cpp bus_expect_6800.h $(RTL) ../m6800_ref.h
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top -Mdir $(OUT) \
	  -CFLAGS "-std=c++20 -O2 -I$(abspath ..)" tb_top.sv $(RTL) $(abspath tb_m6800.cpp) -o Vtb_top >$(OUT).log 2>&1 \
	  || (tail -30 $(OUT).log; false)
run: build
	$(OUT)/Vtb_top $(SEED) $(N) $(GAP)
clean:
	rm -rf $(OUT)

# 6801 bench: the whole chip (MODEL MC6801, mode 7) vs MAME m6801
#   make run01 SEED=1 N=100000 GAP=0 IRQ=0
OUT01 ?= /Work/Projects/verilator_local_files/m6800sv/lockstep01
RTL01 := $(abspath ../../rtl/m6800sv.sv ../../rtl/m6800sv_core.sv ../../rtl/m6800sv_seq_6800.sv ../../rtl/m6800sv_seq_6801.sv ../../rtl/m6800sv_seq_6301.sv ../../rtl/m6800sv_mcu.sv)
IRQ ?= 0
.PHONY: build01 run01
build01: $(OUT01)/Vtb_top01
$(OUT01)/Vtb_top01: tb_top01.sv tb_m6801.cpp bus_expect_6801.h $(RTL01) ../m6800_ref.h
	@mkdir -p $(OUT01)
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top01 -Mdir $(OUT01) \
	  -CFLAGS "-std=c++20 -O2 -I$(abspath ..)" tb_top01.sv $(RTL01) $(abspath tb_m6801.cpp) -o Vtb_top01 >$(OUT01).log 2>&1 \
	  || (tail -30 $(OUT01).log; false)
run01: build01
	$(OUT01)/Vtb_top01 $(SEED) $(N) $(GAP) $(IRQ)

# 6301 bench: the whole chip (MODEL HD6301V1, mode 7) vs MAME hd6301v1
#   make run63 SEED=1 N=100000 GAP=0 IRQ=0
OUT63 ?= /Work/Projects/verilator_local_files/m6800sv/lockstep63
.PHONY: build63 run63
build63: $(OUT63)/Vtb_top01
$(OUT63)/Vtb_top01: tb_top01.sv tb_m6301.cpp bus_expect_6301.h $(RTL01) ../m6800_ref.h
	@mkdir -p $(OUT63)
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top01 -GMODEL='"HD6301V1"' -Mdir $(OUT63) \
	  -CFLAGS "-std=c++20 -O2 -I$(abspath ..)" tb_top01.sv $(RTL01) $(abspath tb_m6301.cpp) -o Vtb_top01 >$(OUT63).log 2>&1 \
	  || (tail -30 $(OUT63).log; false)
run63: build63
	$(OUT63)/Vtb_top01 $(SEED) $(N) $(GAP) $(IRQ)

# directed tests of the HD6301V family additions (traps, SLP, maps): make mcu63 (HD6301V1 and HD63701V0 builds)
OUTM63 ?= /Work/Projects/verilator_local_files/m6800sv/mcu63
.PHONY: mcu63
$(OUTM63)/v1/Vtb_top01 $(OUTM63)/v0/Vtb_top01: tb_top01.sv tb_mcu63.cpp $(RTL01)
	@mkdir -p $(dir $@)
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top01 \
	  -GMODEL='"$(if $(findstring /v0/,$@),HD63701V0,HD6301V1)"' -Mdir $(dir $@) \
	  -CFLAGS "-std=c++20 -O2" tb_top01.sv $(RTL01) $(abspath tb_mcu63.cpp) -o Vtb_top01 >$(dir $@)build.log 2>&1 \
	  || (tail -30 $(dir $@)build.log; false)
mcu63: $(OUTM63)/v1/Vtb_top01 $(OUTM63)/v0/Vtb_top01
	$(OUTM63)/v1/Vtb_top01 v1; $(OUTM63)/v0/Vtb_top01 v0

# directed tests of the 6801-family on-chip blocks: make mcu01
OUTM ?= /Work/Projects/verilator_local_files/m6800sv/mcu01
.PHONY: mcu01
$(OUTM)/Vtb_top01: tb_top01.sv tb_mcu01.cpp $(RTL01)
	@mkdir -p $(OUTM)
	verilator --cc --exe --build -O2 -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=c++20" -Wno-fatal -Wno-UNUSED --top-module tb_top01 -Mdir $(OUTM) \
	  -CFLAGS "-std=c++20 -O2" tb_top01.sv $(RTL01) $(abspath tb_mcu01.cpp) -o Vtb_top01 >$(OUTM).log 2>&1 \
	  || (tail -30 $(OUTM).log; false)
mcu01: $(OUTM)/Vtb_top01
	$(OUTM)/Vtb_top01
