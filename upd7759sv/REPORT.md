# upd7759sv — REPORT

Date 2026-11-27. Reference: MAME `upd775x_device` / `upd7759_device` / `upd7756_device` (`upd7759.cpp` md5 ff357496,
`upd7759.h` md5 be58c1e2), both files pasted whole into `verify/upd7759_ref.h` by `verify/gen_ref.py` behind a shim.
Tools: Verilator 4.204, g++ 16. RTL md5: `rtl/upd7759sv.sv` a7cf38e3, `rtl/upd7759sv_fleet.sv` 1947a5d3.

## Reference selftest (`make selftest`)

43 / 43 checks of the reference against values worked out by hand from MAME's source: ADPCM steps / state / clamps /
int16 wrap; the slave chain (DRQ rises at steps 70 / 114 / 142 / 174 and falls 21 later; req 0x10 vs a last-sample byte
0x0f -> idle, the timer still firing once, IDLE wait 4); header 0x40 at rate 1 -> post-DRQ wait -17 -> slave timer
(u32) -17 = 4,294,967,279 clocks; stand-alone timing (START at the next output sample, first ROM read of address 0 in
the output sample of step 116, then 5 / 6 / 0x201 at steps 176 / 220 / 292, first nibbles 10 + 19 = 29, output value =
`m_sample` at the output sample, none between); the DRQ callback is never called in stand-alone mode; ST / /MD in reset,
/MD + /RESET in one write, ST in slave mode; reset drops DRQ through the callback; 7756 offsets and start delay 250;
0x00 before the first valid header = silence; 0xC1 repeat count; 0x00 ending a sample with the repeat count left over.

## Lockstep (`make full` = `run_full.py`, 16 processes)

Three chips per run against three reference instances: uPD7759, uPD7759 with `START_DELAY` 250, uPD7756.

| | |
|---|---|
| steps compared | **744,453,487** chip-clock steps (directed 85,496,537; random 643,955,163 in 40 runs; slow-ROM 15,001,787 in 4 runs) + 10,574,664 compares right after pin / data events |
| **mismatches** | **0** (0 failing runs); 11.1 G fabric clocks |
| compared | state, clocks_left, post-DRQ state / clocks, nibbles_left, repeat count, req / last sample, header, sample rate, first-valid flag, offset, repeat offset, ADPCM state / data / sample, mode, pool (`m_pos`), internal DRQ, DRQ pin (callback level), `/BUSY`, data latch, /RESET / ST / /MD views, slave timer (steps to fire), stream value + sample count, every ROM address read |
| stimulus | 16B-style slave feeding (DRQ -> NMI latency 1-12 chip clocks, 6 % late 13-60) with control writes (/MD + /RESET in one write), stand-alone hosts (port + ST pulse, starts while busy, aborts), random pins, mode switching (both engines); write pairs around a `ce`; structured synthetic ADPCM (all header kinds, drift blocks to wrap the int16) and random bytes; `ce` every 28-40 / 75 / 30-120 / 28 clk; ROM latency 0, 1 (BRAM), DDR-like 4-240, random 0-150, 5-6 chip clocks, and 50-600 clk in the slow-ROM runs |

Advances per state (timer path / output-sample path):

| state | slave timer | stream |
|---|---|---|
| IDLE | 16,273 | 0 (the stream loop stops at idle, as in MAME) |
| DROP_DRQ | 1,312,486 | 4,570,639 |
| START | 230,002 | 706,443 |
| FIRST_REQ | 148,490 | 505,171 |
| LAST_SAMPLE | 134,074 | 447,735 |
| DUMMY1 | 109,438 | 240,744 |
| ADDR_MSB | 102,931 | 230,462 |
| ADDR_LSB | 95,479 | 217,626 |
| DUMMY2 | 90,042 | 208,171 |
| BLOCK_HEADER | 121,029 | 308,271 |
| NIBBLE_COUNT | 32,330 | 81,454 |
| NIBBLE_MSN | 515,917 | 2,453,584 |
| NIBBLE_LSN | 438,622 | 2,409,966 |

