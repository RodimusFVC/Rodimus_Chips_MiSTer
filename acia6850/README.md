# acia6850

## From the source header

```
 acia6850.sv — Motorola MC6850 ACIA
 Copyright (C) 2026 Rodimus
 Ported from MAME devices/machine/6850acia.cpp (smf, BSD-3-Clause)

 Port mapping: MAME's event interface, one clk = one instant. Within one clk the events are applied in this order:
 pin levels (cts_n, dcd_n, rxd), bus write, bus read side effects, RxC rising edge, TxC edge.
   cs/wr/rs/din   write(): rs = 0 control_w, rs = 1 data_w
   cs/rd/rs/dout  read():  rs = 0 status_r, rs = 1 data_r (dout combinational for rs, side effects on the rd clock)
   rxc_ce  write_rxc(1): the RxC rising edge        txc_ce  write_txc(0): the TxC falling edge (transmitter's edge)
   txc_re  write_txc(1): TxC rising edge, optional (tie 0): only re-evaluates the IRQ line
   cts_n, dcd_n, rxd   pin levels      txd, rts_n   pin levels      irq_n   MAME's m_irq (pin, active low)
```

## Interface

`acia6850(clk, rst, cs, wr, rd, rs, din[7:0], dout[7:0], txc_ce, txc_re, rxc_ce, cts_n, dcd_n, rxd, txd, rts_n, irq_n)`,
one clock domain, no parameters. `wr` / `rd` are one-clock strobes (not together); `dout` is combinational for `rs`
(valid while `cs & rd`); read side effects land on the `rd` clock. `txc_ce` / `txc_re` / `rxc_ce` are one-clock pulses
per real clock edge (falling TxC / rising TxC / rising RxC) and alternate as a pin would. Sente SAC-1: one 500 kHz
clock feeds both TxC and RxC of both ACIAs, so per clock cycle: falling edge -> `txc_ce`, rising edge -> `txc_re` and
`rxc_ce` together. `cts_n` / `dcd_n` are levels (SAC-1: both tied low). `irq_n` = IRQ pin (SAC-1 main board: M6809
FIRQ). All divide ratios (/1 /16 /64), the 8 word formats, break, RTS control,
master reset, status / IRQ flags, overrun, framing / parity error, DCD interrupt sequence, CTS inhibit.

## Files

| File | md5 |
|---|---|
| `rtl/acia6850.sv` | bed05148 |

A core lists `rtl/acia6850.sv` in `files.qip`; no `.qip` of its own.

Written 2026-12-18 (new; no earlier copy in any core).

Verification: `verify/` + `REPORT.md` — Verilator lockstep against a C++ transcription of MAME `acia6850_device`
with one MC6850 datasheet rule on top (below), 0 divergences over 210 M clocks (incl. two-instance loopback);
36 / 36 mutation controls caught.

**Datasheet rule (2026-12-18, Motorola MC6850 data sheet in the 1983 8-Bit Microprocessor and Peripheral Data book, p3-500; replaces MAME):**
the status read reports RDRF = 0 while the DCD pin is high ("Data Carrier Detect being high also causes RDRF to
indicate empty"). MAME reports the flag unmasked. No effect with DCD tied low (SAC-1).

## Fleet users

- BallySenteSAC1 (main board ACIA at 9a04, sound board ACIA at 6000 / e000; both ends of the main <-> sound link)

## License

License: BSD-3-Clause (MAME-derived; the MAME copyright holder is credited). See `LICENSE`.
