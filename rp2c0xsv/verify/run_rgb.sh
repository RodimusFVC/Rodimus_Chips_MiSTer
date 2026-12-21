#!/bin/zsh
# builds and runs the rp2c0xsv_rgb functional check (scratch under verilator_local_files)
V=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv; O=/Work/Projects/verilator_local_files/rp2c0xsv/build/rgb
mkdir -p $O
verilator --cc --exe --build -O1 -Wno-fatal -Wno-lint -Wno-style --top-module rp2c0xsv_rgb --prefix Vrgb -Mdir $O \
  $V/rtl/rp2c0xsv_rgb.sv $V/verify/tb_rgb.cpp -o tb_rgb > $O/build.log 2>&1 || { tail -20 $O/build.log; exit 1; }
$O/tb_rgb