Commands and quirks: block headers 0x00-0x3F 130,920 (14,755 ends, 43,150 zero headers before the first valid one),
0x40-0x7F 100,326, 0x80-0xBF 118,613, 0xC0-0xFF 79,441 (95,176 repeat jumps); ADPCM (state, nibble) pairs **256 / 256**
(min 4,498); state clamps at 0: 88,510, at 15: 2,086,273; int16 wraps 1,428; LAST_SAMPLE with req > last 215,706;
DRQ rises 1,349,595; advances by the slave timer while stand-alone (both engines) 93,997; slave timer wrapped to ~2^32
(negative waits) during 39.6 M steps; pool wraps 28,043; ST accepted 711,640 / ignored 948,355; /MD falling accepted
245,760 / ignored 197,732; chip resets 1,075,187, in every state: IDLE 373,041, DROP_DRQ 151,288, START 5,828,
FIRST_REQ 280,762, LAST_SAMPLE 35,818, DUMMY1 3,862, ADDR_MSB 5,466, ADDR_LSB 10,069, DUMMY2 5,789, BLOCK_HEADER 96,517,
NIBBLE_COUNT 1,861, NIBBLE_MSN 58,046, NIBBLE_LSN 46,840. Output samples 186.1 M. ROM reads 3,782,835.

Timing measured (basis of the README contract):

| | |
|---|---|
| sequencer clk per `ce` in the envelope (one mode, ROM within the window) | max **8** (no step ever late: checked at every `ce`) |
| prefetch window (request to use, in the envelope) | min **8 chip clocks** (220 clk) |
| out of the envelope (slow ROM, first stand-alone burst after slave use) | 148,365 `ce`'s arrived before the previous step was done, 16,640 advances waited for ROM; all caught up and matched step for step |

Directed (`directed 1 / 2 / 3`, 28.5 M steps each): phase sweeps over one sample per chip (power on, play to step k,
then a /RESET pulse, an ST pulse + data write, or /MD toggles; slave and stand-alone), a start in each of the 4
output-sample phases x 4 ROM latency modes, events while the chip is in START, /MD + /RESET in one write (falling and
rising), each continued for 300-500 steps with DRQ feeding.

## Mutants (`make mutants`)

37 single-point RTL bugs, each caught (mismatch, a late step inside the envelope, or a ROM handshake violation):
**37 / 37 caught**, control (unmodified) passes. Waits (DROP_DRQ 20, FIRST_REQ 45, silence in 512 units, MSN at
2 x rate, start delay ignored); LAST_SAMPLE `>=`; slave req 0x0f; 7759 offset shift; DUMMY2 increment; repeat jump;
end without the first-valid flag; first-valid set by 0x00; silence keeping the sample; nibble count + 1; ADPCM clamp 14,
sign, one step-table entry, LSN using the high nibble; slave timer without the u32 wrap, timer stopping at idle; reset
keeping the DRQ pin; DRQ pin moved in stand-alone mode; pool + 3, pool only in stand-alone, idle break keeping the count,
pool compare `>`; idle output holding the last value; output-sample phase; ST accepted in slave mode; /MD in reset;
/MD after /RESET and ST before /RESET in one write; data write using the old latch; ST pulse lost while busy; events
before a pending `ce`; ROM ack ignored; prefetch disabled. Results: `/Work/Projects/verilator_local_files/upd7759sv/build/mutants_results.txt`.

Three first-round mutants were equivalent and replaced (not counted): idle output = `m_sample` (MAME's `m_sample` is
always 0 when the chip is idle: idle is only reached through reset or a 0x00 header, which clears it); a prefetch hit
check without the address compare (by construction the buffer is refilled before the next advance that reads); a
wrong DUMMY2 prediction (the miss is refetched 36 chip clocks before it is needed).

## Lint

`verilator --lint-only -Wall` (4.204): `rtl/upd7759sv.sv` clean for (UPD7756, START_DELAY) = (0, 0), (1, 0), (0, 250);
`tb_top.sv` clean; `rtl/upd7759sv_fleet.sv` clean against the scratch master package + `pool_type_proposal.sv`.
`fwdref.py` (master tools) on the RTL and the wrapper: no output. The master `tools/` has no Quartus-17 checker; the
chips repo's `t48sv/verify/lint/q17_check.py`: 0 findings (`declare_before_use.py` only flags the package name in the
wrapper's port list, a false positive).

## Not measured

No Quartus run (owner compiles): ALMs / Fmax unknown. Expected: ~295 flip-flops (of which a 32-bit slave timer and a
16-bit pending-`ce` counter), no M10K, no DSP; the ADPCM step table is a 128 x 8 case ROM in logic; adders: 18-bit
waits (3), 17-bit offsets (2), 16-bit sample, 12-bit pool, 32-bit timer.
