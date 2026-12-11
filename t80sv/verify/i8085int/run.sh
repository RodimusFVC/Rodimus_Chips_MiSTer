#!/bin/bash
# 8085 interrupt bench for t80sv (RST 5.5 / 6.5 / 7.5, TRAP, SIM / RIM, SID / SOD, HALT wake, EI delay).
# usage: run.sh <build dir>   -> prints PASS / FAIL per check, exit 0 = all pass. Expected values per MAME i8085.
set -e
HERE=$(dirname "$(realpath "$0")"); RTL=$HERE/../../rtl; B=$(realpath -m "$1"); mkdir -p "$B"
python3 -B -I "$HERE/asm85.py" "$B" > /dev/null
verilator --cc --exe --build -j 2 -O2 -Wno-fatal -Wno-lint -Wno-style --top-module tb85 -Mdir "$B/obj" -o sim \
    "$HERE/tb85.sv" "$RTL/t80sv_all.sv" "$HERE/main.cpp" > "$B/build.log" 2>&1
cd "$B" && ./obj/sim > run.txt 2>&1
python3 -B -I "$HERE/check.py" "$B" | tee "$B/check.txt"
grep -q '^ALL PASS' "$B/check.txt"
