# ym2151sv

Yamaha **YM2151 (OPM)** FM synthesizer in SystemVerilog: 8 channels x 4 operators, 8 algorithms, operator 1
self-feedback, DT1 / DT2 detune, key code + key fraction pitch, LFO with 4 waveforms (sawtooth, square, triangle,
noise) and AM / PM depths, noise on channel 7 operator 4, stereo L / R per channel, timers A / B with IRQ and status
register, CSM, busy flag, CT1 / CT2 output pins. The **YM2164 (OPP)** is the same chip in MAME's model (ymfm's
`ym2164` is `ym2151` with a variant tag nothing reads; MAME's YM2164 device just has no /IC pin): use ym2151sv with
`ic_n` tied high. Own design, written from the behaviour of MAME's `ym2151_device` (`src/devices/sound/ymopm.cpp`,
`.h`, `ymfm_mame.h`), which runs Aaron Giles' ymfm library (`3rdparty/ymfm/src/ymfm_opm.cpp` / `.h` `ym2151`, on
`fm_engine_base<opm_registers>` in `ymfm_fm.h` / `.ipp`); BSD-3-Clause. MAME / ymfm is the reference for every value,
step and quirk; `verify/` holds a lockstep bench against MAME's own code (the MAME and ymfm files compiled as they are
behind a small shim, not retyped). Not derived from any other FPGA OPM implementation (clean room: jotego's jt51,
which this chip replaced in the fleet, was not opened).
Status: 🟢 on hardware in SegaSystem16 (A/B against jt51 first, then sole YM2151), Williams and Atari68K (owner 2026-12-02); sim and Quartus numbers in `REPORT.md`.

Users (replaced jotego's jt51 fleet-wide, 2026-12-02, all on hardware): **Arcade-SegaSystem16_MiSTer** (16A / 16B
sound), **Arcade-Atari68K_MiSTer** (Atari JSA / System 1 boards), **Arcade-Williams_MiSTer** (Joust 2 BG board). Also **Arcade-NamcoSystem1_MiSTer** (namcos1 stereo, namcos86 right
channel; on hardware with the round-2 copy 2026-12-03, synced to the fmsv version 2026-12-03 — it was missing from this
list, so the fmsv rollout skipped it).

## Files

