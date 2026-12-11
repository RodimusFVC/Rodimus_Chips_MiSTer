# mc68705p3 lockstep rig (Verilator 4.204, g++ >= 11).  Build output: /Work/Projects/verilator_local_files/mc68705p3
#   make ref        regenerate m68705_ref.h from verify/mame (gen_ref.py)
#   make selftest   reference vs hand-derived MAME values (g++ only)
#   make lint       RTL + tb_top, verilator --lint-only -Wall; fwdref.py on the RTL
#   make build      Verilator model + C++ bench
#   make quick      directed + every opcode x 2000 + 1 M random steps
#   make full       run_full.py: >= 100 M steps over JOBS processes
#   make mutants    run_mutants.py: single-point RTL bugs, every one must be caught
#   make quick-r3 / full-r3   the same rig built for the MC68705R3 (tb_top -GR3=1'b1, bench -DTB_R3) vs MAME's m68705r3
OUT    ?= /Work/Projects/verilator_local_files/mc68705p3/build
OUTR3  ?= /Work/Projects/verilator_local_files/mc68705p3/build_r3
RTL    ?= $(abspath ../rtl/mc68705p3.sv)
TOP    := $(abspath tb_top.sv)
TB     := $(abspath tb_m68705.cpp)
REFH   := $(abspath m68705_ref.h)
JOBS   ?= 20
VROOT  ?= /usr/local/share/verilator
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
VFLAGS := --cc --build -j 8 -O3 -Wall -Wno-fatal --public-flat-rw --top-module tb_top

.PHONY: all ref selftest lint build quick full mutants build-r3 quick-r3 full-r3
all: selftest lint build quick

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -o $@ ref_selftest.cpp

lint:
	verilator --lint-only -Wall --top-module mc68705p3 $(RTL)
	verilator --lint-only -Wall --top-module tb_top $(TOP) $(RTL)
	verilator --lint-only -Wall -GR3=1\'b1 --top-module mc68705p3 $(RTL)
	verilator --lint-only -Wall -GR3=1\'b1 --top-module tb_top $(TOP) $(RTL)
	python3 -B -I $(FWDREF) $(RTL)
	@echo "lint clean: mc68705p3 + tb_top (P3 and R3); fwdref silent"

build: $(OUT)/obj/Vtb_top

$(OUT)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUT)/obj -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUT)/obj/Vtb_top: $(OUT)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -I$(abspath .) -I$(OUT)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUT)/obj/Vtb_top__ALL.a $(OUT)/obj/verilated.o $(OUT)/obj/verilated_dpi.o -lpthread

quick: build
	$(OUT)/obj/Vtb_top directed 1
	$(OUT)/obj/Vtb_top ops 0 255 2000 1
	$(OUT)/obj/Vtb_top rand 1000000 1

full: build
	python3 -B -I run_full.py $(OUT)/obj/Vtb_top $(JOBS)

mutants: build build-r3
	python3 -B -I run_mutants.py $(abspath ..) $(OUT)
	python3 -B -I run_mutants.py $(abspath ..) $(OUTR3) r3

build-r3: $(OUTR3)/obj/Vtb_top

$(OUTR3)/obj/Vtb_top__ALL.a: $(RTL) $(TOP)
	@mkdir -p $(OUTR3)/obj
	verilator $(VFLAGS) -GR3=1\'b1 -Mdir $(OUTR3)/obj $(TOP) $(RTL)
	$(MAKE) -C $(OUTR3)/obj -f Vtb_top.mk verilated.o verilated_dpi.o

$(OUTR3)/obj/Vtb_top: $(OUTR3)/obj/Vtb_top__ALL.a $(TB) $(REFH)
	g++ -std=c++20 -O2 -DTB_R3 -I$(abspath .) -I$(OUTR3)/obj -I$(VROOT)/include -I$(VROOT)/include/vltstd -DVM_COVERAGE=0 -DVM_SC=0 -DVM_TRACE=0 \
	    -faligned-new -Wno-attributes -o $@ $(TB) $(OUTR3)/obj/Vtb_top__ALL.a $(OUTR3)/obj/verilated.o $(OUTR3)/obj/verilated_dpi.o -lpthread

quick-r3: build-r3
	$(OUTR3)/obj/Vtb_top directed 1
	$(OUTR3)/obj/Vtb_top ops 0 255 2000 1
	$(OUTR3)/obj/Vtb_top rand 1000000 1

full-r3: build-r3
	python3 -B -I run_full.py $(OUTR3)/obj/Vtb_top $(JOBS)
