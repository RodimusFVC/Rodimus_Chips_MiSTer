# ym3526sv

Yamaha **YM3526 (OPL)** and **YM3812 (OPL2)** FM synthesizer in SystemVerilog: 9 channels x 2 operators, rhythm mode
(bass drum, snare, tom, top cymbal, high hat), AM / PM LFOs with selectable depth, CSM, timers A / B with IRQ and
status register; on the YM3812 the four waveforms (register 0x01 WSE + 0xE0-0xF5); `TYPE` 2 = either chip, chosen at
run time (one pooled instance serves both). Own design, written from the
behaviour of MAME's `ym3526_device` / `ym3812_device` (`src/devices/sound/ymopl.cpp`, `.h`, `ymfm_mame.h`), which run
Aaron Giles' ymfm library (`3rdparty/ymfm/src/ymfm_opl.cpp` / `.h` `ym3526` / `ym3812`, on
`fm_engine_base<opl_registers / opl2_registers>` in `ymfm_fm.h` / `.ipp`); BSD-3-Clause. MAME / ymfm is the
reference for every value, step and quirk; `verify/` holds a lockstep bench against MAME's own code (the MAME and ymfm
files compiled as they are behind a small shim, not retyped). Not derived from any other FPGA OPL implementation.
Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

First user: **Arcade-Technos6502_MiSTer**, Mania Challenge (`matmania.cpp`, `maniach`: YM3526 at 12 MHz / 4 = 3 MHz on
a 6809E sound CPU, IRQ to FIRQ). Later: other OPL / OPL2 boards (Technos Renegade, Super Dodge Ball, Data East dec8
family, ...). The Y8950 (OPL + ADPCM-B, MSX-Audio) is **not done** (see "Y8950").

## Files