| File | |
|---|---|
| `rtl/ym2151sv.sv` | the chip: bus side (address latch, busy, CT pins, timers, status, IRQ), event queue, register and state RAMs, sequencer, accumulators |
| `rtl/ym2151sv_lfo.sv` | LFO + noise generator (ymfm `opm_registers::clock_noise_and_lfo`), with the 256 x 8 noise-waveform RAM |
| `rtl/ym2151sv_pg.sv` | phase step of one operator (DT2 + PM on the key code / fraction, phase table, octave shift, DT1, MUL); 2 stages |
| `rtl/ym2151sv_tables.sv` | OPM ROM modules generated from ymfm's source (`verify/gen_tables.py`): DT1 128 x 5, key-code phase table 768 x 12 (registered) |
| `../fmsv/rtl/fmsv_*.sv` | the shared FM engine (2026-12-03): effective rates, key state + envelope (2 stages), operator output (log-sine + envelope -> power, noise operator; sine + power in one M10K ROM; 3 stages), YM3012 output format, tables. See `../fmsv/README.md` |
| `rtl/ym2151sv_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::ym2151_i_t` / `ym2151_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/mame/` | MAME's `ymopm.cpp`, `ymopm.h`, `ymfm_mame.h` and the ymfm sources (`ymfm.h`, `ymfm_opm.*`, `ymfm_fm.*`, `ymfm_ssg.h`, ymfm's `LICENSE`) in MAME's tree layout, copied unchanged (checked with `cmp` against the MAME tree) |
| `verify/shim/` | `emu.h` stand-in for MAME's device, stream, timer (exact half-chip-clock schedule), IRQ and output-port callbacks; `opm_access.h` (forced include: opens `private` / `protected` for reading the state, after the standard headers) |
| `verify/ref_api.*` | the bench's only view of the reference (create / time / reset / /IC / write / read / one sample / full state / bus state) |
| `verify/ref_selftest.cpp` | 86 checks of the reference against values worked out by hand from MAME's / ymfm's source |
| `verify/gen_tables.py` | writes (and `--check`s) `rtl/ym2151sv_tables.sv` from ymfm's source |
| `verify/tb_top.sv`, `tb_ym2151.cpp` | lockstep bench (Verilator model vs MAME's device, per clk on the bus side, per sample on the synthesizer side, whole state) |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | full campaign + coverage holes, mutants, `make selftest / lint / build / quick / full / mutants / tables` |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

Build output goes to `/Work/Projects/verilator_local_files/ym2151sv/build` (Verilator 4.204). A core lists the seven
`rtl/ym2151sv*.sv` files in `files.qip` (tables and engine modules first, `ym2151sv.sv` after them, the wrapper last
if it uses the pool types) with this folder's `LICENSE`.

## Interface (`ym2151sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; everything is synchronous to it |
| `rst` | in | 1 | power-on reset (synchronous, high): MAME's constructor + `device_start` + `device_reset` (registers, voices, envelope counter, LFO, noise, noise waveform, address latch, timers, status, busy, CT pins, sample phase, bus queue) |
| `ce` | in | 1 | chip clock (phiM) enable, one pulse per chip clock (3.579545 MHz on most boards, 4 MHz on Sega System 16) |
| `cs_n`, `we_n` | in | 1, 1 | `/CS`, `/WR`: a write happens when the strobe (`cs_n` and `we_n` both low) **ends**, with `a0` / `din` of the strobe's **last** clk. Either pin may stay low between writes |
| `rd_n` | in | 1 | `/RD`: no effect (reads have no side effects; `dout` is live) |
| `a0` | in | 1 | write: 0 = address register, 1 = data; read: 1 = status, 0 = 0xFF (MAME `read(offset & 1)`) |
| `din` | in | 8 | D7-D0 in |
| `dout` | out | 8 | read data, combinational from the chip state and `a0`: `a0` = 1: status `{BUSY, 0, 0, 0, 0, 0, flag B, flag A}`; `a0` = 0: 0xFF |
| `irq_n` | out | 1 | `/IRQ`: low while a timer flag is set |
| `ic_n` | in | 1 | `/IC` (MAME `reset_w`): while low, writes (address and data) are **ignored**; the **rising edge** resets the chip (registers to 0, registers 20-27 to 0xC0, voices and feedback, status 0, both timers stopped, key-on sources cleared). Kept: address latch, envelope counter, LFO / noise state and noise waveform, active-channel mask, prepare counter, sample count, busy time, CT pins. The synthesizer keeps running while `ic_n` is low. Tie 1 if the board never drives it |
| `left`, `right` | out | 16 signed each | sound: MAME's stream outputs 0 / 1 (see below) |
| `sample_ce` | out | 1 | one clk when `left` / `right` change (one sample per 64 `ce`) |
| `ct1`, `ct2` | out | 1, 1 | CT1 / CT2 output pins: bits 6 / 7 of the last data written to register 0x1B (MAME's output-port callback, `data >> 6`); not changed by `/IC` |
| `ovf` | out | 1 | sticky (cleared by `rst`): a bus event was dropped because the event queue was full (contract violated, see timing). Leave open in a core that meets the contract |

Parameter: `QLOG2` (default 5): bus event queue depth = 2 ** `QLOG2` entries (one entry per clk that has a data write,
a `/IC` rising edge, a CSM timer A expiry and / or a sample tick).

### Output samples: width and scaling

`left` / `right` are exactly the integers MAME puts on its stream (`ym2151::generate`): every active channel adds its
algorithm's output operators (each a 14-bit signed value; ymfm's `output(..., rshift 0, clipmax 32767, ...)`; its clamp
is never reached: at most 4 x 8168 = 32672 per channel) to the outputs its register 0x20 bits select (bit 6 = left =
output 0, bit 7 = right = output 1), unclamped, then MAME's `roundtrip_fp` (the YM3012 DAC's floating point): a sum
outside -32768..32767 gives the clamp value as it is, otherwise the bits below the 10-bit mantissa are cleared
(towards minus infinity: magnitude >= 16384 drops 6 bits, >= 8192 5, ... >= 512 1). **MAME's float sample = value /
32768** (`put_int(..., 32768)`).

Rate: one sample per 64 `ce` (prescale 2 x 32 operators): 55,930.4 Hz at 3.579545 MHz, 62,500 Hz at 4 MHz. MAME
allocates its stream at the integer rate `clock / 64`; the sample sequence is the same.

## Timing contract

**The synthesizer is MAME's, sample for sample; the bus side (address latch, busy, CT pins, timers, status, IRQ) is
MAME's at chip-clock resolution.** ymfm has no sub-sample timing for the synthesizer: register writes take effect at
the next sample computed (one `generate()` = one `clock()` + `output()`); key-ons / key-offs, the CSM key-on and the
active-channel mask are processed in its `prepare()` at the start of that sample. MAME's timers and busy flag run in
real time. Here:

