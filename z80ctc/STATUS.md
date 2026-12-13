# z80ctc — status

2026-12-12: daisy-chain pins (`iei`, `ieo`, `ack_oe`) added and sim-verified (README "Verification"): A/B vs the
2026-10-31 version 0 mismatches with `iei` 1 and no `inta` / `reti`; MAME lockstep 0 mismatches (5 x 20 M); the old
version fails the same lockstep (INT while channel 0 is under service: fixed); mutants 12 / 12 (+ 6 / 6 `iei` mutants
in `z80pio/verify`). Not yet in Quartus / on hardware with these pins. Open: Zilog datasheet audit (R1-R3 in README).
Resume: `make -C verify quick` (2 x 2 M clocks), `make -C verify full`, `make -C verify mutants`.

**Fleet copies (checked 2026-12-12):** BallyMidwayMCR carries the OLD chips copy (`rtl/rodimus/z80ctc/z80ctc.sv`
md5 23a36930), and MCR runs its CTCs in IM 2. The new version changes behaviour **under acknowledge** (channel 0
no longer ORed into INT while in service; an empty `inta` leaves state alone; a terminal count in its own ack clock
stays pending). MCR is HW-validated: do not sync it in silently. Moving MCR over = owner's call + an MCR regression
(and `iei` tied 1, or its interrupts die). First user of the new version: TehkanZ80.
