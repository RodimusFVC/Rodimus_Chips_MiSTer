# sega_decrypt lockstep rig.  Build output goes to ../build (scratch, not part of the chip; override with OUT=).
#   make all       gencheck + lint + run + controls
#   make gencheck  generator --check (Python port, every chip / address-bit combination / byte) into $(OUT), cmp with
#                  the RTL; --check-ref (sega_decrypt_ref.h = MAME's code, verbatim)
#   make run       exhaustive Verilator lockstep vs MAME's own decode(), chips 0-31 (CHIPS=lo-hi to narrow)
#   make controls  must FAIL: new ids against the wrong MAME table, and one flipped ROM bit per new id
OUT    ?= $(abspath ../build)
RTL    ?= $(abspath ../rtl/sega_decrypt.sv)
TB     := $(abspath tb_sega_decrypt.cpp)
REFH   := $(abspath sega_decrypt_ref.h)
CHIPS  ?= 0-31
NEW    := 28 29 30
VFLAGS  = --cc --exe --build -j 2 -O3 -Wall -Wno-UNUSED -Wno-fatal --top-module sega_decrypt \
          -CFLAGS "-std=c++17 -O2 -I$(abspath .)" -MAKEFLAGS "CFG_CXXFLAGS_STD_NEWEST=-std=gnu++17"
GEN    := python3 -B -I $(abspath gen_sega_decrypt.py)

.PHONY: all gencheck lint build run controls
all: gencheck lint run controls

gencheck:
	@mkdir -p $(OUT)
	$(GEN) --check --out $(OUT)/regen.sv
	cmp $(OUT)/regen.sv $(RTL)
	$(GEN) --check-ref

# -Wno-UNUSED: the only -Wall warning; the port takes the full 16-bit Z80 address (pool contract) but the tables read
# only A0 A3 A4 A6 A8 A9 A12 A14 (+ A15 = off)
lint:
	verilator --lint-only -Wall -Wno-UNUSED --top-module sega_decrypt $(RTL)
	@echo "lint clean: sega_decrypt"

build: $(OUT)/obj/Vsega_decrypt

$(OUT)/obj/Vsega_decrypt: $(RTL) $(TB) $(REFH)
	@mkdir -p $(OUT)/obj
	verilator $(VFLAGS) -Mdir $(OUT)/obj $(RTL) $(TB)

run: build
	$(OUT)/obj/Vsega_decrypt --chips $(CHIPS)

# each control must report mismatches (exit 1); a control that passes fails the target
controls: build
	@if $(OUT)/obj/Vsega_decrypt --chips 28-30 --ref-map 28:29,29:30,30:28; then \
		echo "CONTROL DID NOT FAIL: wrong table"; exit 1; else echo "control ok: wrong table mismatches"; fi
	@for c in $(NEW); do \
		mkdir -p $(OUT)/mut$$c/obj; \
		$(GEN) --out $(OUT)/mut$$c/sega_decrypt.sv --mutate $$c >/dev/null || exit 1; \
		verilator $(VFLAGS) -Mdir $(OUT)/mut$$c/obj $(OUT)/mut$$c/sega_decrypt.sv $(TB) >/dev/null || exit 1; \
		if $(OUT)/mut$$c/obj/Vsega_decrypt --chips $$c-$$c; then \
			echo "CONTROL DID NOT FAIL: mutant $$c"; exit 1; else echo "control ok: mutant $$c mismatches"; fi; \
	done
