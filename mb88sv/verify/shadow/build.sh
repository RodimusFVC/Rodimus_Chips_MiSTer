#!/bin/bash
# build.sh <build dir> <define: none | P_STALL3 | P_AFTER>  -> <build dir>/shadow_<define>
set -e
OUT=$(realpath -m "$1"); D=${2:-none}
HERE=$(dirname "$(realpath "$0")")
OLD=$HERE/../oracle/rtl; NEW=$HERE/../../rtl
DEF=""; [ "$D" != none ] && DEF="+define+$D"
mkdir -p "$OUT"
verilator --cc --exe --build -j 4 -O3 --x-assign 0 --x-initial 0 -Wno-fatal -Wno-lint -Wno-style $DEF \
    --top-module shadow_tb -Mdir "$OUT/obj_$D" -o shadow_$D \
    "$HERE/shadow_tb.sv" "$OLD/mb88_oracle_core.sv" "$OLD/mb88_oracle.sv" "$NEW/mb88sv_core.sv" "$NEW/mb88sv.sv" "$HERE/shadow.cpp" \
    > "$OUT/build_$D.log" 2>&1 || { grep -m10 "%Error\|error" "$OUT/build_$D.log"; exit 1; }
cp "$OUT/obj_$D/shadow_$D" "$OUT/"
echo "built $OUT/shadow_$D"
