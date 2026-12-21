# cem3394

## From the source header

```
 cem3394.sv -- Curtis CEM3394 synthesizer voice (VCO + wave shaper + VCF + VCA), VOICES voices time-multiplexed
 Copyright (C) 2026 Rodimus
 Ported from MAME devices/sound/cem3394.cpp (Aaron Giles, m1macrophage, BSD-3-Clause) and the va_vco / va_vcf /
 va_vca / flt_rc devices it is built from (m1macrophage, Olivier Galibert, Derrick Renaud, Couriersud, BSD-3-Clause)

 Port mapping: MAME's set_voltage() CV inputs are the board's DAC writes (wr + voice + rsel + 12-bit dac code,
 voltage = code * 8/4096 - 4). One 36-bit micro-programmed lane shared by all voices; per-voice state in RAM.
```

## Interface

`cem3394 #(VOICES = 6, FS_DIV = 1000)(clk, rst, wr, voice[2:0], rsel[2:0], dac[11:0], ext_in[15:0], cal_restart,
cal_stop, smp, voice_out[VOICES*16-1:0], mono_out[15:0], cal_max[35:0], cal_tick, cal_active, ovf)`, one clock domain
(40 MHz assumed by the generated tables).

- `wr` (one clk) queues a DAC write: `rsel` 0 VCO freq, 1 final gain, 2 filter resonance, 3 filter freq, 4 mixer
  balance, 5 mod amount, 6 pulse width, 7 wave select (Sente 6VB register order). One queued write is applied per
  audio frame (FIFO, 32 deep); `voice >= VOICES` is dropped; a full FIFO drops the write and sets sticky `ovf`.
- Output: one signed 16-bit sample per voice per frame (`voice_out[16*v +: 16]`), mono = the board's 0.5 mono sum,
  all changing together on the one-clk `smp` pulse. Frame = FS_DIV clk (25 us at the default, Fs = 40 kHz).
- `ext_in` signed 16-bit, +-32768 = +-1.0, sampled once per frame (the board's noise stream through its highpass).
- Calibration (counter-0 path): `cal_max` = NCO step word of the fastest live source (VCO freq, or filter freq
  with resonance > 3, only voices with final gain > 0.1). `cal_restart` arms a restart taken at the next frame start
  with an empty write FIFO; then `cal_tick` pulses once per period (first tick one full period after the load) while
  `cal_active`. `cal_stop` stops it (wins over a same-clk restart).
- `FS_DIV` must match the value the tables were generated for (`CEM_FS_DIV`, default 1000).

## Files

| File | md5 |
|---|---|
| `rtl/cem3394.sv` | 003ab373 |
| `rtl/cem3394_gen.sv` (generated: micro-code, constants, tables) | a63370dc |

A core lists both in `files.qip`; no `.qip` of its own. `verify/gen_cem3394.py` regenerates `cem3394_gen.sv` and
`verify/cem_prog.h` (env `CEM_FS_DIV`).

Written 2026-12-18 (new). Verification: `verify/` + `REPORT.md`.

## Fleet users

- BallySenteSAC1 (6 voices, Sente 6VB: r_vco 301k, c_vco 2 nF, c_vcf 33 nF, c_ac 10 uF baked into the tables)

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
