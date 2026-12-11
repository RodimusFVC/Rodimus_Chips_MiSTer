#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> [jobs] -- single-point bugs in rtl/ym2413sv.sv; each must be caught by the
# lockstep bench (a mismatch, or the bench stopping on a queue overflow / missing sample). The unmodified RTL is
# run as a control and must pass. Each mutant gets its own copy of the RTL and its own Verilator build.
import os, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor

chip, out = sys.argv[1], sys.argv[2]
jobs = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 2
verify = os.path.join(chip, "verify")
check_only = "--check" in sys.argv
# the shared FM engine (../fmsv/rtl) and the OPLL file; mutants in fmsv are run through this bench too
FMSV = ["fmsv_tables.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv"]
FILES = FMSV + ["ym2413sv.sv"]
PATH = {f: os.path.join(chip, "..", "fmsv", "rtl", f) if f in FMSV else os.path.join(chip, "rtl", f) for f in FILES}
SRC = {f: open(PATH[f]).read() for f in FILES}
VROOT = "/usr/local/share/verilator"
T, RT, EG, OP = "ym2413sv.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv"

# Equivalent mutant found and replaced (2026-12-03, fmsv): "depress rate ignores attack end" (the !d_q guard on the
# attack -> decay check): in the depress state this chip always hands fmsv_eg the release state (OPLL state 0 maps to
# 3), and every way into depress starts from release, so the check is never true there; replaced by "depress never
# ends".
# (name, file, old text, new text): old must occur exactly once in the file
MUTANTS = [
    ("depress rate 48 -> 44", EG, "rate = 6'd48;", "rate = 6'd44;"),
    ("RS rate 20 -> 24", T, "assign crl = r20[ch_cur][5] ? 6'd20 :", "assign crl = r20[ch_cur][5] ? 6'd24 :"),
    ("RR constant 28 -> 32", T, "(cb0[5] ? crrv : 6'd28);", "(cb0[5] ? crrv : 6'd32);"),
    ("key-on instant attack >= 61", EG, "phz = 1'b1;\n                if (ar >= 6'd62)", "phz = 1'b1;\n                if (ar >= 6'd61)"),
    ("attack rate 62 still steps", EG, "if (rate < 6'd62)", "if (rate < 6'd63)"),
    ("depress threshold 0x1ff", EG, "if ((DEPRESS != 0) && (a < 10'h200))", "if ((DEPRESS != 0) && (a < 10'h1ff))"),
    ("depress->attack at 0x1f0", EG, "if (d_q && a2 >= 10'h200) begin", "if (d_q && a2 >= 10'h1f0) begin"),
    ("sustain level 15 -> 15 (not 31)", EG, "(sl4 == 4'hf) ? 10'h3e0", "(sl4 == 4'hf) ? 10'h1e0"),
    ("rate clamp 61", RT, "        rate = 6'd63;", "        rate = 6'd61;"),
    ("KSR off = keycode >> 1", T, "cksr = cb0[4] ? ckc : {2'b00, ckc[3:2]};", "cksr = cb0[4] ? ckc : {1'b0, ckc[3:1]};"),
    ("KSL block offset", T, "s = {1'b0, ~blk, 3'b000};", "s = {1'b0, ~blk, 3'b001};"),
    ("KSL shift - 1", T, "({4'd0, cka} << cksl)", "({4'd0, cka} << (cksl - 2'd1))"),
    ("rhythm volume TL from ch 6", T, "if (opi || (rhy && (ch_cur >= 4'd7)))", "if (opi || (rhy && (ch_cur >= 4'd6)))"),
    ("multiple 11 = 11", T, "4'd11: mult_x = 5'd20;", "4'd11: mult_x = 5'd22;"),
    ("PM step 1 = 8", T, "3'd1: pm_step = 5'sd4;", "3'd1: pm_step = 5'sd8;"),
    ("PM weight of fnum bit 8", T, "(cfn[8] ? (cpm8 <<< 2)", "(cfn[8] ? (cpm8 <<< 1)"),
    ("multiple 0.5 = 1", T, "cstep = (cmx == 5'd1) ? {4'd0, cps[16:1]} : cprod;", "cstep = (cmx == 5'd1) ? {3'd0, cps} : cprod;"),
    ("AM LFO period 13439 steps", T, "amc      <= (amc >= 14'd13439)", "amc      <= (amc >= 14'd13438)"),
    ("AM LFO down slope", T, "(6'd41 - amc[12:7]", "(6'd42 - amc[12:7]"),
    ("noise tap 8 -> 9", T, "lfsr[22] ^ lfsr[8] ^ lfsr[7] ^ lfsr[0]", "lfsr[22] ^ lfsr[9] ^ lfsr[7] ^ lfsr[0]"),
    ("periodic prepare 4096 -> 4095", T, "prep     <= modified || (pcount >= 13'd4096);", "prep     <= modified || (pcount >= 13'd4095);"),
    ("active ignores release level", EG, "act = d || (s != EG_RL) || (a < 10'h380);", "act = d || (s != EG_RL);"),
    ("AM depth halved", T, "vam10 = vam ? {4'd0, lfo_am} : 10'd0;", "vam10 = vam ? {5'd0, lfo_am[5:1]} : 10'd0;"),
    ("feedback 7 shift", T, "3'd7:    fmod10 = fsum[12:3];", "3'd7:    fmod10 = fsum[13:4];"),
    ("carrier without delay", T, "                vidx = o_ph1 + h1n10;", "                vidx = o_ph1 + hv210;"),
    ("bass drum carrier delayed", T, "            vidx = o_ph1 + hv210;\n        end\n    endcase", "            vidx = o_ph1 + h1n10;\n        end\n    endcase"),
    ("rhythm clamp value -256", T, "        tcl = -10'sd257;", "        tcl = -10'sd256;"),
    ("bass drum not doubled", T, "add_b = {{3{t2[8]}}, t2, 1'b0};", "add_b = {{4{t2[8]}}, t2};"),
    ("high hat phase 0x35", T, "9'h034 : 9'h0d0", "9'h035 : 9'h0d0"),
    ("snare phase swap", T, "(o_ph0[8] ? 10'h200 : 10'h100)", "(o_ph0[8] ? 10'h100 : 10'h200)"),
    ("top cymbal phase 0x000", T, "vidx = {psel, 9'h100};", "vidx = {psel, 9'h000};"),
    ("phase select AND", T, "(p13[0] ^ p13[2]) | p13[1]", "(p13[0] ^ p13[2]) & p13[1]"),
    ("channel 8 processed twice", T, "4'd8:    ch_order = 4'd7;", "4'd8:    ch_order = 4'd8;"),
    ("half-sine zero level", OP, "(zl_q ? 12'h859 : s_q)", "(zl_q ? 12'h858 : s_q)"),
    ("scaling 128*5/9 = 72", T, "4'd5: div9_frac = 7'd71;", "4'd5: div9_frac = 7'd72;"),
    ("rhythm key SD from bit 2", T, "5'd15:        rk = r0e[3];", "5'd15:        rk = r0e[2];"),
    ("write at strobe start", T, "assign ev_wr = stb_q & ~stb;", "assign ev_wr = ~stb_q & stb;"),
    ("sample every 71 ce", T, "assign ev_tk = ce & (cecnt == 7'd71);", "assign ev_tk = ce & (cecnt == 7'd70);"),
    ("attack step rounds down", EG, "{9'd0, (prod[3:0] != 4'd0)}", "{9'd0, 1'b0}"),
    ("sustain switch >", EG, "a_q >= sl2)", "a_q > sl2)"),
    ("EG type from KSR bit", T, "assign csr = cb0[5] ? 6'd0 : crrv;", "assign csr = cb0[4] ? 6'd0 : crrv;"),
    ("waveform bits swapped", T, "cws  = opi ? ib[3][4] : ib[3][3];", "cws  = opi ? ib[3][3] : ib[3][4];"),
    ("volume nibbles swapped", T, "cvol = opi ? r30[ch_cur][3:0] : r30[ch_cur][7:4];", "cvol = opi ? r30[ch_cur][7:4] : r30[ch_cur][3:0];"),
    ("instrument index off by one", T, "pf_tidx = {1'b0, r30[pch][7:4]} - 5'd1;", "pf_tidx = {1'b0, r30[pch][7:4]} - 5'd0;"),
    ("rhythm instruments 14..16", T, "pf_tidx = {1'b0, pch} + 5'd9;", "pf_tidx = {1'b0, pch} + 5'd8;"),
    ("/IC leaves operator 0", T, "                        opflag   <= 18'h3ffff;", "                        opflag   <= 18'h3fffe;"),
    ("/IC keeps register 0E", T, "                        r0e      <= 6'd0;\n                        opflag", "                        opflag"),
    ("address write marks modified", T, "                        if (!qhead[9])\n                            addr <= qhead[8:1];", "                        if (!qhead[9]) begin\n                            addr <= qhead[8:1];\n                            modified <= 1'b1;\n                        end"),
    ("block bits of 20-28 shifted", T, "r20[addr[3:0]] <= qhead[6:1];", "r20[addr[3:0]] <= qhead[7:2];"),
    ("AM always on", T, "vam10 = vam ? {4'd0, lfo_am} : 10'd0;", "vam10 = {4'd0, lfo_am};"),
    ("depress key-off keeps depress",  EG, "            s = EG_RL;\n            d = 1'b0;", "            s = EG_RL;\n            d = d;"),
    ("depress->attack without phase reset", EG, "                phz2 = 1'b1;", "                phz2 = 1'b0;"),
    ("depress never ends",             EG, "                d2   = 1'b0;\n                phz2 = 1'b1;", "                d2   = 1'b1;\n                phz2 = 1'b1;"),
    ("sine mirror on bit 9",            OP, "qi  = idx[8] ? ~idx[7:0] : idx[7:0];", "qi  = idx[9] ? ~idx[7:0] : idx[7:0];"),
    ("envelope not clamped",            OP, "env = (es > 12'h3ff) ? 10'h3ff : es[9:0];", "env = es[9:0];"),
    ("sign from the stage-1 register",  OP, "val = sgn_q2 ? -$signed", "val = sgn_q ? -$signed"),
    ("power shift one stage early",     OP, "mag = {1'b1, pq, 2'b00} >> sh_q2;", "mag = {1'b1, pq, 2'b00} >> tot[12:8];"),
    ("quiet threshold 0x300",           OP, "quiet_q <= (att > 10'h380);", "quiet_q <= (att > 10'h300);"),
]