| File | |
|---|---|
| `rtl/ym3526sv.sv` | the chip: bus side, queue, timers, register decode, operator cache (rates, KSL, multiple, PM), rhythm, sequencer (no multiplier / DSP; the OPL tables generated from ymfm's source) |
| `../fmsv/rtl/fmsv_*.sv` | the shared FM engine (2026-12-03): effective rates, key state + envelope (`HELD` 1: the cached rates feed it directly), operator output incl. the OPL2 waveforms (sine + power in one M10K ROM), YM3014 output format, tables. See `../fmsv/README.md` |
| `rtl/ym3526sv_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::ym3526_i_t` / `ym3526_o_t` (master, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs, kept equal to the master `chip_pool_pkg.sv` text |
| `verify/mame/` | MAME's `ymopl.cpp`, `ymopl.h`, `ymfm_mame.h` and the ymfm sources (`ymfm.h`, `ymfm_opl.*`, `ymfm_fm.*`, `ymfm_adpcm.*`, `ymfm_pcm.*`, `ymfm_ssg.h`, ymfm's `LICENSE`) in MAME's tree layout, copied unchanged (byte-identical to the MAME tree, checked with `cmp`) |
| `verify/shim/` | `emu.h` / `dirom.h` stand-ins for MAME's device, stream, timer (exact half-chip-clock schedule), IRQ callback and ROM API; `opl_access.h` (forced include: opens `private` / `protected` for reading the state, after the standard headers) |
| `verify/ref_api.*` | the bench's only view of the reference (create / time / reset / write / read / one sample / full state / bus state) |
| `verify/ref_selftest.cpp` | 61 checks of the reference against values worked out by hand from MAME's / ymfm's source |
| `verify/gen_tables.py` | writes (and `--check`s) the RTL's key-scale, multiple and PM tables from ymfm's source (sine / power / increments: `../fmsv`) |
| `verify/tb_top.sv`, `tb_ym3526.cpp` | lockstep bench (Verilator model vs MAME's device, per clk on the bus side, per sample on the synthesizer side, whole state). `TB_TYPE` = RTL TYPE, `TB_CHIP` = reference + stimulus chip, `TB_SEL` = `opl2` in the `rst` clks |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | full campaign + coverage holes, mutants, `make selftest / lint / build / quick / full / controls / mutants / tables`. Bench configurations: obj0 TYPE 0 vs YM3526, obj1 TYPE 1 vs YM3812, obj2 / obj3 TYPE 2 with `opl2` 0 / 1 vs YM3526 / YM3812; controls obj4 / obj5 = TYPE 2 with the wrong `opl2` (must fail) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

Build output goes to `/Work/Projects/verilator_local_files/ym3526sv/build` (Verilator 4.204). A core lists
`rtl/rodimus/fmsv/fmsv_*.sv` (the shared engine, with its `LICENSE`), then `rtl/ym3526sv.sv` (and the wrapper if it
uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Interface (`ym3526sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; everything is synchronous to it |
| `rst` | in | 1 | power-on reset (synchronous, high): MAME's constructor + `device_start` + `device_reset` (registers, voices, envelope counter, LFOs, noise, address latch, timers, status, sample phase, bus queue) |
| `opl2` | in | 1 | `TYPE` 2 only (ignored otherwise): 1 = YM3812, 0 = YM3526. Taken while `rst` is high, held until the next reset (see TYPE 2) |
| `ce` | in | 1 | chip clock (phiM) enable, one pulse per chip clock (maniach: 3 MHz; OPL2 boards typically 3.58-4 MHz) |
| `cs_n`, `we_n` | in | 1, 1 | `/CS`, `/WR`: a write happens when the strobe (`cs_n` and `we_n` both low) **ends**, with `a0` / `din` of the strobe's **last** clk (the chip latches on the rising edge). Either pin may stay low between writes |
| `rd_n` | in | 1 | `/RD`: no effect on the YM3526 / YM3812 (MAME's reads have no side effects; `dout` is live) |
| `a0` | in | 1 | 0 = address register (write) / status (read), 1 = data (MAME `write(offset & 1)` / `read(offset & 1)`) |
| `din` | in | 8 | D7-D0 in |
| `dout` | out | 8 | read data, combinational from the chip state and `a0`: `a0` = 0: status `{IRQ, flag A, flag B, 0, 0, 1, 1, 0}` (flags hidden by their mask bits in register 0x04; MAME `status() | 0x06`); `a0` = 1: 0xFF |
| `irq_n` | out | 1 | `/IRQ`: low while a timer flag is set and not masked (MAME's IRQ callback) |
| `ic_n` | in | 1 | `/IC`: a **falling edge** = MAME `device_reset()` (registers to 0, voices and feedback reset, status 0, IRQ off, both timers stopped). Kept, as in MAME: address latch, envelope counter, LFO / noise state, active-channel mask, prepare counter, sample count. Writes while it is low are accepted (MAME has no lockout). Tie 1 if the board never pulses it |
| `snd` | out | 16 signed | sound: MAME's stream output 0 (see below) |
| `sample_ce` | out | 1 | one clk when `snd` changes (one sample per 72 `ce`) |
| `ovf` | out | 1 | sticky (cleared by `rst`): a bus event was dropped because the event queue was full (contract violated, see timing). Leave open in a core that meets the contract |

Parameters:

| Parameter | Default | |
|---|---|---|
| `TYPE` | 0 | 0 = YM3526 (OPL), 1 = YM3812 (OPL2: register 0x01 bit 5 WSE + 0xE0-0xF5 waveform select), 2 = YM3526 or YM3812 chosen at run time by `opl2` (see TYPE 2). On TYPE 0 the waveform logic and its register RAM are constant-folded away; TYPE 0 / 1 ignore `opl2` (the select is the constant `TYPE == 1`, as before) |
| `QLOG2` | 4 | bus event queue depth = 2 ** `QLOG2` entries (one entry per clk that has a data write, `/IC`, a timer A expiry and / or a sample tick) |

### TYPE 2: YM3526 or YM3812 at run time

For a core with one rbf for games on either chip (TehkanZ80: rygar YM3526, gemini / silkworm / backfirt / tbowl
YM3812). `opl2` = 0 behaves exactly as TYPE 0 (register 0x01 bit 5 and 0xE0-0xF5 change nothing), `opl2` = 1 exactly
as TYPE 1. TYPE 0 / 1 ignore `opl2` and are unchanged (the select folds to the same constant as before).

- **When `opl2` may change:** it is taken while `rst` is high; the value in the last `rst` clk holds until the next
  reset, and changes outside `rst` have no effect (a 1-bit latch). MAME fixes the device type per machine, so a type
  change only means something at a machine start: drive `opl2` from the game select and let the pool reset (asserted
  on every game load) take it. After such a reset the chip is in that type's reset state.
- **Power-up without a reset** = the YM3526 (`opl2` 0). Reset once with `opl2` set before use (fleet cores hold `rst`
  during the ROM download).
- **`/IC` does not re-take `opl2`** (only `rst` does): `/IC` is the board's chip reset, the chip type is the machine's.
- **Size:** one flip-flop; the waveform logic and its 32 x 2 register RAM are kept, as on TYPE 1.

### Output samples: width and scaling

`snd` is exactly the integer MAME puts on its stream (`ym3526::generate`): every channel adds its operator values
>> 1 (ymfm `output(..., rshift 1, clipmax 32767, ...)`; rhythm channels 6-8 doubled), unclamped, then MAME's
`roundtrip_fp` (the YM3014 DAC's 3.10 floating point): a sum outside -32768..32767 gives the clamp value as it is,
otherwise the bits below the 10-bit mantissa are cleared (towards minus infinity: magnitude >= 16384 drops 6 bits,
>= 8192 5, ... >= 512 1). **MAME's float sample = value / 32768** (`put_int(..., 32768)`). maniach routes
`ALL_OUTPUTS` to the speaker at 1.0.

Rate: one sample per 72 `ce` (prescale 4 x 18 operators): 41,666.7 Hz at 3 MHz, 49,715.9 Hz at 3.579545 MHz. MAME
allocates its stream at the integer rate `clock / 72`; the sample sequence is the same, only MAME's clock is off by that
rounding (< 25 ppm).

## Timing contract

**The synthesizer is MAME's, sample for sample; the bus side (address latch, timers, status, IRQ) is MAME's at
chip-clock resolution.** ymfm has no sub-sample timing for the synthesizer: register writes take effect at the next
sample computed (one `generate()` = one `clock()` + `output()`), key-ons / key-offs, the CSM key-on and the active-channel
mask are processed in its `prepare()` at the start of that sample. MAME's timers run in real time (an `emu_timer` per
timer, armed at the mode write). Here:

* **Time.** Every event of a clk (a write = end of a strobe, a `/IC` falling edge) comes before the `ce` of that clk.
  A timer expires on the `ce` that ends its period; its flag, `irq_n` and `dout` show it from the next clk. (In MAME
  terms: chip clock k at time k, a bus event between two chip clocks; a MAME timer due at the same instant as a bus
  event fires first.)
* **Sample ticks**: every 72nd `ce` after `rst` is a tick (the first at the 72nd `ce`). Each tick computes one sample.
* **Synthesizer events** (data writes, `/IC`, timer A expiries for CSM) and ticks enter one queue in arrival order;
  within one clk the order is `/IC`, write, tick, then the timer expiry (it comes after that clk's `ce`). Events that
  arrive before a tick, or in its clk, are applied before that sample; a timer A expiry in a tick's clk lands after it.
  This equals MAME with the stream brought up to date every sample. Note: MAME's own stream is updated lazily (before
  a CPU read / write, and by the sound system), and its timer callback does not update it first, so in MAME a CSM
  key-on lands in the first sample *generated* after the expiry, which can be a sample whose nominal time is up to one
  stream update earlier. The chip keeps the time-ordered behaviour (the first sample whose tick follows the expiry).
* **Bus side, at the pins**: the address latch takes an address write in its clk (address writes never enter the
  queue: they change nothing else, as in MAME). Data writes to 0x02 / 0x03 / 0x04 act on the timers in their own clk
  (and are queued like every data write, which marks the engine modified). Timer A: period 4 x (256 - reg 0x02)
  samples = 288 x (256 - value) chip clocks from the load; timer B: 16 x (256 - reg 0x03) samples minus (samples
  computed so far & 15) (MAME's free-running x16 phase), x 72 chip clocks; each re-arms from its expiry with the
  value of that moment (timer B without the phase adjustment). A load bit written while the timer runs does not
  restart it.
* **Computation**: a sample takes at most **111 clk** from its tick, then `snd` changes with a one-clk `sample_ce`.
  Queued events cost 1 clk each, between samples.
* **Clock requirement**: `clk` >= 2 x the chip clock (one sample = 72 `ce` >= 144 clk > 111 + events). The fleet's
  48-50 MHz with a 3-4 MHz chip clock gives 864-1,200 clk per sample.
* **Bus event rate** (queue: 16 entries with `QLOG2` = 4): **at most 13 data writes / `/IC` may arrive while one sample
  is computed** (111 clk); keeping **>= 9 clk between data writes** guarantees it (address writes are free).
  Only when `clk` / `ce` < 4: also at most 30 data writes per sample period on average (the queue drains 1 event per
  idle clk). Any CPU slower than one write per 9 fabric clocks meets it (the maniach 6809E at 1.5 MHz writes at most
  every few CPU cycles = >= 64 clk at 48 MHz; a datasheet-compliant writer waits 12 / 84 chip clocks after an address
  / data write). `ovf` flags a violation.
* Samples are never lost: if a computation runs late (events backed up), the next one starts as soon as the queue
  reaches its tick; `sample_ce` then comes later, the sequence is unchanged.

Not modelled, because MAME does not model it either: a busy flag (OPL `STATUS_BUSY` = 0; `ymfm_set_busy_end` is called
on every write, but nothing reads it back for these chips) and any minimum write spacing inside the chip.

### MAME behaviours reproduced (checked by the bench, so they are not guesses)

| | MAME / ymfm | here |
|---|---|---|
| sample | `generate()`: `clock(ALL)` (prepare if needed, envelope counter + 4, noise / LFO, every channel: feedback shift, envelope, phase), then `output()`, then `roundtrip_fp` | same order, channels computed one at a time (0-8; in rhythm mode channel 7's output is computed after channel 8, since both need the phase select of operators 13 and 17; the sum does not depend on the order) |
| prepare | only when a register was written (any data write, any address incl. 0x04 through the mode-write path), after a CSM trigger, or every 4097 samples (`m_prepare_count++ >= 4096`); a device reset marks it too; address writes do not | same: `modified` flag + 13-bit counter |
| key on / off | from the key-on sources (B0-B8 bit 5, rhythm bits of 0xBD while bit 5 is set, CSM): key on -> attack (phase 0; rate >= 62: attenuation 0 at once), key off -> release; no depress state on OPL | same |
| CSM | 0x08 bit 7: every timer A expiry sets the CSM key-on source of all 18 operators and marks every channel modified; the next prepare keys them on and clears the source (so the following prepare keys them off unless another source holds them) | same (one source flag; the expiry is a queue event) |
| active mask | recomputed only in prepare: a channel produces output (and updates its feedback input) only if an operator is not in release or below 0x380 | same |
| envelope | ymfm's: rate shift / 3-bit step from the counter, increment table, attack `att += (~att * inc) >> 4`, rates 62 / 63 frozen after the key-on; decay -> sustain when attenuation >= SL (15 means 31); EG type 0: sustain uses RR, EG type 1: sustain holds | same (attack step as `att - ceil((att + 1) * inc / 16)`, equal for every reachable value) |
| key scaling | KSR: keycode = block:(fnum bit 9, or bit 8 with note select 0x08 bit 6), `>> 2` when KSR = 0; KSL: `max(0, table[fnum 9:6] - 8 * (7 - block)) << ksl` with the register bits 7:6 **swapped** (01 = x4, 10 = x2, 11 = x8) | same |
| levels | total level x 8 + KSL per operator (0x40-0x55), + AM (if enabled) + attenuation, clamped to 0x3FF | same |
| phase | `((fnum << 2) + PM * fnum[9:7] / 2) & 0xFFF << block >> 2) * multiple(x.1) >> 1`, PM = {8,4,0,-4,-8,-4,0,4}[pm counter 12:10] (depth 0: halved); the 12-bit wrap is kept; multiple table 0.5,1..10,10,12,12,15,15 | same (20-bit phase) |
| LFOs, noise | AM: 210 x 64 steps, triangle `>> 7` (depth 1, 0..52) or `>> 9` (depth 0, 0..13); PM: 8192 steps; noise: 23-bit LFSR taps 23 / 9 / 8 / 1, bit 23 used; none reset by `device_reset` | same |
| connection / feedback | modulator self-feedback `(fb0 + fb1) >> (10 - FB)`; FM: the carrier is modulated by the **previous** sample's modulator (`MODULATOR_DELAY`); additive: (previous modulator >> 1) + (carrier >> 1) | same |
| waveforms (YM3812) | only with 0x01 bit 5: sine, half sine (second half = the zero-level attenuation 0x859, positive), absolute sine, quarter sine (index bit 8 set: 0x859) | same |
| rhythm | channel 6 bass drum (carrier modulated by **this** sample's modulator, or not at all with connection 1; x 2); channel 7 HH (operator 13, phase from the phase select + noise) + SD (operator 16, phase from operator 13 bit 8 + noise); channel 8 TOM (operator 14, no modulation) + TC (operator 17, phase select); each pair x 2; channels 7 / 8 never update their feedback input | same |
| status / IRQ | status = flags & ~mask (0x04 bits 6 / 5), bit 7 = IRQ = any unmasked flag, `| 0x06`; 0x04 bit 7 resets both flags, keeps the other register bits, touches no timer; bits 6 / 5 reset their flag (and mask it); bits 1 / 0 load (start) / stop the timers | same |
| reset | `device_reset`: status 0 (IRQ off), registers 0, mode write 0 (both timers stopped), voices / channels reset; address latch, counters, LFOs, noise, prepare counter, active mask, sample count kept | same (`ic_n` falling edge) |
| unused registers | every data write is stored in MAME's 256-byte file and marks the engine modified; only the bits ymfm reads matter | the chip keeps only those bits; every data write marks it modified |

## Y8950

Not done. The Y8950 (OPL + ADPCM-B + 4-bit I/O port + keyboard port) was the optional last phase. It is blocked on a
STOP item found in MAME's model (see `STATUS.md`): MAME's `y8950::read_data()` serves the ADPCM data read at
address **0x09** and 0x1A (`m_adpcm_b.read(m_address - 0x07)` = ADPCM register 2 / 0x13, which
`adpcm_b_channel::read()` answers with 0), while the write side and the Y8950 register map put the ADPCM data
register at **0x0F** (ADPCM register 8, which `read()` serves from memory). Run against MAME's own code, a CPU read of
ADPCM memory through the data port returns 0xFF at 0x0F (the "unexpected read" default) and 0 at 0x09 / 0x1A, never the
memory bytes. The owner decides whether the Y8950 follows MAME there or the datasheet before it is built.

## Mania Challenge hookup (`matmania.cpp`, `maniach`)

| | MAME |
|---|---|
| clock | `YM3526(config, "ymsnd", 12_MHz_XTAL / 4)`: 3 MHz |
| bus | sound CPU (MC6809E, 1.5 MHz) map: `0x2000-0x2001` write `ym3526_device::write` (A0 = CPU A0); no read mapped |
| IRQ | `irq_handler().set_inputline(m_audiocpu, M6809_FIRQ_LINE)` |
| mixing | `add_route(ALL_OUTPUTS, "speaker", 1.0)`; the two AY-3-8910 at 0.3 and the DAC at 0.4 on the same speaker |

| Chip pin | Connect to |
|---|---|
| `ce` | 3 MHz enable from the core clock (48 MHz / 16) |
| `cs_n` / `we_n` | low while the 6809 write cycle to 0x2000-0x2001 is active (one strobe per bus cycle; the write happens at its end) |
| `rd_n` | 1 (no read mapped on this board) |
| `a0` / `din` | CPU A0 / D7-D0 |
| `irq_n` | 6809 `/FIRQ` |
| `ic_n` | 1 (MAME only resets the chip with the machine: use `rst`) |
| `snd` | signed 16-bit, MAME float x 32768; mix at 1.0 against the AYs at 0.3 / DAC at 0.4 |

## Fleet pool types (in the master since 2026-12-02)

`verify/pool_type_proposal.sv` (in the master `chip_pool_pkg` since 2026-12-02; `opl2` added 2026-12-11 as a
superset: last field, tie 0 where unused; `rtl/ym3526sv_fleet.sv` is linted against the master package itself). One
pair for every TYPE:

```systemverilog
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic  [7:0] din;
    logic        ic_n;
    logic        opl2;      // TYPE 2 chip select (1 = YM3812), taken while rst is high; ignored by TYPE 0 / 1
} ym3526_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] snd;
    logic        sample_ce;
    logic        ovf;
} ym3526_o_t;
```

## Implementation notes

* One shared datapath: per channel and operator, operator state from a small RAM, cache (phase step, total level +
  KSL, rates, sustain level, waveform) computed from the operator registers, key state, envelope step, phase step, write
  back; then a two-stage operator-output pipeline (sine ROM + waveform + envelope, power ROM + shift) and the
  accumulator.
* Storage: operator registers in five 32 x 8 RAMs (0x20 / 0x40 / 0x60 / 0x80 groups; 0xE0 group 32 x 2, OPL2 only),
  read in parallel by register offset; operator RAM 32 x 33 (phase 20, attenuation 10, state 2, key 1), channel RAM
  16 x 28 (feedback[1], feedback input; feedback[0] is always the previous sample's feedback[1]); all marked
  `ramstyle = "MLAB, no_rw_check"` (no M10K); reset by per-entry flags, so `rst` / `/IC` take one clk. The read and
  write addresses of the operator and channel RAMs are never equal in one clk (the bench checks it every clk), and the
  register RAMs are written only while idle, so `no_rw_check` is safe. Channel registers (A0 / B0 / C0) and the
  globals in flops (only the bits ymfm reads). Tables in logic: sine 256 x 12, power 256 x 10, increments 64 x 32,
  KSL 16 x 6, multiple 16 x 5, PM 8 x 5.
* No multiplier anywhere: phase step x multiple, PM x fnum, attack step, timer periods are shift-and-add.
* Quartus 17: declared before use, no `for (genvar`, no casts / bit-selects of expressions (fleet `q17_check` and
  `fwdref` clean). Not yet compiled: ALMs / Fmax unknown (see REPORT.md).

## Verification

Reference = MAME's own device code compiled standalone: `ymopl.cpp`, `ymfm_opl.cpp`, `ymfm_adpcm.cpp`, `ymfm_pcm.cpp`
(+ headers) from `verify/mame/` unmodified, behind `verify/shim/` (device / stream / timer / IRQ stand-ins; an exact
timer schedule in half chip clocks; stream brought up to date every sample; synchronize callbacks run at once).
`ref_selftest` checks it against 61 hand-derived values. Every clk the bench moves the reference to that clk's time
(firing MAME's due timers) and compares the bus side: `dout` for the current `a0` against MAME's `read()`, `irq_n`,
both timers (running, chip clocks left to expiry), the flags, registers 0x02-0x04, the address latch and the sample
count; then it applies the clk's `/IC` and write to the reference. On every tick MAME generates the sample and the
bench keeps its output and whole synthesizer state, compared at the RTL's `sample_ce`: output (and MAME's stream divisor /
float), every register bit ymfm reads, envelope counter, noise, both LFO counters and the AM value, modified flag,
prepare counter, active mask, CSM source, every operator (phase, attenuation, envelope state, key, key-on sources) and
every channel (feedback pipe). Stimulus: music-like sequences, register chaos over all 256 addresses, envelope
sweeps, rhythm sequences, timer programming (short periods, masks, resets, IRQ reset, CSM), writes landing on the clk of
a timer expiry (-2..+2) and at every clk offset around a tick, quiet stretches past the 4097-sample prepare, bursts at
the contract limit, `/IC` in every state and with running timers, the 16-bit output clamp; clock ratios 2-16 clk per
`ce`, with and without jitter; both TYPEs. TYPE 2 runs the same campaign twice (`opl2` = 0 against MAME's
YM3526 with the YM3526 stimulus, `opl2` = 1 against the YM3812 with the YM3812 stimulus; the YM3526 stimulus writes
0x01 with bit 5 set and 0xE0-0xF5, which must do nothing); the `opl2` pin carries the opposite value in the first
`rst` clk of every reset and noise outside `rst` (TYPE 0 / 1: the wrong value in every `rst` clk after the first), and
the wrong `opl2` (controls obj4 / obj5) must be caught. Results: `REPORT.md`, `STATUS.md`.
