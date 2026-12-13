# z80pio — status

2026-12-12: Z80 mode-2 interrupts + daisy chain (`bstb_n`, `iei`, `ieo`, `int_n`, `inta`, `reti`, `ack_vector`,
`ack_oe`) added and sim-verified (README "Verification"): A/B vs the 2026-10-29 version 0 mismatches with the new pins
inactive; MAME lockstep single PIO and both chain orders with the CTC 0 mismatches (5 x 20 M each); mutants 26 / 26.
Not yet in Quartus / on hardware. Next: first build in Arcade-TehkanZ80 (senjyo sub CPU, chain CTC -> PIO) once the
master pool types carry the new fields; SegaSystem1-2 moves over with the new inputs tied (bstb_n 1, iei 1, inta 0,
reti 0).
Resume: `make -C verify quick` (4 x 2 M clocks), `make -C verify full`, `make -C verify mutants`.