* **Time.** Every event of a clk (a write = end of a strobe, a `/IC` edge) comes before the `ce` of that clk. A timer
  expires on the `ce` that ends its period; its flag, `irq_n` and `dout` show it from the next clk. (In MAME terms:
  chip clock k at time k, a bus event between two chip clocks; a MAME timer due at the same instant as a bus event
  fires first.)
* **Sample ticks**: every 64th `ce` after `rst` is a tick (the first at the 64th `ce`). Each tick computes one sample.
* **Synthesizer events** (data writes, `/IC` rising edges, timer A expiries with CSM on) and ticks enter one queue in
  arrival order; within one clk the order is `/IC`, write, tick, then the timer expiry (it comes after that clk's
  `ce`). Events that arrive before a tick, or in its clk, are applied before that sample; a CSM expiry in a tick's clk
  lands after it.
* **Bus side, at the pins**: the address latch takes an address write in its clk (address writes never enter the
  queue). Data writes to 0x10 / 0x11 / 0x12 / 0x14 act on the timers in their own clk and a data write to 0x1B sets
  the CT pins in its own clk (and every data write is queued, which marks the engine modified). **Busy**: a data write
  sets the busy bit for 64 chip clocks (ymfm `32 * prescale`), counted from the write: the write clk's own `ce`
  counts. Timer A: period (1024 - value) x 64 chip clocks from the load (value = reg 0x10 x 4 + reg 0x11 bits 1:0);
  timer B: 16 x (256 - reg 0x12) samples minus (samples computed so far & 15) (MAME's free-running x16 phase), x 64
  chip clocks; each re-arms from its expiry with the value of that moment (timer B without the phase adjustment). A
  load bit written while the timer runs does not restart it. An expiry sets its flag only if its enable bit (0x14 bit
  2 / 3) is set at that moment; timer A with 0x14 bit 7 also queues the CSM key-on (all 32 operators).
* **Computation**: a sample takes at most **123 clk** from its tick's start, then `left` / `right` change with a
  one-clk `sample_ce`. Queued events cost 1 clk each, between samples.
* **Clock requirement**: `clk` >= 2 x the chip clock (one sample = 64 `ce` >= 128 clk > 123 + events). The fleet's
  48-57 MHz with a 3.58-4 MHz chip clock gives 768-1,024 clk per sample.
* **`/IC`**: its rising edge costs a 32-clk RAM clear (the registers and voices are reset by writing every RAM entry)
  before the queue moves on; `rst` does the same clear right after power-on.
* **Bus event rate** (queue: 32 entries with `QLOG2` = 5): keep **>= 9 clk between data writes / `/IC` edges**
  (address writes are free); then at most 14 events arrive while one sample is computed (124 clk with the tick's own
  queue clk) and 4 more during an `/IC` clear, far below the queue depth. Only when `clk` / `ce` < 3: also at most 3
  data writes per sample period on average (the queue drains 1 event per idle clk: 128 - 125 = 3 at `clk` = 2 x `ce`;
  at `clk` = 3 x `ce` it is 67, more than any bus can write). Any CPU bus is far slower (a Z80
  at 4 MHz writes at most every few CPU cycles = >= 40 clk at 50 MHz; a datasheet-compliant writer waits for busy
  = 64 chip clocks after a data write). `ovf` flags a violation.
* Samples are never lost: if a computation runs late (events backed up), the next one starts as soon as the queue
  reaches its tick; `sample_ce` then comes later, the sequence is unchanged.

### MAME behaviours reproduced (checked by the bench, so they are not guesses)

| | MAME / ymfm | here |
|---|---|---|
| sample | `generate()`: `clock(ALL)` (prepare if needed, envelope counter, noise / LFO, every channel: feedback shift, every operator: envelope on envelope clocks, phase), then `output()`, then `roundtrip_fp` | global step, then per channel: its 4 operators (key state, envelope, phase, output) in ymfm's order, then the channel sum. Equivalent: prepare reads only registers, and no channel reads another's state |
| prepare | only when a register was written (any data write, 0x14 through the mode-write path), after a CSM trigger, or every 4097 samples (`m_prepare_count++ >= 4096`); a reset marks it too; address writes do not | same: `modified` flag + 13-bit counter |
| operator order | channel c uses operators c, c + 16, c + 8, c + 24 (register offsets) as its operators 1-4; register 0x08 bits 3-6 key them in that order | same |
| key on / off | from the key-on sources (0x08 per operator, CSM): key on -> attack (phase 0; effective AR >= 62: attenuation 0 at once) unless already in attack, key off -> release | same |
| CSM | 0x14 bit 7: every timer A expiry sets the CSM key-on source of all 32 operators and marks every channel modified; the next prepare keys them on and clears the source | same (one source flag; the expiry is a queue event) |
| active mask | recomputed only in prepare: a channel produces output (and updates its feedback input) only if an operator is not in release or below 0x380 | same |
| envelope | envelope counter + 1 per sample skipping sub-count 3 (clocked every 3rd sample); ymfm's rate shift / 3-bit step, increment table, attack `att += (~att * inc) >> 4`, rates 62 / 63 frozen after the key-on; state changes only on envelope clocks; D1L 15 means 31 | same (attack step as `att - ceil((att + 1) * inc / 16)`) |
| rates | AR x 2, D1R x 2, D2R x 2, RR x 4 + 2, each + (key code >> (KS ^ 3)), 0 stays 0, clamp 63 | same |
| levels | TL x 8 + LFO AM (if 0xA0 bit 7: `lfo_am << (AMS - 1)`) + attenuation, clamped to 0x3FF; silent above 0x380 | same |
| phase | key code with the gaps removed (`kc - kc >> 2`) x 64 + key fraction + DT2 (0 / 384 / 500 / 608) + PM (`pm >> (6 - PMS)`, `<< 1`, `<< 2`), octave wrap (lowest step / highest step at the ends), 768-entry phase table >> (7 - block), + DT1 (table by key code, sign bit 2), x MUL (0 = 0.5) | same (20-bit phase) |
| LFO | counter += (16 + rate low nibble) << rate high nibble per sample, bits 29:22 index the waveform; 0x01 bit 1 holds it at 0; AM = (wave AM x AMD) >> 7, PM = (signed wave PM x PMD) >> 7; noise waveform written one entry ahead of the index (entries never written read 0) | same |
| noise | 17-bit LFSR (bit 0 = bit 17 ^ bit 14 ^ 1 after the shift) clocked twice per sample, latched when the counter reaches 0x0F bits 4:0 ^ 0x1F; noise operator = (envelope ^ 0x3FF) x 2, signed by the noise bit, no silence test | same |
| connection / feedback | operator 1 self-feedback `(fb0 + fb1) >> (10 - FB)`; modulation = operator / sum >> 1 by ymfm's algorithm table | same |
| status / IRQ | status = flags (bit 0 A, bit 1 B) + busy (bit 7); IRQ = any flag; 0x14 bits 4 / 5 reset the flags, bits 0 / 1 load / stop the timers | same |
| /IC | writes ignored while low; reset on the rising edge (`ym2151::reset`); MAME's output-port value is not touched | same |
| unused registers | every data write is stored in MAME's 256-byte file and marks the engine modified; only the bits ymfm reads matter; 0x19 goes to 0x19 or 0x1A by bit 7, a write to 0x1A is not stored | the chip keeps only those bits; every data write marks it modified |

## Fleet pool types (in the master since 2026-12-02)

`verify/pool_type_proposal.sv` = the text added to the master `chip_pool_pkg.sv` (md5 666d41d5); `rtl/ym2151sv_fleet.sv`
is linted against it. `jt51_i_t` / `jt51_o_t` were removed from the master once every core had moved (2026-12-02).
Users: SegaSystem16, Atari68K, Williams, NamcoSystem1 (slot `ym2151_0`).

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
} ym2151_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] left;
    logic signed [15:0] right;
    logic        sample_ce;
    logic        ct1;
    logic        ct2;
    logic        ovf;
} ym2151_o_t;
```

Swap notes for the per-core tasks (from the master's `jt51_i_t` comment only): there is no `cen_p1`; `ce` is the chip
clock itself (3.58 / 4 MHz). `left` / `right` are MAME's stream values (full scale 32768), so each core's mix level is
re-checked against MAME's route gains when it moves. Status is read at A0 = 1 (MAME).

## Implementation notes

* The FM engine every ymfm chip shares lives in `../fmsv` (2026-12-03, with ym3526sv): `fmsv_rate`, `fmsv_eg`
  (HELD 0: rates and sustain level registered with the stage-1 state), `fmsv_op` (`ws` tied 0), `fmsv_fp`, the sine /
  power / increment tables. OPM-specific: `ym2151sv_pg`, `ym2151sv_lfo`, the DT1 / phase tables, the rate scaling
  (x 2, RR x 4 + 2, key code >> (3 - KS)) in `ym2151sv.sv`, which also holds the register map, bus side and
  sequencing. A core lists `rtl/rodimus/fmsv/fmsv_*.sv` before this chip's files.
* One shared datapath, 3 clk per operator: S_A (register / state RAM data -> key state, rates, sustain level,
  phase-table index), S_B (envelope step, phase step), S_C (state written back; modulation, sine lookup + envelope
  level); the power table read follows in the next clk and the operator value in the one after, which is the next
  operator's S_B (or S_D2 after operator 4). Per channel: 4 x 3 + S_D + S_D2 + S_E (sum, feedback written back) = 15
  clk; 2 clk global step (counters, LFO / noise, noise-waveform RAM) and 1 clk to finish: 123 clk. The stage cuts keep the key-scaled rates apart from the envelope step (S_A / S_B) and the phase
  step chain (table shift, DT1, MUL, phase add) apart from the sine lookup (S_B / S_C).
* Storage (ALMs are the scarce resource in the fleet, so the register files sit in block RAM): operator registers in
  two M10Ks with byte enables (32 x {40, 60, 80, A0} and 32 x {C0, E0}, one 8-bit lane per register group), channel
  registers in one M10K (8 x {20, 28, 30, 38}); operator state RAM 32 x 33 (phase 20, attenuation 10, state 2, key 1)
  and channel RAM 8 x 28 (feedback[1], feedback input; feedback[0] is always the previous sample's feedback[1]) as
  `ramstyle = "MLAB, no_rw_check"`; sine + power share one dual-port M10K ROM; reset by a 32-clk clear sweep (`rst`, `/IC`), no per-entry flags. Outside the
  sweep the read and write addresses of the operator RAM are never equal in one clk (the bench checks it), the channel
  RAM is written at the channel being finished while the next one is read, and the register RAMs are written only while
  idle. The event queue is a 32 x 20 MLAB. The noise
  waveform is a 256 x 8 RAM (Quartus picks the block; one flag remembers whether entry 0 was written since `rst`,
  the only entry that can be read before it is written). Key-on sources (32) and the global registers in flops.
* No multiplier anywhere: MUL, the LFO depths and the attack step are shift-and-add.
* Quartus 17: declared before use, no `for (genvar`, no casts / bit-selects of expressions, no package imports
  (fleet `q17_check` and `fwdref` clean). Quartus numbers: REPORT.md.

## Verification

Reference = MAME's own device code compiled standalone: `ymopm.cpp` and `ymfm_opm.cpp` (+ headers) from `verify/mame/`
unmodified, behind `verify/shim/` (device / stream / timer / IRQ / output-port stand-ins; an exact timer and busy
schedule in half chip clocks; stream brought up to date every sample; synchronize callbacks run at once).
`ref_selftest` checks it against 86 hand-derived values. Every clk the bench moves the reference to that clk's time
(firing MAME's due timers) and compares the bus side: `dout` for the current `a0` against MAME's `read()`, `irq_n`,
busy time left, both timers (running, chip clocks left to expiry), the flags, registers 0x10-0x14, the address latch,
the reset-line state, the CT pins and the sample count; then it applies the clk's `/IC` edge and write to the
reference. On every tick MAME generates the sample and the bench keeps its outputs and whole synthesizer state,
compared at the RTL's `sample_ce`: both outputs (and MAME's stream divisor / floats), every register bit ymfm reads,
key-on sources, envelope counter, LFO counter, AM value, noise LFSR / counter / state, every written noise-waveform
entry, modified flag, prepare counter, active mask, every operator (phase, attenuation, envelope state, key) and every
channel (feedback pipe). Stimulus: music-like sequences, register chaos over all 256 addresses, envelope sweeps, LFO
sweeps (every waveform, rate, depth, PMS / AMS, LFO reset), noise at every frequency, all 128 key codes with DT1 / DT2
/ MUL, the octave underflow / overflow ends of the phase table, timer programming (short periods, flag resets,
enables, CSM), writes landing around timer expiries and at every clk offset around a tick, quiet stretches past the
4097-sample prepare, data-write bursts at the contract limit, `/IC` pulses and `/IC` held low with writes, a power-on
without rebuilding the model (stale noise-waveform RAM), the 16-bit output clamp; clock ratios 2-16 clk per `ce`, with
and without jitter. Results: `REPORT.md`.
