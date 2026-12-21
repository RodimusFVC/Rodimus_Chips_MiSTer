#!/bin/zsh
# usage: sweep_param.sh <MODEL> <tag> "<-G flags>" "<plusargs>" <rom substr ...>
# builds the harness with the -G flags into nes/m<MODEL>p_<tag> and runs the ROMs on it
M=$1; T=$2; G=$3; A=$4; shift 4
S=/Work/Projects/verilator_local_files/rp2c0xsv/nes
[[ -x $S/m${M}p_$T/nes_tb ]] || EXTRA_G="$G" /Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes/run_nes_build.sh $M 0 $S/m${M}p_$T > /dev/null || exit 1
NES_ARGS="$A" NES_TAG="_t" python3 -B -I /Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes/run_roms.py $M _$T "$@" 2>&1
