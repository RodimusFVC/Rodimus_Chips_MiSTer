# upd7759sv

NEC **uPD7759** ADPCM speech processor in SystemVerilog, plus the **uPD7756** (`UPD7756 = 1`). Own design, written from
the behaviour of MAME's `upd775x_device` / `upd7759_device` / `upd7756_device` (`src/devices/sound/upd7759.cpp`, `.h`;
BSD-3-Clause, copyright-holders Juergen Buchmueller, Mike Balfour, Howie Cohen, Olivier Galibert, Aaron Giles). MAME
is the reference for every state, wait, byte and quirk; `verify/` holds a lockstep bench against MAME's own code
(MAME's two files compiled as they are behind a shim, not retyped). Not derived from any other FPGA implementation.
Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers in `REPORT.md`).

First user: Sega System 16B (slave mode, DRQ = sound Z80 NMI). Later: System 18 and other boards in stand-alone mode
(ROM port), Sega C2 (`START_DELAY = 250`).

## Files

| File | |
|---|---|
| `rtl/upd7759sv.sv` | the chip (one module; no RAM, no multiplier; the 128-entry ADPCM step table is a case ROM) |
| `rtl/upd7759sv_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::upd7759_i_t` / `upd7759_o_t` (**proposed**, see below) |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/mame/` | MAME's `upd7759.cpp` / `upd7759.h`, copied unchanged (md5 `ff357496` / `be58c1e2`) |
| `verify/gen_ref.py` -> `verify/upd7759_ref.h` | the reference: both MAME files pasted whole + shim (edits listed in the script) |
| `verify/gen_tables.py` | prints the RTL's step-table function from MAME's `upd775x_step` (checks the sign symmetry it relies on) |
| `verify/ref_selftest.cpp` | 43 checks of the reference against values worked out by hand from MAME's source |
| `verify/tb_top.sv`, `tb_upd7759.cpp` | lockstep bench: 3 chips (7759, 7759 + delay 250, 7756) against 3 reference instances |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | full campaign, mutants, `make selftest / lint / build / quick / full / mutants` |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

Build output goes to `/Work/Projects/verilator_local_files/upd7759sv/build` (Verilator 4.204).

## Interface (`upd7759sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock; everything is synchronous to it |
| `rst` | in | 1 | power-on state (synchronous, high): MAME's constructor + `device_reset`. Pin views start high (`/MD`, `/RESET`, `ST` = 1): hold the pins high while `rst` is high, or a low pin is seen as an edge afterwards. `rst` drops `rom_req` at once (a request in flight is abandoned) |
| `ce` | in | 1 | chip clock enable, one pulse per chip clock (MAME `STANDARD_CLOCK` = 640 kHz) |
| `md` | in | 1 | `/MD` level. 1 = stand-alone, 0 = slave. Falling while idle and not in reset starts a slave sample; rising while idle and not in reset selects stand-alone; otherwise only the level is kept (MAME `md_w`). Ignored with `UPD7756 = 1` |
| `reset_n` | in | 1 | `/RESET` level. Falling: chip reset (MAME `device_reset`); while low, `ST` and `/MD` edges are ignored (MAME `reset_w`) |
| `start` | in | 1 | `ST` level. Falling while idle, stand-alone and not in reset: start the sample whose number is in the data latch (MAME `start_w`). Tie 1 if unused |
| `wr`, `din` | in | 1, 8 | data port: one write per `wr` clk (MAME `port_w`); the chip keeps the last byte (sample number / slave data) |
| `busy_n` | out | 1 | MAME `busy_r()`: 1 = idle |
| `drq` | out | 1 | DRQ as the board sees it (the level MAME last passed to the DRQ callback: slave mode only, see quirks). 0 for the 7756 |
| `rom_req`, `rom_a` | out | 1, 17 | ROM request (stand-alone only): `rom_req` rises with `rom_a` stable and stays high until the first clk with `rom_ack` = 1; it is low for at least one clk before the next request |
| `rom_ack`, `rom_d` | in | 1, 8 | `rom_d` is taken in the clk with `rom_ack` = 1 (that clk or any later one; `rom_ack` while `rom_req` is low is ignored). A 1-clk BRAM (ack the clk after req), a same-clk cache hit (ddr_rom byte port `byte_rdy`) and DDR3 all work |
| `sample` | out | 16 signed | output sample, see below |
| `sample_ce` | out | 1 | one clk per output sample (every 4th `ce`: 160 kHz at 640 kHz), in the clk `sample` changes |

