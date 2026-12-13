# x86sv V25 / V35 lockstep reference (MAME NEC V25 / V35, extracted).  g++ >= 11, no other dependencies.
# Build output: /Work/Projects/verilator_local_files/x86sv/v35ref  (override with OUT=...)
#   make ref        regenerate v35_ref.h from mame/ (gen_ref.py)
#   make selftest   build + run ref_selftest (V35 required, V25 extra)
#   make csv        regenerate cycles_v35.csv cycles_v25.csv in this directory
#   make clean      remove the build dir
OUT ?= /Work/Projects/verilator_local_files/x86sv/v35ref
REFH := $(abspath v35_ref.h)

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
