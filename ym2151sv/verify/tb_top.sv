// tb_top: one ym2151sv for the lockstep bench (Verilator --public-flat-rw reaches tb_top.u.*).
module tb_top #(
    parameter int QLOG2 = 4
) (
    input  logic               clk,
    input  logic               rst,
    input  logic               ce,
    input  logic               cs_n,
    input  logic               we_n,
    input  logic               rd_n,
    input  logic               a0,
    input  logic         [7:0] din,
    output logic         [7:0] dout,
    output logic               irq_n,
    input  logic               ic_n,
    output logic signed [15:0] left,
    output logic signed [15:0] right,
    output logic               sample_ce,
    output logic               ct1,
    output logic               ct2,
    output logic               ovf
);

ym2151sv #(.QLOG2(QLOG2)) u (
    .clk(clk), .rst(rst), .ce(ce), .cs_n(cs_n), .we_n(we_n), .rd_n(rd_n), .a0(a0), .din(din), .dout(dout),
    .irq_n(irq_n), .ic_n(ic_n), .left(left), .right(right), .sample_ce(sample_ce), .ct1(ct1), .ct2(ct2), .ovf(ovf)
);

endmodule
