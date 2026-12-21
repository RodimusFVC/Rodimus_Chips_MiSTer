#!/bin/zsh
# usage: [EXTRA_G='-GDOC=1 -GPUT=0'] run_dma.sh [rp2a03.sv path] [objdir] [tb arg: doc0 | doc1 (DMC_DMA_DOC bench, PUT_INIT 0 / 1)]   builds + runs the OAM DMA directed bench (default: rtl/rp2a03.sv)
R=/Work/Projects/Rodimus_Chips_MiSTer
V=$R/rp2a03/verify
RTL=${1:-$R/rp2a03/rtl/rp2a03.sv}
O=${2:-/Work/Projects/verilator_local_files/rp2c0xsv/dma}
mkdir -p $O
verilator --cc --exe --build -O2 -Wno-fatal -Wno-lint -Wno-style --top-module dma_top ${=EXTRA_G} -Mdir $O \
  $R/t65sv/verify/pool/chip_pool_pkg_stub.sv $RTL $R/rp2a03/rtl/rp2a03_apu.sv $V/dma_top.sv $V/dma_tb.cpp -o dma_tb > $O/build.log 2>&1 || { tail -30 $O/build.log; exit 1; }
$O/dma_tb $3
