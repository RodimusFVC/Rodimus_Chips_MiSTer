#!/bin/zsh
# usage: sweep_align.sh <MODEL> <PHASE> "<m2shift list>" "<mcinit list>" <rom substr ...>
M=$1; P=$2; SH=(${=3}); MC=(${=4}); shift 4
for S in $SH; do for K in $MC; do
  echo "##### m2shift $S mcinit $K"
  NES_ARGS="+m2shift=$S +mcinit=$K" NES_TAG="_s${S}k${K}" python3 -B -I /Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes/run_roms.py $M $P "$@"
done; done
