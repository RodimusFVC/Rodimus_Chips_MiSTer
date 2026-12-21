# rp2a03

Ricoh RP2A03 (NES / Vs. System CPU): 6502 wrapper (`t65sv`), APU, DMC DMA, and since v2 the OAM sprite DMA (`$4014`).

## From the source header

```
 Copyright (C) 2026 Rodimus
```

## Version 2 (2026-12-18): OAM sprite DMA, a strict superset of v1

`$4014` write = OAM DMA, per `DMA.wiki` (Claude/rp2c0xsv/docs/nesdev): the CPU is halted on the next READ cycle, one alignment
cycle if the DMA does not start on a get cycle, then 256 x { get from `{page, i}`, put to `$2004` } = 513 / 514 cycles.
get / put alternate every CPU cycle (`cyc_put`, reset to get). A DMC DMA fetch has priority over the OAM get; while OAM DMA runs
the DMC fetch is moved onto a get cycle (an extra alignment cycle when needed). Two `$4014` writes in a row (read-modify-write) = the second page wins.
Not modelled: DMC bus conflicts on `$2007` / `$4016` and the DMC abort / unexpected-DMA bugs (`DMA.wiki`), the controller-port double clocking.

New ports, at the END of the port list (existing ports unchanged):

| port | dir | what |
|---|---|---|
| `oam_dma_busy` | out | OAM DMA running (halt + get / put) |
| `oam_dma_we` | out | one strobe per put cycle: the board's PPU sees `ext_a == $2004`, `ext_rw == 0`, `ext_dout` = the byte; the same cycle is on the normal `ext_*` bus |
| `oam_dma_d[7:0]` | out | the byte being put (= `ext_dout` during the put) |

Parameter `PUT_INIT` (default 0): cycle type at reset (get / put); DMA.wiki says the real power-on alignment is random.

