# ym2608sv

Yamaha **YM2608 (OPNA)** in SystemVerilog: 6 FM channels x 4 operators (two register banks), stereo L / R per channel,
LFO with AM / PM, SSG-EG, the channel 3 special-frequency mode, CSM, timers A / B, the OPNA status / IRQ registers (29,
110, upper status port), ID register FF, the **SSG** (3 tones, noise, envelope, ports A / B), the **ADPCM-A rhythm**
unit (6 drums from the internal 8 KB ROM) and the **ADPCM-B** (delta-T) unit with its external memory (playback from
ROM / 8-bit DRAM / 1-bit DRAM units, CPU-fed playback, record writes, CPU memory reads, repeat, limit, EOS / BRDY /
PLAYING flags). Own design from the behaviour of MAME's `ym2608_device` (`src/devices/sound/ymopn.cpp`, `ymopn.h`,
`ymfm_mame.h`) on Aaron Giles' ymfm (`ymfm_opn.*`, `ymfm_adpcm.*`, `ymfm_fm.*`, `ymfm_ssg.*`, `ymfm.h`). `verify/`
holds a lockstep bench against MAME's own code (compiled unchanged behind a shim). Clean room: no other FPGA OPN /
OPNA / ADPCM implementation was looked at. Status: 🟡 sim-verified, not yet in Quartus / on hardware (`STATUS.md`).

**Licence:** our files MIT (fleet header); behaviour from MAME / ymfm (BSD-3-Clause, attribution kept): `LICENSE`.

## What is reused, what is new

| Part | Where |
|---|---|
| FM (6 channels, both banks, LFO AM / PM, stereo, SSG-EG, CSM), SSG + resampler, bus side (address latch, prescaler, busy, timers, status, IRQ, SSG read-back, ports), event queue, sequencer | `../ym2203sv/rtl/ym2203sv.sv`, module **`ym2203sv_core` with `OPNA = 1`** (the YM2203's own code, made a superset 2026-12-12; `ym2203sv` = `OPNA = 0`, unchanged behaviour, proof in `../ym2203sv/STATUS.md`) |
| envelope, operator output (sine / power ROM, AM input), rates, tables | `../fmsv` (shared FM engine), through ym2203sv_core, unchanged |
| ADPCM-A rhythm unit (sequencer order) | `rtl/ym2608sv_adpcma.sv` (new) |
| ADPCM-B unit + memory port (pins, real time) + output FIFO | `rtl/ym2608sv_adpcmb.sv` (new) |
| top: the three, ADPCM sums into the FM output | `rtl/ym2608sv.sv` (new) |

**SSG = ymfm's, not `ay8910sv`:** MAME's YM2608 device is `ymfm_ssg_device_base<ymfm::ym2608>` (no SSG override), so the
SSG the lockstep has to match is ymfm's `ssg_engine` + `ssg_resampler`, which `ym2203sv_core` already is (the same
decision ym2203sv made, 2026-12-03). `ay8910sv` ports MAME's `ay8910.cpp` and would not match ymfm sample for sample.

## Files

| File | |
|---|---|
| `rtl/ym2608sv.sv` | top: `ym2203sv_core` (OPNA), the ADPCM-A and ADPCM-B units, the ADPCM sums |
| `rtl/ym2608sv_adpcma.sv` | ADPCM-A: 6 channels, fixed drum ranges, channel state in one M10K, ROM read port |
| `rtl/ym2608sv_adpcmb.sv` | ADPCM-B: registers, status, nibble buffer, addressing (start / end / limit, 4- / 32-byte units), ADPCM decoder, interpolation x level, memory port, event queue, output FIFO |
| `rtl/ym2608sv_fleet.sv` | wrapper on the pool types `ym2608_i_t` / `ym2608_o_t` (**proposed**, `verify/pool_type_proposal.sv`) |
| `../ym2203sv/rtl/ym2203sv.sv`, `_tables.sv`, `../fmsv/rtl/fmsv_*.sv` | needed too (see "Core files") |
| `verify/mame/` | MAME's `ymopn.cpp` / `.h`, `ymfm_mame.h` and ymfm's `ymfm.h`, `ymfm_opn.*`, `ymfm_fm.*`, `ymfm_ssg.*`, `ymfm_adpcm.*`, `LICENSE`, unchanged (`cmp` against the MAME tree) |
| `verify/shim/` | `emu.h` (device, stream, timers on an exact half-chip-clock schedule, callbacks, the "internal" region with real bytes), `dirom.h` (ADPCM-B space -> bench memory), `opn_access.h` |
| `verify/ref_api.*`, `ref_selftest.cpp` | the bench's view of the reference; 32 checks of it against hand-derived values |
| `verify/tb_top.sv`, `tb_ym2608.cpp` | lockstep bench |
| `verify/run_full.py`, `run_mutants.py`, `Makefile`, `add_proposal.py` | campaign + coverage holes, mutants, lint (fleet wrapper against a scratch copy of the master package + proposal) |
| `STATUS.md`, `LICENSE` | numbers (verification, footprint estimate), resume notes; licence |

