# s14001a

SSi / TSI S14001A ("CRC", Custom ROM Controller) speech synthesizer: 2-bit delta-modulation speech from an external
4K x 8 ROM, word select C0-C5, START / BUSY, 4-bit DAC. Own design from the behaviour of MAME
`sound/s14001a.cpp` (BSD-3-Clause, Ed Bernard, Jonathan Gevaryahu, hap; thanks-to Kevin Horton), which models the
chip's two-phase state machine register by register; every register of both phases is mirrored.

## Ports

| Port | Dir | |
|---|---|---|
| `clk` | in | fabric clock |
| `rst` | in | power-on clear (MAME device_start zero-fill, output 7) |
| `ce` | in | one strobe per half cycle of the chip clock (= one MAME `Clock()`; MAME's stream runs at the device clock). The board makes it from its own divider (Berzerk: 2.5 MHz / (9..16) / 8) |
| `word[5:0]` | in | C0-C5 level, read in the WORDWAIT state (the board keeps its latch) |
| `start` | in | START pin level: a rising edge forces WORDWAIT (MAME `start_w`); a ce in the same clk runs first, with the old level |
| `rom_a[11:0]` | out | ROM address pins (change on phase 2) |
| `rom_q[7:0]` | in | byte at `rom_a`, valid by the next `ce` (any synchronous ROM) |
| `busy` | out | BUSY, active high (MAME `busy_r`) |
| `dout[3:0]` | out | DAC code 0..15, 7 = rest (MAME output = `dout - 7`) |
| `romen` | out | ROM enable = phase 1 (MAME `romen_r`) |

Pool type (master `chip_pool_pkg`, 2026-12-02): `s14001a_i_t` / `s14001a_o_t`.

## Verification (`verify/`, 2026-12-02)

Lockstep against MAME's own code: `gen_ref.py` copies the helpers, `Clock`, `ReadMem`, `data_w`, `start_w`, `busy_r`,
the state enum and the register members verbatim from `verify/mame/` (unmodified MAME sources) into `ref_s14001a.h`.
Every fabric clock the bench compares all registers of both phases, the carries, the START latch and the pins.

- `make full`: directed (every word 0-63 to the end, START held over chip clocks, restarts mid-word) + 8 x 100 M random
  clocks (random ROM, START pulses / holds / restarts in PLAY, word changes, power cycles): 26.4 G compares,
  0 mismatches, 0 coverage holes (22 bins: every state, voiced / unvoiced / silence, mirrored quarter, both output
  clamps, repeat and length carries, stop -> DELAY, START on a ce clock, ...).
- `make mutants`: 29 / 29 single-point RTL bugs caught. Equivalent mutants found and replaced are listed in
  `run_mutants.py`.
- Lint clean on Verilator 4.204 (`make lint`).

Hardware: in Quartus 17 and on MiSTer 2026-12-02 (Exidy core, Stern Berzerk / Frenzy / Moon War): speech "really great" on every set (owner).

## Not modelled

- The DAC's analog output (below ground on the real chip) and any board filter: the board scales `dout - 7`.
- TEST pin; the DIGITAL OUT pins' possible input use on alternate cycles (MAME: unknown).

## Files

| File | md5 |
|---|---|
| `rtl/s14001a.sv` | 97ac83da |

## Fleet copies

- Identical: Exidy (`rtl/rodimus/s14001a/`, Stern Berzerk / Frenzy / Moon War board)
- Different: -

## License

BSD-3-Clause (MAME-derived behaviour). See `LICENSE`.
