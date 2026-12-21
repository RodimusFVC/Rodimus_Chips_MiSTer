# acia6850 — verification report

Written 2026-12-18. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/acia6850/`). Verilator 4.204.

**"Exact" here means:** every clk, the RTL's `dout` (as MAME's side-effect-free `read()` would return), `txd`, `rts_n`,
`irq_n` and the whole internal state (control byte, TDR / RDR, all status flags, pending DCD / overrun flags, both
serial state machines with their bit counters / shift registers / parity) equal those of a C++ transcription of MAME's
`acia6850_device` fed the same stimulus: bus cycles, pin levels and TxC / RxC edges, in the event order documented in
the RTL header. Where MAME is time-driven (the scheduler-deferred IRQ callback) the event order of the interface is
the definition of "same instant" (see "differences").

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall` (SELRANGE / WIDTH not suppressed, no lint_off) | clean, no warnings |
| `fwdref.py rtl/acia6850.sv` | prints nothing |
| `grep -rnE 'for *\( *genvar\|\+\+' rtl`, `grep -rn SYNTHESIS rtl` | print nothing |
| Lockstep (directed + loopback + 8 seeds x 25 M random) | **0 divergences**, 210,809,654 clocks (2026-12-18) |
| Mutation controls (36 single-bug RTL copies) | 36 caught, 0 survivors |

## Method

