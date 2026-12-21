// A/B bench top #2: the committed RTL before DMC_DMA_DOC (verify/rp2a03_cur_ref.sv, renamed rp2a03_cur_ref by run_ab_cur.sh) vs rtl/rp2a03.sv
// with every new parameter at its default.  Same random CPU-side inputs; $4014 writes allowed (ab_tb arg 3).  Module name stays ab_top (shares ab_tb.cpp).
module ab_top (
    input  logic        clk, reset, ce, nmi_n,
    input  logic [15:0] cpu_a,
    input  logic  [7:0] cpu_dout,
    input  logic        cpu_rw,
    input  logic  [7:0] ext_din,
    output logic        diff,
    output logic        fetch_seen,
    output logic        halted_seen
);
    chip_pool_pkg::t65_o_t o;
    chip_pool_pkg::t65_i_t ia, ib;
    assign o.a = cpu_a; assign o.dout = cpu_dout; assign o.rw = cpu_rw;
    logic [15:0] ea, eb, a1a, a1b, a2a, a2b;
    logic ra, rb; logic [7:0] da, db;
    logic busya, wea, busyb, web; logic [7:0] wda, wdb;
    rp2a03_cur_ref u_old (.clk(clk), .reset(reset), .ce(ce), .nmi_n(nmi_n), .t65_i(ia), .t65_o(o),
        .ext_a(ea), .ext_rw(ra), .ext_dout(da), .ext_din(ext_din), .aux_a(a1a), .aux_b(a2a),
        .oam_dma_busy(busya), .oam_dma_we(wea), .oam_dma_d(wda));
    rp2a03 u_new (.clk(clk), .reset(reset), .ce(ce), .nmi_n(nmi_n), .t65_i(ib), .t65_o(o),
        .ext_a(eb), .ext_rw(rb), .ext_dout(db), .ext_din(ext_din), .aux_a(a1b), .aux_b(a2b),
        .oam_dma_busy(busyb), .oam_dma_we(web), .oam_dma_d(wdb));
    assign diff = (ia !== ib) || ea !== eb || ra !== rb || da !== db || a1a !== a1b || a2a !== a2b
                  || busya !== busyb || wea !== web || wda !== wdb;
    assign fetch_seen = eb != cpu_a;
    assign halted_seen = !ib.rdy;
endmodule
