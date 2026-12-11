# ay8910sv

General Instrument **AY-3-8910 / AY-3-8912 / AY-3-8913** and Yamaha **YM2149** PSG: three square-wave tones, one noise
generator, one envelope generator, two 8-bit I/O ports; `TYPE` 4 = AY-3-8910 or YM2149 chosen at run time. Own
SystemVerilog design, written 2026-11-26 to replace jotego's jt49 across the fleet. Behaviour is MAME 0.289
`ay8910.cpp`'s, proved by a lockstep against MAME's own code (see Verify: 236.9 M chip-clock steps x 12 configurations,
0 mismatches; 45 / 45 mutants).

## Files

| File | md5 | |
|---|---|---|
| `rtl/ay8910sv.sv` | 3674208c | the chip (one module) |
| `rtl/ay8910sv_fleet.sv` | 05368b49 | wrapper on the pool types `chip_pool_pkg::ay8910_i_t` / `ay8910_o_t` (`i.ym` -> `ym`) |

A core lists `rtl/ay8910sv.sv` (and the wrapper if it uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Parameters

| Parameter | Default | |
|---|---|---|
| `TYPE` | 0 | 0 AY-3-8910, 1 AY-3-8912 (port A only), 2 AY-3-8913 (no ports, BC2 tied high inside), 3 YM2149, 4 AY-3-8910 or YM2149 chosen at run time by `ym` (see TYPE 4) |
| `PORTA_PINS` | 0 | **read-back of register 14.** 1 = the read returns `ioa_in` and also stores it into register 14 (MAME: the board has a port A read callback). 0 = the read returns register 14 (no read callback). Either way, whatever the port direction. |
| `PORTB_PINS` | 0 | the same for port B / register 15 (ignored on the 8912 / 8913, which have no port B: always the register) |
| `MIX3D` | 0 | 0 = `mix` is the sum of the three `ch_val`; 1 = `mix` is the tied-outputs value (MAME `AY8910_SINGLE_OUTPUT`; AY types only, `mix` = 0 on the YM2149 and on TYPE 4 while `ym` = 1) |
| `VOL_TAB`, `ENV_TAB`, `TAB3D` | 0 | output tables (see Outputs). All zero = built-in: MAME's default flags (legacy output, 1 kOhm loads) for the type; tied outputs: `AY8910_SINGLE_OUTPUT`, 1 kOhm. Other flags / loads: `verify/gen_tables.py params` prints the override. TYPE 4: `VOL_TAB` / `ENV_TAB` must stay 0, `TAB3D` = the AY side's tied outputs (see TYPE 4). |

YM2149 differences (all from MAME): 32-step envelope with a step every period samples (AY: 16 steps every 2 x period),
its own volume / envelope tables, register read-back not masked. The 8912 / 8913 read back all 8 bits of every register
too (MAME masks only for the AY-3-8910 device).

### TYPE 4: AY-3-8910 or YM2149 at run time

For a core with one rbf for games on either chip (Technos6502: bogeyman / dogfgt / ssozumo YM2149, mystston / tagteam /
matmania AY-3-8910). `ym` = 0 behaves exactly as TYPE 0 (AY-3-8910: read-back masks, 16-step envelope at 2 x period,
AY tables, tied output), `ym` = 1 exactly as TYPE 3 (YM2149). Both have ports A and B. TYPE 0-3 ignore `ym` and are
unchanged (the select folds to a constant).

- **When `ym` may change:** it is taken while `rst` is high; the value in the last `rst` clk holds until the next reset,
  and changes outside `rst` have no effect (a 1-bit latch). MAME fixes the device type per machine, so a type change
  only means something at a machine start: drive `ym` from the game select and let the pool reset (asserted on every
  game load) take it. After such a reset the chip is in that type's reset state; registers 14 / 15 keep their value,
  as on every reset.
- **Power-up without a reset** = the AY-3-8910 (ym 0). Reset once with `ym` set before use (fleet cores hold `rst`
  during the ROM download).
- **Tables:** `VOL_TAB` / `ENV_TAB` must be 0: the built-in tables (MAME default flags, legacy, 1 kOhm) of the chip `ym`
  selects. A non-zero one stops elaboration (missing module `ay8910sv_TYPE4_takes_no_VOL_TAB_or_ENV_TAB`), because one
  override cannot describe both chips (MAME builds different tables per chip for the same flags / loads; the YM2149
  envelope table has 32 steps). Every current TYPE 4 game uses MAME's default flags. A board needing other flags under
  TYPE 4 would need a second table pair (owner decision; not provided). `TAB3D` (with `MIX3D` = 1) is the AY side's
  tied-output table (`gen_tables.py params 4 <flags> <loads>` prints it); `mix` = 0 while `ym` = 1, as TYPE 3.
- **Size:** one flip-flop plus the YM2149 table lookup next to the AY one (the `ch_val` mux).

## Ports

| Port | Dir | |
|---|---|---|
| `clk` | in | fabric clock (48-50 MHz in the fleet; any rate works) |
| `rst` | in | synchronous, active high. Registers 0-13 = 0 (both ports become inputs, envelope shape 0), registers 14 / 15 keep their value, chip deselected (reads 0xFF, data writes ignored until an address is latched), LFSR = 1. The first `rst` clk strobes `ioa_wr` / `iob_wr` with 0xFF |
| `cen` | in | chip CLOCK pin enable: one clk per AY clock cycle (1-4 MHz) |
| `sel` | in | pin 26: 1 = normal (one sample per 8 `cen`), 0 = clock halved (one sample per 16 `cen`) = YM2149 /SEL low; on an AY type it is jt49's `sel` (MAME: the same chip at half the clock) |
| `ym` | in | TYPE 4 only (ignored otherwise): 1 = YM2149, 0 = AY-3-8910. Taken while `rst` is high, held until the next reset (see TYPE 4) |
| `bdir`, `bc2`, `bc1` | in | bus control pins. `{bdir,bc2,bc1}` = 001 / 100 / 111 latch address, 110 write, 011 read, 000 / 010 / 101 inactive (a jt49_bus-style 2-pin bus: `bc2 = 1`) |
| `din` [7:0] | in | data bus in |
| `dout` [7:0] | out | read data for the selected register (combinational from the state and the pins; 0xFF while no register is selected) |
| `ioa_in`, `iob_in` [7:0] | in | port pins |
| `ioa_out`, `iob_out` [7:0] | out | the value last sent to the port: MAME's port write callback argument. 0xFF while the port is an input |
| `ioa_wr`, `iob_wr` | out | one clk when a value is sent (MAME calls the port write callback): a write to register 14 / 15 while the port is an output, a direction change in register 7 (to output: the register; to input: 0xFF), and reset (0xFF) |
| `ioa_oe`, `iob_oe` | out | register 7 bit 6 / 7 (1 = output) |
| `ch_idx` [2:0][4:0] | out | per channel volume index, channel A = `ch_idx[0]` |
| `ch_env` [2:0] | out | 1 = `ch_idx` is an envelope step, 0 = a fixed volume |
| `ch_val` [2:0][15:0] | out | per channel output value, two's complement |
| `mix` [17:0] | out | output value, two's complement |
| `sample` | out | one clk when `ch_val` / `mix` change (once per sample) |

## Timing contract

- **Sample tick:** the chip counts `cen`; every 8th (16th with `sel` = 0) is a sample tick, MAME's `sound_stream_update`
  step (MAME runs the stream at clock / 8). Reset restarts the count.
- **Per sample:** the tick takes the register values of that clk. Over the next 6 clk the tone counters are worked out
  (MAME's `while (count >= period)` loop as a division, 2 bits a clk). `ch_idx` / `ch_env` change 6 clk after the tick,
  `ch_val` / `mix` 7 clk after it, with `sample` = 1 in that clk. Ticks must be >= 8 clk apart, which any `cen` rate
  meets (8 `cen` per tick). Tested with `cen` every 1-3, 8-24, 12 (4 MHz at 48 MHz) and 48-50 clk (1 MHz at 50 MHz).
- **Bus:** an access is carried out on the clk edge where the bus code changes away from it (to anything else), using
  `din` and the pins of the access's last clk. So `din` must be valid in the last clk of a write / latch, and the pins
  in the last clk of a read. Write / latch codes need >= 1 clk; **a read code needs >= 2 clk** (`dout` is valid from the
  read's 2nd clk; a 1-clk read right after another access sees the state before that access). A write and a tick in
  the same clk: the sample uses the old value (MAME: the write lands just after that sample).
- **Reset:** `rst` is synchronous; accesses in progress when it rises are dropped. Outputs go to index 0 / fixed volume
  (MAME's value for every sample after a reset until a volume register is written).

## Outputs (in MAME terms)

MAME runs one `sound_stream_update` iteration per sample tick. For channel c in that iteration:

- **`ch_env[c]`** = `tone_envelope(tone)` (register 8+c bit 4).
- **`ch_idx[c]`** = `m_vol_enabled[c] ? (ch_env ? envelope->volume : tone_volume(tone)) : 0`, i.e. exactly the index
  MAME looks up in `m_env_table[c]` / `m_vol_table[c]` (three-output case). AY: 0-15; YM2149 envelope: 0-31.
  `m_vol_enabled[c] = (tone output | tone disable) & (noise bit | noise disable)`. This is the raw value for a board
  that applies its own output load curve (vault: *AY channel levels need the board's output load curve*).
- **`ch_val[c]`** = `round(32768 x s)` where s is MAME's stream-c sample for a three-output device built with the flags /
  loads the tables were made for, i.e. `m_vol_table[c][idx]` or `m_env_table[c][idx]` (from `build_single_table`, or
  `build_mosfet_resistor_table` for `AY8910_RESISTOR_OUTPUT`). For `AY8910_RESISTOR_OUTPUT` MAME's sample is R, the
  channel's equivalent resistance to 5 V in ohms (for a netlist), and `ch_val` = `round(32768 x RL / (R + RL))` with
  RL = `res_load[c]`: the channel's voltage across RL as a fraction of 5 V. With `MIX3D` = 1 (MAME builds no per-channel
  tables) `ch_val` uses the three-output tables of the same flags without `AY8910_SINGLE_OUTPUT`.
- **`mix`**, `MIX3D` = 0: `ch_val[0] + ch_val[1] + ch_val[2]` = sum of the rounded per-channel values (within 1.5 LSB of
  `round(32768 x (s0 + s1 + s2))`), what MAME's speaker gets from `add_route(ALL_OUTPUTS, ..., 1.0)`.
  `MIX3D` = 1: `round(32768 x s)` with s = MAME's single stream sample, `mix_3D()` = `m_vol3d_table[indx]`
  (`AY8910_SINGLE_OUTPUT`: outputs tied together, `res_load[0]`; normalised x 3 if `AY8910_LEGACY_OUTPUT` is also set).
- Scale: 1.0 in MAME = 32768. Ranges: default (legacy, 1 kOhm) `ch_val` -4096..12288 per channel (MAME
  (`(temp - min) / (max - min) - 0.25) x 0.5` = -0.125..0.375), `mix` -12288..36864; discrete (`res_load` 3.3 kOhm)
  5615..19176; resistor (1 kOhm) 0..6222; tied, not normalised, 1 kOhm: `mix` 5186..18412; tied + legacy: 0..98304. YM2149 legacy: as the AY.

`verify/gen_tables.py params <kind> <flags> <load_a> <load_b> <load_c>` prints the parameter override, computed by
MAME's own `build_mixer_table()` (`verify/ay_tables.cpp` on `verify/ay8910_ref.h`). Example, Gyruss
(`AY8910_DISCRETE_OUTPUT`, `set_resistors_load(RES_K(3.3), ...)`):
`python3 -B -I verify/gen_tables.py params 0 4 3300 3300 3300`. Flags: 1 legacy, 2 single output, 4 discrete,
8 resistor (AY types only, three outputs only; MAME refuses it for the YM2149).

## MAME behaviour reproduced

- Tone period 0 = 1 (`std::max<int>(1, period)`), noise period 0 = 1 (`++count >= period`). Envelope period 0 = a step
  every sample (half of period 1 on the AY).
- Tone: the count runs up; when the period has been lowered below it, the period is subtracted as often as it fits and
  the output toggles that many times (remainder kept), as MAME's `while` loop.
- Noise: 5-bit period counter, prescaler, 17-bit LFSR (bit 0 xor bit 3, reset value 1), output = LFSR bit 0.
- Envelope: count restarts at 0 on every step; frozen while holding; a shape write sets step / attack / hold /
  alternate and clears holding but **keeps the count running**. Shapes as `set_shape()` (continue = 0 mapped to hold,
  alternate = attack). Alternating shapes show the end value twice at the turn.
- Registers: every write stored (AY-3-8910: unused bits read 0; others: all 8 bits); registers 14 / 15 not cleared by
  reset; an address with a non-zero upper nibble deselects the chip (reads 0xFF, data writes ignored, latch kept);
  deselected after reset.
- Ports: read-back per `PORTx_PINS` (pins read also stores into the register); 0xFF sent on a switch to input, the
  register on a switch to output, writes sent only while the port is an output, 0xFF sent at reset.

## Fleet: pool types and wrapper

`rtl/ay8910sv_fleet.sv` uses `chip_pool_pkg::ay8910_i_t` / `ay8910_o_t` (master `chip_pool_pkg.sv`; the text in
`verify/pool_type_proposal.sv` is what was added). `ay8910_i_t.ym` (2026-12-02) is the last (lowest) field, so 0 = AY /
no change and a core's idle constant `{1'b1, {($bits(ay8910_i_t)-1){1'b0}}}` keeps its meaning; cores that assign the
fields one by one leave it undriven (0), which TYPE 0-3 ignore. These are the fleet's only AY pool types: the jt49-era types (`ay_*`,
`ayr_*`, `ayio_*`, `aysel_*`, `jt49_*`) were removed from the master 2026-11-30, once every core had migrated.

## Migrating from `jt49_bus`

| jt49_bus | ay8910sv | Notes |
|---|---|---|
| `.rst_n` | `.rst(~rst_n)` | synchronous here |
| `.clk` | `.clk` | |
| `.clk_en` | `.cen` | same signal (the AY clock) |
| `.bdir` | `.bdir` | |
| `.bc1` | `.bc1` | |
| (BC2 high inside) | `.bc2(1'b1)` | |
| `.din` | `.din` | valid in the access's last clk |
| `.sel` | `.sel` | same meaning (0 = clock / 2) |
| `.dout` | `.dout` | jt49: registered, R0 readable straight after reset. Here: combinational, 0xFF until an address is latched; hold the read code >= 2 clk |
| `.sound` [9:0] | `.mix` [17:0] | see levels below |
| `.A` / `.B` / `.C` [7:0] | `.ch_val[0..2]` (or `.ch_idx` / `.ch_env` + the board's curve) | |
| `.sample` | `.sample` | jt49: every 8 `clk_en` at the sample count; here 7 clk after the tick |
| `.IOA_in` / `.IOB_in` | `.ioa_in` / `.iob_in` | choose `PORTA_PINS` / `PORTB_PINS` from the MAME driver: read callback set = 1 |
| `.IOA_out` / `.IOB_out` | `.ioa_out` / `.iob_out` | jt49: always register 14 / 15. Here 0xFF while the port is an input; `ioa_wr` / `iob_wr` strobe each send |
| `.IOA_oe` / `.IOB_oe` (newer jt49) | `.ioa_oe` / `.iob_oe` | same (register 7 bits 6 / 7) |
| `COMP` parameter | `VOL_TAB` / `ENV_TAB` (from `gen_tables.py params`) | output curve |
| `CLKDIV` parameter | none | fixed at MAME's /8 (`sel` = 0: /16) |
| `MUTE_NULL_PERIOD` (newer jt49) | none | period 0 always = 1 (MAME) |

What jt49's outputs correspond to here:
- jt49 `A` = `lut[COMP][i]`, 8-bit unsigned 0..255, with i = `{vol, vol[3]}` (fixed volume) or the 5-bit envelope (32
  steps on every chip). The nearest here: `(ch_val + 4096) >> 6` with the default tables (0..256: same full scale as
  `A`, MAME's AY curve instead of `lut[COMP]`).
- jt49 `sound` = A + B + C, 10-bit unsigned 0..765. The nearest: `(mix + 12288) >> 1` with the default tables
  (0..24576) is the same full scale as jt49 `{sound, 5'd0}` (0..24480, the fleet's usual 16-bit packing) within 0.4 %.

Known level changes (fixed volume v, relative to full scale; MAME legacy 1 kOhm = the default tables):

| v | MAME legacy | MAME discrete 3.3 k | MAME resistor 1 k | jt49 COMP 0 | COMP 2 (3'b010) | COMP 4 (3'b100) |
|---|---|---|---|---|---|---|
| 15 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| 14 | 0.792 | 0.850 | 0.816 | 0.706 | 0.839 | 0.898 |
| 13 | 0.599 | 0.689 | 0.654 | 0.498 | 0.706 | 0.808 |
| 12 | 0.473 | 0.571 | 0.509 | 0.353 | 0.592 | 0.725 |
| 11 | 0.354 | 0.449 | 0.385 | 0.247 | 0.498 | 0.651 |
| 10 | 0.266 | 0.351 | 0.303 | 0.176 | 0.420 | 0.584 |
| 9 | 0.192 | 0.262 | 0.213 | 0.122 | 0.353 | 0.525 |
| 8 | 0.117 | 0.165 | 0.127 | 0.086 | 0.294 | 0.471 |
| 7 | 0.095 | 0.135 | 0.105 | 0.051 | 0.227 | 0.380 |
| 6 | 0.058 | 0.085 | 0.064 | 0.035 | 0.192 | 0.251 |
| 5 | 0.044 | 0.063 | 0.044 | 0.024 | 0.161 | 0.220 |
| 4 | 0.031 | 0.046 | 0.030 | 0.016 | 0.133 | 0.173 |
| 3 | 0.023 | 0.034 | 0.020 | 0.012 | 0.114 | 0.114 |
| 2 | 0.018 | 0.026 | 0.014 | 0.008 | 0.094 | 0.063 |
| 1 | 0.014 | 0.020 | 0.010 | 0.004 | 0.078 | 0.039 |

- From jt49 COMP 0: mid volumes come out louder (v14 +12 %, v12 +34 %, v8 +36 %, v4 +94 %); from COMP 2 / COMP 4 the low
  volumes come out much quieter (COMP 4 v8: 0.47 -> 0.12). Re-trim the board's gain after migrating.
- MAME's legacy curve has a DC offset (-0.125 per channel, `mix` = -12288 with all channels at 0); jt49 starts at 0.
  The DC blocker removes it.
- Envelope: 16 steps on the AY (jt49: 32 half-size steps), same cycle length.

Behaviour differences, measured side by side (`make jt49cmp`: the fleet's jt49 from Konami82; `make jt49cmp_new`: the
newer upstream copy probed earlier; same bus traffic, `cen` every 12 clk; ay8910sv = MAME):

| Case | ay8910sv (MAME) | jt49 (Konami82) | newer jt49 |
|---|---|---|---|
| read straight after reset, no address latched | FF (deselected) | 00 (R0) | as Konami82 |
| data write before any address | ignored | accepted | as Konami82 |
| R14 / R15 after reset | kept | cleared | reads the pins |
| R14 read, port input (pins A5, R14 3C) | `PORTA_PINS` 1: A5, 0: 3C | A5 | A5 |
| R14 read, port output | `PORTA_PINS` 1: A5, 0: 3C | 3C | A5 |
| IOA_out while the port is an input | FF | register 14 | register 14 |
| read-back masks | AY-3-8910 only | every type | every type |
| tone period 0 | = period 1 | = period 1 | **muted** (`MUTE_NULL_PERIOD` = 1) |
| noise period 0 | = period 1 | = period 1 | **muted** |
| period lowered below the running count | subtracted as often as it fits, toggling each time | one toggle, count restarts: output level differs in about half the cases (22 / 40) | about half (18 / 40) |
| noise bit | LFSR bit 0 | **inverted** (same LFSR, leads by 2 x NP - 3 samples) | inverted |
| envelope steps (AY) | 16, end value twice at a turn | 32 half-size steps | 32 |
| envelope cycle, period 0 / 1 / 2 | 32 / 64 / 128 samples | same | same |
| shape rewritten mid-step | the step count runs on (next step after the remaining count: 63 samples in the test) | step timing restarts (2 samples) | same |
| output timing | once per sample, 7 clk after the tick | A / B / C round-robin every 4 `clk_en` | same |
| write timing | at the end of the write code | register follows `din` during the strobe | same |

## Verify

`verify/`: `make selftest | lint | build | quick | full | mutants | jt49cmp | jt49cmp_new` (Verilator 4.204, g++;
`make full JOBS=n`, `JOBS=n VJ=1 make mutants` to limit parallel jobs).
Build output goes to `/Work/Projects/verilator_local_files/ay8910sv/`. `make ref` regenerates
`ay8910_ref.h` from `verify/mame/` (MAME's files verbatim behind a framework shim, `gen_ref.py`); `make tables`
regenerates the RTL's built-in tables and the bench top from MAME's table code (`gen_tables.py`).

Results (2026-12-02, RTL md5 3674208c, TYPE 4 added; the 2026-11-27 run of 48b56699 had the same eight configurations,
the same stimulus and 0 mismatches):
- `make selftest`: 70 / 70 checks of the generated reference against values worked out by hand from `ay8910.cpp`.
- `make full`: twelve configurations on one stimulus, each against its own MAME devices. The original eight: 8910
  legacy / discrete 3.3 k / resistor 1 k / single output, 8912 legacy + single 2.2 k, 8913 discrete 1 k / 2.2 k / 4.7 k,
  YM2149 legacy / discrete; both read-back modes per port. TYPE 4: `t4_ay` (`ym` 0 at every reset, vs MAME's
  AY-3-8910), `t4_ym` (`ym` 1, vs MAME's YM2149), `t4_switch` and `t4_switch3d` (`MIX3D` = 1, AY side legacy + single
  output with `TAB3D` passed; `ym` random at each reset, sometimes changed again within the reset). A TYPE 4 DUT runs
  both MAME devices on every access and is compared with the one its latched `ym` selects; its `ym` pin carries random
  noise outside `rst`, which must change nothing. Whole state compared before every `cen` edge (not while `rst` is
  high on TYPE 4), port strobes after every clk, every read, every `sample` strobe: **236,918,641 chip-clock steps,
  2.37 G state compares, 0 mismatches** (original eight: 1,577,389,815 compares, the same as 2026-11-27; TYPE 4:
  790,414,525). TYPE 4 resets: 1,608 per configuration; `t4_switch` 805 ending in AY / 803 in YM, `t4_switch3d` 788 /
  820; YM side 13.8 M / 14.6 M of their 27.8 M / 28.6 M samples. Coverage as before: every register, period 0 / 1 /
  max for tone / noise / envelope, the tone period lowered below the count (quotients 2 to >= 256), noise at every
  period, all 16 envelope shapes (steps, wraps, holds, rewrites while holding / running), direction switches both ways
  on both ports, both read-back modes, 19.3 k resets (8.1 k mid-sample), `sel` low, `cen` every 1-3 / 8-24 / 12 clk;
  the 2026-11-27 run also had `cen` every 48-50 clk.
- `make mutants`: 45 / 45 single-point bugs caught, control passes: the original 31 (re-pointed at the renamed
  lines) and 14 on the TYPE 4 select (live `ym`, latch outside reset, reset using the old `ym`, inverted select,
  masks never / always, fixed envelope period / steps, AY-only / YM-only tables, AY envelope table on the YM side,
  tied output on the YM side / zero on the AY side, no port B).
- Lint: `verilator --lint-only -Wall` clean (RTL at TYPE 0-4 with and without `MIX3D`, the twelve bench
  configurations, the wrapper at TYPE 0 / 4 against the master package and against a scratch package with the
  proposal); TYPE 4 with `VOL_TAB` / `ENV_TAB` refused at elaboration; master `tools/fwdref.py` prints nothing; the
  fleet's `q17_check.py` (in `t48sv/verify/lint`): 0 findings. Not yet compiled in Quartus as TYPE 4 (TYPE 0-3 are, in
  the fleet, as md5 48b5669c; the 17,442-bit `TAB3D` parameter and its `initial` ROM are still unused by any core).

## Fleet copies

2026-12-02: all 21 core copies (the 20 below + Technos6502) hold the version before TYPE 4 (`ay8910sv.sv` 48b5669c,
`ay8910sv_fleet.sv` af815e8f); a fleet sweep copies 3674208c / 05368b49 and the master `chip_pool_pkg.sv` (4e1777d6) in.
TYPE 0-3 behave the same in both versions.

Identical (both files, md5 checked 2026-11-30), 20 cores: Arabian, BallyMidwayMCR, BluePrint, Centipede,
ChampionBaseball, CrazyClimber, DECOCassette, Galaxian, Irem1, Kangaroo, Konami82, Kyugo, LaserdiscGames, Nintendo,
Pacman, Phoenix, SegaVICDual, SpaceInvaders, TaitoSJ, Vastar. Different: none.

Hardware: all but LaserdiscGames compiled and played on hardware by the owner, 2026-11-30 (Phoenix first, as the pilot).
LaserdiscGames migrated the same day, hardware test pending. Per-core migration reports (inventory, MAME config,
parameters, before / after levels): `/Work/Projects/verilator_local_files/_aymig/<core>/REPORT.md`.

Still on jt49 by design: jotego's YM2203 / YM2610 (jt03 / jt12, NeoGeo and UPLFramebuffer) carry jt49 inside the FM chip
(vendor, not a standalone AY). JunoFirst and Tutankham are deprecated (folded into Konami82) and were not migrated.

## License

BSD-3-Clause (own work, Rodimus; behaviour from MAME `ay8910.cpp`, Couriersud). See `LICENSE`.
