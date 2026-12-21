#!/bin/zsh
# lint: both RTL files + the fleet wrapper (against stub package + pool_type_proposal.sv) + rp2a03 (v2).  Verilator 4.204 -Wall.
R=/Work/Projects/Rodimus_Chips_MiSTer
S=/Work/Projects/verilator_local_files/rp2c0xsv/lint
mkdir -p $S
cat $R/t65sv/verify/pool/chip_pool_pkg_stub.sv | sed '/^endpackage/d' > $S/pkg.sv
cat $R/rp2c0xsv/verify/pool_type_proposal.sv >> $S/pkg.sv
echo endpackage >> $S/pkg.sv
echo "== rp2c0xsv"; verilator --lint-only -Wall -Wno-DECLFILENAME --top-module rp2c0xsv $R/rp2c0xsv/rtl/rp2c0xsv.sv
echo "== rp2c0xsv_rgb"; verilator --lint-only -Wall -Wno-DECLFILENAME --top-module rp2c0xsv_rgb $R/rp2c0xsv/rtl/rp2c0xsv_rgb.sv
echo "== rp2c0xsv_fleet"; verilator --lint-only -Wall -Wno-DECLFILENAME --top-module rp2c0xsv_fleet $S/pkg.sv $R/rp2c0xsv/rtl/rp2c0xsv.sv $R/rp2c0xsv/rtl/rp2c0xsv_rgb.sv $R/rp2c0xsv/rtl/rp2c0xsv_fleet.sv
echo "== rp2a03"; verilator --lint-only -Wall -Wno-DECLFILENAME --top-module rp2a03 $R/t65sv/verify/pool/chip_pool_pkg_stub.sv $R/rp2a03/rtl/rp2a03.sv $R/rp2a03/rtl/rp2a03_apu.sv
echo "== done"
