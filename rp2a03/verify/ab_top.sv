// A/B bench top: rp2a03 v1 (renamed rp2a03_v1_old by run_ab.sh) vs v2 with the same random CPU-side inputs.
module ab_top (
    input  logic        clk, reset, ce, nmi_n,
    input  logic [15:0] cpu_a,
    input  logic  [7:0] cpu_dout,
    input  logic        cpu_rw,
    input  logic  [7:0] ext_din,
    output logic        diff,          // any output differs this clk
    output logic        fetch_seen,    // v2 ext_a != cpu_a (DMC fetch active)
    output logic        halted_seen    // v2 rdy low
);
    chip_pool_pkg::t65_o_t o;
    chip_pool_pkg::t65_i_t ia, ib;
    assign o.a = cpu_a; assign o.dout = cpu_dout; assign o.rw = cpu_rw;
    logic [15:0] ea, eb, a1a, a1b, a2a, a2b;
    logic ra, rb; logic [7:0] da, db;
    logic busy, we; logic [7:0] wd;
    rp2a03_v1_old u_old (.clk(clk), .reset(reset), .ce(ce), .nmi_n(nmi_n), .t65_i(ia), .t65_o(o),
        .ext_a(ea), .ext_rw(ra), .ext_dout(da), .ext_din(ext_din), .aux_a(a1a), .aux_b(a2a));
    rp2a03 u_new (.clk(clk), .reset(reset), .ce(ce), .nmi_n(nmi_n), .t65_i(ib), .t65_o(o),
        .ext_a(eb), .ext_rw(rb), .ext_dout(db), .ext_din(ext_din), .aux_a(a1b), .aux_b(a2b),
        .oam_dma_busy(busy), .oam_dma_we(we), .oam_dma_d(wd));
    assign diff = (ia !== ib) || ea !== eb || ra !== rb || da !== db || a1a !== a1b || a2a !== a2b || busy || we;
    assign fetch_seen = eb != cpu_a;
    assign halted_seen = !ib.rdy;
endmodule
