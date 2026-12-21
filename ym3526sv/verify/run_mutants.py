#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> [jobs] [--check] -- single-point bugs in rtl/ym3526sv.sv and the shared engine
# (../fmsv/rtl/fmsv_*.sv); each must be caught by the lockstep bench (a mismatch, or the bench stopping on a queue overflow / missing sample). The unmodified RTL is run
# as a control (TYPE 0 / 1 / 3) and must pass. TYPE 3 mutants (Y8950) run against the Y8950 bench (TB_CHIP 2). Each mutant gets its own copy of the RTL and its own Verilator build, for
# the TYPE(s) listed with it (1 = YM3812 by default: it has everything the YM3526 has, plus the waveforms).
# (Adapted from ym2413sv/verify/run_mutants.py, ours.)
import os, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor

chip, out = sys.argv[1], sys.argv[2]
jobs = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3].isdigit() else 2
check_only = "--check" in sys.argv
verify = os.path.join(chip, "verify")
# the shared FM engine (../fmsv/rtl) and the OPL file; mutants in fmsv are run through this bench too
FMSV = ["fmsv_tables.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv", "fmsv_fp.sv"]
FILES = FMSV + ["ym3526sv.sv"]
PATH = {f: os.path.join(chip, "..", "fmsv", "rtl", f) if f in FMSV else os.path.join(chip, "rtl", f) for f in FILES}
SRC = {f: open(PATH[f]).read() for f in FILES}
VROOT = "/usr/local/share/verilator"
T, RT, EG, OP, FP = "ym3526sv.sv", "fmsv_rate.sv", "fmsv_eg.sv", "fmsv_op.sv", "fmsv_fp.sv"

