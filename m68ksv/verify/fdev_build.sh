#!/bin/bash
# Build the FD1094 event test (tb/fdev.cpp: m68ksv's ev_cmp / cmp_reg / cmp_imm / ev_rte against MAME's m68000 / m68008
# cmpild / rte callbacks, bus-cycle lockstep): fdev_build.sh <build dir> [CPU] [rtl dir]
#   CPU: 68000 (default; MAME m68000) or 68008 (MAME m68008, 8-bit bus). Verilator 4.204 (PATH default).
#   rtl dir: another m68ksv rtl/ (the mutants of tools/fdev_mutants.sh); default this tree's, regenerated first.
# Builds the MAME model first (mame/build.sh <build dir>/mame; MAME source read-only, $MAME_M68K). 2026-11-26.
# M68KSV_RES=1: build the logic-heavy setting (parameter RES; default 0)
set -e
OUT=$(realpath -m "$1")
CPU=${2:-68000}
HERE=$(dirname "$(realpath "$0")")
RTL=$(realpath "${3:-$HERE/../rtl}")
mkdir -p "$OUT"
bash "$HERE/mame/build.sh" "$OUT/mame" > /dev/null
[ -n "$3" ] || python3 "$RTL/gen/m68ksv_ucode.py" > /dev/null
SRC="$RTL/m68ksv_upkg.sv $RTL/m68ksv_alu.sv $RTL/m68ksv_urom.sv $RTL/m68ksv_drom.sv $RTL/m68ksv_rf.sv $RTL/m68ksv_eu.sv $RTL/m68ksv_biu.sv $RTL/m68ksv_biu32.sv $RTL/m68ksv.sv"
TAG=${CPU}_r${M68KSV_RES:-0}
verilator --cc --exe --build -j 8 -O3 --x-assign 0 --x-initial 0 -Wno-fatal -Wno-lint -Wno-style -GRES=${M68KSV_RES:-0} -GCPU=$CPU \
    +define+M68KSV_TESTLOAD --top-module m68ksv -Mdir "$OUT/obj$TAG" -CFLAGS "-O2 -std=c++20 -I$HERE/mame -I$HERE/tb" \
    -o fdev $SRC "$HERE/tb/fdev.cpp" "$OUT/mame/libmame68k.a" > "$OUT/build$TAG.log" 2>&1 \
    || { grep -m10 -A3 "%Error\|error" "$OUT/build$TAG.log"; exit 1; }
cp "$OUT/obj$TAG/fdev" "$OUT/fdev_$TAG"
echo "built $OUT/fdev_$TAG"
