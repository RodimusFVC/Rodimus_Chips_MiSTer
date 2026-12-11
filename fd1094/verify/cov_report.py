#!/usr/bin/env python3
"""Branch / line coverage of the extracted MAME functions in fd1094_ref.h, from the gcov data of the coverage build
(make cov). usage: python3 -B -I cov_report.py <cov_dir> [--list]   (gcov is run with --stdout, nothing is written)"""
import glob, re, subprocess, sys

d = sys.argv[1]
gcdas = glob.glob(d + "/*tb_fd1094*.gcda")
assert gcdas, "no tb_fd1094 gcda in " + d
out = subprocess.run(["gcov", "-b", "-c", "-t", "-o", d, gcdas[0]], capture_output=True, text=True, cwd="/tmp").stdout

# split per source file
files = {}
cur = None
for line in out.split("\n"):
    m = re.match(r"\s*-:\s*0:Source:(.*)", line)
    if m:
        cur = m.group(1); files.setdefault(cur, []); continue
    if cur: files[cur].append(line)
ref = [k for k in files if k.endswith("fd1094_ref.h")]
assert ref, "fd1094_ref.h not in gcov output: " + ", ".join(files)
L = files[ref[0]]

# group into (count, text, [branches]) per source line
rows = []
for line in L:
    m = re.match(r"\s*([0-9#=\-]+\*?):\s*(\d+):(.*)", line)
    if m:
        rows.append([m.group(1), int(m.group(2)), m.group(3), []]); continue
    m = re.match(r"\s*branch\s+(\d+)\s+(never executed|taken (\d+))", line)
    if m and rows:
        rows[-1][3].append(m.group(3) if m.group(3) is not None else None)

def span(start, end_pat):
    s = next(i for i, r in enumerate(rows) if start in r[2])
    e = next(i for i in range(s, len(rows)) if re.search(end_pat, rows[i][2]))
    return rows[s:e + 1]

regions = {
    "decrypt_one": span("uint16_t fd1094_device::decrypt_one(", r"^\s*return val;"),
    "change_state": span("void fd1094_device::change_state(", r"m_state_change\(state\(\)\);"),
    "cmp_callback": span("void fd1094_device::cmp_callback(", r"change_state\(data"),
    "irq/rte callbacks": span("IRQ_CALLBACK_MEMBER( fd1094_device::irq_callback )", r"change_state\(STATE_RTE\)"),
}
print("%-18s %6s %8s %10s %12s %14s" % ("function", "lines", "unhit", "branches", "executed", "taken >= once"))
listing = "--list" in sys.argv
for name, rs in regions.items():
    lines = [r for r in rs if r[0] not in ("-",)]
    unhit = [r for r in lines if r[0].startswith("#") or r[0].startswith("=")]
    br = [b for r in rs for b in r[3]]
    exe = [b for b in br if b is not None]
    taken = [b for b in exe if int(b) > 0]
    print("%-18s %6d %8d %10d %12d %14d" % (name, len(lines), len(unhit), len(br), len(exe), len(taken)))
    if listing:
        for r in rs:
            for i, b in enumerate(r[3]):
                if b is None or int(b) == 0:
                    print("    line %d branch %d %s | %s" % (r[1], i, "never executed" if b is None else "taken 0 times", r[2].strip()[:80]))
        for r in unhit:
            print("    line %d never executed | %s" % (r[1], r[2].strip()[:80]))
