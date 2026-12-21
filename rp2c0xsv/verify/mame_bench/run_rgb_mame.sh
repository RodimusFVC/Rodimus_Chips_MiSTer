#!/bin/zsh
# builds + runs the rp2c0xsv_rgb vs MAME init_palette_tables check (needs run_mame_build.sh to have built the MAME objects)
R=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv; V=$R/verify; B=$V/mame_bench
O=/Work/Projects/verilator_local_files/rp2c0xsv/mame_bench; mkdir -p $O/rgb
verilator --cc --exe --build -O1 -Wno-fatal -Wno-lint -Wno-style --top-module rp2c0xsv_rgb --prefix Vrgb \
  -CFLAGS "-std=c++17 -I$B" -Mdir $O/rgb $R/rtl/rp2c0xsv_rgb.sv $B/tb_rgb_mame.cpp -LDFLAGS "$O/ppu2c0x.o $O/ref_ppu.o" -o tb_rgb_mame > $O/rgb/build.log 2>&1 || { tail -20 $O/rgb/build.log; exit 1; }
$O/rgb/tb_rgb_mame
