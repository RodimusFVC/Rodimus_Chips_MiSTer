# adc0808

## From the source header

```
 adc0808.sv -- ADC0808 / ADC0809 8-bit A/D converter with 8-channel multiplexer
 Port of MAME src/devices/machine/adc0808.cpp (license:BSD-3-Clause, copyright-holders: Dirk Best).
 MAME's cycle timer runs in ADC clocks from the moment of each event; here it is a countdown in fabric clocks,
 DIV fabric clocks per ADC clock: "one ADC clock from now" = DIV, the conversion = 64 x DIV, "never" = 0.
```

## Interface

`adc0808 #(DIV)(clk, reset, start, ale, aos, rd, addr[2:0], vin[63:0], dout[7:0], eoc, eoc_ff)`, one clock domain.

| Port | Meaning |
|---|---|
| `DIV` | fabric clocks per ADC clock (1-1023). Food Fight 36.288 MHz / 756 kHz = 48; Escape 42.954545 MHz / 894.886 kHz = 48 |
| `start` | START pin, level (`start_w`): rising -> conversion START; falling -> timer re-armed to one ADC clock (any state) |
| `ale` + `addr` | 1-clk strobe: latch the channel (`address_w`) |
| `aos` + `addr` | 1-clk strobe: `address_offset_start_w` / `address_data_start_w` (start high, latch, start low in one clock) — what both Atari boards do |
| `rd` | 1-clk strobe: data read (`data_r`), clears `eoc_ff` |
| `vin` | channel n = `vin[8n +: 8]`; tie unconnected channels to `8'hFF` (MAME's default) |
| `dout` | the SAR register (`data_r` value; holds the first sample during a conversion, the result after it) |
| `eoc` / `eoc_ff` | EOC pin; EOC flip-flop (MAME `eoc_ff` callback: set at the end, cleared by a read) |
| `reset` | power-on state (MAME `device_start`; the device has no `device_reset`). No declaration initialisers: hold `reset` at power-up |

Per clock, in this order: timer step, `rd`, `start`, `ale`, `aos` (`verify/adc_ref.h` uses the same order).

## Files

| File | md5 |
|---|---|
| `rtl/adc0808.sv` | a84f1c91 |

Written 2026-11-22 (new; not the ADC0804 — different pins, protocol and timing; see `REPORT.md`).

## Verification

`verify/`: `adc_ref.h` (MAME transcription), `ref_selftest.cpp` (reference vs hand-derived MAME timings, g++ only),
`tb_top.sv` + `tb_adc.cpp` (Verilator lockstep, DIV 1 / 2 / 3 / 48), `run_mutants.py` (16 single-bug controls),
`Makefile`. Status (`REPORT.md`): lint clean on Verilator 4.204 and 5.052, lockstep 0 divergences, 0 coverage holes,
16 / 16 mutants caught. Not yet in Quartus / on hardware.

## Fleet copies

- Atari68K (Food Fight, pool slot `adc_0`); Escape planned.

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holders are credited). See `LICENSE`.
