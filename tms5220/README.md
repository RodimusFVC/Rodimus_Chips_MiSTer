# tms5220

TI TMS5220 speech synthesizer: the Speak External (FIFO) path, a SystemVerilog port of MAME 0.289 `tms5220.cpp`
(default build, analog output via `clip_analog`), bit-exact against MAME sample for sample. `tms5220_rsws` puts it
behind the real chip's /RS /WS pins for boards that drive those from a PIA or latch.

## From the source header

```
 tms5220.sv -- TMS5220 speech synthesizer, Speak External (FIFO) path.
 Ported from MAME src/devices/sound/tms5220.cpp (default build, analog output via clip_analog,
 instant data_w / status_r). Tables: tms5220_tables.vh, generated from MAME tms5110r.hxx.
 One ce_sample = one sample (TMS clock / 80): bit-serial frame parse, one shared multiplier for the
 20 lattice products; CPU accesses wait for the sequencer so they land between samples.
 No VSM: Speak / Read Byte read all ones (as MAME with no VSM attached).
```

## Files

| File | md5 | Use |
|---|---|---|
| `rtl/tms5220.sv` | a38eed4c | the chip: bus-style `wr` / `rd` strobes (MAME `data_w` / `status_r`), `ce_sample` = TMS clock / 80 |
| `rtl/tms5220_tables.vh` | 0bd8d2f6 | `` `include``d by `tms5220.sv`; keep it in the same folder |
| `rtl/tms5220_rsws.sv` | 2ea096b3 | pin front end: `rs_n` / `ws_n` / `d_in` / `d_out` / `ready_n` / `int_n`, MAME's /RS /WS I/O timing (READY low 16 TMS clocks on a write, ~13 us on a read), sample enable from `CLK_HZ` / `TMS_HZ`, `pause` |

Pool type (master `chip_pool_pkg`): `tms5220rsws_i_t` / `tms5220rsws_o_t` for `tms5220_rsws` (`CLK_HZ`, `TMS_HZ`
stay instance parameters). A board that uses the bus-style `tms5220` directly has no master type yet.

Unified 2026-11-05 from the fleet's two copies: PolePosition `rtl/sound/tms5220.sv` (this file, byte-identical) and
Exidy `rtl/sound/tms5220.sv` (the same code with the comments stripped: master `codediff.py` CODE IDENTICAL); the
tables were byte-identical in both; `tms5220_rsws.sv` is Exidy's (its only copy).

## Verify

`verify/`: `make check` regenerates the tables from MAME's `tms5110r.hxx` (must equal `rtl/tms5220_tables.vh`),
extracts MAME's `tms5220.cpp` member functions verbatim into an oracle (`gen_oracle.py`) and runs the RTL against it
in lockstep on 28 s of captured Pole Position bootleg (`polepos2bi`) speech traffic: every sample, the status byte and
/INT. 2026-11-05 (here): tables identical; 209,790 samples, 0 sample / 0 status / 0 INT mismatches. Mutation check: a
one-LSB change to the unvoiced excitation gives 435 sample mismatches. `tms5220_rsws` is not in the rig (pin timing
is Exidy's port of MAME's `rsq_w` / `wsq_w`).

## Fleet copies

- Identical (`rtl/rodimus/tms5220/`, all through `tms5220_rsws`, 2026-11-11): Qix (sndPIA2; no Qix game sends it
  anything; HW 2026-11-05), Exidy (Victory speech; moved from `rtl/sound/`, regression byte-identical), PolePosition
  (bootleg speech, HW OK 2026-11-11 with READY -> Z80 WAIT_n).
- **Gotcha (HW 2026-11-11):** `tms5220_rsws` only takes a byte while /WS (or /RS) stays low for the chip's latency
  and signals it on `ready_n`. A CPU board must hold the cycle on READY (Z80: `WAIT_n = ~ready_n`); without it every
  byte is lost (polepos2bi went silent). Pole Position's bootleg = Z80 I/O port 00, wait on READY.
- Different: -

## License

BSD-3-Clause (port of MAME `tms5220.cpp`; tables from `tms5110r.hxx`). See `LICENSE`.

## TMS5200 variant (2026-12-12, for BallyMidwayMCR Squawk n Talk)

Parameter `TMS5200` (default 0 = TMS5220, unchanged) on `tms5220` and `tms5220_rsws`: 1 selects MAME's
`T0285_2501E_coeff` pitch and LPC tables (MAME picks only the coefficient set by variant; `gen_tables.cpp` checks that
energy, chirp, interpolation and the bit layout equal the TMS5220's). The tables file gains `t5200_pitch` / `t5200_k`
(its first 333 lines regenerate unchanged). `make check` runs both: polepos2bi traffic, 209,790 samples, TMS5220 0 / 0 /
0 and TMS5200 (oracle on `T0285_2501E_coeff`) 0 / 0 / 0 sample / status / INT mismatches; the two outputs differ
(non-idle 71,006 vs 69,544). PolePosition / Qix / Exidy copies: same behaviour at the default, resync when convenient.

## tms5220_rsws: clocks above 53.7 MHz (2026-12-12)

`CLK_HZ * 80` (sample modulus) and `16 * CLK_HZ` (write READY timer) were 32-bit int / 30-bit products: at 80 MHz
(BallyMidwayMCR) the modulus wrapped to 2,105,032,704 and the chip ran at 24.3 kHz instead of 8 kHz ("Donald Duck",
HW). Now 64-bit constants, 36-bit accumulators. Bench (scratch, old vs new side by side, random /RS /WS traffic, 4 M
clocks): 80 MHz 8,000.0 Hz (old 24,320); 20 M / 22.578 M / 49.152 M / 42.954545 M (Qix, Exidy, PolePosition, Atari68K):
0 clocks where pins or audio differ.
