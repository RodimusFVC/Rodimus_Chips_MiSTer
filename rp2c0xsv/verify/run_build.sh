#!/bin/zsh
# usage: run_build.sh <MODEL> <objdir> [rtl dir]   builds the bench for one MODEL
set -e
M=$1; O=$2; RTL=${3:-/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/rtl}
V=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify
mkdir -p $O
verilator --cc --exe --build -O2 -Wno-fatal -Wno-lint -Wno-style --top-module rp2c0xsv -GMODEL=${${RT:+0}:-$M} -GMODEL_RT=${RT:-0} -GPHASE=${PHASE:-0} \
  -CFLAGS "-DMODEL_N=$M -DPHASE_N=${PHASE:-0} -std=c++17" -Mdir $O --prefix Vrp2c0xsv \
  $RTL/rp2c0xsv.sv $V/tb_main.cpp -I$V -o tb_$M > $O/build.log 2>&1 || { tail -30 $O/build.log; exit 1; }
echo built $O/tb_$M
