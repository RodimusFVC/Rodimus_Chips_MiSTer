# fmsv — shared FM engine

The parts of a Yamaha FM chip that every ymfm-modelled chip shares, as one module set: key state and envelope (with
the OPN SSG-EG and the OPLL depress state), effective rates, operator output (log-sine → power, OPL2 / OPLL
waveforms, OPM noise operator, OPN SSG-EG inversion), the YM3012 / YM3014 output format, and the tables. Own design
from the behaviour of MAME's ymfm library (`fm_operator` / `fm_engine`), split out of our `ym2151sv` and `ym3526sv`
on 2026-12-03; `ym2203sv` and `ym2413sv` moved onto it the same day. The chips keep only what is theirs: the bus
side, timers, sequencing, register decode, rate scaling, phase generation, LFO / noise, rhythm, output scaling.

Not a chip on its own: a core that uses one of the four chips also carries `rtl/rodimus/fmsv/` (byte-identical to
`rtl/` here), listed in `files.qip` **before** the chip's files.

## Modules

| File | Module | What it does | Stages |
|---|---|---|---|
| `rtl/fmsv_tables.sv` | `fmsv_sinpow` | log-sine (256 × 12) + power mantissas (256 × 10) in one dual-port ROM, one M10K; registered outputs | 1 |
| | `fmsv_inc` | envelope increment words (64 × 32), logic ROM | comb |
| `rtl/fmsv_rate.sv` | `fmsv_rate` | effective rate: raw 0 stays 0, else raw + KSR, at most 63 (the chip scales raw: OPM × 2 / RR × 4 + 2, OPL × 4) | comb |
| `rtl/fmsv_eg.sv` | `fmsv_eg` | key on / off on a prepare (attack, phase reset, instant attack at rates 62 / 63, release), active flag; envelope step (attack curve, decay / sustain / release, sustain level 15 → 31, `egclk` gate); SSG-EG (`ssg`, `inv` / `inv_n`); depress (`DEPRESS`, `dp` / `dp_n`, stage-2 phase reset `phz2`) | 2 |
| `rtl/fmsv_op.sv` | `fmsv_op` | index → sine (mirrored), + envelope (att, SSG-EG inverted if `inv`, + TL + AM, clamp 0x3FF) → power → sign; silent above 0x380 (plain att); waveforms 1-3; noise operator | 3 (`val` two clks after the inputs) |
| `rtl/fmsv_fp.sv` | `fmsv_fp` | roundtrip_fp: clamp to 16 bits (the clamp value as it is), else drop the bits below the 10-bit mantissa | comb |

`fmsv_eg` parameter `HELD`: 0 registers the rates and the sustain level with the stage-1 state (OPM: the register RAM
moves on); 1 takes them straight from the inputs in stage 2 (OPL: the chip has them cached and steady from its
cache state through the envelope state).

## Users

| Chip | Instances | Ties |
|---|---|---|
| `ym2151sv` (OPM) | 4 × `fmsv_rate`, `fmsv_eg` (HELD 0), `fmsv_op`, 2 × `fmsv_fp` | `ws` = 0; `egclk` = envelope counter sub-count 0 (every third sample); `egc` = counter >> 2 |
| `ym3526sv` (OPL / OPL2) | 3 × `fmsv_rate`, `fmsv_eg` (HELD 1), `fmsv_op`, `fmsv_fp` | `noise` = 0; `egclk` = 1 |
| `ym2203sv` (OPN) | 4 × `fmsv_rate`, `fmsv_eg` (HELD 0, SSG-EG), `fmsv_op` (`inv`), `fmsv_fp` | `ws`, `am`, `noise` = 0; `egclk` every third sample |
| `ym2413sv` (OPLL) | 3 × `fmsv_rate`, `fmsv_eg` (HELD 1, DEPRESS 1), `fmsv_op` (`ws` = half sine) | no `fmsv_fp` (own output scaling); `egclk` = 1; OPLL states 0-4 mapped to `dp` + 2-bit state |
| `ym2608sv` (OPNA) | through `ym2203sv_core` with `OPNA = 1`: as ym2203sv, + `am` (LFO AM) | `fmsv_fp` unused (OPNA output has no roundtrip_fp); added 2026-12-12, fmsv unchanged |

Every chip ties the features it does not have (`inv`, `ssg`, `dp` = 0; `ws` = 0; `noise` = 0): those terms fold away,
so each chip synthesizes only its own logic.

## Verification

There is no separate bench: the engine is verified bit for bit inside each user chip's lockstep bench against MAME's
own code (`ym2151sv`, `ym3526sv`, `ym2203sv`, `ym2413sv`: full campaign, coverage bins, mutants). Every runner takes
its mutants in `fmsv` too, each the ones its chip can reach (waveforms: OPL2 / OPLL; noise: OPM; SSG-EG: OPN;
depress: OPLL; the rest: all).
`make -C verify lint` lints every module (both `HELD` values) and checks the tables against `ymfm_fm.ipp`;
`make -C verify tables` regenerates them. A change here is done only when all four chips' campaigns and mutants pass.

Results: `STATUS.md`.
