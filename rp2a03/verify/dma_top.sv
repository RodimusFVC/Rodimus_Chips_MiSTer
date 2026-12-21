// dma_top: rp2a03 (v2) with the CPU side driven from C++ (a scripted cycle list); DMA directed bench.
module dma_top #(parameter logic PUT = 1'b0, parameter logic DOC = 1'b0) (
    input  logic        clk, reset, ce,
    input  logic [15:0] cpu_a,
    input  logic  [7:0] cpu_dout,
    input  logic        cpu_rw,
    input  logic  [7:0] ext_din,
    output logic        rdy,
    output logic [15:0] ext_a,
    output logic        ext_rw,
    output logic  [7:0] ext_dout,
    output logic        busy, we,
    output logic  [7:0] wd
);
    chip_pool_pkg::t65_o_t o;
    chip_pool_pkg::t65_i_t i;
    assign o.a = cpu_a; assign o.dout = cpu_dout; assign o.rw = cpu_rw;
    logic [15:0] a1, a2;
    rp2a03 #(.PUT_INIT(PUT), .DMC_DMA_DOC(DOC)) u (.clk(clk), .reset(reset), .ce(ce), .nmi_n(1'b1), .t65_i(i), .t65_o(o),
        .ext_a(ext_a), .ext_rw(ext_rw), .ext_dout(ext_dout), .ext_din(ext_din), .aux_a(a1), .aux_b(a2),
        .oam_dma_busy(busy), .oam_dma_we(we), .oam_dma_d(wd));
    assign rdy = i.rdy;
endmodule