# (name, file, old text, new text[, types]): old must occur exactly once in the file.
# Equivalent mutants found and replaced (2026-12-02): "quiet threshold 0x37f" (for any attenuation >= 0x340 the power
# shift is >= 13, so the value is 0 with or without the quiet test) and "YM3526 with waveforms" via cws only (on TYPE 0
# wse is never written: its write is OPL2-gated as well).
MUTANTS = [
    # operator cache
    ("KSL bits not swapped", T, "cksl = {b40[6], b40[7]};", "cksl = {b40[7], b40[6]};"),
    ("KSL block offset", T, "s = {1'b0, ~blk, 3'b000};", "s = {1'b0, ~blk, 3'b001};"),
    ("note select inverted", T, "r08[0] ? cfn[8] : cfn[9]", "r08[0] ? cfn[9] : cfn[8]"),
    ("KSR off = keycode >> 1", T, "cksr = b20[4] ? ckc : {2'b00, ckc[3:2]};", "cksr = b20[4] ? ckc : {1'b0, ckc[3:1]};"),
    ("rate clamp 61",                   RT, "        rate = 6'd63;", "        rate = 6'd61;"),
    ("sustain level 15 -> 15 (not 31)", EG, "(sl4 == 4'hf) ? 10'h3e0", "(sl4 == 4'hf) ? 10'h1e0"),
    ("EG type from KSR bit",            T, "assign csr = b20[5] ? 6'd0 : crr;", "assign csr = b20[4] ? 6'd0 : crr;"),
    ("multiple 11 = 11", T, "4'd11: mult_x = 5'h14;", "4'd11: mult_x = 5'h16;"),
    ("PM depth 0 not halved", T, "(rbd[6] ? lfo_pm : (lfo_pm >>> 1))", "(rbd[6] ? lfo_pm : lfo_pm)"),
    ("PM weight from fnum bits 8:6", T, "(cfn[7] ? cpm8 : 8'sd0) + (cfn[8] ? (cpm8 <<< 1) : 8'sd0) + (cfn[9] ? (cpm8 <<< 2) : 8'sd0)",
                                       "(cfn[6] ? cpm8 : 8'sd0) + (cfn[7] ? (cpm8 <<< 1) : 8'sd0) + (cfn[8] ? (cpm8 <<< 2) : 8'sd0)"),
    ("PM not halved", T, "cpmh = cpmf >>> 1;", "cpmh = cpmf;"),
    ("operator offset ch 5 carrier", T, "4'd5:    op_off = op ? 5'd13 : 5'd10;", "4'd5:    op_off = op ? 5'd12 : 5'd10;"),
    # envelope / key
    ("key-on instant attack >= 61",     EG, "phz = 1'b1;\n                if (ar >= 6'd62)", "phz = 1'b1;\n                if (ar >= 6'd61)"),
    ("attack rate 62 still steps",      EG, "if (rate < 6'd62)", "if (rate < 6'd63)"),
    ("attack step rounds down",         EG, "{9'd0, (prod[3:0] != 4'd0)}", "{9'd0, 1'b0}"),
    ("sustain switch >",                EG, "a_q >= sl2)", "a_q > sl2)"),
    ("envelope rate step 3 tick",       EG, "4'd3:    begin tick = (egc[7:0] == 8'd0);", "4'd3:    begin tick = (egc[6:0] == 7'd0);"),
    ("rhythm key HH from bit 1", T, "5'd14:        rk = rbd[0];", "5'd14:        rk = rbd[1];"),
    ("rhythm key BD only op 12", T, "5'd12, 5'd13: rk = rbd[4];", "5'd12:        rk = rbd[4];"),
    ("CSM source ignored by keys", T, "kon = rb0[ch_cur][5] | (rbd[5] & rk) | csm_pend;", "kon = rb0[ch_cur][5] | (rbd[5] & rk);"),
    ("active ignores release level",    EG, "act = d || (s != EG_RL) || (a < 10'h380);", "act = d || (s != EG_RL);"),
    # LFOs, noise, prepare
    ("AM depth bit inverted", T, "lfo_am   <= rbd[7] ? am_tri[12:7]", "lfo_am   <= !rbd[7] ? am_tri[12:7]"),
    ("AM LFO period 13439 steps", T, "amc      <= (amc >= 14'd13439)", "amc      <= (amc >= 14'd13438)"),
    ("AM triangle 13502", T, "(14'd13503 - amc)", "(14'd13502 - amc)"),
    ("noise tap 8 -> 9", T, "lfsr[22] ^ lfsr[8] ^ lfsr[7] ^ lfsr[0]", "lfsr[22] ^ lfsr[9] ^ lfsr[7] ^ lfsr[0]"),
    ("periodic prepare 4096 -> 4095", T, "prep     <= modified || (pcount >= 13'd4096);", "prep     <= modified || (pcount >= 13'd4095);"),
    # output datapath
    ("quiet threshold 0x300",           OP, "quiet_q <= (att > 10'h380);", "quiet_q <= (att > 10'h300);"),
    ("feedback 7 shift", T, "3'd7:    fmod10 = fsum[12:3];", "3'd7:    fmod10 = fsum[13:4];"),
    ("FM carrier without delay", T, "                vidx = o_ph1 + h1n10;", "                vidx = o_ph1 + hv210;"),
    ("additive uses this sample's mod", T, "tf      = f1n[13:1];", "tf      = fin[13:1];"),
    ("connection bit inverted", T, "kind = c_alg ? K_ADD : K_FM;", "kind = c_alg ? K_FM : K_ADD;"),
    ("BD ignores connection", T, "hv210 = c_alg ? 10'd0 : v2[10:1];", "hv210 = v2[10:1];"),
    ("BD not doubled", T, "add_b   = {{4{t2[12]}}, t2, 1'b0};", "add_b   = {{5{t2[12]}}, t2};"),
    ("channel output not halved", T, "add_fm  = {{5{t2[12]}}, t2};", "add_fm  = {{4{v2[13]}}, v2};"),
    ("high hat phase 0x35", T, "9'h034 : 9'h0d0", "9'h035 : 9'h0d0"),
    ("snare phase swap", T, "(h_b8 ? 10'h200 : 10'h100)", "(h_b8 ? 10'h100 : 10'h200)"),
    ("top cymbal phase 0x000", T, "vidx = {psel, 9'h100};", "vidx = {psel, 9'h000};"),
    ("tom with feedback", T, "                vidx = o_ph0;\n", "                vidx = o_ph0 + fmod10;\n"),
    ("phase select AND", T, "(p13[0] ^ p13[2]) | p13[1]", "(p13[0] ^ p13[2]) & p13[1]"),
    ("held channel 7 output skipped", T, "if (rhy && h_act) begin", "if (1'b0) begin"),
    ("half-sine zero level",            OP, "(zl_q ? 12'h859 : s_q)", "(zl_q ? 12'h858 : s_q)"),
    ("quarter sine on bit 9",           OP, "((ws == 2'd3) && idx[8])", "((ws == 2'd3) && idx[9])"),
    ("absolute sine keeps the sign",    OP, "sg  = idx[9] && (ws == 2'd0);", "sg  = idx[9] && (ws != 2'd1) && (ws != 2'd3);"),
    ("OPL2 waveform without WSE", T, "cws  = (osel && wse) ? be0 : 2'd0;", "cws  = osel ? be0 : 2'd0;"),
    ("YM3526 decoded as YM3812", T, "localparam bit OPL2 = (TYPE == 1);", "localparam bit OPL2 = (TYPE <= 1);", [0]),
    ("key off keeps the state",         EG, "            s = EG_RL;\n            d = 1'b0;", "            s = s;\n            d = 1'b0;"),
    ("sine mirror on bit 9",            OP, "qi  = idx[8] ? ~idx[7:0] : idx[7:0];", "qi  = idx[9] ? ~idx[7:0] : idx[7:0];"),
    ("envelope not clamped",            OP, "env = (es > 12'h3ff) ? 10'h3ff : es[9:0];", "env = es[9:0];"),
    ("sign from the stage-1 register",  OP, "val = sgn_q2 ? -$signed", "val = sgn_q ? -$signed"),
    ("power shift one stage early",     OP, "mag = {1'b1, pq, 2'b00} >> sh_q2;", "mag = {1'b1, pq, 2'b00} >> tot[12:8];"),
    ("roundtrip exponent 7 mask",       FP, "mask = 16'hffc0;", "mask = 16'hff80;"),
    ("roundtrip masks overflow",        FP, "ov = (x < -20'sd32768) || (x > 20'sd32767);", "ov = 1'b0;"),
    # timers / status / IRQ
    ("timer A step 280", T, "n_ca = {ta_p, 8'd0} + {3'd0, ta_p, 5'd0};\n                end", "n_ca = {ta_p, 8'd0} + {3'd0, ta_p, 4'd0};\n                end"),
    ("timer B phase added", T, "tb_pd = tb_p - {9'd0, tclk};", "tb_pd = tb_p + {9'd0, tclk};"),
    ("timer B re-arm with the phase", T, "n_cb = {tb_p, 6'd0} + {3'd0, tb_p, 3'd0};", "n_cb = {tb_pd, 6'd0} + {3'd0, tb_pd, 3'd0};"),
    ("timer A load restarts it", T, "else if (!n_ra) begin", "else begin"),
    ("mask A from bit 5", T, "assign st_a  = fa & ~r04[6];", "assign st_a  = fa & ~r04[5];"),
    ("IRQ reset drops low bits", T, "n_r04 = d_h[7] ? (n_r04 | 8'h80) : d_h;", "n_r04 = d_h;"),
    ("flag A reset from bit 5", T, "                if (d_h[6])\n", "                if (d_h[5])\n"),
    ("status constant bits 0x04", T, "{irq, st_a, st_b, 5'b00110}", "{irq, st_a, st_b, 5'b00100}"),
    ("A0 = 1 reads status", T, "assign dout = a0 ? 8'hff :", "assign dout = 1'b0 ? 8'hff :"),
    ("/IC leaves timer A running", T, "        n_ra  = 1'b0;\n        n_rb  = 1'b0;\n    end", "        n_rb  = 1'b0;\n    end"),
    ("sample count not counted", T, "tclk <= tclk + 4'd1;", "tclk <= tclk;"),
    ("CSM from note select bit", T, "csm_aw = qhead[19] ? 1'b0 : r08[1];", "csm_aw = qhead[19] ? 1'b0 : r08[0];"),
    ("CSM after tick ignored", T, "csm_do <= csm_after && r08[1];", "csm_do <= 1'b0;"),
    ("CSM source not cleared", T, "                if (prep)\n                    csm_pend <= 1'b0;", "                if (1'b0)\n                    csm_pend <= 1'b0;"),
    # bus
    ("write at strobe start", T, "assign ev_wr = stb_q & ~stb;", "assign ev_wr = ~stb_q & stb;"),
    ("sample every 71 ce", T, "assign ev_tk = ce & (cecnt == 7'd71);", "assign ev_tk = ce & (cecnt == 7'd70);"),
    ("/IC keeps register BD", T, "                        rbd <= 8'd0;\n", ""),
    # Y8950 (TYPE 3, 2026-12-13): ADPCM-B decode / output
    ("Y8950 delta / 4", T, "ddel  = dprod[18:3];", "ddel  = dprod[17:2];", [3]),
    ("Y8950 delta without + 1", T, "dodd  = {dnib[2:0], 1'b1};", "dodd  = {dnib[2:0], 1'b0};", [3]),
    ("Y8950 sign from nibble bit 2", T, "(dnib[3] ? -$signed", "(dnib[2] ? -$signed", [3]),
    ("Y8950 accumulator wraps high", T, "dacc = 16'sd32767;", "dacc = dsum[15:0];", [3]),
    ("Y8950 step scale 1.6 = 1.5", T, "3'd5:    ab_scale = 8'd102;", "3'd5:    ab_scale = 8'd96;", [3]),
    ("Y8950 step max 24575", T, "STEP_MAX = 15'd24576;", "STEP_MAX = 15'd24575;", [3]),
    ("Y8950 step min not clamped", T, "dstep = STEP_MIN;", "dstep = dsp6[14:0];", [3]),
    ("Y8950 interpolation at half", T, "$signed({1'b0, pos});", "$signed({1'b0, 16'h8000});", [3]),
    ("Y8950 level >> 10", T, "fq[fw] <= m2[23:11];", "fq[fw] <= m2[22:10];", [3]),
    ("Y8950 ADPCM not mixed", T, "assign acc20 = {{2{acc[17]}}, acc} + {{7{ab_out[12]}}, ab_out};", "assign acc20 = {{2{acc[17]}}, acc};", [3]),
    ("Y8950 idle tick keeps position", T, "        t_pos   = 16'd0;", "        t_pos   = w_pos;", [3]),
    # ADPCM-B sequencing / addresses
    ("Y8950 end without repeat keeps playing", T, "if (!w_rep)\n                        t_iplay = 1'b0;", "if (w_rep)\n                        t_iplay = 1'b0;", [3]),
    ("Y8950 end chops 2 nibbles", T, "t_nib = (t_nib > 3'd3) ? (t_nib - 3'd3) : 3'd0;", "t_nib = (t_nib > 3'd2) ? (t_nib - 3'd2) : 3'd0;", [3]),
    ("Y8950 repeat without re-latch", T, "                            t_cur = latv;", "                            t_cur = t_cur;", [3]),
    ("Y8950 limit wrap ignored", T, "else if (lo && (un == 22'h00ffff))", "else if (1'b0)", [3]),
    ("Y8950 ROM unit 16 bytes", T, "ssh  = sh5 ? {3'd0, w_sta, 5'd0}", "ssh  = sh5 ? {4'd0, w_sta, 4'd0}", [3]),
    ("Y8950 64K bit ignored", T, "sh5  = w_r1[0] | w_r1[1];", "sh5  = w_r1[0];", [3]),
    ("Y8950 latch ignores MEMDATA", T, "latv = w_ext ? ssh : 24'd0;", "latv = ssh;", [3]),
    ("Y8950 first read pads one byte", T, "                if (h_nib < 3'd4) begin\n                    h_buf = ab_app", "                if (1'b0) begin\n                    h_buf = ab_app", [3]),
    ("Y8950 drain ends with nibbles left", T, "            if (h_nib == 3'd0) begin                               // drained", "            if (1'b1) begin                               // drained", [3]),
    ("Y8950 drain-repeat byte position 24", T, "                        h_rsh  = 6'd16;", "                        h_rsh  = 6'd24;", [3]),
    ("Y8950 read byte position off by 4", T, "h_rsh  = {1'b0, 5'd24 - {h_nib, 2'b00}};", "h_rsh  = {1'b0, 5'd20 - {h_nib, 2'b00}};", [3]),
    ("Y8950 end-chop position + 8", T, "t_rsh = {1'b0, t_sh5b} + 6'd12;", "t_rsh = {1'b0, t_sh5b} + 6'd8;", [3]),
    ("Y8950 record writes at the start", T, "h_wa   = h_cin[20:0];", "h_wa   = latv[20:0];", [3]),
    ("Y8950 suppressed write buffer", T, "h_buf = {8'd0, wd, 16'd0};", "h_buf = {16'd0, wd, 8'd0};", [3]),
    ("Y8950 memory byte not to CPU data", T, "        if (rpc)\n            a_cpd = mem_rd;", "        if (1'b0)\n            a_cpd = mem_rd;", [3]),
    # ADPCM-B control / status
    ("Y8950 CPU byte keeps BRDY", T, "                        w_brdy = 1'b0;", "                        w_brdy = w_brdy;", [3]),
    ("Y8950 CPU byte ignores BRDY", T, "if (!w_brdy) begin\n                        t_buf = ab_app", "if (1'b1) begin\n                        t_buf = ab_app", [3]),
    ("Y8950 START keeps the buffer", T, "                        w_buf   = 32'd0;", "                        w_buf   = a_buf;", [3]),
    ("Y8950 reset flag always sets EOS", T, "if (a_iplay)\n                        w_eos = 1'b1;", "if (1'b1)\n                        w_eos = 1'b1;", [3]),
    ("Y8950 EOS cleared by 04 bit 3", T, "8'h04: if (wd[4]) w_eos = 1'b0;", "8'h04: if (wd[3]) w_eos = 1'b0;", [3]),
    ("Y8950 /IC keeps start address", T, "a_r1 = 2'd0; a_sta = 16'd0;", "a_r1 = 2'd0; a_sta = a_sta;", [3]),
    ("Y8950 status EOS not masked", T, "(IRQ_DS ? ab_feos : ab_eos) & ~r04[4];", "(IRQ_DS ? ab_feos : ab_eos);", [3]),
    ("Y8950 BRDY mask from bit 4", T, "(IRQ_DS ? ab_fbrdy : ab_brdy) & ~r04[3];", "(IRQ_DS ? ab_fbrdy : ab_brdy) & ~r04[4];", [3]),
    # Y8950 IRQ SOURCES (owner 2026-12-13: datasheet, OPL-style flags)
    ("Y8950 IRQ ignores the ADPCM flags", T, "assign irq    = st_a | st_b | (IRQ_DS & (s_eos | s_brdy));", "assign irq    = st_a | st_b;", [3]),
    ("Y8950 IRQ RST keeps the EOS flag", T, "if (wd[7] || wd[4])", "if (wd[4])", [3]),
    ("Y8950 mask write keeps the BUF RDY flag", T, "if (wd[7] || wd[3])", "if (wd[7])", [3]),
    ("Y8950 masked EOS rise does not set", T, "    else if (!a_eos && x_eos)\n        w_fe = 1'b1;", "    else if (!a_eos && x_eos && !msk_eos)\n        w_fe = 1'b1;", [3]),
    ("Y8950 status read keeps masked EOS", T, "        w_fe = w_fe & ~msk_eos;", "        w_fe = w_fe;", [3]),
    ("Y8950 BUF RDY flag kept when BRDY clears", T, "    if (x_brdy && !n_brdy)\n        n_fb = 1'b0;", "    if (1'b0)\n        n_fb = 1'b0;", [3]),
    ("Y8950 power-on BUF RDY flag 0", T, "fe <= 1'b0; fb <= 1'b1;", "fe <= 1'b0; fb <= 1'b0;", [3]),
    ("Y8950 EOS flag read-cleared by mask bit 3", T, ".msk_eos(n_r04[4])", ".msk_eos(n_r04[3])", [3]),
    ("Y8950 status read keeps masked A", T, "        n_fa = n_fa & ~n_r04[6];", "        n_fa = n_fa;", [3]),
    # bus / ports / read map
    ("Y8950 ADPCM writes reach the FM engine", T, "assign ev_dwf = ev_dw & (~Y8950 | fm_a);", "assign ev_dwf = ev_dw;", [3]),
    ("Y8950 read at strobe start", T, "assign ev_rd  = stbr_q & ~stbr;", "assign ev_rd  = ~stbr_q & stbr;", [3]),
    ("Y8950 read map 09 (MAME)", T, "8'h0f:   rdat = (!exe && !rec && ext) ? rtop : 8'h00;", "8'h09:   rdat = (!exe && !rec && ext) ? rtop : 8'h00;", [3]),
    ("Y8950 1A reads 0xFF", T, "8'h1a:   rdat = 8'h00;", "8'h1a:   rdat = 8'hff;", [3]),
    ("Y8950 I/O out ignores direction", T, "n_iout = wd[3:0] & ddr;", "n_iout = wd[3:0];", [3]),
]

