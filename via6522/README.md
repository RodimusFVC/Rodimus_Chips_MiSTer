# via6522

## From the source header

```
 via6522.sv -- 6522 VIA (Versatile Interface Adapter): two 8-bit ports with CA1/CA2/CB1/CB2 control lines,
 two 16-bit timers, an 8-bit shift register, interrupt logic
 Port of MAME src/devices/machine/6522via.cpp (license:BSD-3-Clause, copyright-holders: Peter Trauner,
 Mathis Rosenhauer), MAME 0.289.

 One clock domain: clk + ce (one pulse per phi2 / E cycle). Per ce cycle, in this order (verify/via_ref.h, the
 MAME transcription it is checked against, uses the same order):
   1. the timers due this cycle (MAME's timer callbacks: T1, T2, CA2 pulse end, delayed SR IRQ, shift clock),
   2. the bus access (cs: read side effects / write) -- dout is the read value after step 1,
   3. the pins, sampled once per ce: PA, PB (PB6 falling edge counts T2), CA2, CB2, CA1, CB1 (CB1 clocks the
      shift register in modes 0, 3, 7 -- MAME also shifts in on CB1 rising edges in mode 0),
   4. res (RES pin = MAME device_reset): the bus is ignored, the state after steps 1 and 3 is reset.
```

The whole chip as MAME models it: the 16 registers (ORB / IRB, ORA / IRA, DDRB, DDRA, T1C-L / H, T1L-L / H,
T2C-L / H, SR, ACR, PCR, IFR, IER, ORA without handshake), input latching on CA1 / CB1, every CA2 / CB2 mode
(input edges, independent interrupt, handshake, pulse, fixed), T1 one-shot / free-run with PB7, T2 one-shot /
PB6 counting / 8-bit in the shift-register T2 modes, the shift register in all 8 ACR modes (incl. MAME's CB1 shifting
in mode 0), IFR / IER / IRQ, and MAME's exact cycle timing of timers and read side effects. MOS 6522 / R65C22 /
R65NC22 / W65C22S are one device in MAME (no variant differences), so they are one module here.

## Interface

`via6522(clk, rst, ce, res, cs, rw, rs[3:0], din[7:0], dout[7:0], irq_n, pa_i, pa_o, pa_oe, pb_i, pb_o, pb_oe,
ca1, ca2_i, ca2_o, ca2_oe, cb1_i, cb1_o, cb1_oe, cb2_i, cb2_o, cb2_oe)`, one clock domain, no parameters.

