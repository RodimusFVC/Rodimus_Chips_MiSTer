// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.u.* (Verilator --public-flat-rw).
module tb_top #(
    parameter int QLOG2 = 4
) (
    input  logic               clk,
    input  logic               rst,
    input  logic               ce,
    input  logic               ic_n,
    input  logic               cs_n,
    input  logic               we_n,
    input  logic               rd_n,
    input  logic               a0,
    input  logic         [7:0] din,
    output logic         [7:0] dout,
    output logic               irq_n,
    input  logic         [7:0] ioa_in,
    input  logic         [7:0] iob_in,
    output logic         [7:0] ioa_out,
    output logic         [7:0] iob_out,
    output logic               ioa_oe,
    output logic               iob_oe,
    output logic               ioa_wr,
    output logic               iob_wr,
    output logic signed [15:0] fm,
    output logic               fm_ce,
    output logic        [13:0] ssg_a,
    output logic        [13:0] ssg_b,
    output logic        [13:0] ssg_c,
    output logic               sample_ce,
    output logic               ovf
);

ym2203sv #(.QLOG2(QLOG2)) u (.*);

endmodule
