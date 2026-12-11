// tb_top01.sv -- Verilator top for the m6800sv 6801 / 6301 benches: the whole chip (m6800sv, MODEL MC6801 / HD6301V1) with
// its debug taps pulled out of the core by hierarchical reference.
module tb_top01 #(parameter string MODEL = "MC6801") (
    input  logic        clk,
    input  logic        cen4,
    input  logic        reset_n,
    input  logic        irq_n,
    input  logic        nmi_n,
    input  logic  [7:0] d,
    input  logic  [7:0] rom_d,
    input  logic  [7:0] p1_in,
    input  logic  [4:0] p2_in,
    input  logic  [7:0] p3_in,
    input  logic  [7:0] p4_in,
    input  logic        is3_n,
    output logic [15:0] a,
    output logic  [7:0] dout,
    output logic        rw,
    output logic        x_cs,
    output logic [13:0] rom_a,
    output logic  [7:0] p1_out, p1_ddr, p3_out, p3_ddr, p4_out, p4_ddr,
    output logic  [4:0] p2_out, p2_ddr,
    output logic        os3_n,
    output logic  [2:0] mode,
    output logic        cyc_end,
    output logic [15:0] dbg_pc,
    output logic [15:0] dbg_x,
    output logic [15:0] dbg_sp,
    output logic  [7:0] dbg_a,
    output logic  [7:0] dbg_b,
    output logic  [7:0] dbg_cc,
    output logic        dbg_ifetch,
    output logic        dbg_int,
    output logic        dbg_waiting,
    output logic        dbg_fetchcyc,
    output logic        dbg_sleep,      // 6301: SLP sleep or WAI wait
    output logic [15:0] dbg_cnt,
    output logic  [7:0] dbg_tcsr
);
    logic vma, ba, e, q;
    m6800sv #(.MODEL(MODEL)) u_dut (
        .clk(clk), .cen4(cen4), .reset_n(reset_n), .halt_n(1'b1), .mr(1'b1), .re(1'b1), .irq_n(irq_n), .nmi_n(nmi_n),
        .d(d), .a(a), .dout(dout), .rw(rw), .vma(vma), .ba(ba), .e(e), .q(q), .x_cs(x_cs),
        .rom_a(rom_a), .rom_d(rom_d), .p1_in(p1_in), .p2_in(p2_in), .p3_in(p3_in), .p4_in(p4_in), .is3_n(is3_n),
        .p1_out(p1_out), .p1_ddr(p1_ddr), .p2_out(p2_out), .p2_ddr(p2_ddr), .p3_out(p3_out), .p3_ddr(p3_ddr),
        .p4_out(p4_out), .p4_ddr(p4_ddr), .os3_n(os3_n), .mode(mode)
    );
    assign cyc_end    = u_dut.u_core.cyc_end;
    assign dbg_pc     = u_dut.u_core.dbg_pc;
    assign dbg_x      = u_dut.u_core.dbg_x;
    assign dbg_sp     = u_dut.u_core.dbg_sp;
    assign dbg_a      = u_dut.u_core.dbg_a;
    assign dbg_b      = u_dut.u_core.dbg_b;
    assign dbg_cc     = u_dut.u_core.dbg_cc;
    assign dbg_ifetch = u_dut.u_core.dbg_ifetch;
    assign dbg_int    = u_dut.u_core.dbg_int;
    assign dbg_waiting = u_dut.u_core.waiting;
    assign dbg_fetchcyc = u_dut.u_core.dbg_fetchcyc;
    assign dbg_sleep    = u_dut.u_core.dbg_sleep;
    assign dbg_cnt      = u_dut.g_mcu.u_mcu.cnt;
    assign dbg_tcsr     = u_dut.g_mcu.u_mcu.tcsr;
endmodule
