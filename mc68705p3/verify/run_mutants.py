#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> [r3] -- single-point RTL bugs; the lockstep bench must catch every one.
# r3: the R3-specific mutants, built with the R3 rig (make build-r3: tb_top -GR3=1'b1, bench -DTB_R3, MAME m68705r3).
# Each mutant = one exact text replacement in rtl/mc68705p3.sv (asserted to match exactly once), built into its own model
# and run through: directed, every opcode x 3000 random-state executions, 2 x 1 M random-program steps.  A mutant is
# CAUGHT when any of those exits non-zero (mismatch or hang).  A control run (no change) must pass the same set.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
R3 = len(sys.argv) > 3 and sys.argv[3] == "r3"
rtl = open(os.path.join(chip, "rtl", "mc68705p3.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 # cycle counts
 ("cyc_bset_6",            "            4'h1:    f_cyc = 4'd7;", "            4'h1:    f_cyc = 4'd6;"),
 ("cyc_jsr_minus1",        "(o[3:0] == 4'hD) ? b + 4'd3 : b;", "(o[3:0] == 4'hD) ? b + 4'd2 : b;"),
 ("cyc_irq_entry_10",      "n_ent = 1'b1;  n_cyc = 4'd11;", "n_ent = 1'b1;  n_cyc = 4'd10;"),
 ("cyc_all_plus1_old_core", "({1'b0, mc_cnt} + 5'd1 >= {1'b0, cyc})", "({1'b0, mc_cnt} >= {1'b0, cyc})"),
 # timer
 ("timer_prescale_not_masked", "assign ps_mask  = ~(7'h7F << tdiv);", "assign ps_mask  = 7'h7F;"),
 ("timer_hit_strict",      "assign t_hit    = (tdr != 8'd0) && (tdr <= ps_dec);", "assign t_hit    = (tdr != 8'd0) && (tdr < ps_dec);"),
 ("timer_tdr0_is_0",       "assign t_hit    = (tdr != 8'd0) && (tdr <= ps_dec);", "assign t_hit    = (tdr <= ps_dec);"),
 ("timer_pin_source_counts", "assign t_cnt    = (tsrc == 2'd3) ? 4'd0 : cyc;", "assign t_cnt    = cyc;"),
 ("timer_disabled_counts", "end else if (tupd && tsrc != 2'd2) begin", "end else if (tupd) begin"),
 ("timer_psc_ignored",     "if (tcr_d[3]) prescale <= 7'd0;", "if (1'b0) prescale <= 7'd0;"),
 ("timer_tir_written_1",   "assign tcr_new  = (tcr & (tcr_d & 8'h80)) | (tcr_d & 8'h77);", "assign tcr_new  = (tcr & 8'h80) | (tcr_d & 8'h77);"),
 ("timer_line_state_ignored", "if (!tcr[6] && !tim_line) begin", "if (!tcr[6]) begin"),
 ("tcr_read_bit3_mor",     "4'h9: io_rd = mor_mode ? (tcr | 8'h08) : (tcr & 8'hF7);", "4'h9: io_rd = tcr & 8'hF7;"),
 # interrupts
 ("irq_level_sensitive",   "else                  irq_pend <= irq_pend | irq_edge;", "else                  irq_pend <= (irq_pend | irq_edge) & irq_s;"),
 ("irq_timer_priority",    "n_vk = irq_eff ? VK_IRQ : VK_TIMER;", "n_vk = tim_pend ? VK_TIMER : VK_IRQ;"),
 ("irq_entry_no_sei",      "n_CC[3] = 1'b1;  ra = {{(AW - 3){1'b1}}, vk, 1'b0};", "ra = {{(AW - 3){1'b1}}, vk, 1'b0};"),
 ("bil_samples_live_line", "default: bc = il_state;", "default: bc = irq_s;"),
 ("bil_sampled_every_part", "if (state == ST_DEC)  il_state <= irq_s;", "if (state == ST_DEC || state == ST_FETCH)  il_state <= irq_s;"),
 ("entry_samples_events",  "n_state = ent ? ST_FETCH : ST_DEC;", "n_state = ST_DEC;"),
 # flags / ALU
 ("adc_half_carry_bit3",   "b_cc[4] = A[4] ^ b_t[4] ^ b_r9[4];", "b_cc[4] = A[3] ^ b_t[3] ^ b_r9[3];"),
 ("sbc_ignores_carry",     "b_r9 = {1'b0, A} - {1'b0, b_t} - {8'd0, CC[0]};", "b_r9 = {1'b0, A} - {1'b0, b_t};"),
 ("neg_carry_inverted",    "u_cc[0] = (u_in != 8'h00); end", "u_cc[0] = (u_in == 8'h00); end"),
 ("ror_shifts_in_zero",    "4'h6: begin u_r = {CC[0], u_in[7:1]};", "4'h6: begin u_r = {1'b0, u_in[7:1]};"),
 ("cmp_carry_lost",        "if (opx[3:0] <= 4'h3 || opx[3:0] == 4'h9", "if (opx[3:0] <= 4'h2 || opx[3:0] == 4'h9"),
 ("brclr_carry_inverted",  "n_CC[0] = md[op[3:1]];", "n_CC[0] = md[op[3:1]] ^ op[0];"),
 ("bclr_is_bset",          "wd = op[0] ? (md & ~bmask) : (md | bmask);", "wd = (md | bmask);"),
 # stack / PC / CC width
 ("pch_pushed_11bit",      "3'd1:    wd = PC[15:8];", "3'd1:    wd = {5'd0, PC[10:8]};"),
 ("rti_cc_5bit",           "3'd0:    n_CC = md;", "3'd0:    n_CC = {3'b000, md[4:0]};"),
 ("rsp_wrong",             "4'hC: n_SP = 5'h1F;", "4'hC: n_SP = 5'h1E;"),
 # ports / registers
 ("ddr_reads_back",        "default: io_rd = 8'hFF;", "default: io_rd = (ra[3:0] == 4'h4) ? pa_ddr_r : 8'hFF;"),
 ("pc_upper_nibble_0",     "4'h2: io_rd = {{(8 - PCW){1'b1}}, (pc_latch", "4'h2: io_rd = {{(8 - PCW){1'b0}}, (pc_latch"),
 ("pa_not_open_drain",     "assign pa_out       = pa_latch | ~pa_ddr_r;", "assign pa_out       = pa_latch & pa_ddr_r;"),
 ("pa_strobe_any_io",      "pa_wr_stb_r <= we && (wa == '0);", "pa_wr_stb_r <= we && (wa[AW-1:1] == '0);"),
 ("mor_captured_at_785",   "AW'(11'h784)))", "AW'(11'h785)))"),
]

# R3 only (run with the R3 rig)
M_R3 = [
 ("r3_portd_reads_ff",     "4'h3: io_rd = R3 ? pd_in : 8'hFF;", "4'h3: io_rd = 8'hFF;"),
 ("r3_misc_not_written",   "4'hA: if (R3) misc_r  <= wd;", "4'hA: ;"),
 ("r3_acr_bit7_clear",     "{5'b11111, acr_mux}", "{5'b01111, acr_mux}"),
 ("r3_arr_wrong_channel",  "an_in[{acr_mux[1:0], 3'b000} +: 8]", "an_in[{~acr_mux[1:0], 3'b000} +: 8]"),
 ("r3_arr_vr_not_ff",      "(R3 && !acr_mux[2]) ?", "(R3) ?"),
 ("r3_hole_not_ff",        "? RS_FF : RS_ROM;", "? RS_ROM : RS_ROM;"),
 ("r3_mor_at_784",         "rom_addr == (R3 ? AW'(12'hF38) : AW'(11'h784))", "rom_addr == (R3 ? AW'(12'h784) : AW'(11'h784))"),
 ("r3_reset_vector_7fe",   "ra = {{(AW - 3){1'b1}}, VK_RESET, 1'b0};", "ra = {{(AW - 4){1'b1}}, 1'b0, VK_RESET, 1'b0};"),
 ("r3_portc_low_nibble",   "4'h2: pc_latch <= wd[PCW-1:0];", "4'h2: pc_latch <= PCW'(wd[3:0]);"),
 ("r3_acr_mux_2bit",       "4'hE: if (R3) acr_mux <= wd[2:0];", "4'hE: if (R3) acr_mux <= {1'b0, wd[1:0]};"),
 ("r3_vector_fetch_11bit", "ra = {hib[AW-9:0], md};", "ra = {1'b0, hib[AW-10:0], md};"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "mc68705p3.sv")
    open(f, "w").write(text)
    r = subprocess.run(["nice", "-n", "19", "make", "-C", verify, "build-r3" if R3 else "build", "RTL=" + f,
                        ("OUTR3=" if R3 else "OUT=") + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("ops", ["ops", "0", "255", "3000", "7"]),
         ("rand-a", ["rand", "1000000", "71"]),
         ("rand-b", ["rand", "1000000", "72"] + ([] if R3 else ["p3"]))]

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if exe is None:
        return name, "BUILD-FAILED", log[-200:]
    for tn, args in TESTS:
        try:
            r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=1800)
        except subprocess.TimeoutExpired:
            return name, "CAUGHT(%s: timeout)" % tn, ""
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l or "FAILED" in l or "hang" in l), ls[0])[:110]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + (M_R3 if R3 else M)
res = []
with cf.ThreadPoolExecutor(max_workers=4) as ex:      # <= 4 heavy jobs on this machine
    for name, st, info in ex.map(run_one, items):
        print("%-28s %-20s %s" % (name, st, info), flush=True)
        res.append((name, st))
ctrl = [s for n, s in res if n == "control_unmodified"][0]
muts = [(n, s) for n, s in res if n != "control_unmodified"]
caught = sum(1 for n, s in muts if s.startswith("CAUGHT"))
print("control (unmodified RTL): %s" % ("PASS (no mismatch)" if ctrl == "SURVIVED" else "FAILED: " + ctrl))
print("mutants caught: %d / %d" % (caught, len(muts)))
sys.exit(0 if caught == len(muts) and ctrl == "SURVIVED" else 1)
