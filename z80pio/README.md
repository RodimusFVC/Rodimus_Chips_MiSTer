# z80pio

## From the source header

```
 z80pio.sv — Z80 PIO (Z8420)
 Copyright (C) 2026 Rodimus
 Written from the Z80 PIO technical manual, checked against MAME devices/machine/z80pio.cpp.
 Register select as MAME: ba_sel = A0 (0 = port A, 1 = port B), cd_sel = A1 (0 = data, 1 = control).
 Modes 0 (output), 1 (input), 2 (port A bidirectional: the output side and ARDY / ASTB; the input handshake on
 port B's lines is not modelled) and 3 (bit control).
 Interrupts (Z80 mode 2, daisy chain), MAME z80pio.cpp behaviour, lockstep-verified against it (verify/).
```

## Files

| File | md5 |
|---|---|
| `rtl/z80pio.sv` | ff3a11ad (2026-12-12: interrupts + daisy chain) |
| `verify/` | `gen_ref.py` (builds `ref_z80.h` from `verify/mame/`: MAME's `z80daisy`, `z80ctc`, `z80pio` .cpp / .h, unchanged), `tb_top.sv`, `tb_z80pio.cpp`, `run_full.py`, `run_mutants.py`, `Makefile`; `ab/z80pio_2026-10-29.sv.orig` = the previous version, verbatim (md5 9d0cf061) |

Imported 2026-10-29 from `SegaSystem1-2` (`rtl/cpu/z80pio/`). The md5 listed here before (701fa926) was stale: the file
on disk until 2026-12-12 was 9d0cf061.

## Interface

Original ports unchanged (`clk`, `reset`, `cs`, `wr`, `ba_sel`, `cd_sel`, `din`, `dout`, `pa_in`, `pb_in`, `pa_out`,
`pb_out`, `pa_upd`, `pb_upd`, `astb_n`, `ardy`; parameter `RDY_LOW`). New 2026-12-12:

| Port | Dir | Tie when unused | |
|---|---|---|---|
| `bstb_n` | in | 1 | port B strobe; rising edge = transfer interrupt (mode 0 while BRDY, mode 1; with A in mode 2 while BRDY) |
| `iei` | in | 1 | daisy in: 1 = no higher-priority device under service. Chain top = 1 |
| `ieo` | out | - | daisy out, to the next device's `iei` |
| `int_n` | out | - | /INT; AND every chained device's `int_n` into the CPU's INT_n |
| `inta` | in | 0 | one clock at the start of the IM 2 acknowledge (M1 + IORQ) |
| `reti` | in | 0 | one clock when RETI (ED 4D) has been fetched |
| `ack_vector` | out | - | vector of the last acknowledge this PIO answered |
| `ack_oe` | out | - | 1 = this PIO answered the last `inta`: drive `ack_vector` on the CPU's data bus for that INTA cycle |

Contract (MAME parity, see the source header for the full list):
- vector register per port (control word, D0 = 0; kept through reset); interrupt control word (x7: enable, AND / OR,
  high / low, mask follows), enable word (x3), mask register. IP is set even while IE is low; reset keeps ICW bits 6:0.
- INT = no port under service and a port with IE and IP, gated by `iei`. **No nesting inside the PIO** (MAME): a port
  under service blocks both ports. `ieo` = `iei` and no port under service, and low during `inta` while requesting.
- `inta` with `iei` and INT: the first port with IP (A before B; IE not checked, as MAME) goes under service.
  `reti` with `iei`: the first port under service leaves service. Both act on the state before the clock; a strobe
  or mode 3 match in the same clock lands after them.
- Mode 3: logic equation evaluated every clock from the pins (MAME: on each port write), interrupt on its rising edge,
  not while that port is under service.
- New pins tied inactive: every original output identical to the 2026-10-29 version (A/B below).

Not modelled (unchanged from before): control-register read (FF; MAME returns ICW bits), the mode 1 input latch and
input-mode RDY on reads (`dout` follows the pins; there is no read strobe), BRDY output, mode 2 on port B (ours takes
the word, MAME ignores it), reset keeps a pending IOR / mask word wait in MAME but not here.

## Verification (sim only, 2026-12-12)

`verify/`: Verilator 4.204 lockstep against MAME's own `z80pio_device` / `z80ctc_device` / `z80_daisy_chain_interface`
(copied verbatim by `gen_ref.py`; shim = types, timers, devcb). `make quick` / `make full` / `make mutants`.

| Run | Clocks | Result |
|---|---|---|
| `ab`: new (pins inactive) vs 2026-10-29 version, every output + register, unconstrained stimulus | 5 x 20 M | 0 mismatches (6.0 M writes, 5,143 resets) |
| `mame`: one PIO vs MAME (daisy of one) | 5 x 20 M | 0 mismatches (1.19 M acks: A 715 k / B 477 k; IP sources: ASTB 632 k, BSTB 405 k, mode 3 335 k) |
| `daisyA`: PIO -> CTC vs MAME chain | 5 x 20 M | 0 mismatches (1.65 M acks, 155 k nested, 91 k with both devices pending) |
| `daisyB`: CTC -> PIO (senjyo's order) vs MAME chain | 5 x 20 M | 0 mismatches (1.62 M acks, 134 k nested, 51 k both pending) |
| mutants (`run_mutants.py`, 2 M each): 20 PIO + 6 CTC daisy-pin bugs | | 26 / 26 caught |

Each run checks every clock: all port registers (mode, next word, output, IOR, ICW, IE, IP, IUS, vector, mask, match,
ARDY outside mode 1, BRDY), INT (chain and line), IEO, the merged vector and "never two devices driving" at every
`inta`, data reads (modes 0 / 3), and the full CTC state in the chains. Stimulus constraints for pre-existing
differences (P1-P4 PIO, R1-R3 CTC) are listed at the top of `tb_z80pio.cpp` and counted in every run. Times: `full`
2 min 18 s, `mutants` 2 min (24-thread box, nice 19).

Status: 🟡 sim-verified; not yet in Quartus or on hardware. First interrupt user: Arcade-TehkanZ80 (senjyo / starforc
sub CPU: CTC -> PIO). Open: datasheet audit (none on disk): PIO-internal A-over-B nesting and IP-while-IE-low are MAME
behaviour, not checked against the Z8420.

## Fleet copies

- Different: SegaSystem1-2 (pool slot `z80pio_0`): the 2026-10-29 version (9d0cf061). Identical behaviour to this one
  with the new pins inactive; System 1 doesn't wire /INT. Moving it over = master pool type additions + ties.

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