**Core files** (`files.qip`, in this order): `rtl/rodimus/fmsv/fmsv_*.sv`, `rtl/rodimus/ym2203sv/ym2203sv_tables.sv`,
`ym2203sv.sv`, then `rtl/rodimus/ym2608sv/ym2608sv_adpcma.sv`, `ym2608sv_adpcmb.sv`, `ym2608sv.sv` (and
`ym2608sv_fleet.sv` with the pool types), each folder's `LICENSE`.

## Interface (`ym2608sv`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | power-on (synchronous, high): MAME constructor + `device_start` + `device_reset`; RAM clear sweeps follow (32 clk FM, 6 clk rhythm) |
| `ce` | in | 1 | master clock enable, one clk per chip clock (wc90: 8 MHz) |
| `ic_n` | in | 1 | `/IC`: a falling edge = MAME `device_reset()`. Kept, as in MAME: address latch, prescaler, busy time, envelope / prepare counters, FM sample count, output sample index, the resampler's held values, the outputs, **the IRQ mask** (ymfm's `m_irq_mask`, not reset by `reset()`), the LFO counter until the next FM sample. Tie 1 if unused |
| `cs_n`, `we_n` | in | 1 | a write happens when the strobe (both low) **ends**, with `a1` / `a0` / `din` of its last clk |
| `cs_n`, `rd_n` | in | 1 | a read's side effects happen when the strobe ends, port = `a1` / `a0` of its last clk: port 2 (the status as read becomes the status: IRQ), port 3 with address & FF = 08 (ADPCM-B memory read cycle). Keep `a1` / `a0` through the end clk |
| `a1`, `a0` | in | 1, 1 | 0 address (lower bank, prescaler 2D-2F) / status, 1 data (SSG, ADPCM-A 10-1F, 29, FM) / data read (SSG, FF = 01), 2 upper address / upper status, 3 upper data (ADPCM-B 100-10F, 110, FM 111-1FF) / ADPCM-B data read. Port 1 data with the upper address latched and port 3 data with a lower one are ignored (no busy) |
| `din`, `dout` | in / out | 8 | `dout` combinational for the current `a1` / `a0` and address: status `{busy, 0, 0, 0, 0, 0, B, A}`; data: SSG register (ports pins for 14 / 15 as inputs), FF -> 01, else 0; upper status `{busy, 0, PLAYING, 0, BRDY, EOS, B, A}` with bits 4:0 masked by register 110; upper data: register 08's memory read value (read mode), else 0 |
| `irq_n` | out | 1 | low while (status & IRQ mask) != 0; IRQ mask = 29 & ~110 & 1F (power-on 03) |
| `ioa_*`, `iob_*` | | | SSG ports as ym2203sv |
| `ra_req`, `ra_addr` | out | 1, 13 | rhythm ROM read: `ra_req` rises with `ra_addr` stable and stays high until the first clk with `ra_ack` = 1; low >= 1 clk before the next request (the fleet ROM-port convention) |
| `ra_ack`, `ra_data` | in | 1, 8 | `ra_data` is taken in the clk with `ra_ack` = 1 (that clk or later); ignored while `ra_req` is low |
| `mb_req`, `mb_we`, `mb_addr`, `mb_wdata` | out | 1, 1, 24, 8 | ADPCM-B memory access, same handshake; `mb_we` = write (record mode); byte address as ymfm computes it (24 bits; MAME's device space masks it to 21) |
| `mb_ack`, `mb_rdata` | in | 1, 8 | as `ra_ack` / `ra_data`; for a write the ack only ends the access |
| `fm_l`, `fm_r` | out | 16 signed | MAME stream outputs 1 / 2: FM (each operator >> 1, summed) + ADPCM-A + ADPCM-B, clamped to 16 bits; **float = value / 32768** |
| `fm_ce` | out | 1 | one clk when `fm_l` / `fm_r` change (once per FM sample) |
| `ssg` | out | 16 | MAME stream output 0: SSG A + B + C mixed as ymfm does ((sum of the three resampler sums) x 2 / 9; 0..32764) |
| `sample_ce` | out | 1 | one clk per output sample (24 chip clocks) |
| `ovf` | out | 1 | sticky: the contract below was broken (event queue full, or an ADPCM-B memory access not done in time) |

| Parameter | Default | |
|---|---|---|
| `QLOG2` | 4 | event queue depth 2^QLOG2 (also the ADPCM-B output FIFO depth) |

## Output format and fidelity (locked to MAME's default)

MAME's `ym2608_device::device_start()` sets `OPN_FIDELITY_MED`: one output sample per **24 chip clocks** (333,333 Hz at
8 MHz), three outputs (MAME rotates ymfm's FM-first order: 0 = SSG, 1 = left, 2 = right). FM + ADPCM are computed on
every 6th / 3rd / 2nd output sample (prescale 6 / 3 / 2; FM rate clock / 144, / 72, / 48) and held in between; the SSG
resampler is 4:3 / 2:3 / 1:3 as in ym2203sv, mixed to one value. Register 29 bit 7 = 0 (the reset value) outputs FM
channels 1-3 only (all six are still clocked). ADPCM-A clocks when the envelope counter's low 2 bits are 0, channels 5 /
6 only when its bit 2 is 0. wc90 mixes them `0.75 x out 0 + 0.5 x out 1 + 0.5 x out 2` to mono (board side).

## Timing contract

**The stream is MAME's, sample for sample; the bus side (address latch, prescaler, busy, timers, status, upper status,
IRQ, SSG read-back, ports, ADPCM-B registers / status / data reads) is MAME's at chip-clock resolution.**