def run(cmd, cwd=None, timeout=None):
    r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=timeout)
    return r.returncode, r.stdout

REFOBJ = [os.path.join(out, "ref", f) for f in ("ymopl.o", "ymfm_opl.o", "ymfm_adpcm.o", "ymfm_pcm.o", "ref_api.o")]
TESTS = [["directed", "1"], ["rand", "60000", "101"], ["rand", "60000", "102", "2"], ["rand", "120000", "103", "10", "4"],
         ["rand", "200000", "104"]]

def build_and_test(idx, name, srcs):
    d = os.path.join(out, "mut", "m%02d" % idx)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    rtls = []
    for f in FILES:                              # each mutant: its own copy of every file (fmsv included)
        q = os.path.join(d, f)
        open(q, "w").write(srcs[f])
        rtls.append(q)
    obj = os.path.join(d, "obj")
    rc, log = run(["nice", "-n", "19", "verilator", "--cc", "--build", "-j", "1", "-O3", "-Wno-fatal", "--public-flat-rw", "--top-module", "tb_top",
                   "-Mdir", obj, os.path.join(verify, "tb_top.sv")] + rtls)
    if rc != 0:
        return (name, "BUILD FAILED", log[-2000:])
    rc, log = run(["nice", "-n", "19", "make", "-C", obj, "-f", "Vtb_top.mk", "verilated.o", "verilated_dpi.o"])
    exe = os.path.join(obj, "Vtb_top")
    rc, log = run(["nice", "-n", "19", "g++", "-std=c++20", "-O2", "-I" + verify, "-I" + obj, "-I" + VROOT + "/include", "-I" + VROOT + "/include/vltstd",
                   "-DVM_COVERAGE=0", "-DVM_SC=0", "-DVM_TRACE=0", "-faligned-new", "-Wno-attributes", "-Wno-unused-parameter",
                   "-o", exe, os.path.join(verify, "tb_ym2413.cpp"), os.path.join(obj, "Vtb_top__ALL.a"),
                   os.path.join(obj, "verilated.o"), os.path.join(obj, "verilated_dpi.o")] + REFOBJ + ["-lpthread"])
    if rc != 0:
        return (name, "LINK FAILED", log[-2000:])
    env = dict(os.environ, YM_STOP1="1")
    for t in TESTS:
        r = subprocess.run(["nice", "-n", "19", exe] + t, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env, timeout=3600)
        if r.returncode != 0:
            first = next((l for l in r.stdout.splitlines() if l.startswith("MISMATCH") or l.startswith("BENCH")), "exit %d" % r.returncode)
            return (name, "caught", "%s: %s" % (" ".join(t), first))
    return (name, "SURVIVED", "")

