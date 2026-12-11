# rstbuf — report (2026-12-10)

Lockstep vs MAME's own `rst_buffer_device` (`verify/ref_rstbuf.h`: `sync_set_input`, `sync_clear_input`, `sync_input`
and both `get_vector()` bodies pasted verbatim by `gen_ref.py`; MAME md5 in the header). Shim: `synchronize()` runs the
callback at once (the end of the step), `m_int_cb` records the line.

Per step: random line toggles (each line 1 in 7), every change passed to `sync_input` plus random repeats of unchanged
lines (a latch's pending callback fires on every write); `pos` switched rarely. Compared before the clock edge (old
buffer: INT + vector) and after it (new buffer: INT = MAME's int line = buffer != 0, vector for the current `pos`).

| Run | Steps | INT asserted | RST 18 + RST 28 together | Result |
|---|---|---|---|---|
| quick (seed 1) | 2 M | 1.75 M | 0.50 M | 0 mismatches |
| full, seeds 1-5 | 5 x 20 M | 87.5 M | 25.0 M | 0 mismatches |

Mutants (`run_mutants.py`, 2 M steps seed 1 each): **7 / 7 caught** (no latch, lines 0 / 1 swapped, INT ignores line 2,
negative vector OR, positive base C0, bits one place low, `pos` inverted).

Lint: Verilator 4.204 `-Wall` clean on the chip and the fleet wrapper against the master package.
Bench bug found while writing (fixed): deasserts were passed to the reference only 1 in 3 (MAME sees every change).
Open: Quartus / HW.
