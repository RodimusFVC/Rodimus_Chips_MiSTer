# z80ctc

## From the source header

```
 z80ctc.sv -- Z80 CTC (Z8430): 4 channels + daisy-chain IRQ
 Copyright (C) 2026 Rodimus
 Port of MAME src/devices/machine/z80ctc.cpp (license:BSD-3-Clause, copyright-holders: Wilbert Pol)
 NOT YET CHECKED AGAINST THE ZILOG Z80 CTC DATASHEET. Behaviour follows MAME, including its quirks
 (listed in the header). zc_to: ZC/TO pulse per channel at each terminal count.
 Daisy chain (2026-12-12): iei / ieo / ack_oe, lockstep-verified against MAME z80ctc.cpp + z80daisy.cpp.
```

## Files

| File | md5 |
|---|---|
| `rtl/z80ctc.sv` | db5cd12d (2026-12-12: daisy-chain pins) |
| `verify/` | `gen_ref.py` (builds `ref_z80ctc.h` from `verify/mame/`: MAME's `z80daisy`, `z80ctc` .cpp / .h, unchanged; same script as `z80pio/verify`), `tb_top.sv`, `tb_z80ctc.cpp`, `run_full.py`, `run_mutants.py`, `Makefile`; `ab/z80ctc_2026-10-31.sv.orig` = the previous version, verbatim (md5 23a36930) |

Imported 2026-10-31 from `BallyMidwayMCR` (`rtl/cpu/z80ctc/ldv_z80ctc.sv`, module renamed `ldv_z80ctc` -> `z80ctc`,
header rewritten; code otherwise identical).

## Interface

Unchanged ports: `clk`, `reset_n`, `ce`, `wr_stb`, `wsel`, `wdata`, `rsel`, `dout`, `trg`, `trg_en`, `inta`, `reti`,
`int_n`, `ack_vector`, `zc_to`. New 2026-12-12:

| Port | Dir | Tie when unused | |
|---|---|---|---|
| `iei` | in | 1 | daisy in: 1 = no higher-priority device under service. Chain top / no chain = 1 |
| `ieo` | out | - | daisy out, to the next device's `iei` |
| `ack_oe` | out | - | 1 = this CTC answered the last `inta`: drive `ack_vector` on the CPU's data bus for that INTA cycle |

Contract: INT = a channel pending ahead of the first channel under service, gated by `iei` (channel 0 highest;
channels nest). `ieo` = `iei` and no channel under service, and low during `inta` while requesting. `inta` with `iei`
and INT: the first pending channel goes under service, `ack_oe` <= 1 (else 0); `ack_vector` is latched at every
`inta`. `reti` with `iei`: the first channel under service leaves service. `inta` / `reti` act on the state before
the clock; a terminal count or trigger in the same clock lands after them (a new request).

Changed vs the 2026-10-31 version, only under acknowledge (with `iei` = 1 and no `inta` / `reti` it is identical, A/B
below): (1) a channel under service no longer drives INT for its own new terminal count before RETI (the old version
ORed channel 0's request in unconditionally; MAME doesn't); (2) an `inta` that finds no request changes nothing;
(3) a terminal count in the same clock as the `inta` that acknowledges that channel stays pending (old: lost).

## Verification (sim only, 2026-12-12)

Verilator 4.204 lockstep against MAME's own `z80ctc_device` in a `z80_daisy_chain_interface` (copied verbatim;
`attotime` = integer CTC clocks, MAME's timer rules). `make quick` / `make full` / `make mutants`.

| Run | Clocks | Result |
|---|---|---|
| `ab`: new (`iei` 1, no `inta` / `reti`) vs 2026-10-31, every output + every register | 5 x 20 M | 0 mismatches (4.0 M writes, 508 resets, 600 k ZC/TO) |
| `mame`: new vs MAME, CPU-like acks / RETI | 5 x 20 M | 0 mismatches (491 k acks, 743 k ZC/TO) |
| `mameold`: 2026-10-31 version vs MAME (control) | 5 x 20 M | FAILS on every seed (INT while channel 0 is under service) |
| `aback`: old vs new under acknowledge (informative) | 20 M | 94,449 clocks differ (the three changes above) |
| mutants (`run_mutants.py`, 2 M each) | | 12 / 12 caught; the `iei` gating mutants are in `z80pio/verify` (6 / 6, chains) |

The chains PIO -> CTC and CTC -> PIO are verified in `z80pio/verify` (5 x 20 M each, 0 mismatches). Times: `full`
23 s, `mutants` 40 s.

Pre-existing RTL-vs-MAME differences found by the rig (unchanged here; the bench steers around them, counted):
- R1 timer read-back on the clock the prescaler wraps (and at start / reload): MAME's remaining-time formula reads
  one more than the real counter.
- R2 a control word to a running timer: MAME keeps the old period and count until the next constant; the RTL's counter
  follows a new prescaler / counter-mode bit at once (and a reset-write stores R1's value in MAME).
- R3 counter -> timer with D2 and no D1: the RTL times the old count at once (its run flag survives from counter
  mode); MAME waits for the constant.
- Reset: MAME keeps the vector, the channel counts and the trigger levels; the RTL clears them (bench resets once).

Status: 🟡 sim-verified daisy chain; not yet in Quartus or on hardware with these pins. Open: Zilog datasheet audit
(none on disk), which decides R1-R3 (the RTL's real counter is likely the hardware behaviour).

## Fleet copies

- Different: BallyMidwayMCR (`rtl/cpu/z80ctc/ldv_z80ctc.sv`, the 2026-10-31 code; moves over in its standards pass
  with `iei` tied 1); LaserdiscGames (`rtl/ldp/ldv1000_fw/ldv_z80ctc.sv`: same code without `zc_to`).

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
