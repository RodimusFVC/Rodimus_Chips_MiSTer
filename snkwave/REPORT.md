# snkwave — report (2026-12-15)

Reference: MAME's own `snkwave_device` (`verify/ref_snkwave.h`: `sound_stream_update`, `snkwave_w`, `update_waveform`
pasted verbatim by `gen_ref.py`, MAME md5 in the header), built twice: `cs0` (CLOCK_SHIFT 0: one sample per chip clock)
and `cs8` (the header's CLOCK_SHIFT 8). Shim: the device members, `sound_stream` (samples() = 1, put_int records).

| Mode | What is compared | Run | Result |
|---|---|---|---|
| `rand` | every clock: freq, counter, position (= RTL step), all 16 waveform entries, MAME's sample = RTL `dout` as MAME's value (`(d - 8) << 12` / `~((7 - d) << 12)`); random writes (F1 biased to the fast range, F2 0x3F, ignored slots 0 / 1), rare resets | 5 seeds x 50 M clocks: 1.15 M steps, 72 k wraps, 151 k freq-0xFFF episodes, 124 resets | 0 mismatches |
| `rand8` | MAME's real 256-clock box-filtered sample = sum of the RTL's 256 per-clock values; state at every sample boundary; writes at sample boundaries (MAME renders a sample with the registers at its end), freq never 0xFFF | 5 seeds x 200 k samples (97 % non-zero) | 0 mismatches |
| `fff` | directed A2003 rule: freq 0xFFF written mid-count -> counter runs on to 0xFFF (3094 clocks from 0x3E8) and holds, step and dout frozen 8192 clocks; freq 0xFC0 -> next clock loads + steps, next step 0x40 clocks later | 1 | 0 mismatches |

Deliberate differences (README): freq 0xFFF (the reference counter is re-synced to the RTL's when freq leaves 0xFFF;
position and output compared throughout, MAME writes no sample there), MAME's zeroed backward half before the first W
write (the bench writes all four W registers after every reset).

Mutants (`run_mutants.py`, each must fail rand 2 M / rand8 20 k / fff): **15 / 15 caught** (F1 / F2 bit fields, slot 1
aliasing F2, W bit field, W register order, ce ignored, reload early, reload freq + 1, stepping at 0xFFF, step + 2,
no mirror, no complement, bit 3 polarity, even / odd swap, register select). One equivalent mutant found and replaced
(step + cnt[0]: cnt is always 0xFFF at a step).

Lint: Verilator 4.204 `-Wall` clean on the chip and the fleet wrapper against the master package.
Open: Quartus / HW (first user SNKZ80 marvins board).
