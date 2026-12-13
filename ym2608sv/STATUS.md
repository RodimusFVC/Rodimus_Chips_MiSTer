# ym2608sv — STATUS

Updated 2026-12-12. **Definition of done met in simulation**; not synthesised (no Quartus run), not on hardware.

## Done / verified
- `rtl/ym2608sv.sv`, `_adpcma.sv`, `_adpcmb.sv`, `_fleet.sv`, `verify/pool_type_proposal.sv` (`ym2608_i_t` / `_o_t`).
- FM + SSG + bus side = `../ym2203sv` `ym2203sv_core` with `OPNA = 1` (superset added 2026-12-12; the YM2203's campaign
  and mutant results are byte-identical before / after: `../ym2203sv/REPORT.md`).
- Reference: MAME's ymopn.cpp (`ym2608_device`) + ymfm (opn, fm, ssg, adpcm) unchanged behind `verify/shim/`;
  `ref_selftest` 32 / 32.
- Lockstep, mutants, controls, lint: below (all on RTL md5 ym2608sv 7514775d, _adpcma c6f3f938, _adpcmb 1b5e6d26,
  _fleet 42c24b16, ym2203sv 58bd35cf, fmsv unchanged).

## Verification (2026-12-12; Verilator 4.204, g++ 16.2; build dir
## /Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2608sv/main)