def run(cmd, cwd=None, timeout=None):
    r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=timeout)
    return r.returncode, r.stdout

REFOBJ = [os.path.join(out, "ref", f) for f in ("ymopl.o", "ymfm_opl.o", "ymfm_adpcm.o", "ymfm_pcm.o", "ref_api.o")]
TESTS = [["directed", "1"], ["rand", "60000", "101"], ["rand", "60000", "102", "2"], ["rand", "120000", "103", "12", "4"],
         ["rand", "200000", "104"]]

def build(d, rtls, t):
    obj = os.path.join(d, "obj%d" % t)
    rc, log = run(["nice", "-n", "19", "verilator", "--cc", "--build", "-j", "1", "-O3", "-Wno-fatal", "--public-flat-rw",
                   "--top-module", "tb_top", "-GTYPE=%d" % t, "-Mdir", obj, os.path.join(verify, "tb_top.sv")] + rtls)
    if rc != 0:
        return None, log
    rc, log = run(["nice", "-n", "19", "make", "-C", obj, "-f", "Vtb_top.mk", "verilated.o", "verilated_dpi.o"])
    exe = os.path.join(obj, "Vtb_top")
    rc, log = run(["nice", "-n", "19", "g++", "-std=c++20", "-O2", "-DTB_TYPE=%d" % t, "-I" + verify, "-I" + obj, "-I" + VROOT + "/include",
                   "-I" + VROOT + "/include/vltstd", "-DVM_COVERAGE=0", "-DVM_SC=0", "-DVM_TRACE=0", "-faligned-new", "-Wno-attributes",
                   "-Wno-unused-parameter", "-o", exe, os.path.join(verify, "tb_ym3526.cpp"), os.path.join(obj, "Vtb_top__ALL.a"),
                   os.path.join(obj, "verilated.o"), os.path.join(obj, "verilated_dpi.o")] + REFOBJ + ["-lpthread"])
    if rc != 0:
        return None, log
    return exe, ""

