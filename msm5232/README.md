# msm5232

OKI **MSM5232** 8-voice tone generator in SystemVerilog: two groups of 4 voices; per voice a pitch ROM, programmable
counter and 8-bit binary counter with 2' / 4' / 8' / 16' outputs, a noise mode, and an envelope made by charging /
discharging the external capacitor through three on-chip resistors (attack, decay 1, decay 2); per group four
footage outputs, the solo 8' / 16' outputs of voice 7, the noise output and the GATE pin. Own design, written from the
behaviour of MAME's `msm5232_device` (`src/devices/sound/msm5232.cpp`, `.h`, **GPL-2.0+**, copyright-holders Jarek
Burczynski, Hiromitsu Shioya). `verify/` holds a lockstep bench against MAME's own code (the MAME files compiled
unchanged behind a small shim). Synthesized, no samples. Status: 🟡 sim-verified, not yet in Quartus / on hardware
(numbers in `REPORT.md`).

> **Licence:** MAME's MSM5232 source is GPL-2.0+, not BSD-3 like most of this repo. This chip's RTL reproduces that
> code's behaviour and arithmetic, so the folder is offered under **GPL-2.0-or-later** (`LICENSE`). Owner decision
> recorded in `REPORT.md`.

## MAME users

| Driver | Sets | Clock | Capacitors | Outputs used |
|---|---|---|---|---|
| `taito/flstory.cpp` | flstory family, ... | 8 MHz / 4 (verified) | 1.0 uF x 8 (verified on PCB) | 0-7 at 1.0 (+ TA7630 groups) |
| `taito/40love.cpp` | 40love, fortyl, undoukai | 2 MHz | 1.0 uF (verified) | 0-7 at 1.0 (+ TA7630) |
| `taito/lkage.cpp` | lkagem (MSM variant) | 8 MHz / 4 | 1 uF | 0-7 at 1.0 (+ TA7630) |
| `taito/msisaac.cpp` | msisaac | 2 MHz | 1 uF | 0-7 (+ TA7630) |
| `taito/buggychl.cpp` | buggychl, buggychlt | 8 MHz / 4 | 1 uF | 0-7 (+ TA7630, whole chip) |
| `taito/nycaptor.cpp` | nycaptor, cyclshtg, bronx, colt | 2 MHz | 1 uF | 0-7 |
| `taito/wyvernf0.cpp` | wyvernf0 | 2 MHz (verified) | 1 uF | 0-7 at 0.5 |
| `taito/bigevglf.cpp` | bigevglf | 8 MHz / 4 | 1 uF | 0-7 |
| `misc/ladyfrog.cpp` | ladyfrog, toucheme | 8 MHz / 4 | 1 uF | |
| `alpha/ad_sound.cpp` | Alpha Denshi 59MC07 sound board (equites, bullfgtr, kouyakyu, splndrbt, hvoltage) | **run-time** `set_clock` 0-6.144 MHz (PORT_ADJUSTER) | 0.47 uF (verified) | 0-7, solo, noise, GATE |
| `korg/poly800.cpp` | (commented out in MAME) | | | |

First user: **Arcade-TaitoZ80_MiSTer** (fls, lkg (lkagem, msisaac), wyv, ftl, bev, bug), slot `msm5232_0`, with the RTL
defaults (2 MHz, 1 uF x 8). The Alpha Denshi board's run-time clock change is not supported (see REPORT).

## Files

