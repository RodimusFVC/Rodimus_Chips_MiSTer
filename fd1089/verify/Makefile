# fd1089 lockstep rig.  Build output goes to ../build (scratch, not part of the chip; override with OUT=).
OUT    ?= $(abspath ../build)
RTL    ?= $(abspath ../rtl/fd1089.sv)
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_fd1089.cpp)
REFH   := $(abspath fd1089_ref.h)
STAGES ?= 1
VFLAGS  = --cc --exe --build -j 4 -O3 -Wall -Wno-fatal --top-module tb_top -GSTAGES=$(STAGES) \
          -CFLAGS "-std=c++17 -O2 -DLAT=$(STAGES) -I$(abspath .)"

.PHONY: all selftest lint gencheck build run run1 run2
all: gencheck selftest lint run

# tables in the RTL = fd1089.cpp's; reference header = fd1089.cpp's text
gencheck:
	python3 -B -I gen_fd1089.py --check
	python3 -B -I gen_fd1089.py --check-ref

# reference vs hand-derived values (g++ only)
selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++17 -O2 -Wall -Wextra -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module fd1089 $(RTL)
	verilator --lint-only -Wall -GSTAGES=2 --top-module fd1089 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	@echo "lint clean: fd1089 (STAGES 1, 2) + tb_top"

build: $(OUT)/s$(STAGES)/obj/Vtb_top

$(OUT)/s$(STAGES)/obj/Vtb_top: $(RTL) $(TOP) $(TB) $(REFH)
	@mkdir -p $(OUT)/s$(STAGES)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/s$(STAGES)/obj $(TOP) $(RTL) $(TB)

run1:
	$(MAKE) -s run STAGES=1
run2:
	$(MAKE) -s run STAGES=2

# exhaustive decode + key address + pass-through + end-to-end, for the STAGES variant
run: build
	$(OUT)/s$(STAGES)/obj/Vtb_top all
