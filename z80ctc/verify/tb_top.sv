// z80ctc bench top: u_new = rtl/z80ctc.sv, u_old = the 2026-10-31 version (ab/z80ctc_2026-10-31.sv.orig, module
// renamed z80ctc_old by the Makefile). Same inputs; the C++ bench (tb_z80ctc.cpp) compares them with each other
// (ab) or one of them with MAME (mame / mameold).
module tb_top (
    input  logic       clk,
    input  logic       reset_n,
    input  logic       ce,
    input  logic       wr_stb,
    input  logic [1:0] wsel,
    input  logic [7:0] wdata,
    input  logic [1:0] rsel,
    input  logic [3:0] trg,
    input  logic       trg_en,
    input  logic       inta,
    input  logic       reti,
    input  logic       iei,
    output logic [7:0] dout_n, dout_o,
    output logic       int_n_n, int_n_o,
    output logic [7:0] ackv_n, ackv_o,
    output logic [3:0] zc_n, zc_o,
    output logic       ieo_n,
    output logic       ack_oe_n
);
z80ctc u_new (.clk(clk), .reset_n(reset_n), .ce(ce), .wr_stb(wr_stb), .wsel(wsel), .wdata(wdata), .rsel(rsel),
    .dout(dout_n), .trg(trg), .trg_en(trg_en), .inta(inta), .reti(reti), .iei(iei), .ieo(ieo_n), .int_n(int_n_n),
    .ack_vector(ackv_n), .ack_oe(ack_oe_n), .zc_to(zc_n));
z80ctc_old u_old (.clk(clk), .reset_n(reset_n), .ce(ce), .wr_stb(wr_stb), .wsel(wsel), .wdata(wdata), .rsel(rsel),
    .dout(dout_o), .trg(trg), .trg_en(trg_en), .inta(inta), .reti(reti), .int_n(int_n_o), .ack_vector(ackv_o),
    .zc_to(zc_o));
endmodule
