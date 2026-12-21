#!/bin/zsh
# usage: sweep_phase.sh <MODEL> "<substr ...>"  runs the listed ROMs on PHASE 0..3 (builds as needed), one at a time
M=$1; shift
for P in 0 1 2 3; do
  echo "##### MODEL $M PHASE $P"
  python3 -B -I /Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes/run_roms.py $M $P "$@"
done
