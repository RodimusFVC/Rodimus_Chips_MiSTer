#!/bin/zsh
# usage: run_ab.sh [cpu cycles] [seed]   A/B of rp2a03 v1 (verify/rp2a03_v1_old.sv) vs rtl/rp2a03.sv, no $4014 writes
R=/Work/Projects/Rodimus_Chips_MiSTer
V=$R/rp2a03/verify
O=/Work/Projects/verilator_local_files/rp2c0xsv/ab
mkdir -p $O
sed -e 's/\brp2a03_apu\b/rp2a03_apu_v1/g' -e 's/\brp2a03\b/rp2a03_v1_old/g' $V/rp2a03_v1_old.sv > $O/old_wrap.sv
sed -e 's/\brp2a03_apu\b/rp2a03_apu_v1/g' $V/rp2a03_apu_v1_old.sv > $O/old_apu.sv
verilator --cc --exe --build -O2 -Wno-fatal -Wno-lint -Wno-style --top-module ab_top -Mdir $O/obj \
  $R/t65sv/verify/pool/chip_pool_pkg_stub.sv $O/old_wrap.sv $O/old_apu.sv $R/rp2a03/rtl/rp2a03.sv $R/rp2a03/rtl/rp2a03_apu.sv \
  $V/ab_top.sv $V/ab_tb.cpp -o ab_tb > $O/build.log 2>&1 || { tail -30 $O/build.log; exit 1; }
$O/obj/ab_tb ${1:-20000000} ${2:-1} $3