| Port | Meaning |
|---|---|
| `rst` | power-on state (MAME `device_start` + `device_reset`), any clock, active high. T1 latch $B5F3, T2 latch $FFFF, counters running from there; the pin trackers take the pins' current levels (no edge when `rst` drops). No declaration initialisers: hold `rst` at power-up |
| `ce` | one pulse per phi2 / E cycle (Atari System 1: the 6502's 1.79 MHz enable). Everything below is sampled on `ce` |
| `res` | the RES pin, active high (MAME `device_reset`): clears ORA / ORB / DDRs / latches / PCR / ACR / IFR / IER, CA2 / CB1 / CB2 high, PB7 high, stops the timers and the shift clock; leaves the T1 / T2 counts running, the T1 / T2 latches and the SR. Bus accesses are ignored while it is high. System 1: the sound-reset latch bit (`m_via->reset()`) |
| `cs`, `rw`, `rs`, `din` | bus access at this `ce`: `cs` = CS1 & /CS2 decode, `rw` 1 = read. Read side effects (IFR clears, CA2 handshake / pulse, SR restart) and writes take effect at the `ce` edge |
| `dout` | the value a read of `rs` returns at this `ce` (combinational from the state and `rs`; stable between `ce` pulses) |
| `irq_n` | /IRQ, low while any IFR flag is enabled in IER (= IFR bit 7) |
| `pa_i` / `pb_i` | pin levels (MAME `write_pa` / `write_pb`). IRA returns `(ORA \| ~DDRA) & pa_i` (output bits read back AND'ed with the pins, MAME's "real 6522" path); IRB returns ORB for output bits, `pb_i` for inputs, PB7 = T1 output while ACR7. A board copying a MAME read handler (System 1: `tms5220 status_r` on PA) feeds `pa_i = handler \| pa_oe` |
| `pa_o` / `pa_oe` | `(ORA & DDRA) \| ~DDRA` (= MAME's `output_pa` value: undriven bits read 1), `DDRA` |
| `pb_o` / `pb_oe` | `(ORB & DDRB) \| ~DDRB`, bit 7 = T1's PB7 output while ACR7 (= MAME `output_pb`); `DDRB`, bit 7 also set while ACR7 |
| `ca1` | CA1 input: active edge per PCR0 sets IFR1, latches PA (ACR0), ends a CA2 handshake |
| `ca2_i` / `ca2_o` / `ca2_oe` | CA2: input edges per PCR3-1; output (`ca2_oe` = PCR3) handshake / pulse / fixed level |
| `cb1_i` / `cb1_o` / `cb1_oe` | CB1: input edges per PCR4 (latch PB with ACR1), external shift clock in SR modes 0, 3, 7; output = shift clock in SR modes 1, 2, 4, 5, 6 (`cb1_oe`) |
| `cb2_i` / `cb2_o` / `cb2_oe` | CB2: input edges per PCR7-5, shift-in data (SR modes 1-3); output in SR modes 4-7 (shift data) or SR mode 0 with PCR7 (handshake / "pulse" / fixed), `cb2_oe` |

The `*_oe` enables are the datasheet's pin directions (MAME has none; checked against the same formula). The chip
never loops its own outputs back: a board where CB1 / CB2 are wired pins drives `cb1_i` / `cb2_i` itself.

Timing (MAME): T1 and T2 interrupt N + 2 cycles after the counter-high write (latch N). T1 reads N in the cycle
after the write, then N-1 ... 0, $FFFF (the interrupt cycle), N ... in both modes; T2 reads N ... 0, $FFFF (the
interrupt cycle) and keeps counting down. CA2 pulse mode =
one cycle low after an ORA access. The internal-clock shift modes put a CB1 edge every 1 cycle (phi2 modes) or
T2LL + 2 cycles (T2 modes); the SR flag comes on the 8th rising edge (shift out), one cycle after it (shift in under
T2 / phi2), at once on the 8th shifting CB1 edge (modes 3, 7). Differences from datasheets and the one change to MAME:
`REPORT.md`.

## Files

| File | md5 |
|---|---|
| `rtl/via6522.sv` | 5338596f |

Written 2026-11-24 (new; our own port of the MAME device).

## Verification

`verify/`: `via_ref.h` (MAME transcription, one marked change RULE-1), `ref_selftest.cpp` (reference vs
hand-derived MAME timings, g++ only), `tb_top.sv` + `tb_via.cpp` (Verilator lockstep, 2 instances: `ce` every
clock / random `ce` with garbage inputs between), `run_mutants.py` (49 single-bug controls), `Makefile`. Status
(`REPORT.md`): lint clean on Verilator 4.204 and 5.054, lockstep 0 divergences (directed 2.32 M clocks + 8 seeds x
4 M clocks, x 2 instances), 0 coverage holes (132 gates per instance), 49 / 49 mutants caught (also 49 / 49 with
only the chip's outside compared). Quartus 17.0 standalone (5CSEBA6U23I7, registered test top, 96 MHz constraint
met in all corners): 467 ALMs, 306 registers, 1 DSP (the T2 8-bit delay multiply), 0 M10K; fmax 105.1 MHz (slow
100C) / 98.3 MHz (slow -40C). Not yet in a core / on hardware.

## Fleet copies

- None yet. Atari System 1 planned (speech boards: VIA at 1000-100F, TMS5220C data on PA, WS / RS / ready / int /
  frequency select on PB; RES from the sound-reset latch bit).

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
