#!/bin/bash
# Verilator --lint-only -Wall over every configuration: lint.sh <out dir> [m68ksv tree, default: this one]
#   m68ksv top: 7 CPUs x RES 0 / 1; the Quartus test top syn/quartus/m68ksv_qtop.sv: 7 M68KSV_CPU macros x (RES default,
#   M68KSV_RES=1). Verilator 4.204 (PATH). One log per configuration in <out dir>, a summary line per configuration on
#   stdout (warning count; 0 = clean). Recreates checkpoint 6's scratchpad lint.sh (2026-11-26, FD1094 events).
set -u
OUT=$(realpath -m "$1")
T=$(realpath "${2:-$(dirname "$(realpath "$0")")/../..}")
R=$T/rtl
mkdir -p "$OUT"
SRC="$R/m68ksv_upkg.sv $R/m68ksv_alu.sv $R/m68ksv_urom.sv $R/m68ksv_drom.sv $R/m68ksv_rf.sv $R/m68ksv_eu.sv $R/m68ksv_biu.sv $R/m68ksv_biu32.sv $R/m68ksv.sv"
tot=0
for c in 68000 68008 68009 68001 68010 68020 68021; do
    for r in 0 1; do
        l="$OUT/m68ksv_${c}_res$r.log"
        verilator --lint-only -Wall -GCPU=$c -GRES=$r --top-module m68ksv $SRC > "$l" 2>&1
        n=$(grep -c "^%Warning\|^%Error" "$l"); tot=$((tot + n))
        printf "m68ksv      CPU %s RES %s: %d\n" $c $r $n
    done
done
for c in 68000 68008 68009 68001 68010 68020 68021; do
    for r in "" 1; do
        l="$OUT/qtop_${c}_res${r:-d}.log"
        verilator --lint-only -Wall +define+M68KSV_CPU=$c ${r:++define+M68KSV_RES=$r} --top-module m68ksv_qtop $SRC \
            "$T/syn/quartus/m68ksv_qtop.sv" > "$l" 2>&1
        n=$(grep -c "^%Warning\|^%Error" "$l"); tot=$((tot + n))
        printf "m68ksv_qtop CPU %s RES %s: %d\n" $c "${r:-default}" $n
    done
done
echo "lint total warnings / errors: $tot"
