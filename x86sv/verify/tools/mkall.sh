#!/bin/bash
# Generate the drop-in files from the split RTL.
#   verify/gen/x86sv_all.sv   the current sources, 8088 / 8086 / V20 / V30 (sims, equiv.sh, yosys.sh)
#   rtl/x86sv35_all.sv        NEC V35, self-contained: x86sv35_alu / x86sv35_eu (x86sv_alu / x86sv_eu renamed, so a
#                             core can compile it next to x86sv_all.sv), x86sv_biu35, x86sv_v35per, x86sv35
#   rtl/x86sv_all.sv          the 8088 / 8086 / V20 / V30 release the fleet users carry: only with --release. It stays
#                             at checkpoint 9 (md5 e06b9929) while the current sources are formally equivalent to it
#                             (equiv.sh, all six configurations); a release changes every user's copy.
H=$(dirname "$(realpath "$0")")/..
R=$H/../rtl
mkdir -p "$H/gen"
{
    echo "// Copyright (C) 2026 Rodimus"
    echo "// x86sv: 8088 / 8086 CPU core, all modules in one file (generated from rtl/x86sv_*.sv by verify/tools/mkall.sh)"
    for f in x86sv_alu.sv x86sv_biu.sv x86sv_biu16.sv x86sv_eu.sv x86sv.sv x86sv16.sv; do echo; tail -n +3 "$R/$f"; done
} > "$H/gen/x86sv_all.sv"
[ "$1" = --release ] && command cp -f "$H/gen/x86sv_all.sv" "$R/x86sv_all.sv"
{
    echo "// Copyright (C) 2026 Rodimus"
    echo "// x86sv35: NEC V35 (uPD70330), all modules in one file (generated from rtl/x86sv_alu.sv, x86sv_eu.sv,"
    echo "// x86sv_biu35.sv, x86sv_v35per.sv, x86sv35.sv by verify/tools/mkall.sh; ALU / EU renamed x86sv35_alu / x86sv35_eu)"
    for f in x86sv_alu.sv x86sv_eu.sv x86sv_biu35.sv x86sv_v35per.sv x86sv35.sv; do echo; tail -n +3 "$R/$f"; done \
        | sed -e 's/\bx86sv_alu\b/x86sv35_alu/g' -e 's/\bx86sv_eu\b/x86sv35_eu/g'
} > "$R/x86sv35_all.sv"
