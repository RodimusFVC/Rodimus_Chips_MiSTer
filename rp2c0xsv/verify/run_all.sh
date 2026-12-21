#!/bin/zsh
# usage: run_all.sh [rtl dir]   builds + runs the bench for MODEL 0..6 one at a time; writes results under the scratch dir
RTL=${1:-/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/rtl}
V=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify
S=/Work/Projects/verilator_local_files/rp2c0xsv/build
export RP2_VERIFY_DIR=$V
for M in 0 1 2 3 4 5 6; do
  $V/run_build.sh $M $S/m$M $RTL || exit 1
  if [[ $M -le 1 ]]; then $S/m$M/tb_$M timing | grep -v "scenario seed"; fi
  $S/m$M/tb_$M directed | grep -v "\[PASS\]"
done
