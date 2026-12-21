#!/bin/zsh
# Build + run the MAME function oracle for every MODEL (1..6), 2 seeds x (no midframe, midframe).
# usage: run_mame_all.sh [frames]
F=${1:-24}
D=${0:A:h}
for M in 1 2 3 4 5 6; do
  $D/run_mame_build.sh $M > /dev/null 2>&1 || { echo "build $M FAILED"; continue; }
  B=/Work/Projects/verilator_local_files/rp2c0xsv/mame_bench/m$M/tb_mame_$M
  for S in 1 2; do for MID in 0 1; do
    $B $F $S $MID | command grep -E "^MODEL|^  class"
  done; done
done
