# Quartus 17 size / timing test (old mb88 vs mb88sv)

Project `mb88_qtop.qpf` (5CSEBA6U23I7, 49.152 MHz = the fleet users' highest clock, `mb88_qtop.sdc`), sources in
`files.qip`, top `mb88_qtop.sv` (IRQ_ENTRY_STALL = 3, program byte from registered pins, ena = clk / 4).
Revisions: `mb88_qtop_old` (the old Dar-derived `mb88`), `mb88_qtop_new` (`mb88sv`, macro `MB88_NEW`).

```bash
quartus_sh --flow compile mb88_qtop -c mb88_qtop_old
quartus_sh --flow compile mb88_qtop -c mb88_qtop_new
```

Result 2026-12-11 (default seed; Fmax over fitter seeds 1-4 in brackets):

| | ALMs | registers | MLAB bits | slack @ 49.152 MHz | Fmax |
|---|---|---|---|---|---|
| old `mb88` | 656 | 766 | 0 | +8.583 ns | 85.0 MHz (76.4 / 85.0 / 82.2 / 81.1, mean 81.2) |
| `mb88sv` | 465 | 258 | 1,024 | +10.284 ns | 99.4 MHz (99.4 / 100.1 / 99.7 / 86.7, mean 96.5) |

The difference is the data RAM: 512 flip-flops with a 128-way read mux and write broadcast in the old chip, two
128 x 4 MLAB copies (one write port, asynchronous read) in mb88sv.
