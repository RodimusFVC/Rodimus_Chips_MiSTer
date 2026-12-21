# ym3526sv

Yamaha **YM3526 (OPL)** and **YM3812 (OPL2)** FM synthesizer in SystemVerilog: 9 channels x 2 operators, rhythm mode
(bass drum, snare, tom, top cymbal, high hat), AM / PM LFOs with selectable depth, CSM, timers A / B with IRQ and
status register; on the YM3812 the four waveforms (register 0x01 WSE + 0xE0-0xF5); `TYPE` 2 = either chip, chosen at
run time (one pooled instance serves both); `TYPE` 3 = **Y8950** (MSX-Audio: the OPL + ADPCM-B with an external memory
port, the 4-bit I/O port and the keyboard ports; see "Y8950"). Own design, written from the
behaviour of MAME's `ym3526_device` / `ym3812_device` (`src/devices/sound/ymopl.cpp`, `.h`, `ymfm_mame.h`), which run
Aaron Giles' ymfm library (`3rdparty/ymfm/src/ymfm_opl.cpp` / `.h` `ym3526` / `ym3812` / `y8950`, `ymfm_adpcm.cpp` on
`fm_engine_base<opl_registers / opl2_registers>` in `ymfm_fm.h` / `.ipp`); BSD-3-Clause. MAME / ymfm is the
reference for every value, step and quirk; `verify/` holds a lockstep bench against MAME's own code (the MAME and ymfm
files compiled as they are behind a small shim, not retyped). Not derived from any other FPGA OPL implementation.
Status: YM3526 🟢 on hardware (Technos6502); YM3812 / TYPE 2 🟡 sim-verified; Y8950 (TYPE 3, 2026-12-13) 🟡 sim-verified,
not yet in Quartus / on hardware (numbers in `STATUS.md` / `REPORT.md`).

First user: **Arcade-Technos6502_MiSTer**, Mania Challenge (`matmania.cpp`, `maniach`: YM3526 at 12 MHz / 4 = 3 MHz on
a 6809E sound CPU, IRQ to FIRQ). Later: other OPL / OPL2 boards (Technos Renegade, Super Dodge Ball, Data East dec8
family, ...). Y8950 (TYPE 3, 2026-12-13): first user **Arcade-SNKZ80_MiSTer** (`snk.cpp`: victroad, bermudat /
worldwar, psychos, gwar, chopper1, tdfever, fsoccer).

## Files

