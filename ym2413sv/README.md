# ym2413sv

Yamaha **YM2413 (OPLL)** FM synthesizer in SystemVerilog: 9 channels x 2 operators, 15 built-in instruments + 1 user
instrument, rhythm mode (bass drum, snare, tom, top cymbal, high hat), AM / PM LFOs. Own design, written from the
behaviour of MAME's `ym2413_device` (`src/devices/sound/ymopl.cpp`, `.h`, `ymfm_mame.h`), which runs Aaron Giles'
ymfm library (`3rdparty/ymfm/src/ymfm_opl.cpp` / `.h` `opll_base` + `ym2413`, on `fm_engine_base<opll_registers>` in
`ymfm_fm.h` / `.ipp`); BSD-3-Clause. MAME / ymfm is the reference for every value, step and quirk; `verify/` holds a
lockstep bench against MAME's own code (the MAME and ymfm files compiled as they are behind a small shim, not
retyped). Not derived from any other FPGA implementation.
Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

First users: the Korean Sega System 16B bootlegs **atomicp** and **snapper** (`segas16b.cpp`: YM2413 at 5 MHz written
directly by the 68000). Later: other fleet cores with an OPLL.

## Files

| File | |
|---|---|
| `rtl/ym2413sv.sv` | the chip: bus side, queue, instrument RAM, register decode, operator cache (rates incl. the OPLL release rules, KSL, multiple, PM), rhythm, sequencer, output scaling (no multiplier / DSP; the OPLL tables generated from ymfm's source) |
| `../fmsv/rtl/fmsv_*.sv` | the shared FM engine (2026-12-03): effective rates, key state + envelope with the depress state (`fmsv_eg`, `DEPRESS` 1, `HELD` 1), operator output with the half-sine waveform (`fmsv_op`; sine + power in one M10K ROM), tables. See `../fmsv/README.md` |
| `rtl/ym2413sv_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::ym2413_i_t` / `ym2413_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/mame/` | MAME's `ymopl.cpp`, `ymopl.h`, `ymfm_mame.h` and the ymfm sources (`ymfm.h`, `ymfm_opl.*`, `ymfm_fm.*`, `ymfm_adpcm.*`, `ymfm_pcm.*`, `ymfm_ssg.h`, ymfm's `LICENSE`) in MAME's tree layout, copied unchanged |
| `verify/shim/` | `emu.h` / `dirom.h` stand-ins for MAME's device, stream, timer and ROM API; `opll_access.h` (forced include: opens `private` / `protected` for reading the state, after the standard headers) |
| `verify/ref_api.*` | the bench's only view of the reference (create / reset / write / one sample / full state) |
| `verify/ref_selftest.cpp` | 48 checks of the reference against values worked out by hand from MAME's / ymfm's source |
| `verify/gen_tables.py` | writes (and `--check`s) the RTL's sine, power, envelope-increment, key-scale and power-on instrument tables from ymfm's source |
| `verify/tb_top.sv`, `tb_ym2413.cpp` | lockstep bench (Verilator model vs MAME's `ym2413_device`, per sample, whole state) |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | full campaign + coverage holes, mutants, `make selftest / lint / build / quick / full / mutants / tables` |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

Build output goes to `/Work/Projects/verilator_local_files/ym2413sv/build` (Verilator 4.204).

## Interface (`ym2413sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; everything is synchronous to it |
| `rst` | in | 1 | power-on reset (synchronous, high): MAME's constructor + `device_start` + `device_reset` (registers, voices, envelope counter, LFOs, noise, address latch, sample phase, bus queue) |
| `ce` | in | 1 | chip clock (XIN) enable, one pulse per chip clock (atomicp / snapper: 5 MHz; typical 3.58 MHz) |
| `cs_n`, `we_n` | in | 1, 1 | `/CS`, `/WE`: a write happens when the strobe (`cs_n` and `we_n` both low) **ends**, with `a0` / `din` of the strobe's **last** clk (the chip latches on the rising edge). Either pin may stay low between writes |
| `a0` | in | 1 | 0 = address register, 1 = data (MAME `write(offset & 1)`) |
| `din` | in | 8 | D7-D0 |
| `ic_n` | in | 1 | `/IC`: a **falling edge** = MAME `device_reset()` (registers to 0, voices and feedback reset). Kept, as in MAME: address latch, envelope counter, LFO / noise state, active-channel mask, prepare counter. Writes while it is low are accepted (MAME has no lockout). Tie 1 if the board never pulses it |
| `inst_wr`, `inst_a`, `inst_d` | in | 1, 8, 8 | instrument table load: byte `inst_a` (0..143) = `inst_d`, one byte per clk; addresses >= 144 are ignored. Accepted also while `rst` is high. See "Instrument table" |
| `mo` | out | 16 signed | melody output: MAME stream output 0 (see below) |
| `ro` | out | 16 signed | rhythm output: MAME stream output 1 |
| `sample_ce` | out | 1 | one clk when `mo` / `ro` change (one sample per 72 `ce`) |
| `ovf` | out | 1 | sticky (cleared by `rst`): a bus event was dropped because the event queue was full (contract violated, see timing). Leave open in a core that meets the contract |

Parameter: `QLOG2` (default 4): bus event queue depth = 2 ** `QLOG2` entries (one entry per clk that has a bus event
and / or a sample tick).

There is no read port: the YM2413 is write-only (MAME's `read()` returns 0).

### Output samples: width and scaling

`mo` / `ro` are exactly the integers MAME puts on its stream: ymfm's output sums (melody channels in output 0, rhythm
channels 6-8 in output 1 when rhythm mode is on; 9-bit DAC-style per-channel values) times 128 / 9, rounded towards zero
(`opll_base::generate`). **MAME's float sample = value / 32768** (`put_int(..., 32768)`). Ranges: `mo` -32768 ..
32640 (9 channels), `ro` -21902 .. 21816 (bass drum x 2 + two clamped voice pairs x 2). MAME's atomicp routes
`ALL_OUTPUTS` to the mono speaker at 1.0, i.e. mono = (`mo` + `ro`) / 32768 (a 17-bit sum; it can exceed 1.0, as in
MAME).

Rate: one sample per 72 `ce` (prescale 4 x 18 operators): 69,444.4 Hz at 5 MHz. MAME allocates its stream at the
integer rate `clock / 72` (69,444 Hz at 5 MHz, 49,715 Hz at 3.579545 MHz); the sample sequence is the same, only
MAME's clock is off by that rounding (< 10 ppm).

### Instrument table

MAME's `ym2413_device` loads the 15 melodic + 3 rhythm instruments (18 x 8 bytes, register layout) from its device ROM
`ym2413_instruments.bin` (ROM set `ym2413`, CRC 6f582d01, SHA1 bb5537717e0b34849456b5ca7d405403dc3f8fda; MAME's note:
"not the exact format" of the die). That file is not part of this repository and was not opened here. The chip keeps
the table in a 144-byte RAM: it **powers up with ymfm's built-in table** (`ymfm::ym2413::s_default_instruments`,
copyright-free patches, CRC f30b33da: these are approximations and sound different) and the core **loads MAME's file
through `inst_wr`** (e.g. as an extra ROM region in the MRA, from the `ym2413` device set) to sound exactly like MAME.
The bench proves the chip exact for any table (ymfm's and random ones), so it is exact with MAME's file too.
Load it before the chip plays (during `rst` or before the first key-on); a table write while a sample is being computed
may be seen by that sample or not.

## Timing contract

**The model is MAME's, sample for sample.** ymfm has no sub-sample timing: register writes take effect at the next
sample computed (one `generate()` = one `clock()` + `output()`), key-ons / key-offs and the active-channel mask are
processed in its `prepare()` at the start of that sample. Here:

* **Sample ticks**: every 72nd `ce` after `rst` is a tick (the first at the 72nd `ce`). Each tick computes one sample.
* **Bus events** (a write = end of a `/CS` + `/WE` strobe; a `/IC` falling edge) and ticks enter one queue in arrival
  order; within one clk the order is `/IC`, write, tick. Events that arrive before a tick, or in its clk, are applied
  before that sample (MAME: `update_streams()` brings the stream up to date, then the write); events arriving while a
  sample is computed are applied after it. This equals MAME with the stream brought up to date every sample and the
  writes made between those samples (MAME's synchronize callbacks, e.g. the register 0x3F mode-write path, run before
  the next sample).
* **Computation**: a sample takes at most **131 clk** from its tick (all 9 channels active, rhythm mode, a ROM
  instrument on channel 0), then `mo` / `ro` change with a one-clk `sample_ce`. Queued events cost 1 clk each, between
  samples.
* **Clock requirement**: `clk` >= 2 x the chip clock (one sample = 72 `ce` >= 144 clk > 131 + events). The fleet's
  48-50 MHz with a 3.58-5 MHz chip clock gives 691-1,004 clk per sample.
* **Bus event rate** (queue: 16 entries with `QLOG2` = 4): **at most 15 bus events may arrive while one sample is
  computed** (131 clk); keeping **>= 9 clk between bus events** guarantees it. Only when `clk` / `ce` < 4: also at most
  12 bus events per sample period on average (the queue drains 1 event per idle clk). Any CPU slower
  than one write per 9 fabric clocks meets it (a 10 MHz 68000 needs >= 4 CPU clocks = 20 clk at 50 MHz per write; a
  datasheet-compliant writer waits 12 / 84 chip clocks after an address / data write). `ovf` flags a violation.
* Samples are never lost: if a computation runs late (events backed up), the next one starts as soon as the queue
  reaches its tick; `sample_ce` then comes later, the sequence is unchanged.

### MAME behaviours reproduced (checked by the bench, so they are not guesses)

| | MAME / ymfm | here |
|---|---|---|
| sample | `generate()`: `clock(ALL)` (prepare if needed, envelope counter + 4, noise / LFO, every channel: feedback shift, envelope, phase), then `output()` | same order, channels computed one at a time (order 0-6, 8, 7: channel 7's rhythm voices need channel 8's carrier phase; the sums do not depend on the order) |
| prepare | only when a register was written (any data write, any address incl. >= 0x40, and 0x3F through the mode-write path), or every 4097 samples (`m_prepare_count++ >= 4096`); a device reset marks it too; address writes do not | same: `modified` flag + 13-bit counter |
| key on / off | processed in prepare from the key-on sources (`0x20-0x28` bit 4, rhythm bits of `0x0E` while bit 5 is set): key on with attenuation < 0x200 -> depress (rate 48), else attack (phase 0; rate >= 62: attenuation 0 at once); key off -> release | same |
| active mask | recomputed only in prepare: a channel produces output (and updates its feedback input) only if an operator is not in release or below 0x380; a channel that went quiet keeps its path until the next prepare, a masked channel's feedback input freezes | same |
| envelope | ymfm's: rate shift / 3-bit step from the counter, increment table, attack `att += (~att * inc) >> 4`, rates 62 / 63 frozen after the key-on; decay -> sustain when attenuation >= SL (15 means 31); EG type 0: sustain uses RR, release RR 28; EG type 1: sustain holds, release RR; sustain bit (0x20 bit 5): release 20; depress 48 -> attack at 0x200 | same (attack step as `att - ceil((att + 1) * inc / 16)`, equal for every reachable value) |
| key scaling | KSR: keycode = block:fnum8, `>> 2` when KSR = 0; KSL: `max(0, table[fnum 8:5] - 8 * (7 - block)) << ksl` (ymfm's shift, KSL 1 / 2 / 3 = x2 / x4 / x8) | same |
| levels | modulator: instrument TL x 8; carrier and rhythm voices 7 / 8 (HH, SD, TOM, TC): volume x 32; bass-drum modulator: rhythm instrument TL | same |
| phase | `(((fnum << 3) + PM) << block >> 2) * multiple(x.1) >> 1`, PM = {8,4,0,-4,-8,-4,0,4}[pm counter 12:10] x fnum 8:6 / 2 when VIB is set; multiple table 0.5,1..10,10,12,12,15,15 | same (20-bit phase) |
| LFOs, noise | AM: 210 x 64 steps, triangle `>> 7` (0..52); PM: 8192 steps; noise: 23-bit LFSR taps 23 / 9 / 8 / 1, bit 23 used; none of them reset by `device_reset` | same |
| feedback / modulation | modulator self-feedback `(fb0 + fb1) >> (10 - FB)`; the carrier is modulated by the **previous** sample's modulator (`MODULATOR_DELAY`), except the bass drum (current sample) | same |
| waveforms | full sine; half sine = second half at the zero-level attenuation 0x859 (a tiny positive value, not 0) | same |
| rhythm | phase select from **operator 13 and operator 17** in ymfm's fixed OPLL operator map, i.e. channel 6's carrier (bass drum) and channel 8's carrier (top cymbal), HH / SD / TOM / TC phases from it and noise bit 23; HH + SD and TOM + TC clamped to -257..256, every rhythm channel x 2; rhythm channels 7 / 8 never update their feedback input | same |
| output | per channel `value >> 5`; sums x 128 / 9 (towards zero); stream scale 32768 | same (no divider: reciprocal multiply in shifts and adds, exhaustively checked) |
| reset | `device_reset`: registers 0, voices / channels reset, mode write; address latch, counters, LFOs, noise, prepare counter, active mask kept | same (`ic_n` falling edge) |
| writes >= 0x40 | not stored, but mark the engine modified (a prepare) | same |

Not modelled: MAME's busy-time bookkeeping (`ymfm_set_busy_end`): the OPLL has no status read, so nothing reads it.

## Sega System 16B hookup (atomicp / snapper, `segas16b.cpp`)

| | MAME |
|---|---|
| clock | `YM2413(config, m_ym2413, XTAL(20'000'000)/4)`: 5 MHz; no sound CPU, no YM2151 / uPD7759 on these sets |
| write path | mapper region 1 on the Korean ROM board: `map_as_handler(0x00000, 0x10000, 0xff0000, ..., atomicp_sound_w)`; `atomicp_sound_w(offset, data)` = `m_ym2413->write(offset, data >> 8)`: word offset bit 0 = A0 (even word = address, odd word = data), data = D15-D8, `mem_mask` ignored |
| mixing | `add_route(ALL_OUTPUTS, "mono", 1.0)`: melody + rhythm, both at 1.0 |
| sound IRQ (board) | a 10 kHz timer pulses 68000 IRQ 2 (`HOLD_LINE`) every 1 (atomicp) / 4 (snapper) ticks; not part of the chip |

| Chip pin | Connect to |
|---|---|
| `ce` | 5 MHz enable from the core clock (50 MHz / 10, or a fractional 5 / 48 at 48 MHz) |
| `cs_n` / `we_n` | low while the 68000 write cycle to region 1 is active (one strobe per bus cycle; the write happens at its end) |
| `a0` / `din` | 68000 A1 / D15-D8 |
| `ic_n` | 1 (MAME only resets the chip with the machine: use `rst`) |
| `inst_wr` / `inst_a` / `inst_d` | the ROM loader, for MAME's `ym2413_instruments.bin` (144 bytes) |
| `mo`, `ro` | mono = `mo` + `ro` (17-bit; MAME float x 32768); scale / clip to the core's DAC |

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (in the master `chip_pool_pkg`; `rtl/ym2413sv_fleet.sv` is linted against the master itself; was a scratch copy of
the master package with it appended):

```systemverilog
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
    logic        inst_wr;
    logic  [7:0] inst_a;
    logic  [7:0] inst_d;
} ym2413_i_t;

typedef struct packed {
    logic signed [15:0] mo;
    logic signed [15:0] ro;
    logic        sample_ce;
    logic        ovf;
} ym2413_o_t;
```

## Implementation notes

* One shared datapath: per channel, operator state from a small RAM, cache (phase step, total level + KSL, rates,
  sustain level) computed from the instrument bytes, key state, envelope step, phase step, write back; then a two-stage
  operator-output pipeline (sine ROM + envelope, power ROM + shift) and the accumulators. The next channel's instrument
  bytes are prefetched from the instrument RAM while the current channel is computed.
* Storage: instrument RAM 144 x 8, operator RAM 18 x 34 (phase 20, attenuation 10, state 3, key 1), channel RAM 9 x 28
  (feedback[1], feedback input; feedback[0] is always the previous sample's feedback[1]); all three marked
  `ramstyle = "MLAB, no_rw_check"` (no M10K); reset by per-entry flags, so `rst` / `/IC` take one clk. Registers in
  flops (only the bits ymfm reads). Tables in logic: sine 256 x 12, power 256 x 10, increments 64 x 32, KSL 16 x 6.
* No multiplier anywhere: phase step x multiple, attack step, output x 128 / 9 are shift-and-add.
* Quartus 17: declared before use, no `for (genvar`, no casts / bit-selects of expressions (fleet `q17_check` and
  `fwdref` clean). Not yet compiled: ALMs / Fmax unknown (see REPORT.md).

## Verification

Reference = MAME's own device code compiled standalone: `ymopl.cpp`, `ymfm_opl.cpp`, `ymfm_adpcm.cpp`, `ymfm_pcm.cpp`
(+ headers) from `verify/mame/` unmodified, behind `verify/shim/` (device / stream / timer / ROM stand-ins; stream
brought up to date every sample; synchronize callbacks run at once; the "internal" ROM region = the bench's table).
`ref_selftest` checks it against 48 hand-derived values. The bench drives the RTL's pins (strobes of 1-5 clk, glitching
data inside strobes, either pin held low, `/IC` pulses, power-on with a reloaded table), mirrors the chip's event
capture independently, and after every sample compares the outputs (and MAME's stream divisor / float) and the whole
state: registers, address latch, envelope counter, noise, both LFO counters and the AM value, modified flag, prepare
counter, active mask, every operator (phase, attenuation, envelope state, key, key-on sources) and every channel
(feedback pipe). Stimulus: music-like sequences, register chaos (incl. unused registers and addresses >= 0x40),
envelope sweeps, rhythm sequences, quiet stretches past the 4097-sample prepare, bursts at the contract limit, writes
landing at every clk offset around a tick, `/IC` in every state, reactive key-ons exactly at attenuation 0x1FE-0x201
and prepares exactly at 0x37F / 0x380; instrument tables: ymfm's and random; clock ratios 2-14 clk per `ce`, with and
without jitter. Results: `REPORT.md`.
