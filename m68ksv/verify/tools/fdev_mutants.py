#!/usr/bin/env python3
# Copyright (C) 2026 Rodimus
# fdev_mutants.py: single-bug controls for the FD1094 event test (tb/fdev.cpp). Each mutant is a copy of rtl/ with the
# event block of m68ksv_eu.sv changed in one way; fdev must report event mismatches against MAME for every mutant, and
# none for the unchanged copy (control). 2026-11-26.
#   python3 -B -I fdev_mutants.py <out dir> [fdev options, default: -seed 11 -runs 4 -clocks 300000]
# Needs MAME_M68K (verify/mame/build.sh). Mutants:
#   prefetch   both events when the opcode is prefetched (IRN <- IRC at the start of the previous instruction's final
#              prefetch), whether or not it then executes (for RTE this is also "one bus cycle early")
#   int_trace  the right events, plus one more when an interrupt / trace dispatch preempts a CMPI.L / RTE in IRN
#   priv       the right events, plus an RTE event when RTE in user mode goes to the privilege violation
#   reg        the wrong register (cmp_reg = IR[5:3])
#   swap       the immediate's halves swapped
#   early      CMPI.L one bus cycle early (at IMML's first word, before the immediate's low word is read)
#   late       both one bus cycle late (at the start of the next bus cycle)
#   any_ea     CMPI.L to any effective address (not only Dn)
#   any_limm   any long-immediate instruction to Dn (ORI / ANDI / SUBI / ADDI / EORI / CMPI .L)
import os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
V = os.path.dirname(HERE)
RTL = os.path.join(os.path.dirname(V), 'rtl')
out = os.path.abspath(sys.argv[1])
opts = sys.argv[2:] or ['-seed', '11', '-runs', '4', '-clocks', '300000']

CMP0 = "    ev_cmp_q <= !rst && !tl && e0 && (ua_r == UE_CMPL) && (ir_nx[15:3] == 13'h0190);\n"
RTE0 = "    ev_rte_q <= !rst && !tl && e0 && fin_q && (ua_r == UE_RTE) && (ir_nx == 16'h4e73);\n"
REG0 = "assign cmp_reg = ir[2:0];\n"
IMM0 = "assign cmp_imm = {im[31:16], irc};\n"
MUT = {
    'control': [],
    'prefetch': [(CMP0, "    ev_cmp_q <= !rst && !tl && e0 && (uq_bus == BUS_NPF) && (irc[15:3] == 13'h0190);\n"),
                 (RTE0, "    ev_rte_q <= !rst && !tl && e0 && (uq_bus == BUS_NPF) && (irc == 16'h4e73);\n")],
    'int_trace': [(CMP0, "    ev_cmp_q <= !rst && !tl && e0 && (((ua_r == UE_CMPL) && (ir_nx[15:3] == 13'h0190)) || "
                         "(fin_q && (ua_r == UA_INT || ua_r == UA_TRACE) && (irn[15:3] == 13'h0190)));\n"),
                  (RTE0, "    ev_rte_q <= !rst && !tl && e0 && fin_q && (((ua_r == UE_RTE) && (ir_nx == 16'h4e73)) || "
                         "((ua_r == UA_INT || ua_r == UA_TRACE) && (irn == 16'h4e73)));\n")],
    'priv': [(RTE0, "    ev_rte_q <= !rst && !tl && e0 && fin_q && (((ua_r == UE_RTE) && (ir_nx == 16'h4e73)) || "
                    "((ua_r == UA_PRIV) && (irn == 16'h4e73)));\n")],
    'reg': [(REG0, "assign cmp_reg = ir[5:3];\n")],
    'swap': [(IMM0, "assign cmp_imm = {irc, im[31:16]};\n")],
    'early': [(CMP0, "    ev_cmp_q <= !rst && !tl && e0 && (ua_r == UE_CMPL - 11'd2) && (ir_nx[15:3] == 13'h0190);\n")],
    'late': [(CMP0 + RTE0,
              "    if (e0 && (ua_r == UE_CMPL) && (ir_nx[15:3] == 13'h0190)) mut_pc <= 1'b1; else if (e0 && uq_bus != BUS_NONE) mut_pc <= 1'b0;\n"
              "    if (e0 && fin_q && (ua_r == UE_RTE) && (ir_nx == 16'h4e73)) mut_pr <= 1'b1; else if (e0 && uq_bus != BUS_NONE) mut_pr <= 1'b0;\n"
              "    ev_cmp_q <= !rst && !tl && e0 && mut_pc && (uq_bus != BUS_NONE);\n"
              "    ev_rte_q <= !rst && !tl && e0 && mut_pr && (uq_bus != BUS_NONE);\n"),
             ("logic ev_cmp_q, ev_rte_q;\n", "logic ev_cmp_q, ev_rte_q;\nlogic mut_pc = 1'b0, mut_pr = 1'b0;\n")],
    'any_ea': [(CMP0, "    ev_cmp_q <= !rst && !tl && e0 && (ua_r == UE_CMPL) && (ir_nx[15:6] == 10'h032);\n")],
    'any_limm': [(CMP0, "    ev_cmp_q <= !rst && !tl && e0 && (ua_r == UE_CMPL) && (ir_nx[15:12] == 4'h0) && (ir_nx[8:3] == 6'h10);\n")],
}
env = dict(os.environ)
res = []
for name, edits in MUT.items():
    d = os.path.join(out, name)
    shutil.rmtree(d, ignore_errors=True)
    shutil.copytree(RTL, os.path.join(d, 'rtl'), ignore=shutil.ignore_patterns('gen', 'm68ksv_all.sv'))
    p = os.path.join(d, 'rtl', 'm68ksv_eu.sv')
    s = open(p).read()
    for a, b in edits:
        assert s.count(a) == 1, (name, a)
        s = s.replace(a, b)
    open(p, 'w').write(s)
    b = subprocess.run(['bash', os.path.join(V, 'fdev_build.sh'), os.path.join(d, 'build'), '68000', os.path.join(d, 'rtl')],
                       env=env, capture_output=True, text=True)
    if b.returncode != 0:
        res.append((name, 'BUILD FAILED', b.stdout + b.stderr)); continue
    r = subprocess.run([os.path.join(d, 'build', 'fdev_68000_r0')] + opts, capture_output=True, text=True)
    open(os.path.join(d, 'fdev.txt'), 'w').write(r.stdout + r.stderr)
    m = re.search(r'event mismatches (\d+)\)', r.stdout)
    n = int(m.group(1)) if m else -1
    ok = (n == 0) if name == 'control' else (n > 0)
    res.append((name, 'ok' if ok else 'NOT OK', 'event mismatches %d' % n))
print('%-10s %-7s %s' % ('mutant', 'result', 'fdev'))
for name, st, info in res:
    print('%-10s %-7s %s' % (name, st, info.strip().splitlines()[-1] if info.strip() else ''))
bad = [r for r in res if r[1] != 'ok']
print('fdev_mutants: %d of %d mutants caught, control %s' % (sum(1 for r in res if r[0] != 'control' and r[1] == 'ok'),
      len(res) - 1, 'clean' if any(r[0] == 'control' and r[1] == 'ok' for r in res) else 'NOT CLEAN'))
sys.exit(1 if bad else 0)