| File | |
|---|---|
| `rtl/ym3526sv.sv` | the chip: bus side, queue, timers, register decode, operator cache (rates, KSL, multiple, PM), rhythm, sequencer (no multiplier / DSP; the OPL tables generated from ymfm's source); at its end `ym3526sv_adpcmb`, the Y8950's ADPCM-B unit, memory port and I/O / keyboard ports (instantiated by TYPE 3 only) |
| `../fmsv/rtl/fmsv_*.sv` | the shared FM engine (2026-12-03): effective rates, key state + envelope (`HELD` 1: the cached rates feed it directly), operator output incl. the OPL2 waveforms (sine + power in one M10K ROM), YM3014 output format, tables. See `../fmsv/README.md` |
| `rtl/ym3526sv_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::ym3526_i_t` / `ym3526_o_t` (master, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs: the 2026-12-13 superset with the Y8950 fields (**not yet in the master**; see "Fleet pool types") |
| `verify/make_scratch_pkg.py` | a scratch copy of the master `chip_pool_pkg.sv` with its ym3526 block replaced by the proposal's (the fleet wrapper is linted against it) |
| `verify/mame/` | MAME's `ymopl.cpp`, `ymopl.h`, `ymfm_mame.h` and the ymfm sources (`ymfm.h`, `ymfm_opl.*`, `ymfm_fm.*`, `ymfm_adpcm.*`, `ymfm_pcm.*`, `ymfm_ssg.h`, ymfm's `LICENSE`) in MAME's tree layout, copied unchanged (byte-identical to the MAME tree, checked with `cmp`) |
| `verify/shim/` | `emu.h` / `dirom.h` stand-ins for MAME's device, stream, timer (exact half-chip-clock schedule), IRQ callback and ROM API; `opl_access.h` (forced include: opens `private` / `protected` for reading the state, after the standard headers) |
| `verify/ref_api.*` | the bench's only view of the reference (create / time / reset / write / read / one sample / full state / bus state; Y8950: ADPCM-B state, reads with the data-port read map chosen, side-effect-free peek) |
| `verify/ref_selftest.cpp` | 91 checks of the reference against values worked out by hand from MAME's / ymfm's source (30 for the Y8950) |
| `verify/gen_tables.py` | writes (and `--check`s) the RTL's key-scale, multiple and PM tables from ymfm's source (sine / power / increments: `../fmsv`) |
| `verify/tb_top.sv`, `tb_ym3526.cpp` | lockstep bench (Verilator model vs MAME's device, per clk on the bus side, per sample on the synthesizer side, whole state). `TB_TYPE` = RTL TYPE, `TB_CHIP` = reference + stimulus chip (2 = Y8950), `TB_SEL` = `opl2` in the `rst` clks, `TB_MAMEMAP` = 1: the Y8950 data port read through MAME's own map (control), `TB_MAMEIRQ` = 1: MAME's timer-only /IRQ expected (control) |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | full campaign + coverage holes, mutants, `make selftest / lint / build / quick / full / controls / mutants / tables` (Y8950: `build6 / quick6 / full6 / controls6`). Bench configurations: obj0 TYPE 0 vs YM3526, obj1 TYPE 1 vs YM3812, obj2 / obj3 TYPE 2 with `opl2` 0 / 1 vs YM3526 / YM3812, obj6 TYPE 3 vs Y8950; controls (must fail): obj4 / obj5 = TYPE 2 with the wrong `opl2`, obj7 = TYPE 3 vs the Y8950 read through MAME's data-port map, obj8 = TYPE 3 vs YM3526, obj9 = TYPE 3 vs the Y8950 with MAME's timer-only /IRQ |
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
| `rd_n` | in | 1 | `/RD`: no effect on the YM3526 / YM3812 (MAME's reads have no side effects; `dout` is live). TYPE 3: a read happens when the `/CS` + `/RD` strobe (with `/WR` high) **ends**, with `a0` of its last clk (side effects: see "Y8950"); `dout` stays live |
| `a0` | in | 1 | 0 = address register (write) / status (read), 1 = data (MAME `write(offset & 1)` / `read(offset & 1)`) |
| `din` | in | 8 | D7-D0 in |
| `dout` | out | 8 | read data, combinational from the chip state and `a0`: `a0` = 0: status `{IRQ, flag A, flag B, 0, 0, 1, 1, 0}` (flags hidden by their mask bits in register 0x04; MAME `status() | 0x06`); `a0` = 1: 0xFF. TYPE 3: status `{IRQ, T1, T2, EOS, BUF RDY, 0, 0, PCM BSY}`, data port per the read map ("Y8950") |
| `irq_n` | out | 1 | `/IRQ`: low while a timer flag is set and not masked (MAME's IRQ callback); TYPE 3 also the EOS / BUF RDY flags ("IRQ SOURCES") |
| `ic_n` | in | 1 | `/IC`: a **falling edge** = MAME `device_reset()` (registers to 0, voices and feedback reset, status 0, IRQ off, both timers stopped). Kept, as in MAME: address latch, envelope counter, LFO / noise state, active-channel mask, prepare counter, sample count. Writes while it is low are accepted (MAME has no lockout). Tie 1 if the board never pulses it |
| `snd` | out | 16 signed | sound: MAME's stream output 0 (see below) |
| `sample_ce` | out | 1 | one clk when `snd` changes (one sample per 72 `ce`) |
| `ovf` | out | 1 | sticky (cleared by `rst`): a bus event was dropped because the event queue was full (contract violated, see timing); TYPE 3 also: the ADPCM memory contract was violated ("Y8950"). Leave open in a core that meets the contract |
| `mem_req`, `mem_we`, `mem_a`, `mem_wd` | out | 1, 1, 21, 8 | TYPE 3: ADPCM memory request (read / write `mem_wd`) of byte `mem_a` (MAME's 21-bit space); 0 on TYPE 0 / 1 / 2 |
| `mem_ack`, `mem_rd` | in (tri0) | 1, 8 | TYPE 3: the request is done in the clk with `mem_ack` = 1 (read: `mem_rd` taken then); tie 0 / leave open elsewhere |
| `kb_in`, `kb_out`, `kb_we` | in (tri0), out, out | 8, 8, 1 | TYPE 3: keyboard IN0-IN7 (read at register 05), OUT0-OUT7 (register 06, latched) and a one-clk pulse after each write to 06 |
| `io_in`, `io_out`, `io_dir`, `io_we` | in (tri0), out, out, out | 4, 4, 4, 1 | TYPE 3: I/O port IO0-IO3 as read (register 19), output value (register 19 & register 18, latched), direction (register 18, 1 = output), one-clk pulse after each write to 19 |

Parameters:

| Parameter | Default | |
|---|---|---|
| `TYPE` | 0 | 0 = YM3526 (OPL), 1 = YM3812 (OPL2: register 0x01 bit 5 WSE + 0xE0-0xF5 waveform select), 2 = YM3526 or YM3812 chosen at run time by `opl2` (see TYPE 2), 3 = Y8950 (see "Y8950"). On TYPE 0 / 3 the waveform logic and its register RAM are constant-folded away; TYPE 0 / 1 / 3 ignore `opl2` (the select is the constant `TYPE == 1`, as before); TYPE 0 / 1 / 2 have no ADPCM-B logic (outputs constant 0, inputs unused) |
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

## Y8950 (TYPE 3)

MSX-Audio: the OPL of TYPE 0 (YM3526 register set, FM engine unchanged) plus ADPCM-B with an external memory port, the
4-bit I/O port and the 8-bit keyboard ports. Written from MAME's `y8950_device` (`ymopl.cpp`) on ymfm `y8950`
(`ymfm_opl.cpp`) and `adpcm_b_engine` / `adpcm_b_channel` / `adpcm_b_registers` (`ymfm_adpcm.cpp`); the datasheet
(`docs/Y8950_datasheet.pdf`, Yamaha No.85-10: register map, pins, bus timing) for the data-port read map. MAME is the
reference for every value, step and quirk, with **two deliberate deviations (owner decisions): the data-port read map
and the /IRQ sources** (below), each in one marked place in the RTL with MAME's behaviour as the fallback.

### Register writes (MAME `y8950::write_data`)

| Address | Goes to |
|---|---|
| 04 | the FM engine (timers, flags, masks; as TYPE 0), and bit 4 = 1 clears EOS. Bits 4 / 3 mask EOS / BUF RDY in the status |
| 06 | keyboard out: `kb_out` = data, `kb_we` pulse (MAME's keyboard write callback) |
| 07 | ADPCM-B control: bit 7 START, 6 REC, 5 MEMDATA (external memory), 4 REPEAT, 0 RESET (3 SP-OFF: no effect in MAME) |
| 08 | bits 7:6 to the FM engine (CSM, NOTE SEL); bits 1:0 to ADPCM-B (bit 1 64K, bit 0 ROM: 32-byte address units, else 4-byte units; bits 3:2 no effect in MAME) |
| 09-0C | ADPCM-B start / stop address (units) |
| 0F | ADPCM-B CPU data (and the memory actions below) |
| 10-11, 12 | delta-N (pitch), level |
| 0D-0E, 15-17 | prescale, DAC data: stored by MAME, read by nothing (not kept here) |
| 18 | I/O direction (bits 3:0); **not reset by `/IC`** (MAME's `reset` leaves `m_io_ddr`) |
| 19 | I/O data: `io_out` = data & direction, `io_we` pulse (MAME's I/O write callback) |
| others (05, 13, 14, 1A-FF) | the FM engine. Writes to 06, 07, 09-12, 15-19 never reach the FM engine (no "modified" mark, no prepare) |

### Reads (TYPE 3: a read happens at the end of the `/CS` + `/RD` strobe; `dout` is live, so the CPU sees the value before the side effect)

* **Status** (`a0` = 0): `{INT, T1, T2, EOS, BUF RDY, 0, 0, PCM BSY}`; T1 / T2 / EOS / BUF RDY hidden by register 04
  bits 6 / 5 / 4 / 3; EOS / BUF RDY are the interrupt flags of "IRQ SOURCES" below, INT = /IRQ. Side effect (MAME
  `read_status` -> `set_reset_status(status, ~status)`): **a timer flag that is set but masked is cleared by the
  read** (an unmasked one stays; the EOS / BUF RDY flags are not touched).
* **DATA-PORT READ MAP** (`a0` = 1), owner decision 2026-12-02, one clearly marked block in the RTL
  (`ym3526sv_adpcmb`, "DATA-PORT READ MAP"): the datasheet's readable registers, p.7:

  | Address | Here (datasheet) | MAME `y8950::read_data` |
  |---|---|---|
  | 05 Key Board IN | `kb_in` (MAME's keyboard read callback) | same |
  | 0F ADPCM-DATA | ymfm `adpcm_b_channel::read(8)`: with MEMDATA, no START, no REC: the next memory byte (`read_ram`, with its side effects: two dummy bytes first, address advance, drain / EOS / repeat at the end), else 0 | 0xFF (`default`) |
  | 09 | 0xFF (not readable) | ADPCM-B `read(2)` = 0 |
  | 19 I/O DATA | `{4'b0000, io_in}` (MAME returns its I/O read callback's byte; here the upper nibble is 0) | same |
  | 1A PCM-DATA | 0 (ymfm `read(0x13)`; no AD converter in MAME) | same |
  | anything else | 0xFF | same |

  **This is deliberate deviation 1**: MAME's `case 0x09: // ADPCM data` is a typo for 0x0F (0x0F - 7 = ADPCM-B
  register 8, the only one `adpcm_b_channel::read()` answers). The bench reads the reference through the datasheet map
  (`ref_api` `ym_ref_read_y(..., mamemap 0)`: 0x0F -> ymfm's own `m_adpcm_b.read(0x08)`, 0x09 -> 0xFF, everything else
  MAME's `read_data()`); control obj7 reads it through MAME's map and is caught. **Fallback (owner 2026-12-13):** if
  the datasheet map fails on hardware, change `8'h0f` to `8'h09` in that block and in the heavy-read condition
  (`ev_rd && addr == 8'h0f`) and record it in `STATUS.md`. SNK boards map no data-port read at all (`status_r` only).

### IRQ SOURCES (deliberate deviation 2, owner decisions 2026-12-13)

MAME's ymfm drives the Y8950's /IRQ from the timers only (`m_irq_mask = TIMERA | TIMERB`; `y8950::ALL_IRQS` is never
applied) and shows the live ADPCM-B EOS / BRDY in the status. The datasheet's pin table says /IRQ comes "from two
timers and ADPCM / memory control. Maskable depending on program"; the owner decided to follow it. **The datasheet
gives bit names only (04: IRQ RST, T1 MSK, T2 MSK, EOS MSK, BR MSK, ST2, ST1; status: INT, T1, T2, EOS, BUF RDY,
PCM BSY); the semantics below are the owner's assumption — the OPL timer-flag rules (as verified on TYPE 0 / MAME)
extended to EOS / BUF RDY — not datasheet text:**

* EOS and BUF RDY are latched interrupt flags with exactly the timer flags' rules: a flag is **set when its ADPCM-B
  condition rises** (MAME's channel EOS / BRDY going 0 -> 1), **masked or not**; while its mask (04 bit 4 / bit 3) is on
  it is hidden from the status, INT and /IRQ, and it shows (and interrupts) again when the mask comes off. It is
  cleared by: writing 04 with its mask bit set (bit 7 clear; as bits 6 / 5 reset T1 / T2), IRQ RST (04 bit 7 = 1:
  all four flags), a status read while it is masked (as the Y8950's timer flags, MAME `read_status`), and when its
  ADPCM-B condition clears (EOS: 04 bit 4 written 1, START; BUF RDY: a CPU byte written in CPU-driven playback).
* /IRQ is a level: low while any unmasked flag (T1, T2, EOS, BUF RDY) is set; status bit 7 INT = the same OR. PCM BSY
  never interrupts.
* Power-on and `/IC`: register 04 = 0, EOS flag 0, **BUF RDY flag 1** (the ADPCM-B powers up with BRDY set) — so
  **/IRQ is low from power-on until the program masks BUF RDY (04 bit 3) or resets it (04 bit 7, or a 04 write with
  bit 3)**. SNK's sound CPU takes the IRQ on its assert edge (`ymirq_callback_2`); a program that never touches those
  bits would see one stuck /IRQ and no timer edges. **The first SNKZ80 HW test (Victory Road / Guerrilla War / Psycho
  Soldier sound) is the check.**
* The timer flags T1 / T2 are unchanged (MAME / the OPL as on TYPE 0, plus the Y8950's status-read clear).
* One marked place in the RTL: "IRQ SOURCES" in `g_y8950` (`localparam bit IRQ_DS = 1'b1`). **Fallback (owner): if
  hardware shows it wrong, set `IRQ_DS = 0`** = MAME's timer-only /IRQ with the live EOS / BRDY in the status (the flag
  logic is then unused), and say so in `STATUS.md`.
* Bench: the reference is MAME; the bench keeps the two flags itself from MAME's ADPCM-B flag changes per event
  (`/IC`, write, read, tick; `y_flags`), builds the expected status and /IRQ from them, and compares the chip's flags
  every clk. Control obj9 (`TB_MAMEIRQ`: expect MAME's /IRQ and status) must be caught.

### ADPCM-B behaviours reproduced (checked every clk by the bench)

| | MAME / ymfm `adpcm_b_channel` | here |
|---|---|---|
| clock | once per sample (`y8950::generate`: FM clock, ADPCM clock, FM output, ADPCM output, roundtrip): idle unless START, no REC and internally playing (then: previous output = output, position 0, internal playing off); position += delta-N, on a carry one nibble: delta = (2n + 1) x step / 8 (sign bit 3), accumulator clamped to 16 bits, step x {57,57,57,57,77,102,128,153} / 64 clamped 127..24576, previous = output, output = accumulator; buffer empty: accumulator 0, step 127, EOS, (no REPEAT) internal playing off; then with fewer than 3 nibbles a fetch | the same, in the tick's clk (the FM sample's `ce`), at the pins |
| fetch | CPU-driven (no MEMDATA): the CPU byte is taken if one was written (BUF RDY 0), BUF RDY set; memory: latch the start (`start << 5` for ROM / 64K, `<< 2` otherwise; 0 without MEMDATA) on the first access, read a byte, also into the CPU data register, advance (end unit at its last byte stops: the last 3 nibbles are dropped, REPEAT re-latches; unit 0xFFFF wraps to 0, the "limit" of the Y8950 is never written) | the same |
| START (07 bit 7, bit 0 clear) | buffer, position, accumulator, output cleared, step 127, PLAYING + internal playing, EOS off, BUF RDY on, address to latching | the same |
| RESET (07 bit 0) | BUF RDY on, EOS on if it was playing, internal playing off; output held, PLAYING kept | the same |
| 07 without START | BUF RDY on; PLAYING / drain / internal playing / suppress off; address to latching (EOS kept) | the same |
| 0F write | START: (CPU-driven) BUF RDY off; MEMDATA + REC: `write_ram` (write, advance; at the end EOS, latching, with REPEAT suppress: later writes put the byte back into the buffer and do a read cycle); otherwise `read_ram` (a read whose byte is dropped) | the same |
| `read_ram` | first access: pad the buffer to 2 bytes with the CPU data (the two dummy reads), then the top byte out, BUF RDY on; at the end: drain the buffer, then EOS and (REPEAT) a dummy byte + a fetch from the start, else back to latching | the same |
| output | `(prev x (0x10000 - pos) + out x pos) >> 16`, `x level >> (8 + 3)`, added to the FM sum before `roundtrip_fp` | the same, from the state right after each tick (2 multiplies, pipelined, a 2-entry FIFO into the sample computation) |
| `/IC` | ADPCM-B registers 0 (limit 0xFFFF), channel reset (BUF RDY on, address 0 = not latching, step 127) | the same; ports and I/O direction kept |

Not modelled, because MAME does not model it either: AD / DA conversion (REC without MEMDATA records nothing; SP-OFF,
DAC data, PCM-DATA = 0), the prescaler, busy times after writes.

### Memory port (TYPE 3; contract in the `upd7759sv` style)

* `mem_req` rises with `mem_a` / `mem_we` / `mem_wd` stable and stays high until the first clk with `mem_ack` = 1 (that
  clk or any later one); it is low for at least one clk before the next request. A read's `mem_rd` is taken in the
  clk with `mem_ack`. `mem_ack` while `mem_req` is low is ignored. A same-clk ack (cache hit), a 1-clk BRAM and DDR3 all
  work. `rst` drops `mem_req` at once (a request in flight is abandoned); `/IC` lets it finish.
* Accesses come in MAME's order: at most one read per sample during playback (in the tick that needs it), and per
  data-port access to 0F outside START at most one write (REC) and one read; a write goes out before a read.
* **Latency contract.** The chip holds one read and one write; a read's byte is merged into the buffer / CPU data when
  it arrives. Each access must complete (a) during playback: within one sample period (72 `ce`) of its tick, and (b)
  for CPU accesses: before the next ADPCM memory event of the bus, i.e. **the ADPCM memory events of the bus (writes
  to 07; reads of 0F with MEMDATA and no START / REC; writes to 0F without START) must be at least 2 x (latency + 1)
  clk apart**. The bench runs latencies 0 .. 48 clk with those events >= 112 clk apart; any 8-bit CPU at <= 4 MHz on a
  48-50 MHz fabric is slower (Z80 at 4 MHz: >= 11 T-states = 132 clk per I/O instruction; 6809 at 1.5 MHz: >= 160 clk
  per store). Violations set `ovf` (a new access while one of its kind is pending, buffer data used before its byte
  came, the output FIFO). While a read is pending, `dout` at 0F shows the buffer without that byte (within the
  contract no read strobe ends then; the bench does not compare `dout` at 0F while a read is pending).

### Ports

`kb_in` is read at 05, `{0000, io_in}` at 19 (MAME's read callbacks); `kb_out` / `io_out` are latched with a one-clk
`kb_we` / `io_we` (MAME's write callbacks; `io_out` = data & direction at the write); `io_dir` = register 18. Power-on
(`rst`): all 0. `/IC` changes none of them (MAME's reset calls no callback and keeps the direction).

## Victory Road / SNK Y8950 hookup (`snk.cpp`; owner's core, for reference)

| | MAME |
|---|---|
| clock | `Y8950(config, "ym2", 8_MHz_XTAL / 2)` (victroad, bermudat family: "verified on pcb"), `4000000` (tdfever family): 4 MHz = 55,555 Hz samples |
| bus | sound Z80: `0xF000` read `status_r`, write `address_w`; `0xF400` write `data_w` (no data-port read) |
| IRQ | `ymirq_callback_2`: assert only (sound IRQ scheduler) |
| ADPCM memory | ROM region `"ym2"` (0x20000 bytes, read-only: `mem_we` is never 1 unless a game records) |
| mixing | `add_route(ALL_OUTPUTS, "mono", 2.0)` (victroad, bermudat, psychos, gwar, chopper1); 1.0 (tdfever family) |

| Chip pin | Connect to |
|---|---|
| `ce` | 4 MHz enable |
| `cs_n` / `we_n` / `rd_n` / `a0` | Z80 access to 0xF000 (A0 = 0) / 0xF400 (A0 = 1): strobes end at the end of the bus cycle |
| `mem_*` | the ADPCM ROM (BRAM or DDR3 byte port); `mem_a` within 0x20000 for these sets (mask it to the ROM size) |
| `kb_in` / `io_in` | 0 (not connected on SNK; MAME's unset callbacks read 0) |
| `snd` | signed 16-bit, MAME float x 32768, x 2.0 (or 1.0) into the mono mix |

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

## Fleet pool types (in the master since 2026-12-02; Y8950 superset in the master since 2026-12-13)

`verify/pool_type_proposal.sv` = the master `chip_pool_pkg` ym3526 block, text-identical (`make lint` checks it with
`verify/make_scratch_pkg.py` + `cmp`, and lints `rtl/ym3526sv_fleet.sv` against the master package itself, TYPE 0-3).
History: the pair since 2026-12-02, `opl2` 2026-12-11, the Y8950 fields 2026-12-13 (superset, new fields last; master
md5 37554936). Users of the types (TehkanZ80, Technos6502, SNKZ80) tie the new input fields (`mem_ack`, `mem_rd`,
`kb_in`, `io_in` = 0) at their next sync, as with `opl2`. One pair for every TYPE:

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
    logic        opl2;      // TYPE 2 chip select (1 = YM3812), taken while rst is high; ignored by TYPE 0 / 1 / 3
    logic        mem_ack;   // TYPE 3: ADPCM memory answer (tie 0 elsewhere)
    logic  [7:0] mem_rd;
    logic  [7:0] kb_in;     // TYPE 3: keyboard IN0-IN7
    logic  [3:0] io_in;     // TYPE 3: IO0-IO3
} ym3526_i_t;

typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic signed [15:0] snd;
    logic        sample_ce;
    logic        ovf;
    logic        mem_req;   // TYPE 3 only (0 elsewhere): ADPCM memory request
    logic        mem_we;
    logic [20:0] mem_a;
    logic  [7:0] mem_wd;
    logic  [7:0] kb_out;    // keyboard OUT0-OUT7 + write pulse
    logic        kb_we;
    logic  [3:0] io_out;    // I/O port value, direction (1 = out), write pulse
    logic  [3:0] io_dir;
    logic        io_we;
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
* TYPE 3 (`ym3526sv_adpcmb`, only instantiated there): the ADPCM-B state (~200 flops), no RAM. Multipliers: decode
  (2n + 1) x step (4 x 15 bits) and step x scale (15 x 8), output (out - prev) x position (17 x 17) and x level
  (16 x 9): four `*` operators, i.e. up to 4 DSP blocks (or LUT multipliers) on TYPE 3, none on TYPE 0 / 1 / 2. The
  whole ADPCM-B step of a tick or a bus access is one clk (the decode, the address advance and compare, the buffer
  shifts): the longest new path; split the decode into a second clk if Quartus misses timing.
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

**Y8950 (TYPE 3, obj6):** the same per-clk / per-sample machinery against MAME's `y8950_device`, plus: `dout` compared
every clk against a side-effect-free peek of the reference (`ym_ref_peek_y`: the ADPCM-B channel / registers and the
FM status / IRQ are saved and restored), the read itself applied to the reference at its strobe end through the
datasheet read map; the **whole ADPCM-B state compared every clk** (status incl. the internal drain / playing /
suppress bits, buffer, nibble count, position, address incl. the latching state, accumulator, output, previous output,
step, every register bit ymfm reads, the I/O direction; a byte still on its way from memory is taken from the bench
memory), the port writes (`kb_we` / `io_we` against MAME's callbacks) and **every memory access one by one** (the bench
is the memory: MAME's accesses are logged by its hooks, the chip's are compared at their `mem_ack`, in order, and the
number pending must match every clk). Memory latency per segment: 0, 1, 0-3, 0-48 or 46-48 clk. Stimulus: the FM
stimulus above (half the segments; its register chaos hits the ADPCM-B registers too) plus CPU-driven and memory
playback in every memory mode, repeat, START / stop / RESET, memory reads through 0F (dummy reads, drain, repeat),
recording (end, suppressed writes, read back, play back), ports and data-port reads at every address, status reads
with masked timer flags, ADPCM-B writes and START landing at clk offsets around ticks, `/IC` with memory accesses in
flight; directed: every nibble, both accumulator and step clamps, each memory mode x repeat x latency mode, the 0xFFFF
wrap, addresses above 1 MB, memory reads and recording in each mode. Controls obj7 (MAME's read map), obj8 (TYPE 3
against the YM3526) and obj9 (MAME's timer-only /IRQ) must be caught.
