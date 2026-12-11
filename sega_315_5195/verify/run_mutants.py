#!/usr/bin/env python3
# run_mutants.py <chip dir> <build dir> -- single-point RTL bugs; the lockstep bench must catch every one.
# Each mutant = one exact text replacement in rtl/sega_315_5195.sv (asserted to match exactly once), built into its own
# model and run through: directed, 2 x 1.5 M random clocks, every size / base, overlaps. CAUGHT = any run exits non-zero. The unmodified control must pass the same runs.
import os, sys, subprocess, concurrent.futures as cf

chip, out = sys.argv[1], sys.argv[2]
rtl = open(os.path.join(chip, "rtl", "sega_315_5195.sv")).read()
verify = os.path.join(chip, "verify")

M = [
 ("priority_1_over_0", "if      (win[0]) sel = 3'd0;\n    else if (win[1]) sel = 3'd1;", "if      (win[1]) sel = 3'd1;\n    else if (win[0]) sel = 3'd0;"),
 ("claim_ignored", "assign win    = hit & claim;", "assign win    = hit;"),
 ("size2_mask_256k", "2'd2:    mask_hi = 8'h07;", "2'd2:    mask_hi = 8'h03;"),
 ("base_bit7_ignored", "hit[n] = ((dec_a[23:16] ^ rbase[8*n +: 8]) & ~mask_hi(rsz[2*n +: 2])) == 8'h00;", "hit[n] = ((dec_a[23:16] ^ rbase[8*n +: 8]) & ~mask_hi(rsz[2*n +: 2]) & 8'h7F) == 8'h00;"),
 ("offset_size1_wrong", "2'd1:    acc_off = {4'd0, dec_a[16:1]};", "2'd1:    acc_off = {5'd0, dec_a[15:1]};"),
 ("size_reg_bits_2_1", "else           rsz[{op_off[3:1], 1'b0} +: 2]     <= op_wd[1:0];", "else           rsz[{op_off[3:1], 1'b0} +: 2]     <= op_wd[2:1];"),
 ("status_any_bit", "5'h02:   op_rd = (r2 == 2'b11) ? 8'h00 : 8'h0F;", "5'h02:   op_rd = (r2 != 2'b00) ? 8'h00 : 8'h0F;"),
 ("mcu_port_reads_obus", "default: op_rd = op_p16 ? obus : 8'hFF;", "default: op_rd = obus;"),
 ("uds_write_hits_registers", "op_unit = cpu_be[0];", "op_unit = 1'b1;"),
 ("irq_7_sets_level", "op_wr && op_off == 5'h04 && op_wd[2:0] != 3'b111", "op_wr && op_off == 5'h04"),
 ("irq_level_not_inverted", "irq_lvl   <= ~op_wd[2:0];", "irq_lvl   <= op_wd[2:0];"),
 ("iack_clears_any_level", "if (iack && irq_q && iack_lvl == irq_lvl)", "if (iack && irq_q)"),
 ("rst_clears_held_irq", "        pbf_q     <= 1'b0;\n        mcu_int_q <= 1'b0;\n    end else begin", "        pbf_q     <= 1'b0;\n        mcu_int_q <= 1'b0;\n        irq_q     <= 1'b0;\n    end else begin"),
 ("latch_read_beats_write", "5'h03: begin to_snd <= op_wd; pbf_q <= 1'b1; end", "5'h03: begin to_snd <= op_wd; pbf_q <= !snd_rd; end"),
 ("reg3_read_keeps_mcu_int", "if (op_rdx && op_off == 5'h03) mcu_int_q <= 1'b0;", "if (1'b0) mcu_int_q <= 1'b0;"),
 ("pwrite_drops_byte", "from_snd  <= snd_din;", "from_snd  <= from_snd;"),
 ("dma_write_uses_read_address", "st     <= S_DMA;\n                        dma_rw <= (op_wd == 8'h02);\n                        dma_a  <= (op_wd == 8'h02) ? {r7, r8, r9} : {ra, rb, rc};",
                                 "st     <= S_DMA;\n                        dma_rw <= (op_wd == 8'h02);\n                        dma_a  <= {r7, r8, r9};"),
 ("dma_reg_read_hi_byte", "r0 <= 8'hFF;", "r0 <= op_rd;"),
 ("dma_writes_high_byte", "op_wd   = r1;", "op_wd   = r0;"),
 ("no_nested_transfer", "if (op_dma) begin\n                        dma_rw", "if (1'b0) begin\n                        dma_rw"),
 ("dma_open_bus_as_mcu", "        op_off  = dma_a[5:1];", "        op_off  = dma_a[5:1];\n        op_p16  = 1'b0;"),
 ("mcu_overtakes_cpu", "end else if (st == S_IDLE && !cpu_req && mcu_req) begin", "end else if (st == S_IDLE && mcu_req) begin"),
 ("pass_ack_early", "assign cpu_ack  = (pass && acc_ack) ||", "assign cpu_ack  = pass ||"),
 ("a24_kept", "5'h07: r7 <= op_wd[6:0];", "5'h07: r7 <= {op_wd[7], op_wd[5:0]};"),
 ("dma_byte_enables_from_cpu", "assign acc_be   = (st == S_DMA) ? 2'b11 : cpu_be;", "assign acc_be   = cpu_be;"),
 ("no_mcu_mode", "assign op_wr  = op_go && op_unit && op_we && !(op_cpu && mcu_mode);", "assign op_wr  = op_go && op_unit && op_we;"),
 ("mcu_mode_never_set", "else if (op_go && !op_cpu && !op_p16 && op_we)  mcu_mode <= 1'b1;", "else if (1'b0)  mcu_mode <= 1'b1;"),
]

