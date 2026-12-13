# Shadow test: old mb88 vs mb88sv

`build.sh <build dir> <none | P_STALL3 | P_AFTER>` builds `shadow_<def>` (old chip = `../oracle/rtl`, module `mb88_oracle`).
Run `shadow_<def> <clocks> <seed>` in a directory holding `rom.hex` (2048 lines, one byte each; 1K programs mirrored).
Exit 0 = no mismatching clock. Directed programs (hand-assembled): `tv` = EN 80 / TSTV loop (TSTV on the overflow
clock), `sg` = EN 20 / TSTS every ~997-1027 machine cycles set by K (serial runaway guard boundary).
Result 2026-12-10: 8 MCU programs x 3 parameter sets x 10 seeds x 20M clocks + tv / sg: 0 mismatches; mutants
tstv, stall, guard, after, tcedge, ramclr, owr each caught.
