// Copyright (C) 2026 Rodimus
// ym2413sv on the fleet master bus types (chip_pool_pkg::ym2413_i_t / ym2413_o_t; proposed in
// verify/pool_type_proposal.sv). QLOG2 as in ym2413sv (bus event queue depth 2 ** QLOG2). Fields are assigned one by
// one (Quartus 17: no whole-struct outputs driven from a sub-instance).

module ym2413sv_fleet #(
    parameter int QLOG2 = 4
) (
    input  logic                       clk,
    input  chip_pool_pkg::ym2413_i_t   i,
    output chip_pool_pkg::ym2413_o_t   o
);

logic signed [15:0] mo, ro;
logic               sample_ce, ovf;

ym2413sv #(.QLOG2(QLOG2)) chip (
    .clk(clk), .rst(i.rst), .ce(i.ce),
    .cs_n(i.cs_n), .we_n(i.we_n), .a0(i.a0), .din(i.din), .ic_n(i.ic_n),
    .inst_wr(i.inst_wr), .inst_a(i.inst_a), .inst_d(i.inst_d),
    .mo(mo), .ro(ro), .sample_ce(sample_ce), .ovf(ovf)
);

assign o.mo        = mo;
assign o.ro        = ro;
assign o.sample_ce = sample_ce;
assign o.ovf       = ovf;

endmodule