def build(name, text):
    d = os.path.join(out, "mut", name)
    os.makedirs(d, exist_ok=True)
    f = os.path.join(d, "sega_315_5195.sv")
    open(f, "w").write(text)
    r = subprocess.run(["make", "-C", verify, "build", "RTL=" + f, "OUT=" + d], capture_output=True, text=True)
    exe = os.path.join(d, "obj", "Vtb_top")
    return exe if os.path.exists(exe) else None, (r.stdout + r.stderr)[-240:].replace("\n", " ")

TESTS = [("directed", ["directed", "7"]),
         ("rand-a", ["rand", "1500000", "71"]),
         ("rand-b", ["rand", "1500000", "72"]),
         ("sizes", ["sizes", "3"]),
         ("overlap", ["overlap", "3"])]

def run_one(item):
    name, old, new = item
    if old is None:
        text = rtl
    else:
        assert rtl.count(old) == 1, "mutant %s: pattern matches %d times" % (name, rtl.count(old))
        text = rtl.replace(old, new)
    exe, log = build(name, text)
    if exe is None:
        return name, "BUILD-FAILED", log
    for tn, args in TESTS:
        r = subprocess.run([exe] + args, capture_output=True, text=True, timeout=900)
        if r.returncode != 0:
            ls = (r.stdout + r.stderr).strip().split("\n")
            first = next((l for l in ls if "MISMATCH" in l), ls[0])[:110]
            return name, "CAUGHT(%s)" % tn, first
    return name, "SURVIVED", ""

items = [("control_unmodified", None, None)] + M
with cf.ThreadPoolExecutor(8) as ex:
    res = list(ex.map(run_one, items))
caught = 0
for name, st, first in res:
    print("%-28s %-20s %s" % (name, st, first))
    if name != "control_unmodified" and st.startswith("CAUGHT"):
        caught += 1
ctrl_ok = res[0][1] == "SURVIVED"
print("mutants caught: %d / %d; control %s" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
open(os.path.join(out, "mutants.txt"), "w").write("\n".join("%-28s %-20s %s" % r for r in res) +
    "\nmutants caught: %d / %d; control %s\n" % (caught, len(M), "passes" if ctrl_ok else "FAILS"))
sys.exit(0 if (caught == len(M) and ctrl_ok) else 1)
