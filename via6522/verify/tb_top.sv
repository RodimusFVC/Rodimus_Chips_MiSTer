// tb_top.sv — bench wrapper only (not part of the chip): N via6522 instances, each with its own pins (tb_via.cpp
// drives instance 0 with ce every clock, instance 1 with a random ce). Exports each instance's internal state as
// one packed DW-bit word (field order = DBG_FIELDS in tb_via.cpp, LSB first) for the per-clock compare.
module tb_top #(
    parameter integer N  = 2,
    parameter integer DW = 320
) (
    input  wire            clk,
    input  wire [N-1:0]    rst,
    input  wire [N-1:0]    ce,
    input  wire [N-1:0]    res,
    input  wire [N-1:0]    cs,
    input  wire [N-1:0]    rw,
    input  wire [N*4-1:0]  rs,
    input  wire [N*8-1:0]  din,
    input  wire [N*8-1:0]  pa_i,
    input  wire [N*8-1:0]  pb_i,
    input  wire [N-1:0]    ca1,
    input  wire [N-1:0]    ca2_i,
    input  wire [N-1:0]    cb1_i,
    input  wire [N-1:0]    cb2_i,
    output wire [N*8-1:0]  dout,
    output wire [N-1:0]    irq_n,
    output wire [N*8-1:0]  pa_o,
    output wire [N*8-1:0]  pa_oe,
    output wire [N*8-1:0]  pb_o,
    output wire [N*8-1:0]  pb_oe,
    output wire [N-1:0]    ca2_o,
    output wire [N-1:0]    ca2_oe,
    output wire [N-1:0]    cb1_o,
    output wire [N-1:0]    cb1_oe,
    output wire [N-1:0]    cb2_o,
    output wire [N-1:0]    cb2_oe,
    output wire [N*DW-1:0] dbg
);
    genvar i;
    generate
        for (i = 0; i < N; i = i + 1) begin : g
            via6522 u (
                .clk(clk), .rst(rst[i]), .ce(ce[i]), .res(res[i]), .cs(cs[i]), .rw(rw[i]), .rs(rs[i*4 +: 4]),
                .din(din[i*8 +: 8]), .dout(dout[i*8 +: 8]), .irq_n(irq_n[i]),
                .pa_i(pa_i[i*8 +: 8]), .pa_o(pa_o[i*8 +: 8]), .pa_oe(pa_oe[i*8 +: 8]),
                .pb_i(pb_i[i*8 +: 8]), .pb_o(pb_o[i*8 +: 8]), .pb_oe(pb_oe[i*8 +: 8]),
                .ca1(ca1[i]), .ca2_i(ca2_i[i]), .ca2_o(ca2_o[i]), .ca2_oe(ca2_oe[i]),
                .cb1_i(cb1_i[i]), .cb1_o(cb1_o[i]), .cb1_oe(cb1_oe[i]),
                .cb2_i(cb2_i[i]), .cb2_o(cb2_o[i]), .cb2_oe(cb2_oe[i])
            );
            // LSB first: c1 t1tmr t2tmr c2f pcnt hi8 lo9 shtmr scnt sdone t2act t1pb7 ca2p sirq sr ifr ier pcr acr
            //            ora orb ddra ddrb lat_a lat_b t1ll t1lh t2ll t2lh in_a in_b in_ca1 in_ca2 in_cb1 in_cb2
            //            out_ca2 out_cb1 out_cb2   (259 bits)
            assign dbg[i*DW +: DW] = {61'd0,
                u.out_cb2, u.out_cb1, u.out_ca2, u.in_cb2, u.in_cb1, u.in_ca2, u.in_ca1,
                u.in_b, u.in_a, u.t2lh, u.t2ll, u.t1lh, u.t1ll, u.lat_b, u.lat_a, u.ddrb, u.ddra, u.orb, u.ora,
                u.acr, u.pcr, u.ier, u.ifr, u.sr,
                u.sirq, u.ca2p, u.t1pb7, u.t2act, u.sdone, u.scnt, u.shtmr, u.lo9, u.hi8, u.pcnt, u.c2f,
                u.t2tmr, u.t1tmr, u.c1};
        end
    endgenerate
endmodule
