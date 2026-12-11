# m6809sv lockstep reference (MAME 6809 family, extracted).  g++ >= 11, python3, no other dependencies.
# Build output: /Work/Projects/verilator_local_files/m6809sv/build  (override with OUT=...)
#   make ref        regenerate m6809_ref.h from verify/mame (gen_ref.py)
#   make hxx        regenerate mame/gen/*.hxx with MAME's own m6809make.py (only needed if the .lst files change)
#   make selftest   build + run ref_selftest (every device: opcode sweep, programs, interrupts, 6309 native, KONAMI-1)
#   make csv        regenerate cycles_6809.csv cycles_6309.csv in this directory
#   make dscmp      datasheet flowchart vs MAME per-cycle bus (dscmp/, both chart styles)
#   make clean      remove the build dir
OUT ?= /Work/Projects/verilator_local_files/m6809sv/build
REFH := $(abspath m6809_ref.h)

.PHONY: all ref hxx selftest csv dscmp clean
all: selftest

hxx:
	cd mame && python3 -B -I m6809make.py m6809.lst > gen/m6809.hxx
	cd mame && python3 -B -I m6809make.py hd6309.lst > gen/hd6309.hxx

ref:
	python3 -B -I gen_ref.py $(abspath mame) $(REFH)

selftest: $(OUT)/ref_selftest
	$(OUT)/ref_selftest

csv: $(OUT)/ref_selftest
	$(OUT)/ref_selftest --csv $(abspath .)

$(OUT)/ref_selftest: ref_selftest.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -o $@ ref_selftest.cpp

dscmp: $(OUT)/mame_bus_dump
	python3 -B -I dscmp/ds_vs_mame.py $(OUT)/mame_bus_dump --show 5
	python3 -B -I dscmp/ds_vs_mame.py $(OUT)/mame_bus_dump --show 5 --style hitachi

$(OUT)/mame_bus_dump: dscmp/mame_bus_dump.cpp $(REFH)
	@mkdir -p $(OUT)
	g++ -std=c++20 -O2 -Wall -o $@ dscmp/mame_bus_dump.cpp

clean:
	rm -rf $(OUT)