Parameters: `UPD7756` (0 = uPD7759, 1 = uPD7756: no slave mode, no DRQ, sample offsets `msb << 8 | lsb` instead of
`msb << 9 | lsb << 1`); `START_DELAY` (MAME `set_start_delay`, chip clocks added to the first request's wait; 0..65535).

### Output sample: width and scaling

`sample` is MAME's `m_sample` (int16, the ADPCM accumulator) as MAME's stream carries it: the value at the start of each
output sample, and 0 when the chip is idle at that moment. **MAME's float output = `sample` / 256** (`sample_scale` =
128 / 32768), so ±256 is MAME's ±1.0. Like MAME, nothing clamps it: real speech data stays near ±256 (the chip's DAC is
9 bits), synthetic data can walk further, and the 16-bit value wraps where MAME's int16 wraps. A mixer that wants
MAME's levels takes `sample` x gain / 256 (16B: the speech route is 0.48, the YM2151 0.43).

## Timing contract

**The model is MAME's, step for step.** Time is counted in chip clocks; step *n* is the *n*-th `ce`. MAME runs the chip
with two engines, and so does `upd7759sv`:

* **Slave mode** (`/MD` low): a one-shot timer. `/MD` falling arms it to fire at the next `ce` (MAME: a zero-delay timer
  at the `/MD` write); each firing does one *advance* (latch a byte, run the ADPCM decoder, raise / drop DRQ, pick the next
  state and wait) and re-arms it with the new wait as an **unsigned 32-bit** count (MAME `m_clock_period * m_clocks_left`
  with an `s32` going into a `u32` multiply).
* **Stand-alone mode**: MAME's sound stream (chip clock / 4). Every 4th `ce` is an output sample: it outputs `sample`,
  adds 4 chip clocks to a pool (MAME `m_pos`, 12 bits here, wraps like the `u32` it is in MAME) and spends the pool on the
  waits, advancing whenever a wait runs out, until the pool is empty (a negative wait gives clocks back to the pool). So
  advances happen in batches at the output-sample rate, as in MAME. A sample started by `ST` advances out of `START` at the
  next output sample.
* **Order inside a step**: timer first, then the output sample. Host events (pins, data) that arrive before a `ce`, or in
  its clk, come before that step. This is MAME with the stream updated every output sample, host writes made just before a
  chip-clock edge, and the slave chain at the phase of the `/MD` write (`verify/gen_ref.py` header has the exact schedule).