| | |
|---|---|
| reference selftest | 32 / 32 (`make selftest`) |
| lockstep (`make full`) | 36 runs (9 modes x clk / ce 6, 8, 12, 6-16 jitter; ADPCM-B memory latency 0-16, rhythm ROM 0-12), **0 failed, 0 mismatches**; 24,000,477 output samples, 5,328,195,954 clk, 1,545,171 CPU reads (each against MAME's real read), 27,423,067 whole-ADPCM-B-state compares; max tick to `sample_ce` 250 clk; **161 / 161 required coverage bins, 0 holes** (166 seen); `full_results.txt` md5 6e5d1dc8; **1554 s** |
| controls (must fail) | RTL-side rhythm ROM corrupted (x2 runs) -> exit 1 (mismatch); RTL-side ADPCM-B memory corrupted -> exit 1; memory latency 40 with the bench's access spacing off -> exit 3 (`ovf`): all as required |
| mutants (`make mutants`) | **100 / 100 caught + 2 proven-equivalent survivors**, control passes; 102 single-point bugs over ym2203sv_core's OPNA paths (bus / status / IRQ / banks / LFO / PM / AM / stereo / mix), the rhythm unit and the ADPCM-B unit; `mutants.txt` md5 4e759fd4; **604 s** |
| lint | `make lint`: Verilator -Wall clean (QLOG2 4 / 3, tb_top, fleet wrapper against a scratch master package + proposal); fwdref, patkey, q17_check silent; Quartus-17 grep rule prints nothing |

Compared every clk: `dout` for the current A1 / A0 (ports 2 / 3 while the ADPCM-B unit is up to date), `/IRQ`, IRQ mask /
enable / flag control, address latch (9 bits), prescaler, timers (registers, running, chip clocks left), busy, status
flags incl. the stored ADPCM-B bits, FM sample count, output sample index, port callbacks. At every read's end: the RTL's
`dout` = MAME's real `read()` (side effects included). Every output sample: SSG / L / R outputs, every FM register as the
RTL keeps it (both banks, B0 / B4, frequencies, latches, LFO register), LFO counter / AM, envelope / prepare counters,
modified, active mask, 24 operators (phase, attenuation, state, key, SSG-EG inversion, key-on sources), 6 feedback
pipes, SSG registers / counters / resampler, 6 rhythm channels + their registers. ADPCM-B: whole state whenever nothing is
outstanding; memory writes in order.

Proven-equivalent mutant survivors (no stimulus inside the contract can observe them):
* `adpcmb_fifo_not_waited` (`x_ok = a_done`, without "FIFO not empty"). The FIFO entry of FM tick k is pushed at most 8
  clk after the tick's clk T: the ADPCM-B unit applies the tick in clk T if its event queue is empty, else behind at
  most 3 queued events + 1 continuation step (1 clk each), then 2 clk of output pipeline. The sequencer reaches S_FW
  for that tick no earlier than T + 1 (pop) + 2 (S_G1, S_G2) + 6 channels x 15 clk = T + 93. Entries are pushed and
  taken in tick order (one push per FM tick at the pins, one pop per FM sample at S_FIN), `rst` clears both, `/IC`
  clears neither, so the head is always tick k's entry and is present. The only way to make it late is an ADPCM-B
  event-queue overflow, which raises `ovf` (outside the contract).
* `fm6_kept_by_reset` (register 29 bit 7 not cleared for a tick in the same clk as `/IC`). The bit only gates `chact`
  (AND) for channels 4-6 of that one sample. That entry first runs the `/IC` RAM sweep (every operator: release,
  attenuation 3FF, key 0) and clears the key-on sources and the CSM source; register 27 is 0 from that clk, so no CSM
  key on either. The sample prepares (modified = 1) and every operator is in release at >= 380, so every channel is
  inactive and `chact` = 0 with either bit value. The bit is not used anywhere else.

Mutants replaced during the campaign as equivalent by construction (threshold mutants where the boundary value clamps to
itself: step_max / step_min / acc_clamp / index_max_47; the end-of-sample buffer shift whose shifted-out nibbles are
never read) and one redundant RTL guard removed (upper-bank A8-AA writes go to frequency slots nobody reads, as in
ymfm). Stimulus added after survivors: upper-bank 111-12F writes, register-08 reads with external memory off, the
drain -> reset-flag -> register-08-write path, drums held to their end addresses, CPU bytes during external playback,
a restart while a tick's memory fetch is out.

## Footprint estimate (no Quartus run)

| | ALMs | M10K | DSP | MLAB | notes |
|---|---|---|---|---|---|
| ym2203sv_core OPNA | ~1,400-1,550 | 4 | 1 | ~8 | ym2203sv measured 1,165 ALMs / 4 M10K / 1 DSP (TaitoZ80); + LFO, PM table / shifters, AM, stereo sums + clamps, 6-channel registers, OPNA bus / status; the YM2203's per-channel / 3 DSP and roundtrip_fp are pruned, the SSG mix / 9 takes one DSP |
| ADPCM-A | ~180-250 | 1 | 0 | 0 | shift-add only |
| ADPCM-B | ~450-600 | 0 | 2 | 1 | step x scale; interpolation / level share one multiplier |
| **ym2608sv** | **~2,050-2,400** | **5** | **3** | ~9 | ~1,600-1,800 registers |
| core side (not in the chip) | | +8 if the 8 KB rhythm ROM goes to BRAM | | | |


## Open (owner)
1. ~~Add `ym2608_i_t` / `_o_t` to the master `chip_pool_pkg.sv`~~ done 2026-12-12 (master PASS; synced into TehkanZ80).
2. Quartus 17 compile (estimates in this file; `REPORT.md` was never written).
3. **MAME kludge to replace (fleet rule: model the real chip):** ADPCM-B EOS / BRDY reach `/IRQ` only through an
   upper-status (port 2) read, because ymfm writes status back only there. A real YM2608 raises `/IRQ` from the flag
   (per its flag-control mask) without a read. Fix before / with the wc90 board, and check against the YM2608 manual
   (none on disk yet) and the wc90 sound program's use of EOS.
4. Core side (TehkanZ80 twcup90 / pac90): rhythm ROM load path (mra_lib has no device-ROM path yet), ADPCM-B memory
   = ROM region `ymsnd`, mix 0.75 / 0.5 / 0.5 (README "Core side").

## Resume
`make -C verify selftest lint build quick full mutants` (build output
`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/ym2608sv/main/`). Bench:
`$OUT/obj/Vtb_top <music|chaos|timers|ssg|rhythm|adpcmb|lfo|edge|quiet> <ticks> <seed> [r<min>-<max>] [j] [m<n>] [a<n>]
[cR] [cM]`; `YM_DBG=<clk>-<clk>` prints the bus events / pops in that window. Never edit `verify/mame/*`.
