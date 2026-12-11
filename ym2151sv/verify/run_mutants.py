#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> [jobs] [--check] -- single-point bugs in rtl/ym2151sv*.sv and the shared engine
# (../fmsv/rtl/fmsv_*.sv); each must be caught by
# the lockstep bench (a mismatch, or the bench stopping on a queue overflow / missing sample). The unmodified RTL is
# run as a control and must pass. Each mutant gets its own copy of the RTL and its own Verilator build. --check only
# verifies that every pattern occurs exactly once. (Adapted from ym3526sv/verify/run_mutants.py, ours.)
import os, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor

chip, out = sys.argv[1], sys.argv[2]
jobs = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 2
check_only = "--check" in sys.argv
verify = os.path.join(chip, "verify")
# the shared FM engine (../fmsv/rtl) and the OPM files; mutants in fmsv are run through this bench too
FMSV = ["fmsv_tables.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv", "fmsv_fp.sv"]
FILES = FMSV + ["ym2151sv_tables.sv", "ym2151sv_lfo.sv", "ym2151sv_pg.sv", "ym2151sv.sv"]
PATH = {f: os.path.join(chip, "..", "fmsv", "rtl", f) if f in FMSV else os.path.join(chip, "rtl", f) for f in FILES}
SRC = {f: open(PATH[f]).read() for f in FILES}
VROOT = "/usr/local/share/verilator"
T, LF, PG = "ym2151sv.sv", "ym2151sv_lfo.sv", "ym2151sv_pg.sv"
RT, EG, OP, FP = "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv", "fmsv_fp.sv"