work = []
bad = 0
for i, (name, f, old, new) in enumerate(MUTANTS):
    n = SRC[f].count(old)
    if n != 1:
        print("mutant %r: pattern occurs %d times in %s" % (name, n, f))
        bad += 1
        continue
    srcs = dict(SRC)
    srcs[f] = SRC[f].replace(old, new)
    work.append((i + 1, name, srcs))
if bad:
    sys.exit(2)
if check_only:
    print("run_mutants: %d mutants, every pattern occurs once" % len(work))
    sys.exit(0)
work.insert(0, (0, "control (unmodified)", dict(SRC)))
only = os.environ.get("YM_MUT_ONLY")
if only:
    keep = set(int(x) for x in only.split(","))
    work = [w for w in work if w[0] in keep]

with ThreadPoolExecutor(max_workers=jobs) as ex:
    results = list(ex.map(lambda w: build_and_test(*w), work))

lines = []
ok = True
for (idx, _, _), (name, status, info) in zip(work, results):
    if idx == 0:
        good = (status == "SURVIVED")
        lines.append("control: %s" % ("passes" if good else "FAILS " + status + " " + info))
        ok &= good
    else:
        lines.append("m%02d %-34s %s  %s" % (idx, name, status, info))
        ok &= (status == "caught")
caught = sum(1 for (i, _, _), r in zip(work, results) if i and r[1] == "caught")
lines.append("mutants caught: %d / %d" % (caught, sum(1 for w in work if w[0])))
open(os.path.join(out, "mutants_results.txt"), "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(0 if ok else 1)
