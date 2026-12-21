#!/bin/zsh
D=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes
for ND in 0 1; do for MD in 1 2 3; do
  echo "##### NMI_DELAY $ND MASK_DELAY $MD m2shift 5"
  $D/sweep_param.sh 0 nd${ND}md${MD} "-GNMI_DELAY=$ND -GMASK_DELAY=$MD" "+m2shift=5" 05-nmi_timing 10-even
done; done