# (name, file, old text, new text): old must occur exactly once in the file.
# Equivalent mutant found and replaced (first run): "inactive channel updates fb" (ch_wd = {f1n, o1}): a channel turns
# inactive only at a prepare where every operator is in release at >= 0x380, so its operator 1 was >= 0x378 the sample
# before (output 0: power shift >= 13) and stays silent until the next prepare; its feedback input is 0 either way.
# Weak mutant replaced (optimization round): "/IC pops without waiting for the clear" (pop condition without rs_swept)
# still sweeps after the pop, so it differs only when the /IC queue entry also carries a write or a tick; the direct
# bug (the sweep skipped) replaces it.
MUTANTS = [
    # bus side
    ("write at strobe start",          T, "assign ev_wr = stb_q & ~stb & ic_n;", "assign ev_wr = ~stb_q & stb & ic_n;"),
    ("writes accepted while /IC low",  T, "assign ev_wr = stb_q & ~stb & ic_n;", "assign ev_wr = stb_q & ~stb;"),
    ("/IC reset on the falling edge",  T, "assign ev_rs = ~ic_q & ic_n;", "assign ev_rs = ic_q & ~ic_n;"),
    ("sample tick at ce 62",           T, "assign ev_tk = ce & (cecnt == 6'd63);", "assign ev_tk = ce & (cecnt == 6'd62);"),
    ("busy 63 chip clocks",            T, "bcnt <= ce ? 7'd63 : 7'd64;", "bcnt <= ce ? 7'd62 : 7'd63;"),
    ("busy ignores the write clk ce",  T, "bcnt <= ce ? 7'd63 : 7'd64;", "bcnt <= 7'd64;"),
    ("CT pins from bits 5:4",          T, "ct <= d_h[7:6];", "ct <= d_h[5:4];"),
    ("/IC clears the CT pins",         T, "        if (ev_dw && addr == 8'h1b)\n            ct <= d_h[7:6];",
                                          "        if (ev_rs)\n            ct <= 2'd0;\n        else if (ev_dw && addr == 8'h1b)\n            ct <= d_h[7:6];"),
    ("timer A period 1023 - value",    T, "ta_p  = 11'd1024 - {1'b0, w10, w11};", "ta_p  = 11'd1023 - {1'b0, w10, w11};"),
    ("timer A value bits swapped",     T, "{1'b0, w10, w11}", "{1'b0, w11, w10}"),
    ("timer B phase added",            T, "tb_pd = tb_p - {9'd0, tclk};", "tb_pd = tb_p + {9'd0, tclk};"),
    ("timer B re-arm with the phase",  T, "n_cb = {tb_p, 6'd0};", "n_cb = {tb_pd, 6'd0};"),
    ("timer A load restarts it",       T, "        else if (!n_ra) begin", "        else begin"),
    ("flag A without enable",          T, "                if (n_r14[2])\n                    n_fa = 1'b1;", "                if (1'b1)\n                    n_fa = 1'b1;"),
    ("flag B enable from bit 2",       T, "if (n_r14[3])", "if (n_r14[2])"),
    ("CSM from bit 6",                 T, "ev_cx = n_r14[7];", "ev_cx = n_r14[6];"),
    ("flag A reset from bit 5",        T, "        if (d_h[4])\n            n_fa = 1'b0;", "        if (d_h[5])\n            n_fa = 1'b0;"),
    ("/IC leaves timer A running",     T, "        n_ra  = 1'b0;\n        n_rb  = 1'b0;\n    end", "        n_rb  = 1'b0;\n    end"),
    ("status flags swapped",           T, "{busy, 5'b00000, fb, fa}", "{busy, 5'b00000, fa, fb}"),
    ("status on A0 = 0",               T, "assign dout  = a0 ? {busy", "assign dout  = !a0 ? {busy"),
    ("IRQ from flag A only",           T, "assign irq_n = ~(fa | fb);", "assign irq_n = ~fa;"),
    ("sample count not counted",       T, "tclk <= tclk + 4'd1;", "tclk <= tclk;"),
    # registers
    ("register 20 reset value 0",      T, "rc_wd = clr ? {8'd0, 8'd0, 8'd0, 8'hc0}", "rc_wd = clr ? {8'd0, 8'd0, 8'd0, 8'h00}"),
    ("operator register lanes rotated", T, "ra_be[bk_a[6:5] ^ 2'b10] = 1'b1;", "ra_be[bk_a[6:5]] = 1'b1;"),
    ("E0 written into the C0 lane",    T, "            rb_be[1] = 1'b1;", "            rb_be[0] = 1'b1;"),
    ("channel registers not cleared",  T, "rc_be = (ccnt[4:3] == 2'b00) ? 4'hf : 4'h0;", "rc_be = 4'h0;"),
    ("clear sweep skips entry 31",     T, "                if (ccnt == 5'd31) begin", "                if (ccnt == 5'd30) begin"),
    ("operator clear attenuation 0",   T, "op_wd = clr ? {20'd0, 10'h3ff, EG_RL, 1'b0}", "op_wd = clr ? {20'd0, 10'h000, EG_RL, 1'b0}"),
    ("channel RAM not cleared",        T, "ch_we = (st == S_E) || (clr && ccnt[4:3] == 2'b00);", "ch_we = (st == S_E);"),
    ("/IC without the RAM clear",      T, "                    clr_ic <= 1'b1;\n                    ccnt   <= 5'd0;\n                    st     <= S_CLR;",
                                          "                    rs_swept <= 1'b1;"),
    ("KF from bits 5:0",               T, "{2'd0, bk_d[7:2]}, {1'b0, bk_d[6:0]}, bk_d};", "{2'd0, bk_d[5:0]}, {1'b0, bk_d[6:0]}, bk_d};"),
    ("AMS from bits 2:1",              T, "{3'd0, bk_d[6:4], bk_d[1:0]}", "{3'd0, bk_d[6:4], bk_d[2:1]}"),
    ("key on bits 4 / 5 swapped",      T, "kon[{2'b10, bk_d[2:0]}] <= bk_d[4];", "kon[{2'b10, bk_d[2:0]}] <= bk_d[5];"),
    ("AMD / PMD swapped",              T, "                            if (bk_d[7])\n                                pmd <= bk_d[6:0];",
                                          "                            if (!bk_d[7])\n                                pmd <= bk_d[6:0];"),
    ("noise enable from bit 6",        T, "nen  <= bk_d[7];", "nen  <= bk_d[6];"),
    ("LFO reset from bit 0",           T, "lfo_rst <= bk_d[1];", "lfo_rst <= bk_d[0];"),
    ("/IC keeps the key-on sources",   T, "                        kon      <= 32'd0;\n                        csm_pend", "                        csm_pend"),
    # sequencing, prepare, key sources
    ("periodic prepare at 4095",       T, "pcount >= 13'd4096", "pcount >= 13'd4095"),
    ("envelope counter without skip",  T, "egcnt    <= (egcnt[1:0] == 2'd2) ? egcnt + 16'd2 : egcnt + 16'd1;", "egcnt    <= egcnt + 16'd1;"),
    ("envelope clocked every sample",  T, ".egclk(egcnt[1:0] == 2'd0)", ".egclk(1'b1)"),
    ("CSM source ignored",             T, ".keyin(kon[opn] | csm_pend)", ".keyin(kon[opn])"),
    ("CSM source not cleared",         T, "                if (prep)\n                    csm_pend <= 1'b0;", "                if (1'b0)\n                    csm_pend <= 1'b0;"),
    ("CSM after the tick ignored",     T, "                if (cx_after) begin", "                if (1'b0) begin"),
    ("active mask ignores prepare",    T, "chact = prep ? actacc : active[ch_cur];", "chact = active[ch_cur];"),
    ("phase reset ignored",            T, "w_ph   <= e_phz ? 20'd0 : o_ph;", "w_ph   <= o_ph;"),
    # channel / algorithm datapath
    ("feedback 7 shift",               T, "3'd7:    mod10 = fsum[12:3];", "3'd7:    mod10 = fsum[13:4];"),
    ("feedback 1 shift",               T, "3'd1:    mod10 = {{4{fsum[14]}}, fsum[14:9]};", "3'd1:    mod10 = {{5{fsum[14]}}, fsum[14:10]};"),
    ("algorithm 2 op4 from O2 + O3",   T, "3'd2:    alg_ops = {3'b000, 3'd6, 3'd2, 1'b0};", "3'd2:    alg_ops = {3'b000, 3'd7, 3'd2, 1'b0};"),
    ("algorithm 5 op3 from O2",        T, "3'd5:    alg_ops = {3'b110, 3'd1, 3'd1, 1'b1};", "3'd5:    alg_ops = {3'b110, 3'd1, 3'd2, 1'b1};"),
    ("algorithm 7 without O1",         T, "default: alg_ops = {3'b111, 3'd0, 3'd0, 1'b0};", "default: alg_ops = {3'b110, 3'd0, 3'd0, 1'b0};"),
    ("O1 + O2 modulation = O2",        T, "3'd5:    mod10 = s12[10:1];", "3'd5:    mod10 = o2[10:1];"),
    ("modulation not halved",          T, "        2'd1:\n            if (alg[0])\n                mod10 = o1[10:1];", "        2'd1:\n            if (alg[0])\n                mod10 = o1[9:0];"),
    ("AMS 3 shift 1",                  T, "2'd3:    amoff = {lfo_am, 2'b00};", "2'd3:    amoff = {1'b0, lfo_am, 1'b0};"),
    ("active mask from operator 1 only", T, "actacc <= actacc | e_act;", "actacc <= (k_cur == 2'd0) ? e_act : actacc;"),
    ("left output from R bit",         T, "if (chact && q20[6])", "if (chact && q20[7])"),
    ("noise on channel 6",             T, ".noise(nen && ch_cur == 3'd7 && k_cur == 2'd3)", ".noise(nen && ch_cur == 3'd6 && k_cur == 2'd3)"),
    ("operator 4 latched one clk early", T, "            S_D:                                         // operator 4: power table read\n                st <= S_D2;",
                                          "            S_D: begin\n                o4 <= ov;\n                st <= S_E;\n            end"),
    ("O3 never in the sum",            T, "    if (alg[9])\n        csum", "    if (1'b0)\n        csum"),
    # envelope
    ("instant attack from rate 61",    EG, "phz = 1'b1;\n                if (ar >= 6'd62)", "phz = 1'b1;\n                if (ar >= 6'd61)"),
    ("attack rate 62 still steps",     EG, "if (rate < 6'd62)", "if (rate < 6'd63)"),
    ("attack step rounds down",        EG, "{9'd0, (prod[3:0] != 4'd0)}", "{9'd0, 1'b0}"),
    ("sustain switch on >",            EG, "if (egclk && !d_q && s2 == EG_DC && a_q >= sl2)", "if (egclk && !d_q && s2 == EG_DC && a_q > sl2)"),
    ("sustain level 15 = 15",          EG, "(sl4 == 4'hf) ? 10'h3e0", "(sl4 == 4'hf) ? 10'h1e0"),
    ("release rate x 4 + 3",           T, ".raw({qe0[3:0], 2'b10})", ".raw({qe0[3:0], 2'b11})"),
    ("KS shift off by one",            T, "assign ksr = q28[6:2] >> (q80[6:5] ^ 2'd3);", "assign ksr = q28[6:2] >> (q80[6:5] ^ 2'd2);"),
    ("rate clamp 61",                  RT, "        rate = 6'd63;", "        rate = 6'd61;"),
    ("active ignores release level",   EG, "act = d || (s != EG_RL) || (a < 10'h380);", "act = d || (s != EG_RL);"),
    ("key off keeps the state",        EG, "            s = EG_RL;\n            d = 1'b0;", "            s = s;\n            d = 1'b0;"),
    ("envelope rate step 3 tick",      EG, "4'd3:    begin tick = (egc[7:0] == 8'd0);", "4'd3:    begin tick = (egc[6:0] == 7'd0);"),
    ("attack end without env clock",   EG, "if (egclk && !d_q && s2 == EG_AT && a_q == 10'd0)", "if (!d_q && s2 == EG_AT && a_q == 10'd0)"),
    # phase
    ("DT2 1 = 383",                    PG, "2'd1:    dt2v = 13'sd384;", "2'd1:    dt2v = 13'sd383;"),
    ("PMS 6 shift 2",                  PG, "3'd6:    pmv = {{4{pm[7]}}, pm, 1'b0};", "3'd6:    pmv = {{3{pm[7]}}, pm, 2'b00};"),
    ("PMS 5 logical shift",            PG, "3'd5:    pmv = $signed({{5{pm[7]}}, pm}) >>> 1;", "3'd5:    pmv = {{5{pm[7]}}, pm} >>> 1;"),
    ("key code gaps kept",             PG, "adj = kc[3:0] - {2'b00, kc[3:2]};", "adj = kc[3:0];"),
    ("lowest step shift 6",            PG, "            sh = 3'd7;\n        end else", "            sh = 3'd6;\n        end else"),
    ("no two-octave overflow",         PG, "if (e1 >= 13'sd768) begin", "if (1'b0) begin"),
    ("highest step from block 6",      PG, "if (b4 >= 4'd7) begin", "if (b4 >= 4'd6) begin"),
    ("DT1 sign ignored",               PG, "det = dt1[2] ? (6'sd0 - $signed({1'b0, dmag})) : $signed({1'b0, dmag});", "det = $signed({1'b0, dmag});"),
    ("MUL 0 = 1",                      PG, "prod = {5'd0, x[16:1]};", "prod = {4'd0, x};"),
    # operator output
    ("quiet threshold 0x300",          OP, "quiet_q <= (att > 10'h380);", "quiet_q <= (att > 10'h300);"),
    ("AM always on",                   T, "assign op_am  = w_amen ? amoff : 10'd0;", "assign op_am  = amoff;"),
    ("total level x 4",                T, "assign op_tl  = {w_tl, 3'b000};", "assign op_tl  = {1'b0, w_tl, 2'b00};"),
    ("sine mirror on bit 9",           OP, "qi  = idx[8] ? ~idx[7:0] : idx[7:0];", "qi  = idx[9] ? ~idx[7:0] : idx[7:0];"),
    ("noise envelope not inverted",    OP, "nv  = {~env_q2, 1'b0};", "nv  = {env_q2, 1'b0};"),
    ("noise sign ignored",             OP, "val = nst_q2 ? -$signed({3'b000, nv}) : $signed({3'b000, nv});", "val = $signed({3'b000, nv});"),
    ("envelope not clamped",           OP, "env = (es > 12'h3ff) ? 10'h3ff : es[9:0];", "env = es[9:0];"),
    ("sign from the stage-1 register", OP, "val = sgn_q2 ? -$signed", "val = sgn_q ? -$signed"),
    ("power shift one stage early",    OP, "mag = {1'b1, pq, 2'b00} >> sh_q2;", "mag = {1'b1, pq, 2'b00} >> tot[12:8];"),
    # LFO / noise
    ("noise tap 13 -> 12",             LF, "s1 = {lfsr[23:0], lfsr[16] ^ lfsr[13] ^ 1'b1};", "s1 = {lfsr[23:0], lfsr[16] ^ lfsr[12] ^ 1'b1};"),
    ("noise one step per sample",      LF, "lfsr <= s2;", "lfsr <= s1;"),
    ("noise counter compare >",        LF, "if (ncnt >= nf) begin", "if (ncnt > nf) begin"),
    ("noise frequency not inverted",   LF, "nf = nfrq ^ 5'h1f;", "nf = nfrq;"),
    ("LFO rate without the 1",         LF, "radd = {25'd0, 1'b1, rate[3:0]} << rate[7:4];", "radd = {25'd0, 1'b0, rate[3:0]} << rate[7:4];"),
    ("LFO reset ignored",              LF, "lc_n = lfo_rst ? 30'd0 : lc + radd;", "lc_n = lc + radd;"),
    ("noise wave written at the index", LF, "widx  = idx_n + 8'd1;", "widx  = idx_n;"),
    ("noise wave entry 0 never empty", LF, "wq = (idx == 8'd0 && !z0) ? 8'd0 : nwq;", "wq = nwq;"),
    ("AM depth from PMD",              LF, "        if (amd[k])", "        if (pmd[k])"),
    ("PM slice off by one",            LF, "pm <= pmp[14:7];", "pm <= pmp[15:8];"),
    ("triangle PM sign from bit 7",    LF, "pm_r = idx[6] ? t2 : ~t2;", "pm_r = idx[7] ? t2 : ~t2;"),
    ("square AM inverted",             LF, "am_r = idx[7] ? 8'h00 : 8'hff;", "am_r = idx[7] ? 8'hff : 8'h00;"),
    # output format
    ("roundtrip exponent 7 mask",      FP, "mask = 16'hffc0;", "mask = 16'hff80;"),
    ("roundtrip masks overflow",       FP, "ov = (x < -20'sd32768) || (x > 20'sd32767);", "ov = 1'b0;"),
]

