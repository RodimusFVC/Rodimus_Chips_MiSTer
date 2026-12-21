#!/bin/zsh
# usage: run_mame_build.sh <MODEL>   builds MAME's ppu2c0x (verbatim, with the shim) + the Verilator model + tb_mame for one MODEL
set -e
M=$1
R=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv
V=$R/verify
B=$V/mame_bench
O=/Work/Projects/verilator_local_files/rp2c0xsv/mame_bench
mkdir -p $O/m$M
# MAME objects (once per source change)
if [[ ! -f $O/ppu2c0x.o || $V/mame/ppu2c0x.cpp -nt $O/ppu2c0x.o || $B/shim/emu.h -nt $O/ppu2c0x.o ]]; then
  g++ -std=c++17 -O2 -I$B/shim -I$V/mame -c $V/mame/ppu2c0x.cpp -o $O/ppu2c0x.o
fi
if [[ ! -f $O/ref_ppu.o || $B/ref_ppu.cpp -nt $O/ref_ppu.o || $B/shim/emu.h -nt $O/ref_ppu.o ]]; then
  g++ -std=c++17 -O2 -I$B/shim -I$V/mame -c $B/ref_ppu.cpp -o $O/ref_ppu.o
fi
verilator --cc --exe --build -O2 -Wno-fatal -Wno-lint -Wno-style --top-module rp2c0xsv -GMODEL=$M -GPHASE=0 -GWARMUP=0 \
  -CFLAGS "-DMODEL_N=$M -DPHASE_N=0 -std=c++17 -I$B -I$V" -Mdir $O/m$M --prefix Vrp2c0xsv \
  $R/rtl/rp2c0xsv.sv $B/tb_mame.cpp -I$V -LDFLAGS "$O/ppu2c0x.o $O/ref_ppu.o" -o tb_mame_$M > $O/m$M/build.log 2>&1 || { tail -30 $O/m$M/build.log; exit 1; }
echo built $O/m$M/tb_mame_$M
