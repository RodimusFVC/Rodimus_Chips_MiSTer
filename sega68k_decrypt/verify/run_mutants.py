#!/usr/bin/env python3
"""run_mutants.py <out dir>: single-bug copies of rtl/sega68k_decrypt.sv, each built with the bench (WRAP=) and run
on every job (1 seed x 100,000 clocks); every one must fail. Prints caught / survived per mutant."""
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = (HERE.parent / "rtl" / "sega68k_decrypt.sv").read_text()

# name, EXTRA_STAGE values where the bug is live, [(old, new), ...]
MUTANTS = [
    ("din_unregistered",  (0, 1), [(".din(din_q)", ".din(din)")]),
    ("chip_unregistered", (0, 1), [(".chip(chip_q)", ".chip(is_94 ? 2'd0 : chip)")]),
    ("fd1089_stages_1",   (1,),   [("fd1089 #(.STAGES(1 + EXTRA_STAGE))", "fd1089 #(.STAGES(1))")]),
    ("key_mux_no_ready",  (0, 1), [("(is_94 || !ready) ? k94_a : k89_a", "is_94 ? k94_a : k89_a")]),
    ("key_mux_swapped",   (0, 1), [("(is_94 || !ready) ? k94_a : k89_a", "(is_94 || !ready) ? k89_a : k94_a")]),
    ("select_short",      (0, 1), [("sel94[LATENCY-1] ? d94 : d89", "sel94[LATENCY-2] ? d94 : d89")]),
    ("select_now",        (0, 1), [("sel94[LATENCY-1] ? d94 : d89", "is_94 ? d94 : d89")]),
    ("select_long",       (0, 1), [("localparam LATENCY = 2 + EXTRA_STAGE;", "localparam LATENCY = 3 + EXTRA_STAGE;")]),
    ("is94_chip_bit1",    (0, 1), [("wire is_94 = chip == 2'd3;", "wire is_94 = chip[1];")]),
    ("vector_fetch_0",    (0, 1), [(".vector_fetch(1'b1)", ".vector_fetch(1'b0)")]),
    ("fd1094_disabled",   (0, 1), [(".enable(is_94)", ".enable(1'b0)")]),
    ("iack_dropped",      (0, 1), [(".ev_iack(ev_iack)", ".ev_iack(1'b0)")]),
    ("cmp_from_rte",      (0, 1), [(".ev_cmp(ev_cmp)", ".ev_cmp(ev_rte)")]),
    ("fd1089_op_late",    (0, 1), [("reg  [15:0] din_q  = 16'd0;", "reg  [15:0] din_q  = 16'd0;\n    reg op_q = 1'b0;"),
                                   ("din_q  <= din;", "din_q  <= din;\n        op_q   <= op;"),
                                   (".op(op), .a(a), .din(din_q)", ".op(op_q), .a(a), .din(din_q)")]),
]


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "/Work/Projects/verilator_local_files/sega68k_decrypt/mutants")
    caught = survived = 0
    for name, xs, edits in MUTANTS:
        src = SRC
        for old, new in edits:
            assert src.count(old) == 1, f"{name}: '{old}' found {src.count(old)} times"
            src = src.replace(old, new)
        d = out / name
        d.mkdir(parents=True, exist_ok=True)
        (d / "sega68k_decrypt.sv").write_text(src)
        for x in xs:
            obj = d / f"obj{x}"
            b = subprocess.run(["make", "-s", "build", f"X={x}", f"WRAP={d / 'sega68k_decrypt.sv'}", f"OBJ={obj}"],
                               cwd=HERE, capture_output=True, text=True)
            if b.returncode != 0:
                print(f"{name:20s} X={x}: BUILD FAILED\n{b.stdout[-500:]}{b.stderr[-500:]}")
                survived += 1
                continue
            r = subprocess.run([str(obj / "Vtb_top"), "all", "--seeds", "1", "--cycles", "100000"],
                               capture_output=True, text=True)
            first = next((l.strip() for l in r.stdout.splitlines() if "MISMATCH" in l), "")
            if r.returncode != 0:
                caught += 1
                print(f"{name:20s} X={x}: caught   {first[:110]}")
            else:
                survived += 1
                print(f"{name:20s} X={x}: SURVIVED")
    print(f"{caught} caught, {survived} survived")
    return 1 if survived else 0


if __name__ == "__main__":
    sys.exit(main())
