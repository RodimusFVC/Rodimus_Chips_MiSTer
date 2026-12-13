// z80pio bench top.
//   u_new / u_old: rtl/z80pio.sv and the 2026-10-29 version (ab/z80pio_2026-10-29.sv.orig, module renamed z80pio_old
//   by the Makefile) on the same bus (modes ab / mame).
//   Chain A: a_pio (iei 1) -> a_ctc;  chain B (senjyo's order): b_ctc (iei 1) -> b_pio. Both chains share the PIO bus,
//   the CTC bus and inta_c / reti_c; the bench checks one chain per run (modes daisyA / daisyB).
//   The chain glue is what a dispatcher does: INT = AND of int_n, the vector from whichever device has ack_oe
//   (none: FF, the pulled-up bus), and *_both flags two devices driving at once (must never happen).
module tb_top (
    input  logic       clk,
    // PIO bus
    input  logic       reset,
    input  logic       cs,
    input  logic       wr,
    input  logic       ba_sel,
    input  logic       cd_sel,
    input  logic [7:0] din,
    input  logic [7:0] pa_in,
    input  logic [7:0] pb_in,
    input  logic       astb_n,
    input  logic       bstb_n,
    // single-PIO daisy pins
    input  logic       iei,
    input  logic       inta,
    input  logic       reti,
    output logic [7:0] dout_n, dout_o,
    output logic [7:0] pa_out_n, pa_out_o, pb_out_n, pb_out_o,
    output logic       pa_upd_n, pa_upd_o, pb_upd_n, pb_upd_o,
    output logic       ardy_n, ardy_o,
    output logic       ieo_n, int_n_n, ack_oe_n,
    output logic [7:0] ackv_n,
    // CTC bus (chains)
    input  logic       ctc_reset_n,
    input  logic       ce,
    input  logic       wr_stb,
    input  logic [1:0] wsel,
    input  logic [7:0] wdata,
    input  logic [3:0] trg,
    input  logic       trg_en,
    input  logic       inta_c,
    input  logic       reti_c,
    output logic       a_int_n, b_int_n,
    output logic [7:0] a_vec, b_vec,
    output logic       a_both, b_both,
    output logic       a_ieo_pio, a_ieo_ctc, b_ieo_ctc, b_ieo_pio,
    output logic [7:0] a_dout, b_dout
);
    logic [7:0] u0, u1, u2, u3, u4, u5;
    logic [3:0] z0, z1;
    logic       x0, x1, x2, x3, x4, x5;

    z80pio u_new (.clk(clk), .reset(reset), .cs(cs), .wr(wr), .ba_sel(ba_sel), .cd_sel(cd_sel), .din(din),
        .dout(dout_n), .pa_in(pa_in), .pb_in(pb_in), .pa_out(pa_out_n), .pb_out(pb_out_n), .pa_upd(pa_upd_n),
        .pb_upd(pb_upd_n), .astb_n(astb_n), .ardy(ardy_n), .bstb_n(bstb_n), .iei(iei), .ieo(ieo_n), .int_n(int_n_n),
        .inta(inta), .reti(reti), .ack_vector(ackv_n), .ack_oe(ack_oe_n));
    z80pio_old u_old (.clk(clk), .reset(reset), .cs(cs), .wr(wr), .ba_sel(ba_sel), .cd_sel(cd_sel), .din(din),
        .dout(dout_o), .pa_in(pa_in), .pb_in(pb_in), .pa_out(pa_out_o), .pb_out(pb_out_o), .pa_upd(pa_upd_o),
        .pb_upd(pb_upd_o), .astb_n(astb_n), .ardy(ardy_o));

    // ---- chain A: PIO -> CTC
    logic       a_pio_int_n, a_ctc_int_n, a_pio_oe, a_ctc_oe;
    logic [7:0] a_pio_v, a_ctc_v;
    z80pio a_pio (.clk(clk), .reset(reset), .cs(cs), .wr(wr), .ba_sel(ba_sel), .cd_sel(cd_sel), .din(din),
        .dout(a_dout), .pa_in(pa_in), .pb_in(pb_in), .pa_out(u0), .pb_out(u1), .pa_upd(x0), .pb_upd(x1),
        .astb_n(astb_n), .ardy(x2), .bstb_n(bstb_n), .iei(1'b1), .ieo(a_ieo_pio), .int_n(a_pio_int_n),
        .inta(inta_c), .reti(reti_c), .ack_vector(a_pio_v), .ack_oe(a_pio_oe));
    z80ctc a_ctc (.clk(clk), .reset_n(ctc_reset_n), .ce(ce), .wr_stb(wr_stb), .wsel(wsel), .wdata(wdata),
        .rsel(2'd0), .dout(u2), .trg(trg), .trg_en(trg_en), .inta(inta_c), .reti(reti_c), .iei(a_ieo_pio),
        .ieo(a_ieo_ctc), .int_n(a_ctc_int_n), .ack_vector(a_ctc_v), .ack_oe(a_ctc_oe), .zc_to(z0));
    assign a_int_n = a_pio_int_n & a_ctc_int_n;
    assign a_vec   = a_pio_oe ? a_pio_v : a_ctc_oe ? a_ctc_v : 8'hFF;
    assign a_both  = a_pio_oe & a_ctc_oe;

    // ---- chain B: CTC -> PIO (senjyo)
    logic       b_pio_int_n, b_ctc_int_n, b_pio_oe, b_ctc_oe;
    logic [7:0] b_pio_v, b_ctc_v;
    z80ctc b_ctc (.clk(clk), .reset_n(ctc_reset_n), .ce(ce), .wr_stb(wr_stb), .wsel(wsel), .wdata(wdata),
        .rsel(2'd0), .dout(u3), .trg(trg), .trg_en(trg_en), .inta(inta_c), .reti(reti_c), .iei(1'b1),
        .ieo(b_ieo_ctc), .int_n(b_ctc_int_n), .ack_vector(b_ctc_v), .ack_oe(b_ctc_oe), .zc_to(z1));
    z80pio b_pio (.clk(clk), .reset(reset), .cs(cs), .wr(wr), .ba_sel(ba_sel), .cd_sel(cd_sel), .din(din),
        .dout(b_dout), .pa_in(pa_in), .pb_in(pb_in), .pa_out(u4), .pb_out(u5), .pa_upd(x3), .pb_upd(x4),
        .astb_n(astb_n), .ardy(x5), .bstb_n(bstb_n), .iei(b_ieo_ctc), .ieo(b_ieo_pio), .int_n(b_pio_int_n),
        .inta(inta_c), .reti(reti_c), .ack_vector(b_pio_v), .ack_oe(b_pio_oe));
    assign b_int_n = b_pio_int_n & b_ctc_int_n;
    assign b_vec   = b_pio_oe ? b_pio_v : b_ctc_oe ? b_ctc_v : 8'hFF;
    assign b_both  = b_pio_oe & b_ctc_oe;

    wire unused = &{1'b0, u0, u1, u2, u3, u4, u5, z0, z1, x0, x1, x2, x3, x4, x5};
endmodule
