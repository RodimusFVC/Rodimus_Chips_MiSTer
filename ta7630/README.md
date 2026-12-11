# ta7630

Toshiba **TA7630P** (dual volume / balance / bass / treble) in SystemVerilog, **as MAME models it: a 16-step volume
gain table** applied to sound samples. Own design, written from the behaviour of MAME's `ta7630_device`
(`src/devices/sound/ta7630.cpp`, `.h`, BSD-3-Clause, copyright-holder Angelo Salese). `verify/` checks it in lockstep
against MAME's own code (extracted, not retyped). Status: 🟡 sim-verified, not yet in Quartus / on hardware (numbers
in `REPORT.md`).

## Chip model or gain block?

A gain block. MAME's device is only a table: `device_start()` builds 16 gains (0 dB at 15, then 1.5 dB steps growing
by 0.125 dB per step, -35.625 dB at 0; the source says "1.50 dB step (at least, maybe more)"), and the drivers call
`set_device_volume(dev, v)` / `set_channel_volume(dev, ch, v)`, which only put `gain[v & 15]` on a sound device's stream
outputs. Balance, bass and treble are a TODO in MAME (no driver uses them; buggychl's / flstory's bass-treble writes
are ignored). There is no state in the chip: the 4-bit volume values come from board latches (the real part takes a DC
control voltage made from them). So this chip is the gain stage, CH channels of it, exactly MAME's gain, no registers
beyond the pipeline. See `REPORT.md` "MAME model incomplete".

## MAME users

| Driver | Sets | Calls |
|---|---|---|
| `taito/flstory.cpp` | flstory family (flstory, flstoryj, flstoryo, ...) | `sound_control_0/1_w`: MSM5232 outputs 0-3 / 4-7 (group 1 / 2) at `data >> 4`; `sound_control_2_w`: AY at `data >> 4` |
| `taito/40love.cpp` | 40love, 40lovebl (fortyl), undoukai | same as flstory |
| `taito/lkage.cpp` | lkagem (`lkagem_state`) | `msm_volume_w`: MSM5232 outputs 0-3 at `data & 0xf`, 4-7 at `data >> 4`; `ay_volume_w<N>`: AY N at `data >> 4` |
| `taito/msisaac.cpp` | msisaac | `sound_control_0_w`: MSM5232 outputs 0-3 at `snd_ctrl0 & 0xf`, 4-7 at `snd_ctrl0 >> 4` |
| `taito/buggychl.cpp` | buggychl, buggychlt | `ta7630_volbal_msm_w`: whole MSM5232 at `data >> 4`; `ta7630_volbal_ay_w<N>`: AY N at `data >> 4` |

First user: **Arcade-TaitoZ80_MiSTer** (fls, lkg (lkagem, msisaac), ftl, bug), slot `ta7630_0`. At most 4 gain stages
per board (lkagem: MSM group 1, MSM group 2, AY 0, AY 1), so the fleet wrapper has CH = 4.

## Files

