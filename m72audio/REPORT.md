# m72audio — report (2026-12-10)

Lockstep vs MAME's own `m72_audio_device` (`verify/ref_m72audio.h`: every member function from `set_sample_start` to the
end of `m72_a.cpp` pasted verbatim by `gen_ref.py`; MAME md5 in the header). Shim: `m_sample_addr` uint32_t as in
`m72_a.h`, `read_byte` = a random 2 MB ROM (mirrored), the DAC records its last write.

Per step: address writes (all four modes, switched rarely; offsets 0-3, 1 in 4 outside the boards' two ports), start
loads, DAC writes; the bench's ROM answers 0-5 clocks after the address settles (`rom_ok`), and every ready clock is a
`sample_r`. Compared every step: address (24 bits), DAC, `dac_wr`, `sample`, and the read data on every read.

| Run | Steps | Address writes | Starts | DAC writes | ROM reads | Result |
|---|---|---|---|---|---|---|
| quick (seed 1) | 2 M | 0.38 M | 15.7 k | 0.73 M | 0.61 M | 0 mismatches |
| full, seeds 1-5 | 5 x 20 M | 18.8 M | 0.78 M | 36.7 M | 30.8 M | 0 mismatches |

Mutants (`run_mutants.py`, 2 M steps seed 1 each): **13 / 13 caught** (shisen / rtype2 / poundfor shifts, high byte on
offs bit 0, bytes swapped, upper bits kept, poundfor end not ignored, no increment, start ignored, DAC not latched,
sample sign, dout source, ready forced).

Lint: Verilator 4.204 `-Wall` clean on the chip and the fleet wrapper against the master package.
Bench bugs found while writing (fixed): read checked after the step's write; inputs changed in the same eval as the
clock edge; offsets 2-3 never sent outside poundfor mode (the high-byte mutant was missed until then).
Open: Quartus / HW.
