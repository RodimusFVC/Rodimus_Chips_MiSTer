#!/bin/bash
# Build the V35 runners: build35.sh <build dir>  -> <build dir>/s35 (SingleStepTests V20 functional run on x86sv35)
set -e
OUT=$(realpath -m "$1")
HERE=$(dirname "$(realpath "$0")")
RTL=$HERE/../rtl
mkdir -p "$OUT"
echo v35 > "$OUT/cfg"
"$HERE/tools/mkall.sh"
verilator --cc --exe --build -j 4 -O3 --x-assign 0 --x-initial 0 -Wno-fatal -Wno-lint -Wno-style \
    +define+X86SV_TESTLOAD --top-module tb_v35 -Mdir "$OUT/s35obj" \
    -CFLAGS "-O2 -fno-strict-aliasing -I$HERE/tb" -LDFLAGS "-lz" -o s35 \
    "$RTL/x86sv35_all.sv" "$HERE/tb/tb_v35.sv" "$HERE/tb/s35.cpp" \
    > "$OUT/s35build.log" 2>&1 || { grep -m10 -A3 "%Error\|error" "$OUT/s35build.log"; exit 1; }
cp "$OUT/s35obj/s35" "$OUT/s35"
# lockstep against MAME's V35 (verify/v35ref/v35_ref.h, g++ >= 11, C++20)
verilator --cc --exe --build -j 4 -O3 --x-assign 0 --x-initial 0 -Wno-fatal -Wno-lint -Wno-style \
    +define+X86SV_TESTLOAD $L35DEF --top-module tb_v35 -Mdir "$OUT/l35obj" \
    -CFLAGS "-O2 -std=c++20 -fno-strict-aliasing -I$HERE/tb -I$HERE/v35ref -Wno-unused -Wno-parentheses" -o l35 \
    "$RTL/x86sv35_all.sv" "$HERE/tb/tb_v35.sv" "$HERE/tb/l35.cpp" \
    > "$OUT/l35build.log" 2>&1 || { grep -m10 -A3 "%Error\|error" "$OUT/l35build.log"; exit 1; }
cp "$OUT/l35obj/l35" "$OUT/l35"
echo "built $OUT/s35 $OUT/l35"