* Events of a clk (strobe end, `/IC` falling edge) come before the `ce` of that clk; a timer expiry and an FM sample
  tick show from the next clk. ADPCM-B: an event at an empty ADPCM-B queue is applied in its own clk (seen from the
  next); events of the same clk queue in order (one per clk).
* **Clock requirement: clk / ce >= 6** (wc90 at 48 MHz: 6). An FM sample takes about 100-110 clk (6 channels) plus the
  ADPCM-A wait, an SSG step up to about 47 clk; at prescale 2 an FM sample comes every 48 chip clocks (288 clk at
  clk / ce 6). Measured worst case tick to `sample_ce` in the campaign: see `STATUS.md`.
* **Bus**: bus accesses at least 4 clk apart (a Z80 at 4 MHz on a 48 MHz clk: >= 48); at most 2^QLOG2 - 1 events
  queued while a sample is computed.
* **Rhythm ROM**: up to 6 reads in one FM sample (every channel at a byte boundary), one at a time, inside the FM
  sample's ~100 clk; the FM sample ends only when they are done. A BRAM copy (ack 1-2 clk) is the intended source;
  the campaign runs latency 0-12 at clk / ce 6-16.
* **ADPCM-B memory**: an access must complete before the next ADPCM-B event that consumes its byte: playback = the
  next FM sample (>= 288 clk), CPU memory reads / record writes through register 08 = the next CPU access (>= 48 clk
  for a Z80 at 4 MHz). A record-mode write that ends a repeat-mode range starts two accesses (a write, then ymfm's
  suppressed-write read): both must finish before the next CPU access (2 x latency + ~8 clk). The bench runs 0-16 clk.
  Otherwise `ovf`.