| File | |
|---|---|
| `rtl/ta7630.sv` | the chip (one module; gain table generated from MAME's code) |
| `rtl/ta7630_fleet.sv` | wrapper on the fleet pool types `chip_pool_pkg::ta7630_i_t` / `_o_t` (**proposed**), CH 4, W 18 |
| `verify/pool_type_proposal.sv` | the two typedefs to add to the master `chip_pool_pkg.sv` |
| `verify/gen_ref.py` | builds `ref_ta7630.h` from `verify/mame/` (class + 4 member functions verbatim, small shim) |
| `verify/gen_tables.cpp`, `gen_tables.py` | run MAME's `device_start` / `set_device_volume` and write (or `--check`) the RTL gain table |
| `verify/` | `ref_selftest.cpp`, `tb_top.sv`, `tb_ta7630.cpp`, `run_full.py`, `run_mutants.py`, `Makefile` |
| `verify/mame/` | MAME's `ta7630.cpp` / `.h`, unchanged (`cmp`-checked against the MAME tree) |
| `REPORT.md`, `STATUS.md`, `LICENSE` | numbers, resume notes, BSD-3 + upstream attribution |

## Interface (`ta7630`)

| Port | Dir | Width | |
|---|---|---|---|
| `clk` | in | 1 | fabric clock |
| `rst` | in | 1 | synchronous: outputs 0, round robin restarts at channel 0 |
| `vol` | in | CH x 4 | channel c volume = `vol[4c+3:4c]` (MAME's `value & 0xf`; 15 = gain 1.0, 0 = -35.6 dB) |
| `snd_in` | in | CH x W | channel c sample = `snd_in[Wc+W-1:Wc]`, two's complement |
| `snd_out` | out | CH x W | channel c gained sample: `floor(snd_in[c] x gain[vol[c]] + 1/2)` with gain = MAME's float gain, exactly |

| Parameter | Default | |
|---|---|---|
| `CH` | 4 | gain channels, 1..16 |
| `W` | 18 | sample width, 2..19 (the exactness argument below holds up to 21; the bench covers 16, 18, 19) |

### Gain and rounding

MAME stores the gain on the stream as a `float` (`set_output_gain(int, float)`) and multiplies every sample by it. Each
of the 16 floats is exactly `M x 2^(s - 30)` (24-bit mantissa M, s = 1..7; `verify/gen_tables.py` derives and checks the
table from MAME's own code), so the chip forms `x x M` exactly (one DSP), then `x 2^s` (a second multiply by a power of
two: the variable shift costs no ALMs), then rounds half up at the input's integer scale. The output is therefore
MAME's gained stream value, in the same scale as `snd_in`, rounded to the nearest integer. No ties occur for W <= 21
(they would need inputs with >= 21 trailing zero bits), so the tie rule never matters. |output| <= |input| (gain <= 1),
no saturation needed.

### Timing contract

* The channels share one datapath, one channel per clk, round robin 0, 1, ..., CH-1. Channel c is sampled (its
  `snd_in` and `vol`) at the edge where the counter is at c; its result is in `snd_out[c]` three edges later. So a
  change on any input reaches its output within CH + 3 clks; every channel is refreshed every CH clks.
* Sound samples change at most once per sample period (thousands of clks at the fleet's 48-50 MHz), so every sample is
  gained, and a volume change takes effect within CH + 3 clks (MAME: at the next stream update; the sample-level
  timing of a volume write is the same for any write that is not within CH + 3 clks of a sample change).
* MAME applies the gain per stream output. For an MSM5232 group (4 outputs at one volume) a board may gain the group's
  sum instead of each output: the real-number result is identical, only rounded once instead of four times.

## Fleet pool types (in the master `chip_pool_pkg.sv` since 2026-12-03)

`verify/pool_type_proposal.sv` (added to the master `chip_pool_pkg.sv` 2026-12-03; `rtl/ta7630_fleet.sv` is linted
against the master package):

```systemverilog
typedef struct packed {
    logic        rst;
    logic [15:0] vol;       // 4 channels x 4 bits
    logic [71:0] snd_in;    // 4 channels x 18 bits, two's complement
} ta7630_i_t;
typedef struct packed {
    logic [71:0] snd_out;   // 4 channels x 18 bits
} ta7630_o_t;
```

## Verification

Reference = MAME's own device code compiled standalone (`verify/gen_ref.py`: class + every member function verbatim;
the shim's `device_sound_interface::set_output_gain` stores the float per output, as MAME's `sound_stream` does). The
bench calls MAME the way the drivers do (`set_channel_volume` when one channel's volume changes, `set_device_volume`
when all change together) and expects `floor(x x gain + 1/2)`, computed exactly (a <= 19-bit integer times a float is
exact in double). The round robin is modelled independently; every clock the whole output vector and the counter are
compared. Three configurations (CH / W = 4 / 18, 1 / 16, 3 / 19). `make -C verify` targets: `ref`, `tables`,
`tables-check`, `selftest`, `lint`, `build`, `quick`, `full`, `mutants` (build output in
`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ta7630/`). Results: `REPORT.md`.
