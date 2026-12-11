#!/bin/bash
# Every gate that runs without the SingleStepTests suite / fx68k (2026-11-26, FD1094 events session):
#   gates.sh <m68ksv tree> <out dir> <pool dir>
# <pool dir>: instruction-pool .bin files for the lockstep harnesses (the converted suite, or tools/mkpool.py output
# without stop.bin: with mkpool's random STOP immediates the MAME model of mame8 stops for good and mame8 waits forever).
# Builds and runs, one after the other (the build scripts regenerate the tree's ROM files): the 68000-family directed
# tests (smoke, retry; RES 0 and 1), MAME m68008 lockstep (68008 / 68008FN / 68EC000), the 68010 Musashi lockstep rows,
# rerun010, loop010, the 68020 / 68EC020 Musashi lockstep rows, rerun020, the directed 68020 tests (dsz020, cache020,
# rmc020, cop020, tim020) and amiga020. One output file per run in <out dir>/out; compare two trees with
# diff -r <a>/out <b>/out. Needs MAME source (MAME_SRC, default the vault's Mame_Source link) for the MAME / Musashi models.
# Not here: the suite runner (harte, run_all.sh / run_family.sh: needs the suite's expected states) and the fx68k
# lockstep (lockstep_build.sh: needs Verilator 5).
set -u
T=$(realpath "$1"); O=$(realpath -m "$2"); P=$(realpath "$3")
V=$T/verify
export MAME_SRC=${MAME_SRC:-/Work/Projects/ZZZ_Obsidian_FPGA/FPGA-Brain/Projects/Mame_Source}
export MAME_M68K=${MAME_M68K:-$MAME_SRC/src/devices/cpu/m68000}
mkdir -p "$O/out"
B=$P/*.bin
# each run limited to GATE_TIMEOUT seconds (default 3600; exit 124 = timed out)
run() { local n=$1; shift; echo "== $n" >> "$O/gates.log"; timeout ${GATE_TIMEOUT:-3600} "$@" > "$O/out/$n.txt" 2>&1; echo "   exit $?" >> "$O/gates.log"; }
bld() { echo "== build: $*" >> "$O/gates.log"; "$@" >> "$O/gates.log" 2>&1 || echo "   BUILD FAILED" >> "$O/gates.log"; }
: > "$O/gates.log"

# 68000 family: directed tests (the suite runner harte is built too but needs the suite)
bld "$V/build.sh" "$O/b68000"
run smoke_68000 "$O/b68000/smoke"
run retry_68000 "$O/b68000/retry"
for c in 68008 68009 68001; do
    bld env M68KSV_CPU=$c "$V/build.sh" "$O/b$c"
    run retry_${c}_bus8 "$O/b$c/retry" -bus8
done
run retry_68001_16 "$O/b68001/retry"
bld env M68KSV_RES=1 "$V/build.sh" "$O/b68000r1"
run smoke_68000_res1 "$O/b68000r1/smoke"
run retry_68000_res1 "$O/b68000r1/retry"

# MAME m68008 bus-cycle lockstep
for c in 68008 68009 68001; do
    bld "$V/mame8_build.sh" "$O/m8" $c
    run mame8_$c "$O/m8/mame8_$c" -cpu $c -seed 7 -runs 40 -clocks 300000 $B
done

# 68010
bld "$V/mus010_build.sh" "$O/m10"
run mus010_s41 "$O/m10/mus010" -seed 41 -runs 8 -instr 10000 -mix 25 $B
run mus010_s41_irq "$O/m10/mus010" -seed 41 -runs 8 -instr 10000 -mix 25 -irq $B
run mus010_s41_w2 "$O/m10/mus010" -seed 41 -runs 8 -instr 10000 -mix 25 -w 2 $B
run mus010_s41_irq_w2 "$O/m10/mus010" -seed 41 -runs 8 -instr 10000 -mix 25 -irq -w 2 $B
run mus010_s21_cyc "$O/m10/mus010" -seed 21 -runs 8 -instr 20000 -mix 10 -cyc $B
for s in 1 2 3 4 5 6 7; do run rerun010_s$s "$O/m10/rerun010" -seed $s -runs 10 -instr 5000 -p 30 -sw $B; done
run loop010 "$O/m10/loop010"
bld env M68KSV_RES=1 "$V/mus010_build.sh" "$O/m10r1"
run mus010_s41_res1 "$O/m10r1/mus010" -seed 41 -runs 8 -instr 10000 -mix 25 $B

# 68020 / 68EC020
bld "$V/mus020_build.sh" "$O/m20" 68020
bld "$V/mus020_build.sh" "$O/m20" 68021
M=$O/m20/mus020_68020; E=$O/m20/mus020_68021
for p in 0 1 2 3; do run mus020_m51_port$p $M -seed 51 -runs 8 -instr 10000 -mix 0 -port $p $B; done
run mus020_port4_mix25 $M -seed 52 -runs 8 -instr 10000 -mix 25 -port 4 $B
run mus020_irq $M -seed 53 -runs 8 -instr 10000 -mix 25 -port 4 -irq $B
run mus020_w2 $M -seed 54 -runs 8 -instr 10000 -mix 25 -port 4 -w 2 $B
run mus020_br $M -seed 55 -runs 8 -instr 10000 -mix 25 -port 4 -br $B
run mus020_halt $M -seed 57 -runs 8 -instr 10000 -mix 25 -port 4 -halt $B
run mus020_rst $M -seed 58 -runs 8 -instr 10000 -mix 25 -port 4 -rst $B
run mus020_mix60 $M -seed 59 -runs 8 -instr 10000 -mix 60 -port 4 $B
run mus020_ec_e56 $E -ec -seed 56 -runs 8 -instr 10000 -mix 25 -port 4 $B
run mus020_ec_irq_w2 $E -ec -seed 60 -runs 8 -instr 10000 -mix 25 -port 4 -irq -w 2 $B
for s in 1 2 3; do
    run rerun020_s$s "$O/m20/rerun020_68020" -seed $s -runs 4 -instr 5000 -p 30 $B
    run rerun020_x020_s$s "$O/m20/rerun020_68020" -seed $s -runs 4 -instr 5000 -p 30 -x020 $B
done
bld env M68KSV_RES=1 "$V/mus020_build.sh" "$O/m20r1" 68020
run mus020_m51_port0_res1 "$O/m20r1/mus020_68020" -seed 51 -runs 8 -instr 10000 -mix 0 -port 0 $B
for c in 68020 68021; do
    bld "$V/dsz020_build.sh" "$O/d20" $c
    run dsz020_$c "$O/d20/dsz020_$c"
    run dsz020_w0_$c "$O/d20/dsz020_$c" -w 0
    run dsz020_be3_$c "$O/d20/dsz020_$c" -be 3
    run dsz020_be4_$c "$O/d20/dsz020_$c" -be 4
    run cache020_$c "$O/d20/cache020_$c"
    run cache020_w0_$c "$O/d20/cache020_$c" -w 0
    for p in 0 1 2 3; do for w in 0 2; do run rmc020_p${p}_w${w}_$c "$O/d20/rmc020_$c" -port $p -w $w; done; done
    for w in 0 2 5; do run cop020_w${w}_$c "$O/d20/cop020_$c" -w $w; done
    run tim020_$c "$O/d20/tim020_$c"
    bld "$V/amiga020_build.sh" "$O/a20" $c
    run amiga020_$c "$O/a20/amiga020_$c"
done
echo "gates done" >> "$O/gates.log"
