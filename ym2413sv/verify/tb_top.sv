// tb_top: one ym2413sv for the lockstep bench (Verilator --public-flat-rw reaches tb_top.u.*).
module tb_top #(
    parameter int QLOG2 = 4
) (
    input  logic               clk,
    input  logic               rst,
    input  logic               ce,
    input  logic               cs_n,
    input  logic               we_n,
    input  logic               a0,
    input  logic         [7:0] din,
    input  logic               ic_n,
    input  logic               inst_wr,
    input  logic         [7:0] inst_a,
    input  logic         [7:0] inst_d,
    output logic signed [15:0] mo,
    output logic signed [15:0] ro,
    output logic               sample_ce,
    output logic               ovf
);

ym2413sv #(.QLOG2(QLOG2)) u (
    .clk(clk), .rst(rst), .ce(ce), .cs_n(cs_n), .we_n(we_n), .a0(a0), .din(din), .ic_n(ic_n),
    .inst_wr(inst_wr), .inst_a(inst_a), .inst_d(inst_d), .mo(mo), .ro(ro), .sample_ce(sample_ce), .ovf(ovf)
);

endmodule
