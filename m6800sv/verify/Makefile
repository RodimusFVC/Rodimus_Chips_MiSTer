# m6800sv lockstep reference (MAME 6800 family, extracted).  g++ >= 11, no other dependencies.
# Build output: /Work/Projects/verilator_local_files/m6800sv/build  (override with OUT=...)
#   make ref        regenerate m6800_ref.h from verify/mame (gen_ref.py)
#   make selftest   build + run ref_selftest (every model: reset, opcode sweep, programs, timer / SCI / ports ...)
#   make csv        regenerate cycles_6800.csv cycles_nsc8105.csv cycles_6801.csv cycles_6301.csv in this directory
#   make clean      remove the build dir
OUT ?= /Work/Projects/verilator_local_files/m6800sv/build
REFH := $(abspath m6800_ref.h)

.PHONY: all ref selftest csv clean
all: selftest

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

csv: $(OUT)/ref_selftest
	$(OUT)/ref_selftest --csv $(abspath .)

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -o $@ ref_selftest.cpp

clean:
	rm -rf $(OUT)