def build_and_test(idx, name, srcs, types):
    d = os.path.join(out, "mut", "m%02d" % idx)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    rtls = []
    for f in FILES:                              # each mutant: its own copy of every file (fmsv included)
        q = os.path.join(d, f)
        open(q, "w").write(srcs[f])
        rtls.append(q)
    env = dict(os.environ, YM_STOP1="1")
    for t in types:
        exe, log = build(d, rtls, t)
        if exe is None:
            return (name, "BUILD FAILED", log[-2000:])
        for tst in TESTS:
            r = subprocess.run(["nice", "-n", "19", exe] + tst, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env, timeout=7200)
            if r.returncode != 0:
                first = next((l for l in r.stdout.splitlines() if l.startswith("MISMATCH") or l.startswith("BENCH")), "exit %d" % r.returncode)
                shutil.rmtree(d, ignore_errors=True)
                return (name, "caught", "T%d %s: %s" % (t, " ".join(tst), first))
    shutil.rmtree(d, ignore_errors=True)
    return (name, "SURVIVED", "")

work = []
bad = 0
for i, m in enumerate(MUTANTS):
    name, f, old, new = m[0], m[1], m[2], m[3]
    types = m[4] if len(m) > 4 else [1]
    n = SRC[f].count(old)
    if n != 1:
        print("mutant %r: pattern occurs %d times in %s" % (name, n, f))
        bad += 1
        continue
    srcs = dict(SRC)
    srcs[f] = SRC[f].replace(old, new)
    work.append((i + 1, name, srcs, types))
if bad:
    sys.exit(2)
if check_only:
    print("run_mutants: %d mutants, every pattern occurs once" % len(work))
    sys.exit(0)
work.insert(0, (0, "control (unmodified)", dict(SRC), [0, 1, 3]))
only = os.environ.get("YM_MUT_ONLY")
if only:
    keep = set(int(x) for x in only.split(","))
    work = [w for w in work if w[0] in keep]

with ThreadPoolExecutor(max_workers=jobs) as ex:
    results = list(ex.map(lambda w: build_and_test(*w), work))

lines = []
ok = True
for (idx, _, _, _), (name, status, info) in zip(work, results):
    if idx == 0:
        good = (status == "SURVIVED")
        lines.append("control: %s" % ("passes (TYPE 0 / 1 / 3)" if good else "FAILS " + status + " " + info))
        ok &= good
    else:
        lines.append("m%02d %-34s %s  %s" % (idx, name, status, info))
        ok &= (status == "caught")
caught = sum(1 for (i, _, _, _), r in zip(work, results) if i and r[1] == "caught")
lines.append("mutants caught: %d / %d" % (caught, sum(1 for w in work if w[0])))
open(os.path.join(out, "mutants_results.txt"), "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
sys.exit(0 if ok else 1)