1. **Reference.** `acia_ref.h` is a line-for-line C++ transcription of `6850acia.cpp` / `.h` (md5 d0e0565e / 4bf873a9):
   `control_w`, `status_r`, `data_w`, `data_r`, `write_cts / dcd / rxd / rxc / txc`, `calculate_txirq / rxirq`,
   `update_irq`, `output_txd / rts / irq` and the delayed IRQ callback (`sync()`). Logging / save_item / devcb are
   omitted. Independent of the RTL (which is written as one next-state block, with decoded word formats instead of
   MAME's tables).
2. **Lockstep.** `tb_acia6850.cpp` drives RTL and reference with the same inputs each clk (inputs settled with clk low
   before the edge). Per clk the reference applies: `write_cts / dcd / rxd`, `write()`, `read()`, `write_rxc`,
   `write_txc`, then the scheduler callback. Compared every clk: `dout` vs the reference peek of address `rs`
   (every read and every idle clk), `txd`, `rts_n`, `irq_n`, and 25 internal state fields.
3. **Stimulus.** TxC / RxC come from clock generators (half period 1-8 clks, optional jitter, TxC and RxC tied or
   independent) that deliver real alternating edges to the reference (MAME's `m_txc != state` filter is the edge
   detector). rxd comes from a frame generator (any word format and bit time, bad parity / stop injection, gaps, line
   noise) or, in the loopback suite, from the other instance's `txd`.

## What is covered

| Suite | Clocks | Content |
|---|---|---|
| directed | 2.7 M | every divide (/1 /16 /64) x 8 word formats x 4 transmit controls x RIE on / off = 192 configurations: protocol-biased bus traffic (status polling, data reads / writes weighted by the flags), source locked to the format with bad parity / stop injection, CTS / DCD toggling, master resets, mid-run control rewrites |
| loopback | 8 M | two instances, txd -> rxd both ways: 72 runs (every divide x format, x 3 variants: same format both ways; different format each end; different clock rates), plus 6 churn runs (resets, random control bytes, CTS / DCD toggling, line noise, mismatched clocks). Clean runs also check the link works as a UART (`loopback sent 37530 ok 5345 bad 0`: every byte read back was one the peer wrote) |
| random | 200 M | 8 seeds x 25 M: per ~3-15 k clock block the bus rate and op weights, clock rates / jitter / tied, source mode (idle, noise, frames, bit stream), bit time (1, 16, 64, random), error injection rates, CTS / DCD toggle rates, resets are re-rolled; strobes without `cs` included |

Counted by the bench (all suites): 959 resets, 380 k master resets, 3.0 M control writes (459 k change the format
mid-run), 3.5 M data writes (1.5 M while in reset), 7.9 M status reads, 1.55 M data reads, 594 k transmitted
frames (every format x divide >= 401), 261 k parity bits sent, 100 k break-idle sequences, 27.6 M clocks where CTS
blocked a pending transmit, 450 k RTS edges; receive: every format x divide >= 319 characters, 47 k parity errors,
105 k framing errors, 90 k overruns pending (37 k flagged), 309 k false starts, 6.5 k DCD receiver resets, 16 k DCD
interrupts, 1.6 k status reads with RDRF masked by DCD (datasheet rule), IRQ edges 628 k (tx side 198 k, rx side 116 k),
CTS edges 73 k, DCD edges 37 k.

## The rig can fail

`run_mutants.py` makes single-bug copies of the RTL under the build dir (never in the repo), builds each, and runs
directed + loopback + 2 M random clocks. All 36 caught, 0 survive (full list and first-divergence cycle in the script
output; log: `.../acia6850/mutants.log`): overrun read keeps / clears RDRF, first-master-reset RTS, TDRE not masked by
CTS, the DCD datasheet rule, odd parity dropped (rx, tx), 7-bit data not masked, start-bit half period (/16, /64), FE
inverted, 8N2 stop count, DCD pending state / status-read / data-read transitions, DCD bit clear, data write in reset,
break, TX IRQ ignoring CTS, RX IRQ ignoring the DCD pending flag, `txc_re` re-evaluating IRQ, status bit order, RTS
decode, DCD bit across master reset, false-start counter, stop bit count, PE without a parity format, overrun pending,
CTS blocking a transmit start, saturating counters (rx 7-bit, tx stop-bit count), IRQ reset level, parity bit
sequencing, receiver reset by DCD, TDRE set at transmit start.

## Divergences

Target 0, result **0** (all suites, all seeds). Random seeds 1..8.

## Not reproduced / differences from MAME

- **Scheduler-deferred IRQ.** MAME's `output_irq` queues `synchronize(delayed_output_irq)`, which later sets the
  status IRQ bit and calls the irq handler from the then-current `m_irq`. The RTL changes `irq_n` and status bit 7
  (`= !irq_n`) with the clk that changed `m_irq`; the bench runs the callback at the end of the same clk. The only
  observable difference is a status read in the same instant as the change (not possible: events of one clk are
  ordered, reads see the pre-clock value in both) — a cycle-level board model sees MAME's behaviour.
- **Rx / Tx edge strobes** are real edges (RxC rising -> `rxc_ce`, TxC falling -> `txc_ce`, TxC rising -> `txc_re`).
  MAME's `m_txc != state` filter ignores a first falling edge after construction; hardware has no such state, so the
  chip takes every strobe as an edge. `txc_re` is optional (tie 0): its only effect in MAME is `update_irq()`, so
  without it a CTS / DCD level change shows in IRQ at the next TxC falling edge instead of the next edge of either
  kind (half a clock period later at most).
- **Saturating counters.** MAME's rx / tx bit and clock counters are `int`s that run on forever when the word format
  or divide is changed mid-frame (the compare never matches again until a reset). The RTL counters saturate (7-bit
  clock counters at 127, 4-bit bit counters at 15). Identical because every compare is against a value <= 64 / <= 9
  (state compared as min(MAME, saturation)). `1 << m_rx_bits` in MAME is UB for bit counts >= 32; the reference
  skips the OR for bits >= 8, which cannot reach the 8-bit RDR.
- **Uninitialised MAME members.** `m_rdr` (and `m_bits`, `m_stopbits`, `m_parity`, `m_brk`, tx / rx shifts) are never
  set before use in MAME; here RDR resets to 0, the format fields are decoded from the control byte, reset value
  `0x03` (master reset).
- **DATASHEET: RDRF masked by DCD.** Data sheet p3-500: "Data Carrier Detect being high also causes RDRF to indicate
  empty." Implemented in the status read only (IRQ and the stored flag are as MAME). Reference carries it as a marked
  deviation (`DATASHEET` in `acia_ref.h`).
- **Other data sheet points checked, no deviation needed:** first master reset holds RTS (and IRQ) high; later
  master resets program RTS from CR5 / CR6; master reset clears the status except CTS (DCD follows the pin); CTS
  high inhibits TDRE and the transmit start; DCD high resets the receiver and raises the DCD interrupt that is
  cleared by status-read then data-read; overrun is flagged only when the character before it is read; Rx start-bit
  validation needs half a bit of low samples (/16: 8, /64: 32); transmitter changes on the falling edge, receiver
  samples on the rising edge; 7-bit + parity strips the parity bit.
- **Break** (CR6:5 = 11) is only output while the transmitter is idle (MAME `output_txd(!m_brk)` in the start state);
  a frame in progress finishes first. The data sheet does not say which.
- **Event order inside one clk** (pins, write, read, RxC, TxC) is an interface convention; MAME orders events by
  time. `wr` and `rd` together, and `txc_ce` with `txc_re`, are not supported.
- Not ported: nothing else in the device (MAME's log macros, `save_item`).

## Proposed pool structs (for the master; not added by this run)

```systemverilog
typedef struct packed {
    logic       cs, wr, rd, rs;       // wr / rd one-clock strobes
    logic [7:0] din;
    logic       txc_ce, txc_re, rxc_ce;   // TxC falling / rising edge, RxC rising edge (one pulse each)
    logic       cts_n, dcd_n, rxd;
} acia6850_i_t;

typedef struct packed {
    logic [7:0] dout;                 // combinational for rs
    logic       txd, rts_n, irq_n;
} acia6850_o_t;
```
(`rst` / `clk` are the pool's). One clock domain.

## Resource notes

Not synthesised (no Quartus here). 81 flip-flops (control 8, TDR 8, RDR 8, 6 status, 2 pending, 3 pins, tx 22, rx 22),
one combinational next-state block, no multipliers / dividers, no RAM; no wide chains: the longest is the receive
byte-complete compare (4-bit) feeding the status flags.

## Run

```
make -C verify            # lint, build, run all suites (about 25 s)
python3 -B -I verify/run_mutants.py
$OUT/obj/Vacia6850 [all|directed|loopback|random] [--seed S] [--cycles N] [--seeds K]
```
Debug env vars of the bench: `ACIA_TRACE=<cyc>` (12 clks of rx state), `ACIA_NOCHURN`, `ACIA_LB`, `ACIA_LBDBG`, `ACIA_EV`, `ACIA_GEN`.
