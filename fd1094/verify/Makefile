# fd1094 lockstep rig. Build output goes outside the repo.
OUT    ?= /Work/Projects/verilator_local_files/fd1094
RTLDIR ?= $(abspath ../rtl)
RTL    ?= $(RTLDIR)/fd1094.sv $(RTLDIR)/fd1094_mask.sv
X      ?= 0
OPTS   := OPT_FAST=-O2 OPT_SLOW=-O1 OPT_GLOBAL=-O2   # Verilator's default -Os would override -O2
LAT    := $(shell expr 2 + $(X))
TB     := $(abspath tb_fd1094.cpp)
REFH   := $(abspath fd1094_ref.h)
VFLAGS := --cc --exe -O3 -Wall -Wno-fatal --top-module fd1094 -GEXTRA_STAGE=$(X) \
          -CFLAGS "-std=c++17 -O2 -DLAT=$(LAT) -I$(abspath .)"

.PHONY: all selftest lint build run gen ref cov
all: selftest lint build run

# regenerate the reference header (verbatim extraction from MAME) and the mask logic
ref:
	python3 -B -I mk_ref.py

gen: $(OUT)/dump_mask
	python3 -B -I gen_mask.py $(OUT)/dump_mask $(RTLDIR)/fd1094_mask.sv

$(OUT)/dump_mask: dump_mask.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -I$(abspath .) -o $@ dump_mask.cpp

# reference vs hand-derived values (g++ only)
selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module fd1094 $(RTL)
	verilator --lint-only -Wall --top-module fd1094 -GEXTRA_STAGE=1 $(RTL)
	@echo "lint clean: fd1094 (EXTRA_STAGE 0 and 1)"

build: $(OUT)/obj$(X)/Vfd1094

$(OUT)/obj$(X)/Vfd1094: $(RTL) $(TB) $(REFH)
	@mkdir -p $(OUT)/obj$(X)
	verilator $(VFLAGS) -Mdir $(OUT)/obj$(X) $(RTL) $(TB)
	$(MAKE) -C $(OUT)/obj$(X) -f Vfd1094.mk -j 8 $(OPTS)

# full run: 16 exhaustive configs (65536 words x 256 states x 2 IRQ modes each), random vectors, event sequences, pass-through
RUNARGS ?= all --seeds 8 --cycles 8000000
run: build
	$(OUT)/obj$(X)/Vfd1094 $(RUNARGS)

# branch coverage of the reference (gcov on the lockstep exe): builds a separate --coverage exe, short run
cov:
	@mkdir -p $(OUT)/cov
	verilator --cc --exe -O1 -Wno-fatal --top-module fd1094 -GEXTRA_STAGE=0 \
	  -CFLAGS "-std=c++17 --coverage -DCOV -DLAT=2 -I$(abspath .)" -LDFLAGS "--coverage" -Mdir $(OUT)/cov $(RTL) $(TB)
	$(MAKE) -C $(OUT)/cov -f Vfd1094.mk -j 8 OPT_FAST=-O0 OPT_SLOW=-O0 OPT_GLOBAL=-O0
	$(OUT)/cov/Vfd1094 all --jobs 1 --cfgs 20 --stride 97 --seeds 1 --cycles 400000
	@echo "gcov: run  gcov -b -c -o $(OUT)/cov $(OUT)/cov/Vfd1094-tb_fd1094.gcda  (see REPORT.md)"
