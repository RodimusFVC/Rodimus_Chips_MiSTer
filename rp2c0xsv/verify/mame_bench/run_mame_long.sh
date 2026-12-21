#!/bin/zsh
# Long MAME function-oracle run (phase 3): MODEL 1..6 x seeds 1..3 x (no / mid-frame writes), N frames each.
# usage: run_mame_long.sh [frames=220]   output: one summary + class lines per run on stdout
F=${1:-220}
D=${0:A:h}
for M in 1 2 3 4 5 6; do
  $D/run_mame_build.sh $M > /dev/null 2>&1 || { echo "build $M FAILED"; continue; }
  B=/Work/Projects/verilator_local_files/rp2c0xsv/mame_bench/m$M/tb_mame_$M
  for S in 1 2 3; do for MID in 0 1; do
    $B $F $S $MID | command grep -E "^MODEL|^  class"
  done; done
done