Parameter `FC_IRQ_EARLY` (default 0 = v1, added 2026-12-18, owner-approved; passed to `rp2a03_apu`): 1 sets the APU frame-IRQ
flag one CPU clock earlier (`ce && !aclk && pla3 && !fc_mask && !fc_z1`). Localised in rp2c0xsv phase 3 (`cpu_interrupts_v2` 3 / 5
differed only in the IRQ-flag clock; t65sv cleared). Verified 2026-12-18: default vs v1 A/B 20 M cycles, seeds 1 and 7, 0 differing
ticks; with `PUT_INIT = 1` + `FC_IRQ_EARLY = 1`, `cpu_interrupts_v2` 1-5 all PASS (MODEL 0 and 1) and ppu_vbl_nmi / vbl_nmi_timing /
sprite_hit unchanged; control (defaults) fails 3 / 4 / 5 again. NintendoVsPC uses `PUT_INIT = 1`, `FC_IRQ_EARLY = 1`; Nintendo /
PunchOut stay on v1 behaviour (frozen cores; moving them is a separate audit, owner's call).

The DMA runs on the normal external bus: `ext_a` / `ext_rw` / `ext_dout` show the get (page read) and put (`$2004` write) cycles, so a board needs no extra path
beyond the `$2004` decode it already has for the CPU. The wrapper owns RDY (`t65_i.rdy`).

Superset proof (`verify/run_ab.sh`): v1 and v2 side by side, same random CPU-side stimulus with no `$4014` write, every clk compared (the `t65_i` struct, `ext_a`, `ext_rw`,
`ext_dout`, `aux_a`, `aux_b`, plus the new busy / we must stay 0): 20,000,000 CPU cycles per seed, seeds 1 and 7, **0 differing ticks**
(about 13.5 K DMC fetch cycles and 46.5 K halted cycles exercised). Negative control (`$4014` writes allowed): 5,996,367 of 5,998,309 ticks differ, so the bench can fail.

Directed DMA bench (`verify/run_dma.sh`): 17 checks, 0 fail: 513 / 514 alignment on get / put start, halt only on a read cycle (write-write-read case), RMW double write,
byte order and values, `oam_dma_we` strobe, gets only on get cycles, DMC overlap scan (offsets 0..1500, 233 DMC fetches inside an OAM DMA, halted cycles stay in 513..520).
Mutants (`verify/run_mutants_dma.py`): 8 planted, 8 caught (get / put swapped, no alignment, halts on writes, first page wins, DMC priority ignored, put data from the CPU, we on get, short count).
One more mutant (DMC fetch always aligns) is dropped: it only moves the DMC cycles by one inside 513..520, no pin-level check can tell.
Known difference from the wiki: with a DMC fetch inside an OAM DMA the halt can be 517 / 518 cycles (v1's fixed 4-cycle DMC sequence), the wiki's "+3" is not exact.
Phase 3 (no RTL change): DMC inside OAM DMA verified against the wiki (+2 / +1). `cpu_interrupts_v2` 3 / 4 / 5 are caused by the APU frame-IRQ flag being one CPU clock late (STOP, owner decision; 4 also needs `PUT_INIT = 1`); `sprdma_and_dmc_dma*` still fail. See `rp2c0xsv/REPORT.md` phase 3. Bench 19 checks, 10 / 10 mutants. A/B final: 20 M cycles, seeds 1 and 7, 0 differing ticks.

## Parameter `DMC_DMA_DOC` (default 0 = behaviour above, bit-identical; added 2026-12-18, owner-approved)

1 = DMC DMA timed as `DMA.wiki` documents it (clean room, docs only). Rules, each cited in the RTL comments:
- **load DMA** (`$4015` write starts a sample, buffer empty; APU strobe `dmc_load_start`): halt attempt on the GET cycle of the 2nd following APU cycle = 4th CPU cycle after a write on a get, 3rd after a write on a put ('DMC DMA', 'Load DMA').
- **reload DMA** (buffer emptied): first halt attempt on a PUT cycle ('Reload DMA').
- a failed halt (CPU write cycle) retries on every following cycle; the CPU halts only on reads ('Behavior').
- then halt, dummy, alignment only if the next cycle is not a get, then the get: 3 or 4 cycles standalone. Inside OAM DMA the existing overlap rules apply unchanged (DMC get has priority, OAM re-aligns; +2 mid-DMA, +1 on the second-to-last put, +3 on the last put: the +3 case now occurs, it did not with v2).
- Sampling a `$4015` write with bit 4 = 0 before the load attempt cancels the load.
Phase relation: the reload request becomes visible one CPU cycle after the DMC timer step; with `PUT_INIT = 1` the timer steps on a get (`aclk`), so the first attempt is the next put, as the wiki describes. `PUT_INIT = 0` shifts it one cycle later (doc-consistent only with `PUT_INIT = 1`).
Not modelled (not needed by any ROM): the abort / unexpected-DMA bugs, DMC bus conflicts on `$2007` / `$4016`, controller double clocking.

Proofs (2026-12-18): (1) `run_ab.sh` v1 vs current, defaults, no `$4014`: 20 M cycles, seeds 1 and 7, 0 differing ticks. (2) `run_ab_cur.sh`: committed RTL before this change (`verify/rp2a03_cur_ref.sv` / `rp2a03_apu_cur_ref.sv`, byte copies, md5 below) vs edited RTL, all new parameters default, `$4014` writes allowed (about 19.8 M DMC fetch cycles, 20 M halted cycles per run): 20 M cycles, seeds 1 and 7, 0 differing ticks. Nintendo, PunchOut, NintendoVsPC keep their behaviour with defaults.
Test ROMs (harness `rp2c0xsv/verify/nes`, `PUT_INIT=1 FC_IRQ_EARLY=1`): `sprdma_and_dmc_dma` and `_512` FAIL -> PASS on MODEL 0 and 1; nothing that passed fails (see `rp2c0xsv/REPORT.md` phase 4).
Directed bench `run_dma.sh`: default 19 checks; `EXTRA_G='-GDOC=1 -GPUT=0' run_dma.sh <rtl> <obj> doc0` 94 checks; `-GPUT=1 ... doc1` 74 checks (load 3 / 4 cycle halt per write parity and delay 0-3, reload halt on put and delay 1-3, random read / write mix, OAM overlap incl. +1 / +3). Mutants: 16 planted (10 + 6 `doc_*`), 16 caught.
NintendoVsPC should use `PUT_INIT = 1`, `FC_IRQ_EARLY = 1`, `DMC_DMA_DOC = 1`.

## Files

| File | md5 |
|---|---|
| `rtl/rp2a03.sv` (v2: `DMC_DMA_DOC` + `EXT_IRQ`, 2026-12-19) | b483ed08baf8e463cee32f504b149b5e |
| `rtl/rp2a03_apu.sv` (v2: `FC_IRQ_EARLY`, `dmc_load_start` output) | a016864e668e738340ce551564aafc85 |
| `verify/rp2a03_cur_ref.sv` / `rp2a03_apu_cur_ref.sv` (RTL before `DMC_DMA_DOC`, byte copies; the frozen cores' version) | df27908cee40e0233896a9f3f97e0346 / 6452afebb70a5d9118138cf8aae8d2df |
| `verify/ab_cur_top.sv`, `run_ab_cur.sh` | A/B bench pre-change vs current |
| `verify/rp2a03_v1_old.sv` (v1 wrapper, byte copy, A/B reference) | 6fb75db5ded93afe6d7390f89019cb50 |
| `verify/rp2a03_apu_v1_old.sv` (v1 apu, byte copy) | 9d6ab89688c3bb50186f15c7ac554faa |
| `verify/ab_top.sv`, `ab_tb.cpp`, `run_ab.sh` | A/B bench v1 vs v2 |
| `verify/dma_top.sv`, `dma_tb.cpp` (57c5a300665f28397efe2f77d99dff1f), `run_dma.sh`, `run_mutants_dma.py` | directed DMA bench + mutants |

(The 8-digit md5 values in the pre-v2 README did not match the files; they were stale.)
Imported 2026-10-29 from `Nintendo` (`rtl/sound/`).

## Fleet copies

- Previous version (v1, no `$4014` DMA), by design: Nintendo, PunchOut. They are not touched; v2 is a superset,, so they can resync whenever they want it (not checked here: cores are not read).
- v2: this repo, first user the NES / Vs. test harness in `rp2c0xsv/verify/nes`; the NintendoVsPC board is the planned first core user.

## License

License: BSD-3-Clause (own work, Rodimus). `rp2a03_apu.sv` source (Breaks wiki) lineage PENDING. See `LICENSE`.

## Parameter `EXT_IRQ` + input `irq_n` (2026-12-19, NintendoVsPC)

The real 2A03's /IRQ pin (open collector) for boards that interrupt the CPU from outside: cart mappers (PlayChoice-10
MMC3), the Vs. DualSystem cross-CPU IRQ (`$4016` bit 1), bnglngby. `EXT_IRQ = 1`: `irq_n` is wired-AND with the APU
/IRQ into the CPU; `EXT_IRQ = 0` (default): ignored, and the port may stay unconnected (new port at the END of the port
list: v1 / v2 instantiations keep working). Proof of no change at the default: A/B `verify/run_ab_cur.sh` (frozen
reference vs `rtl/`, defaults), 2 seeds x 20 M CPU cycles, 0 differing ticks. Lint clean with EXT_IRQ 0 and 1. md5 in the file table above.