def run(cmd, cwd=None, timeout=None):
    r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=timeout)
    return r.returncode, r.stdout

REFOBJ = [os.path.join(out, "ref", f) for f in ("ymopm.o", "ymfm_opm.o", "ref_api.o")]
TESTS = [["directed", "1"], ["rand", "60000", "101"], ["rand", "60000", "102", "2"], ["rand", "100000", "103", "12", "4"],
         ["rand", "200000", "104"]]

def build(d, rtls):
    obj = os.path.join(d, "obj")
    rc, log = run(["nice", "-n", "19", "verilator", "--cc", "--build", "-j", "1", "-O3", "-Wno-fatal", "--public-flat-rw",
                   "--top-module", "tb_top", "-Mdir", obj, os.path.join(verify, "tb_top.sv")] + rtls)
    if rc != 0:
        return None, log
    rc, log = run(["nice", "-n", "19", "make", "-C", obj, "-f", "Vtb_top.mk", "verilated.o", "verilated_dpi.o"])
    exe = os.path.join(obj, "Vtb_top")
    rc, log = run(["nice", "-n", "19", "g++", "-std=c++20", "-O2", "-I" + verify, "-I" + obj, "-I" + VROOT + "/include",
                   "-I" + VROOT + "/include/vltstd", "-DVM_COVERAGE=0", "-DVM_SC=0", "-DVM_TRACE=0", "-faligned-new", "-Wno-attributes",
                   "-Wno-unused-parameter", "-o", exe, os.path.join(verify, "tb_ym2151.cpp"), os.path.join(obj, "Vtb_top__ALL.a"),
                   os.path.join(obj, "verilated.o"), os.path.join(obj, "verilated_dpi.o")] + REFOBJ + ["-lpthread"])
    if rc != 0:
        return None, log
    return exe, ""

def build_and_test(idx, name, srcs):
    d = os.path.join(out, "mut", "m%02d" % idx)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    rtls = []
    for f in FILES:
        p = os.path.join(d, f)                   # each mutant: its own copy of every file (fmsv included)
        open(p, "w").write(srcs[f])
        rtls.append(p)
    env = dict(os.environ, YM_STOP1="1")
    exe, log = build(d, rtls)
    if exe is None:
        return (name, "BUILD FAILED", log[-2000:])
    for tst in TESTS:
        r = subprocess.run(["nice", "-n", "19", exe] + tst, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env, timeout=7200)
        if r.returncode != 0:
            first = next((l for l in r.stdout.splitlines() if l.startswith("MISMATCH") or l.startswith("BENCH")), "exit %d" % r.returncode)
            shutil.rmtree(d, ignore_errors=True)
            return (name, "caught", "%s: %s" % (" ".join(tst), first))
    shutil.rmtree(d, ignore_errors=True)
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
