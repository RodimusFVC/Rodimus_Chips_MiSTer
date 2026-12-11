// tb_top.sv -- Verilator top for the m6800sv lockstep bench (checkpoint 1: core only, MC6800 ISA).
module tb_top (
    input  logic        clk,
    input  logic        cen4,
    input  logic        reset_n,
    input  logic        halt_n,
    input  logic        irq_n,
    input  logic        nmi_n,
    input  logic  [7:0] din,
    output logic [15:0] a,
    output logic  [7:0] dout,
    output logic        rw,
    output logic        vma,
    output logic        ba,
    output logic        cyc_end,
    output logic [15:0] dbg_pc,
    output logic [15:0] dbg_x,
    output logic [15:0] dbg_sp,
    output logic  [7:0] dbg_a,
    output logic  [7:0] dbg_b,
    output logic  [7:0] dbg_cc,
    output logic        dbg_ifetch,
    output logic        dbg_int,
    output logic        dbg_fetchcyc
);
    logic e, q;
    m6800sv_core u_cpu (
        .clk(clk), .cen4(cen4), .reset_n(reset_n), .halt_n(halt_n), .mr(1'b1), .irq_n(irq_n), .nmi_n(nmi_n),
        .irq2(1'b0), .irq2_vec(16'hFFF0), .din(din), .a(a), .dout(dout), .rw(rw), .vma(vma), .ba(ba), .e(e), .q(q), .cyc_end(cyc_end),
        .dbg_pc(dbg_pc), .dbg_x(dbg_x), .dbg_sp(dbg_sp), .dbg_a(dbg_a), .dbg_b(dbg_b), .dbg_cc(dbg_cc),
        .dbg_ifetch(dbg_ifetch), .dbg_int(dbg_int), .dbg_fetchcyc(dbg_fetchcyc)
    );
endmodule
