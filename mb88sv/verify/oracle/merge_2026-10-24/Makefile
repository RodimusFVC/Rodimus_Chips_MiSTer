# MB88 fleet-merge unit test (MB88-2026-10-24). Lockstep differential: the merged fleet mb88 (rtl/rodimus/mb88)
# against every original lineage archived in ref/<lineage>/ (Galaga 10-04, PolePosition 10-11, Kangaroo 09-21,
# Arabian 08-21), each with the parameters that core uses. Random programs + random K/R/IRQ/TC/SI/reset stimulus.
#   make run                     build + 2000 tests x 4000 clocks      (RESULT PASS / RESULT FAIL)
#   make run ARGS="+tests=500 +seed=7 +cycles=20000"
#   make plant                   negative control: merged copy with one planted opcode bug -> must FAIL every pair
# Pair ARA (raw Arabian) may only differ when serial is armed (SERIALRATE-2026-09-19 fix, intended).
# Pair ARA_SF = Arabian with only that fix applied (sed below) -> must match exactly.
# Build output goes to $(OBJ) (default: scratch outside the tree is fine: make OBJ=/tmp/...).
# 2026-12-11: moved here from Galaga verilator/mb88 (the fleet runs mb88sv); merged chip = the oracle (../rtl, module
# mb88_oracle), lineages in ref/ renamed mb88_old / mb88_old_core so no file here declares a module mb88.
MERGED ?= ../rtl
OBJ    ?= obj
ARGS   ?=
VER    ?= verilator
REFS    = Galaga PolePosition Kangaroo Arabian

$(OBJ)/gen/stamp: $(foreach r,$(REFS),ref/$(r)/mb88.sv ref/$(r)/mb88_core.sv)
	@mkdir -p $(OBJ)/gen
	for r in $(REFS); do \
	  sed -e "s/\bmb88_old_core\b/mb88_core_$$r/g" -e "s/^module mb88_old\b/module mb88_$$r/" ref/$$r/mb88.sv      > $(OBJ)/gen/mb88_$$r.sv; \
	  sed -e "s/\bmb88_old_core\b/mb88_core_$$r/g"                                 ref/$$r/mb88_core.sv > $(OBJ)/gen/mb88_core_$$r.sv; \
	  test `grep -c "^module mb88_$$r\b" $(OBJ)/gen/mb88_$$r.sv` = 1 || exit 1; \
	  test `grep -c "^module mb88_core_$$r\b" $(OBJ)/gen/mb88_core_$$r.sv` = 1 || exit 1; \
	done
	@sed -e "s/\bmb88_core_Arabian\b/mb88_core_ArabianSF/g" -e "s/^module mb88_Arabian\b/module mb88_ArabianSF/" $(OBJ)/gen/mb88_Arabian.sv > $(OBJ)/gen/mb88_ArabianSF.sv
	@sed -e "s/\bmb88_core_Arabian\b/mb88_core_ArabianSF/g" -e "s/serial_ps == 3'd5/serial_ps == 3'd0/" $(OBJ)/gen/mb88_core_Arabian.sv > $(OBJ)/gen/mb88_core_ArabianSF.sv
	@test `grep -c "serial_ps == 3'd0" $(OBJ)/gen/mb88_core_ArabianSF.sv` = 1 || exit 1
	@test `grep -c "^module mb88_core_ArabianSF\b" $(OBJ)/gen/mb88_core_ArabianSF.sv` = 1 || exit 1
	@touch $@

GEN_SRC = $(foreach r,$(REFS) ArabianSF,$(OBJ)/gen/mb88_$(r).sv $(OBJ)/gen/mb88_core_$(r).sv)
VFLAGS  = --cc --exe --build -O3 -Wno-fatal -Wno-WIDTH -Wno-UNUSED -Wno-PINCONNECTEMPTY -Wno-BLKSEQ -Wno-DECLFILENAME \
          --top-module tb_mb88_diff -CFLAGS "-O2"

$(OBJ)/ok/Vtb_mb88_diff: $(OBJ)/gen/stamp tb_mb88_diff.sv main.cpp $(MERGED)/mb88_oracle.sv $(MERGED)/mb88_oracle_core.sv
	@$(VER) $(VFLAGS) -Mdir $(OBJ)/ok tb_mb88_diff.sv $(MERGED)/mb88_oracle.sv $(MERGED)/mb88_oracle_core.sv $(GEN_SRC) $(abspath main.cpp) > $(OBJ)/ok.build.log 2>&1 || (tail -30 $(OBJ)/ok.build.log; exit 1)

run: $(OBJ)/ok/Vtb_mb88_diff
	@$(OBJ)/ok/Vtb_mb88_diff $(ARGS)

# negative control: tya (0x14) loads ~Y instead of Y in a copy of the merged core
plant: $(OBJ)/gen/stamp
	@mkdir -p $(OBJ)/plant_src
	@sed -e "s/8'h14: begin A<=Y; zf<=(Y==0); st<=1; end/8'h14: begin A<=~Y; zf<=(Y==0); st<=1; end/" $(MERGED)/mb88_oracle_core.sv > $(OBJ)/plant_src/mb88_core.sv
	@test `grep -c "A<=~Y" $(OBJ)/plant_src/mb88_core.sv` = 1 || (echo "plant edit did not apply"; exit 1)
	@$(VER) $(VFLAGS) -Mdir $(OBJ)/plant tb_mb88_diff.sv $(MERGED)/mb88_oracle.sv $(OBJ)/plant_src/mb88_core.sv $(GEN_SRC) $(abspath main.cpp) > $(OBJ)/plant.build.log 2>&1 || (tail -30 $(OBJ)/plant.build.log; exit 1)
	@$(OBJ)/plant/Vtb_mb88_diff +tests=200 $(ARGS)

.PHONY: run plant