* Samples are never lost; `fm_ce` / `sample_ce` may come later when events back up, the sequence is unchanged.

### MAME behaviours reproduced (checked by the bench)

| | MAME / ymfm | here |
|---|---|---|
| ports | write_address / write_data / write_address_hi / write_data_hi; data on the port of the other bank ignored (no busy); 29 and 110 not FM registers (no "modified") | same |
| FM | ym2203sv's list (registers, key on, CSM, timers, phase, SSG-EG, prepare) with 24 operators: upper bank 1xx = channels 4-6 (key on 28 bit 2), A4-A6 / AC-AE latches shared by both banks (1A8-1AA stored, never read), 1xx below 130 inert; timers in units of 24 operators x prescale | same |
| LFO | 22: counter +1, at the rate's divider count + 0x101 - low byte (ymfm's off-by-one); AM = bits 13:8, inverted while bit 14 = 0; PM = bits 12:10, reflected by bit 13, negated by bit 14; off: counter 0, **AM 3F** (operators with AM on get it even with the LFO off) | same |
| PM / AM | fnum + (fnum bits 10:4 >> shift pair) (x 2 / x 4 at PMS 6 / 7) >> 2, 12-bit wrap; AM offset = (AM x 2) >> {7, 3, 1, 0}[AMS] on operators with 60 bit 7 | same |
| output | each operator >> 1 (rshift 1), no clipping before the sum, no `roundtrip_fp`; L / R by B4 bits 7 / 6; + ADPCM-A + ADPCM-B, clamp16 | same |
| status / IRQ | upper status read: status = (timer flags, ADPCM-B EOS / BRDY / PLAYING) & ~(110 & 1F) **written back** as the status (the only way ADPCM-B flags reach the IRQ); 110 bit 7 clears all flags and EOS / PLAYING; 29 / 110 set the IRQ mask; reset: 29 = 1F, 110 = 1C, mask kept | same |
| ADPCM-A | key on (start, nibble / accumulator / index 0), dump, 12-bit accumulator wrap, step table, index -1 / +2 / 5 / 7 / 9 clamped 0..48, end inclusive (stop at end + 1), output (level ^ 1F) + (TL ^ 3F) >= 63 silent, else x (15 - v & 7) >> (5 + v >> 3) & ~3; stopped channels clear their accumulator only when clocked | same |
| ADPCM-B | every path of `adpcm_b_channel` (clock, read, write, read_ram, write_ram, request_data, advance_address, latch): position += delta-N, ADPCM forecast with 16-bit clamp and step 127..24576, EOS at the drain (also when repeating), the last 3 nibbles dropped, 4- / 32-byte units, limit wrap, register 08 = last fetched byte, CPU-fed BRDY, record writes with the suppress-on-repeat path, read-mode padding / drain / repeat, reset flag; output = linear interpolation x level >> 9 | same |

Not modelled because MAME does not: the test registers (21, 12), the ADPCM-B prescale (06 / 07), DAC / PCM registers
(0E / 0F) and A/D, the analog mixing.

## Differences from the real chip / open points

* **ADPCM-B flags reach `/IRQ` only through an upper status read** (ymfm's `read_status_hi` writes the status back;
  nothing else does). On a real YM2608 EOS / BRDY raise the IRQ directly. This chip follows MAME (the lockstep
  reference); if a game waits for an ADPCM-B IRQ without polling port 2, MAME and this chip both miss it.
* **Rhythm ROM byte order**: the port addresses bytes as MAME's `m_internal->as_u8(offset)`: the region "internal" of
  MAME's `ym2608` device ROM (`ym2608_adpcm_rom.bin`, `ROM_LOAD16_WORD` into an 8-bit little-endian region = file
  order). The core loads that file as is.
