# fmsv — STATUS

Updated 2026-12-03. 🟢 on hardware in all four user cores (owner 2026-12-03: "all four built and sound good"):
SegaSystem16, Atari68K, Williams (ym2151sv), Technos6502 maniach (ym3526sv).

| Core (build 2026-12-03) | chip ALMs / regs / M10K | fmsv_eg | fmsv_op | core setup slack |
|---|---|---|---|---|
| SegaSystem16 | ym2151sv 1,047 / 585 / 7 | 109 ALMs | 65 ALMs, 1 M10K | +0.972 ns (HDMI +0.299) |
| Atari68K | ym2151sv 1,053 / 580 / 7 | 106 | 69 | +3.076 ns (HDMI -0.059: sys/ascal paths, placement; +0.22 / +0.24 in the two builds before) |
| Williams | ym2151sv 1,039 / 582 / 7 | 109 | 69 | +1.792 ns (HDMI +0.127) |
| Technos6502 | ym3526sv **1,047** / 947 / 2 (was 1,172 / 944 / 1) | 85 | 62 | +2.199 ns (HDMI +0.243) |

## Round 2 (2026-12-03): SSG-EG + depress in fmsv_eg, SSG-EG inversion in fmsv_op; ym2203sv and ym2413sv moved on
- ym2413sv (OPLL, DEPRESS 1): full campaign 40 / 40 runs, 116,537,865 samples, 0 mismatches; mutants 58 / 58 (one
  equivalent replaced: "depress rate ignores attack end", see its run_mutants.py).
- ym2203sv (OPN, SSG-EG; x MUL now shift-add): full campaign 24 / 24, 32,000,744 ticks (identical totals to before),
  0 holes; mutants 61 / 61 + the 5 proven-equivalent survivors of its REPORT.
- ym2151sv / ym3526sv (new ports tied off, folds away): quarter-length campaigns 0 mismatches, 0 holes; every fmsv
  mutant they reach caught (19 / 19 each; `*_fmsv2_short.txt`, `*_fmsv2_subset.txt` in their build dirs; the full-run
  result files of round 1 are kept).
- Synced into SegaSystem16, Atari68K, Williams, Technos6502, TaitoZ80; all lint clean. **Built + HW (owner
  2026-12-03): SegaSystem16 (atomicp / snapper: ym2413sv 909 -> 852 ALMs, 3 M10K), TaitoZ80 (lkage / lsasquad:
  ym2203sv 2 -> 1 DSP each, +15 ALMs each), Technos6502 / Williams / Atari68K (unchanged size; Atari68K HDMI back to +0.256 ns) "sound great"**.

## Round 1 verification (2026-12-03, RTL md5: fmsv_eg 13ef13d4, fmsv_op d4a0e549, fmsv_rate 1b5b900f, fmsv_fp b0c4d4f6,
## fmsv_tables d1abd699; ym2151sv.sv 13162a8a, ym3526sv.sv c63e5ea7)
- ym2151sv on fmsv: full campaign 19 / 19 runs, 40,347,816 samples, 0 mismatches, 0 holes, 123 clk; mutants 102 / 102.
- ym3526sv on fmsv: YM3526 45,459,658 + YM3812 45,451,684 samples, 0 mismatches, 0 holes (490 / 496 bins), 111 clk;
  mutants 69 / 69 (64 + 5 more on fmsv).
- Both campaign reports are **byte-identical** to the pre-refactor ones (`full_results.txt` md5 8422808c / 569f589d),
  and ym2151sv's mutant report too (4ca264af): same samples, clocks, queue peaks and per-run lines.
- `make -C verify lint` clean (eg HELD 0 / 1, op, rate, fp; fwdref, q17_check, tables vs `ymfm_fm.ipp`).

## Next
1. Done. Optional later: a clock-for-ALM polish of the shared modules (one change, five cores gain).
