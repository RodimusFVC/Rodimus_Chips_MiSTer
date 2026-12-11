#!/bin/bash
# Build the clock-exact A/B equivalence harness (tb/abeq.cpp, tb/abeq_top.sv) of two m68ksv trees:
#   abeq_build.sh <reference tree> <tree under test> <build dir> <CPU> [RES] [EV]
# The reference's RTL is copied with every "m68ksv" renamed "m68kold" (modules, package), so both trees elaborate side by
# side in one model; neither tree's generator is run (the checked-in generated files are compared as they are).
# EV = 1 (default): the tree under test has the FD1094 event ports (2026-11-26); 0 for two trees without them.
# Verilator 4.204 (PATH). Run: <build dir>/abeq_<CPU>_<RES> -cpu <CPU> -seed N -runs N -clocks N [-gap G] [-w W]
set -e
REF=$(realpath "$1"); DUT=$(realpath "$2"); OUT=$(realpath -m "$3"); CPU=$4; RES=${5:-0}; EV=${6:-1}
HERE=$(dirname "$(realpath "$0")")
F="m68ksv_upkg.sv m68ksv_alu.sv m68ksv_urom.sv m68ksv_drom.sv m68ksv_rf.sv m68ksv_eu.sv m68ksv_biu.sv m68ksv_biu32.sv m68ksv.sv"
B=$OUT/b_${CPU}_$RES
mkdir -p "$B/ref"
SREF=""; SDUT=""
for f in $F; do
    sed 's/m68ksv/m68kold/g' "$REF/rtl/$f" > "$B/ref/${f/m68ksv/m68kold}"
    SREF="$SREF $B/ref/${f/m68ksv/m68kold}"; SDUT="$SDUT $DUT/rtl/$f"
done
verilator --cc --exe --build -j 8 -O3 --x-assign 0 --x-initial 0 -Wno-fatal -Wno-lint -Wno-style \
    -GCPU=$CPU -GRES=$RES -GEV=$EV --top-module abeq_top -Mdir "$B/obj" -CFLAGS "-O2" -o abeq \
    $SREF $SDUT "$HERE/tb/abeq_top.sv" "$HERE/tb/abeq.cpp" > "$B/build.log" 2>&1 \
    || { grep -m10 -A3 "%Error\|error" "$B/build.log"; exit 1; }
cp "$B/obj/abeq" "$OUT/abeq_${CPU}_$RES"
echo "built $OUT/abeq_${CPU}_$RES"
