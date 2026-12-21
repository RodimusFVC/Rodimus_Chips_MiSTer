#!/bin/zsh
D=/Work/Projects/Rodimus_Chips_MiSTer/rp2c0xsv/verify/nes
for K in 0 1 2 3 4 5; do
  echo "##### mcinit $K  (NMI_DELAY 0, MASK_DELAY 1, m2shift 5)"
  $D/sweep_param.sh 0 nd0md1 "-GNMI_DELAY=0 -GMASK_DELAY=1" "+m2shift=5 +mcinit=$K" ppu_vbl_nmi/rom_singles/0 ppu_vbl_nmi/rom_singles/10 vbl_nmi_timing 2-nmi_and_brk 3-nmi_and_irq
done