| File | |
|---|---|
| `rtl/msm5232.sv` | the chip (one module; pitch ROM and per-board constants generated from MAME's code) |
| `rtl/msm5232_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::msm5232_i_t` / `_o_t` (**proposed**), parameters pass through |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/mame/` | MAME's `msm5232.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `verify/shim/` | `emu.h` stand-in (device, stream, GATE callback), `msm_access.h` (forced include: opens private members for reading) |
| `verify/ref_msm5232.h` | the reference: includes MAME's `msm5232.cpp` behind the shim; `ref_create()` / `ref_sample()` |
| `verify/ref_selftest.cpp` | 33 checks of the reference against values worked out by hand from MAME's source |
| `verify/gen_tables.cpp`, `gen_tables.py` | per-board constants (`params` / `vflags <clock> <cap1..cap8>`) and the pitch ROM from MAME's code; `write` / `check` the RTL's GENERATED blocks |
| `verify/tb_top.sv`, `tb.vlt`, `tb_msm5232.cpp` | lockstep bench (Verilator model vs MAME's device, whole state every sample, GATE every clk, coverage bins) |
| `verify/run_full.py`, `run_mutants.py`, `Makefile` | campaign + coverage holes, mutants, `make selftest / tables / tables-check / lint / build / quick / full / mutants` |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, GPL-2.0+ + upstream attribution |

Build output: `/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/msm5232/` (Verilator 4.204). A core lists
`rtl/msm5232.sv` (and the wrapper if it uses the pool types) in `files.qip` with this folder's `LICENSE`.

## Interface (`msm5232`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | power-on (synchronous, high): MAME constructor + `device_start` + `device_reset`. The voice RAM is initialised in the 8 clks after `rst` falls (events arriving then are queued) |
| `ce` | in | 1 | chip clock enable, one clk per chip clock (Taito: 2 MHz) |
| `sreset` | in | 1 | rising edge = MAME `device_reset()` only (machine reset): pitch 0 / key off on every voice, noise generator and both control registers cleared; envelopes, counters, rate indices and ARM kept. Tie 0 if unused |
| `cs_n`, `wr_n` | in | 1, 1 | write strobe = both low; the write happens when the strobe **ends**, with `a` / `din` of the strobe's **last** clk |
| `a` | in | 4 | register: 0-7 pitch / key of voice a, 8 / 9 attack rate group 1 / 2, A / B decay rate, C / D control (bits 3:0 = 2' 4' 8' 16' enables, bit 4 ARM, control 2 bit 5 = GATE enable); E / F ignored |
| `din` | in | 8 | data |
| `g1_2` .. `g1_16` | out | 14 signed each | group 1 (voices 0-3) footage outputs = MAME outputs 0-3 |
| `g2_2` .. `g2_16` | out | 14 signed each | group 2 (voices 4-7) = MAME outputs 4-7 |
| `solo8`, `solo16` | out | 14 signed | voice 7 solo outputs = MAME outputs 8 / 9 |
| `noise` | out | 1 | noise output = MAME output 10 (1.0 / 0.0) |
| `sample_ce` | out | 1 | one clk when the outputs change (one sample per 16 `ce`) |
| `gate` | out | 1 | GATE pin: control 2 bit 5 ? voice 7 key bit (pitch-write bit 7) : 0; follows the write at once, as MAME's `gate_update()` |
| `ovf` | out | 1 | sticky (cleared by `rst`): an event was dropped, queue full (contract violated) |

Output scale: each output is exactly MAME's stream integer (`put_int(..., 32768)`, so **MAME's float = value / 32768**).
Group outputs are the sum of four voices of `((out - 32768) * egvol) >> 16` (out = 0..65536, the time the footage bit
was high in this sample in 1/65536 units; egvol = eg / 16 = 0..2048): -4096..4096. Solo: `(out - 32768) >> 5`,
-1024..1024. A disabled footage output is 0.

### Parameters (per board)

| Parameter | Default | |
|---|---|---|
| `SR` | 125000 | sample rate = clock / 16 (MAME `m_rate`, integer division) |
| `US` | 4096 | MAME `m_UpdateStep` = int(65536 x SR / clock) (4095 when the clock is not a multiple of 16) |
| `NSTEP` | 8192 | MAME `m_noise_step` = int(512 x clock / SR) |
| `NB` | 9 | bits of the envelope division quotient (largest n - 1) |
| `KW`, `FSH`, `KTAB` | Taito | per voice and resistor, a reciprocal K: `(int)(D / rate) = floor(D * K / 2^FSH)` for every D in 0..32768, proven against MAME's double division |
| `QLOG2` | 3 | event queue depth 2^QLOG2 |

The defaults are the Taito boards' (2 MHz, 1 uF on every voice). Other boards:
`python3 -B -I verify/gen_tables.py <verify> <build> params <clock Hz> <cap1> ... <cap8>` prints the instance
override (it rechecks every constant exhaustively against MAME's own arithmetic and fails if one cannot be made exact).

## Timing contract

**The output is MAME's, sample for sample, with every write / soft reset applied at chip-clock resolution.** MAME
brings its stream up to date before every write (`m_stream->update()`), so a write takes effect at the next sample.

* **Ticks**: every 16th `ce` after `rst` is a sample tick (the first at the 16th `ce`); each computes one sample.
* **Events** (write = end of strobe, soft reset = `sreset` rising edge, tick) enter one queue in arrival order; within
  one clk the order is soft reset, write, tick. A sample is computed with exactly the state its tick saw. The GATE pin
  is handled at the pins (no queue).
* **Computation**: at most `8 x (17 + NB) + 3` clk from the tick to `sample_ce` (211 at NB 9, 219 at NB 10; measured
  maximum in the campaign: see REPORT); queued events cost 3 clk (pitch / rate / control write), 7 (control with ARM
  set) or 11 (soft reset), processed between samples.
* **Clock requirement**: `16 x clk / ce >= computation + the events of one sample period`: **clk / ce >= 14** (NB 9 / 10)
  with a few writes per sample. Taito: 48 MHz / 2 MHz = 24 (384 clk per sample).
* **Bus event rate**: at most **2^QLOG2 - 1 = 7 events while one sample is computed**; >= 32 clk between writes
  guarantees it. A Z80 at 4 MHz writes at most every ~130 clk at 48 MHz.
* Samples are never lost: a late computation (events backed up) starts as soon as the queue reaches its tick.

### MAME behaviours reproduced (checked by the bench)

| | MAME | here |
|---|---|---|
| pitch write | bit 7 = key bit (GF); 1: data >= 0xD8 = noise mode (pitch kept), else tone with pitch = data & 7F (ROM: counter data, 16' bit), key on (attack); 0: key off -> decay if ARM else release | same |
| tone | box-filtered footage bits: per sample the high time of TG_cnt bits n, n-1, n-2, n-3 (floored at 0) over the sample, TG_count / TG_count_period in 1/65536-sample units, up to 3 counter steps per sample (pitch 0x57) | same, exact integers |
| noise | 17-bit LFSR (taps 0x24000), one step every 65536 / NSTEP samples; noise-mode voices output the bits 3..0 of the count of level changes as 16' 8' 4' 2' | same |
| envelope | attack: `counter -= (int)((32768 - eg) / ar_rate)`, when <= 0: `n = -counter / SR + 1`, `counter += n * SR`, `eg += n` (max 32768); ARM 0: decay once eg >= 26214; decay / release likewise downwards (min 0), then idle at 0; rates = 2^k x base (duty bit 1 ignored when bit 2 set), decay index bit 3 = R53 | same: the double division as `floor(D * K / 2^(FSH+5))`, the integer division as an NB-step restoring division |
| control | EN masks, ARM for the group (decay voices go back to attack when ARM is set), GATE | same |
| reset | `device_reset`: pitch 0, key off on every voice, noise 1 / 0 / 0, controls 0; keeps envelopes, counters, rates, ARM | `sreset`; `rst` = start + reset |

Not reproduced: MAME's run-time `set_clock()` (used only by the Alpha Denshi 59MC07 board): the clock is a parameter.

## Fleet pool types (in the master `chip_pool_pkg.sv` since 2026-12-03)

`verify/pool_type_proposal.sv` (added to the master `chip_pool_pkg.sv` 2026-12-03; `rtl/msm5232_fleet.sv` is linted
against the master package):

```systemverilog
typedef struct packed {
    logic        rst;
    logic        ce;
    logic        sreset;
    logic        cs_n;
    logic        wr_n;
    logic  [3:0] a;
    logic  [7:0] din;
} msm5232_i_t;
typedef struct packed {
    logic signed [13:0] g1_2;
    logic signed [13:0] g1_4;
    logic signed [13:0] g1_8;
    logic signed [13:0] g1_16;
    logic signed [13:0] g2_2;
    logic signed [13:0] g2_4;
    logic signed [13:0] g2_8;
    logic signed [13:0] g2_16;
    logic signed [13:0] solo8;
    logic signed [13:0] solo16;
    logic        noise;
    logic        sample_ce;
    logic        gate;
    logic        ovf;
} msm5232_o_t;
```

## Implementation notes

* One voice at a time: voice state (pitch, mode, envelope section, key bit, TG counter / count, eg, counter; 72 bits at
  SR 125000) in an 8-entry MLAB (`ramstyle "MLAB, no_rw_check"`, asynchronous read, registered write); the event
  queue in a second MLAB. Group registers, noise generator and outputs in flops.
* Two multipliers: envelope `16 x (KW + 5)` (D x K, the duty shift folded into K) and outputs `18 x 12` (the four footage
  products of a voice through it, one per clk).
* Quartus 17 style: declared before use, no casts, no `for (genvar`, no bit-selects of expressions (`q17_check` /
  `fwdref` clean).

## Verification

Reference = MAME's own `msm5232.cpp` compiled unchanged (stream brought up to date every sample, writes between
samples). `ref_selftest` checks it against 33 hand-derived values (rates, first attack step, VT, ARM, noise LFSR,
GATE, the source's 440 Hz claim). The bench mirrors the bus contract, applies each clk's soft reset / write / tick to
MAME, keeps MAME's outputs and whole state at each tick and compares them at the RTL's `sample_ce`: all 11 outputs, per
voice (counter, eg, egvol, TG_count, TG_cnt, key bit, section, mode, pitch, MAME's derived TG period / footage bits vs
the pitch, ARM, MAME's rate doubles vs the RTL's indices), both control registers and EN masks, noise counter / LFSR /
level-change count; GATE every clk. Three board configurations (2 MHz 1 uF; 6.144 MHz 0.47 uF; 2,000,003 Hz with 1 uF
/ 2.2 uF per group), four stimulus modes, clk / ce 14, 24 and 14-30 with jitter. Results: `REPORT.md`.
