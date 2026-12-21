#!/bin/zsh
# usage: run_nes_build.sh <MODEL> <PHASE> [objdir]   builds the test-ROM harness for one MODEL / PHASE
set -e
M=$1; P=$2
R=/Work/Projects/Rodimus_Chips_MiSTer
V=$R/rp2c0xsv/verify/nes
O=${3:-/Work/Projects/verilator_local_files/rp2c0xsv/nes/m${M}p${P}}
RTL=${RTL:-$R/rp2c0xsv/rtl/rp2c0xsv.sv}
TOP=${NES_TOP:-$V/nes_top.sv}      # mutant runs override the harness top
mkdir -p $O
verilator --cc --exe --build -O3 -CFLAGS -I/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes -Wno-fatal -Wno-lint -Wno-style --top-module nes_top --public-flat-rw \
  -GMODEL=$M -GPHASE=$P ${=EXTRA_G} -Mdir $O \
  $R/t65sv/verify/pool/chip_pool_pkg_stub.sv $R/t65sv/rtl/t65sv.sv $R/t65sv/rtl/t65sv_fleet.sv \
  $R/rp2a03/rtl/rp2a03.sv $R/rp2a03/rtl/rp2a03_apu.sv $RTL $TOP $V/nes_tb.cpp -o nes_tb > $O/build.log 2>&1 || { tail -30 $O/build.log; exit 1; }
echo built $O/nes_tb