* Output sample index kept mod 12, SSG envelope state mod 64, operator phase bits 19:0, LFO counter bits 14:0 (all
  that ymfm ever reads; see ym2203sv's REPORT for the same notes).

## Fleet pool types (proposed, not in the master)

`verify/pool_type_proposal.sv` (to add to `chip_pool_pkg`; `rtl/ym2608sv_fleet.sv` is linted against a scratch copy of
the master package with it inserted):

```systemverilog
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        ic_n;
    logic        cs_n;
    logic        we_n;
    logic        rd_n;
    logic        a0;
    logic        a1;
    logic  [7:0] din;
    logic  [7:0] ioa_in;
    logic  [7:0] iob_in;
    logic        ra_ack;
    logic  [7:0] ra_data;
    logic        mb_ack;
    logic  [7:0] mb_rdata;
} ym2608_i_t;
typedef struct packed {
    logic  [7:0] dout;
    logic        irq_n;
    logic  [7:0] ioa_out;
    logic  [7:0] iob_out;
    logic        ioa_oe;
    logic        iob_oe;
    logic        ioa_wr;
    logic        iob_wr;
    logic        ra_req;
    logic [12:0] ra_addr;
    logic        mb_req;
    logic        mb_we;
    logic [23:0] mb_addr;
    logic  [7:0] mb_wdata;
    logic signed [15:0] fm_l;
    logic signed [15:0] fm_r;
    logic        fm_ce;
    logic [15:0] ssg;
    logic        sample_ce;
    logic        ovf;
} ym2608_o_t;
```

## Core side (TehkanZ80: twcup90 / pac90) — later task

1. **Rhythm ROM**: MAME device ROM `ym2608` (`ym2608.zip`: `ym2608_adpcm_rom.bin`, 8 KB, CRC 23c9e0d8). The fleet's
   `mra_lib` has no device-ROM path yet (engine gap), so no MRA can load it today. Once it can: load it into an 8 KB
   BRAM (8 M10K) or the DDR3 region and answer `ra_*` from it. Until then tie `ra_ack` = 1 with `ra_data` = 0
   (rhythm silent).
2. **ADPCM-B memory**: wc90's ROM region `ymsnd` (128 KB, MAME: the device's own region = its `device_rom_interface`
   space): answer `mb_*` reads from it (`mb_addr[16:0]`), ignore writes (MAME's ROM space drops them).
3. Bus: sound Z80 at f800-f803 = `{a1, a0}`; `/IRQ` to the sound CPU's INT; clock 8 MHz (`ce` every 6th clk at 48 MHz).
4. Mix: `0.75 x ssg + 0.5 x fm_l + 0.5 x fm_r` (all full scale 32768) to mono, as wc90's `add_route`s.

## Implementation notes (footprint)

* FM: ym2203sv_core's time-shared operator pipeline over 24 operators (6 channels x 15 clk); operator registers /
  state and the sine / power ROM in 4 M10K (32 slots each), frequencies (16 x 14), feedback (8 x 28), event queue
  (16 x 27), the SSG copies in MLABs; LFO, PM (table + two shifters), AM, stereo sums in logic; SSG mix / 9 = one
  constant multiply (DSP); the YM2203's per-channel / 3 multiplier is pruned (its outputs are unused here).
* ADPCM-A: one channel per clk (+ ROM wait), state in one M10K (6 x 37), no multiplier (shift-add).
* ADPCM-B: one event per clk at the pins; step x scale and interpolation / level (one shared multiplier) in DSP;
  output FIFO (16 x 18) in an MLAB.
* Quartus 17 style (declared before use, no casts of expressions, no `++`, no `for (genvar`): fwdref / patkey /
  q17_check clean. No Quartus run yet: see `STATUS.md` for the estimate.

## Verification

See `STATUS.md`. The bench mirrors the bus contract, moves MAME to each clk's time (firing its timers), compares the bus
side every clk (ports 2 / 3 whenever the ADPCM-B unit is up to date, and always at a read's end against MAME's real
read), applies the clk's events, lets MAME generate each output sample and compares the outputs and the whole
sequencer-side state at the RTL's `sample_ce`, compares the whole ADPCM-B state whenever it has nothing outstanding,
and checks the memory writes in order.