* **Pin / data events** take effect as soon as they arrive, between `ce`'s: `busy_n` reflects a `ST` or `/MD` start, and a
  reset, in the next clk, as MAME's `busy_r()` does right after the write. Events arriving in one clk are applied in the
  order **`/MD`, `/RESET`, `ST`, data** (16B writes `/MD` then `/RESET` from one control write; MAME's comment: "if the /MD
  line goes low at the same time /RESET goes low, no sample should be started"). A pin pulse of one clk is caught.
  While the sequencer works on a `ce` (at most ~10 clk, see below) events wait and are applied right after it; **changes of
  different pins made in different clks must therefore be at least 16 clk apart** (any CPU writing through a port is far
  slower: the 16B Z80 needs >= 2.2 us per `OUT`). Data writes have no spacing rule.
* **Slave data**: DRQ rises at the advance that requests a byte and falls 21 chip clocks later (`DROP_DRQ`); the byte is
  latched from the data port at the next advance that reads (MAME `m_fifo_in`: the last byte written; the bytes answering
  LAST_SAMPLE's and ADDR_LSB's requests are overwritten by the next request's byte before anything reads them). The CPU has 32-44 chip clocks for header / address bytes and
  8 x the sample rate for ADPCM bytes. A late byte is simply not there yet: the chip reads whatever the latch holds, as
  MAME does. (In slave mode a sample rate of 5 or less stalls the chip, see the quirks.)
* **Fabric clock**: per `ce` the sequencer needs at most 1 clk for pending events plus up to 9 clk (stand-alone: up to
  3 advances in one output sample; slave: 3 clk); measured maximum 8 clk per `ce` in the random runs. Any `clk` >= ~12 x
  the chip clock is enough (7.7 MHz for 640 kHz; the fleet's 48-50 MHz gives 75-78 clk per `ce`).
* **ROM latency** (stand-alone): the byte for the next reading advance is predicted from the state and fetched as soon as
  the previous one is used. Consecutive reads are at least 8 chip clocks apart (measured minimum, at the out-of-spec sample
  rate 1), so the store may take **up to ~7 chip clocks** (~500 clk at 48 MHz) without any effect; verified with latencies
  of 0 clk, 1 clk (BRAM), DDR-like and up to 6 chip clocks in the random runs, with no step ever late. A sample started by `ST` invalidates the
  prefetch (a board may have switched ROM banks while idle); its first read comes 114+ chip clocks later.
* **Outside that envelope** the chip is still exact, but late: a slower ROM, or the clock burst of the first stand-alone
  sample after slave-mode use (see quirks), makes a step take longer than a `ce` period. No `ce` is lost (16-bit pending
  counter); `busy_n` / `drq` / `sample` lag until the chip has caught up, and pin events that arrive meanwhile are applied
  after the pending steps. The bench checks this case too (slow-ROM runs, latencies up to 600 clk, compared per step).

### MAME behaviours reproduced (checked by the bench, so they are not guesses)

| | MAME | here |
|---|---|---|
| waits | FIRST_REQ 70 (+ start delay), LAST_SAMPLE 28, DUMMY1 32, ADDR_MSB 44, ADDR_LSB 36, DUMMY2 36, headers 36, silence 1024 x (n + 1), nibbles 4 x rate; a DRQ state splits off 21 clocks of `DROP_DRQ` first | same |
| negative waits | rate <= 5: `post_drq_clocks` = 4 x rate - 21 < 0 | slave: the timer gets (u32) -n, i.e. the chip stalls ~2^32 chip clocks (1.86 h at 640 kHz) until reset; stand-alone: the clocks go back to the pool |
| stand-alone pool | `m_pos` gains 4 per output sample, also in slave mode while busy (the loop that spends it only runs stand-alone) | 12-bit pool; the first stand-alone sample after slave use spends whatever slave mode left in it (0..4095 clocks) at once |
| idle remainder | the pool clocks left when the chip goes idle (0..3) are spent at the next `START` | same |
| `START` timing | stand-alone: at the next stream sample; slave: immediately | next output sample; next `ce` |
| DRQ pin | the callback is only called from the slave timer and from `device_reset` (only if the internal DRQ was set) | `drq` = last callback level; stand-alone mode never moves it |
| slave sample number | `m_req_sample` = 0x10; a first byte < 0x10 ends at once | same |
| end of sample | header 0x00 after a valid header; 0x00 before the first valid header = 1024-clock silence | same |
| repeat | 0xC0-0xC7: the next block is played r + 1 times; the count survives into the next sample (a sample that ends inside a repeat makes the next sample's first header jump to the old repeat offset) | same |
| ADPCM | 16 x 16 step table, state -1 / 0 / +1 / +2 / +3 clamped 0..15; `m_sample` int16, no clamp, wraps; silence resets sample and state | same |
| idle advance | the slave timer still fires once after the chip goes idle; the IDLE advance sets the wait to 4 | same |
| offsets | 7759: `msb << 9 \| lsb << 1`, + 1 at DUMMY2; 7756: `msb << 8 \| lsb`; ROM reads masked to 17 bits | same |
| pins | `ST` / `/MD` ignored in reset; `/MD` only acts while idle (a rise during a slave sample leaves slave mode on); `ST` ignored while busy or in slave mode; reset keeps the data latch and pin levels | same |
| both engines | `/MD` raised while the slave timer is still pending (after the last DROP_DRQ) and `ST` started: timer and stream both advance the one state machine | same (no known game does this) |
| stream output | 0 while idle (at the stream sample) | same |

Not reproduced (depends on how MAME's sound system happens to split its stream updates, so it is not a property of the
chip): when the chip goes idle in stand-alone mode, MAME adds 4 more pool clocks, and writes the last value instead of 0,
for every remaining sample of the stream buffer being computed. Here the stream is updated every output sample, the
deterministic case of MAME's rule; the pool keeps only the 0..3 remainder.

## Sega System 16B hookup (`segas16b.cpp`)

| | MAME |
|---|---|
| clocks | sound Z80 at 5 MHz (`MASTER_CLOCK_10MHz / 2`); uPD7759 at `STANDARD_CLOCK` 640 kHz (board: D7759C, 640 kHz input) |
| Z80 memory | `0000-7FFF` ROM, `8000-DFFF` bank `soundbank`, `E800` sound latch (mapper `pread`), `F800-FFFF` RAM |
| Z80 I/O (mask FF) | `00-01` (mirror 3E) YM2151; **`40`** (mirror 3F) write: `upd7759_control_w`; **`80`** (mirror 3F) read: `busy_r() << 7`, write: `port_w`; `C0` (mirror 3F) read: sound latch |
| `upd7759_control_w(d)` | only if the sound ROM region is larger than 0x10000 (sets with speech ROMs): `md_w(!d7)`, then `reset_w(d6)`, then the bank from d5-d0 (by ROM board: 171-5358: d5-d2 = /CS for the ROMs at A11 / A10 / A9 / A8 -> 0x30000 / 0x20000 / 0x10000 / 0x00000, the highest low bit wins, d1-d0 = A15-A14 (x 0x4000); 171-5521 / 171-5704: d3 x 0x20000 + d2-d0 x 0x4000; 171-5797: d4 x 0x20000 + d3 x 0x40000 + d2-d0 x 0x4000); `soundbank` = sound ROM + 0x10000 + (offset mod size) |
| DRQ | `upd7759_generate_nmi`: DRQ rising -> `pulse_input_line(NMI)`: one NMI per DRQ |
| speech data | the Z80's NMI handler reads the next byte from the banked ROM window and writes it to port `80`; a sample is started by a control write with d7 = 1 (`/MD` falling) after one with d7 = 0 |
| mixing | `upd7759` 0.48, `ym2151` 0.43 to mono (the netlist build feeds the same into the board's filter model) |
| reset | `machine_reset` points `soundbank` at ROM + 0x10000; the chip gets `device_reset` |

Core side (board logic, not in the chip):

| Chip pin | Connect to |
|---|---|
| `ce` | 640 kHz enable from the core clock (e.g. 48 MHz / 75) |
| `md` / `reset_n` | `!ctrl[7]` / `ctrl[6]` of the control latch written by Z80 `OUT (0x40-0x7F)` (both from one write: same clk) |
| `start` | 1 (not used by 16B) |
| `wr` / `din` | Z80 `OUT (0x80-0xBF)` strobe (one clk) / Z80 data |
| `busy_n` | Z80 `IN (0x80-0xBF)` = `{busy_n, 7'b0}` |
| `drq` | Z80 `nmi_n = !drq` (DRQ stays high 21 chip clocks = 33 us, so the T80 sees one falling NMI edge per DRQ, as MAME's pulse) |
| `rom_ack`, `rom_d` | `1`, `8'h00` (slave mode never requests; tying ack high keeps a stray request from waiting) |
| `sample` | x 0.48 / 256 against the YM2151 at 0.43 of its full scale |

A control latch that powers up as 0 holds the chip in reset (`reset_n` = 0) until the Z80's first control write; MAME's
chip starts with its reset line high, which makes no difference before that first write.

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (paste into `chip_pool_pkg`; `rtl/upd7759sv_fleet.sv` is linted against a scratch copy of
the master package with it appended):

```systemverilog
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        md;
    logic        reset_n;
    logic        start;
    logic        wr;
    logic  [7:0] din;
    logic        rom_ack;
    logic  [7:0] rom_d;
} upd7759_i_t;
typedef struct packed {
    logic        busy_n;
    logic        drq;
    logic        rom_req;
    logic [16:0] rom_a;
    logic signed [15:0] sample;
    logic        sample_ce;
} upd7759_o_t;
```

## Verification

Reference = MAME's own device code, compiled standalone: `verify/gen_ref.py` pastes `upd7759.cpp` and `upd7759.h`
whole (removing three `#include`s and turning `protected:` into `public:`), behind a shim for `device_t`, the sound
stream (MAME's update rule: every sample up to and including the current one), `attotime` (exact attoseconds, `u32`
multiply), the timer / scheduler, `devcb` and the ROM. `ref_selftest` checks it against 43 hand-derived values.
The bench drives 3 chips and 3 reference instances with the same pins, data writes, ROM contents and `ce`'s, and after
every step (and after every batch of pin / data events) compares the whole MAME state: state, waits, post-DRQ state and
wait, nibble / repeat counters, offsets, header, rate, first-valid flag, ADPCM state / data / sample, mode, pool, internal
DRQ and DRQ pin, `/BUSY`, data latch, pin levels, the slave timer, the stream value and sample count, and every ROM
address read. Stimulus: 16B-style slave feeding (DRQ -> NMI latency -> data write), stand-alone hosts, random pins, mode
switching; synthetic ADPCM (structured streams / ROMs and random bytes; no game ROMs); ROM latency 0, 1, DDR-like, random,
near the window, and far beyond it; `ce` every 28-120 clk. Results: `REPORT.md`.
