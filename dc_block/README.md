# dc_block

First-order DC blocker for audio in SystemVerilog, own design (Galaxian's `konami_dc_block` generalised):
`dout = din - dc`, `dc += (din - dc) / 2^K` per `cen` tick (corner = f(cen) / (2 pi 2^K)); output saturated to signed DW.
`UNS = 1`: `din` is unsigned (a sound chip's 0..max output or a sum of them), the estimate starts at 0 of that range.

Fleet setting `dc_block #(.DW(16), .K(10), .UNS(1))` (Centipede, Crazy Climber, Laserdisc Games): verified 2026-12-13
against the filter it replaced: same step response (1/e after 1024 ticks), max |difference| 1 LSB over 4 M samples of
unsigned audio with DC steps.

| File | |
|---|---|
| `rtl/dc_block.sv` | the module |

Users: Centipede (centiped / ccastles POKEY), Crazy Climber (cclimber / swimmer / tangramq / yamato sound). Galaxian keeps
its own identical `konami_dc_block` (signed mode).
