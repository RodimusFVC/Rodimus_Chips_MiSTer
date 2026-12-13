// Copyright (C) 2026 Rodimus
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
    input  logic               a1,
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
    output logic               ra_req,
    output logic        [12:0] ra_addr,
    input  logic               ra_ack,
    input  logic         [7:0] ra_data,
    output logic               mb_req,
    output logic               mb_we,
    output logic        [23:0] mb_addr,
    output logic         [7:0] mb_wdata,
    input  logic               mb_ack,
    input  logic         [7:0] mb_rdata,
    output logic signed [15:0] fm_l,
    output logic signed [15:0] fm_r,
    output logic               fm_ce,
    output logic        [15:0] ssg,
    output logic               sample_ce,
    output logic               ovf
);

ym2608sv #(.QLOG2(QLOG2)) u (.*);

endmodule
