# frac_cen

Fractional clock enable in SystemVerilog, own design: a phase accumulator steps by `n` every clock and `cen[0]` fires
for one clock each time it passes `m` (average rate clk x n / m, +-1 clock jitter); `cen[k]` = every 2^k-th `cen[0]`
pulse, starting with the first after power-up. Parameter `W` = number of outputs. Needs n <= m.

Verified 2026-12-13 against the module it replaced, side by side, every clock: 0 mismatches over 10 M clocks at
(n, m) = (1, 32), (7, 80), (4, 32), (5, 64), (1, 1) (bench retired with the replaced module).

| File | |
|---|---|
| `rtl/frac_cen.sv` | the module |

Users: BluePrint (sound 1/32, CPU 7/80), Kyugo (pixel 4/32), Vastar (pixel 4/32).
