# sega68k_decrypt equivalence rig: the wrapper against fd1089 / fd1094 instanced directly. Build output goes
# outside the repo (OUT= overrides). X = EXTRA_STAGE (0: LATENCY 2, 1: LATENCY 3).
OUT     ?= /Work/Projects/verilator_local_files/sega68k_decrypt
CHIPS   := $(abspath ../..)
WRAP    ?= $(abspath ../rtl/sega68k_decrypt.sv)
RTL      = $(WRAP) $(CHIPS)/fd1089/rtl/fd1089.sv $(CHIPS)/fd1094/rtl/fd1094.sv $(CHIPS)/fd1094/rtl/fd1094_mask.sv
TOP     := $(abspath tb_top.sv)
TB      := $(abspath tb_sega68k_decrypt.cpp)
X       ?= 0
LATENCY := $(shell expr 2 + $(X))
OBJ     ?= $(OUT)/obj$(X)
OPTS    := OPT_FAST=-O2 OPT_SLOW=-O1 OPT_GLOBAL=-O2
VFLAGS   = --cc --exe -O3 -Wall -Wno-fatal --top-module tb_top -GEXTRA_STAGE=$(X) -CFLAGS "-std=c++17 -O2 -DLAT=$(LATENCY)"

.PHONY: all lint build run run0 run1 mutants
all: lint run0 run1

lint:
	verilator --lint-only -Wall --top-module sega68k_decrypt $(RTL)
	verilator --lint-only -Wall --top-module sega68k_decrypt -GEXTRA_STAGE=1 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall --top-module tb_top -GEXTRA_STAGE=1 $(TOP) $(RTL)
	@echo "lint clean: sega68k_decrypt (EXTRA_STAGE 0 and 1) + tb_top"

build: $(OBJ)/Vtb_top

$(OBJ)/Vtb_top: $(RTL) $(TOP) $(TB)
	@mkdir -p $(OBJ)
	verilator $(VFLAGS) -Mdir $(OBJ) $(TOP) $(RTL) $(TB)
	$(MAKE) -C $(OBJ) -f Vtb_top.mk -j 8 $(OPTS)

# full run: every job (rnd sw evt optog hold rst), 8 seeds x 2,000,000 clocks each
RUNARGS ?= all --seeds 8 --cycles 2000000
run: build
	$(OBJ)/Vtb_top $(RUNARGS)

run0:
	$(MAKE) -s run X=0
run1:
	$(MAKE) -s run X=1

# single-bug copies of the wrapper (run_mutants.py): each must fail the bench
mutants:
	python3 -B -I run_mutants.py $(OUT)/mutants
