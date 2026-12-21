# x2212 — verification report

Written 2026-12-18. Paths are relative to `verify/`. Build output lives outside the repo
(`/Work/Projects/verilator_local_files/Rodimus_Chips_MiSTer/x2212/`). Verilator 4.204.

**"Exact" here means:** after every clock in which the interface contract is kept, the RTL's SRAM and E2 contents,
`dout` / `nv_dout` (as registered reads) equal those of a C++ transcription of MAME's `x2212_device`: write, store on
a rising argument (falling pin), recall on a rising argument, with the edge detectors tracking the pin levels. The one
difference by design is time: MAME's store / recall are instantaneous, the RTL's take 257 clks (`busy`), which is why
the contract forbids bus / nv access and new edges while `busy` (the real chip also takes microseconds / milliseconds).

## Result

| Check | Result |
|---|---|
| `verilator --lint-only -Wall` (SELRANGE / WIDTH not suppressed, no lint_off) | clean, no warnings |
| `fwdref.py rtl/x2212.sv` | prints nothing |
| `grep -rnE 'for *\( *genvar\|\+\+' rtl`, `grep -rn SYNTHESIS rtl` | print nothing |
| Lockstep (directed + 8 seeds x 25 M random) | **0 divergences**, 200,752,552 clocks, 200,075 copies (2026-12-18) |
| Mutation controls (18 single-bug RTL copies) | 18 caught, 0 survivors |

## Method

1. **Reference.** `x2212_ref.h` is a line-for-line transcription of `x2212.cpp` / `.h` (md5 bf855052 / e730bd61):
   `write`, `read`, `store`, `recall`, `do_store`, `do_recall`, the arrays and their power-up fills. The `.nv` file
   handling is the nv port (the bench writes / reads E2 directly). Independent of the RTL.
2. **Lockstep.** `tb_x2212.cpp` per clk: `store(!store_n)`, `recall(!recall_n)`, bus write, nv write on the reference,
   the same inputs on the RTL. Compared: `busy` against the exact window (high after the edge clk and the next 256, low
   after the 257th), `dout` and `nv_dout` as registered reads of the previous clk (skipped on a write clk), the cell touched
   each clk, and both whole arrays after every copy, every 1024 idle clks and at the end.
3. **Stimulus.** The contract is enforced by the generator: while `busy` or on an edge clk no bus / nv access, falling edges
   only when idle (one pin per clk), releases any time, reset only when idle (pins high). Pins held low across idle
   periods (no retrigger) are covered in the directed suite.

## What is covered

| Suite | Clocks | Content |
|---|---|---|
| directed | 0.7 M | 24 x: fill SRAM with a pattern, store, scribble, recall, with / without nv writes between, full-array reads through both ports, pin held low 600 clks (no retrigger); small-address stress with dense stores / recalls (0.6 M) |
| random | 200 M | 8 seeds x 25 M: per block bus rate, nv rate, pin toggle rate, reset rate, address mask (1..256 cells), strobes without `cs` |

Counted: 24.8 M bus writes, 1.2 M nv writes, 124 M bus reads and 148 M nv reads compared, 346 k whole-array compares,
3.9 k resets, 5.7 M strobes without `cs`, 200 k copies (stores and recalls).

## The rig can fail

`run_mutants.py` makes single-bug copies of the RTL under the build dir (never in the repo), builds each, runs directed + 2 M
random clocks: store / recall swapped, level instead of edge trigger (both pins), copy one nibble short, write address skew,
nv write dropped, bus write ignoring `cs`, busy not covering the write stage, store writing during a recall, nv_dout bit,
pin levels not tracked while busy, both copy addresses swapped, power-up fills (SRAM, E2), recall / store data source,
dout bit. All 18 caught. Two further candidate mutants were dropped as equivalent under the contract (reset during a
copy; a falling edge while busy) and one (recall write enable held high through the read-only first clk) because the
recall overwrites every cell anyway; the first two are contract points the lockstep cannot see (MAME has no busy).

## Divergences

Target 0, result **0**. Random seeds 1..8.

## Not reproduced / differences from MAME

- **Zero-time copy.** See above: 257 clks (`busy`). A falling `store_n` / `recall_n` while busy is ignored; store and
  recall on the same clk: store wins; neither case is reachable under the contract and neither is in MAME.
- **Registered reads** (`dout`, `nv_dout`, one clk): required for M10K inference. MAME's read is combinational.
- **Read of the address written on the same clk** is undefined (RAM read-during-write).
- **Active level.** MAME's `store()` / `recall()` take an active-high argument ("FIXME: actually active low"); the ports
  are the real active-low pins and the edge is the falling one.
- **MAME's `x2210` (64 x 4) and `auto_save` flag** are not ported as parameters: auto save = a `store_n` pulse (README).
  `space.unmap()` high nibble of read() is not modelled (4-bit `dout`).
- **rst** does not touch the arrays (RAM); MAME `device_start` creates them (`0xff` fill).
- No datasheet in the repo: no datasheet rule applied.

## Proposed pool structs (for the master; not added by this run)

```systemverilog
typedef struct packed {
    logic       cs, we;               // we: one-clock strobe
    logic [7:0] a;
    logic [3:0] din;
    logic       store_n, recall_n;
    logic [7:0] nv_a;
    logic [3:0] nv_din;
    logic       nv_we;
} x2212_i_t;

typedef struct packed {
    logic [3:0] dout;                 // registered, one clk after a
    logic       busy;
    logic [3:0] nv_dout;              // registered, one clk after nv_a
} x2212_o_t;
```

## Resource notes

Not synthesised (no Quartus here). 2 x 1 Kbit of RAM (one M10K for the SRAM as single-port, one for E2 as true dual-port;
power-up contents given by the `initial` loop), plus 28 flip-flops (2 edge detectors, op, 2 valid, 2 x 8-bit address) and
an 8-bit incrementer. No ALM RAM.

## Run

```
make -C verify            # lint, build, run all suites (about 8 s)
python3 -B -I verify/run_mutants.py
$OUT/obj/Vx2212 [all|directed|random] [--seed S] [--cycles N] [--seeds K]
```
