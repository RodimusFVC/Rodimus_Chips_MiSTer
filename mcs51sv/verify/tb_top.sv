// tb_top: thin wrapper so the C++ bench reaches the core's state as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        por,
    input  logic        osc_ce,
    output logic [15:0] rom_a,
    input  logic [7:0]  rom_d,
    output logic [15:0] x_a,
    output logic [7:0]  x_do,
    input  logic [7:0]  x_di,
    output logic        x_rd,
    output logic        x_wr,
    input  logic        x_ack,
    input  logic [7:0]  p0_i,
    input  logic [7:0]  p1_i,
    input  logic [7:0]  p2_i,
    input  logic [7:0]  p3_i,
    output logic [7:0]  p0_o,
    output logic [7:0]  p1_o,
    output logic [7:0]  p2_o,
    output logic [7:0]  p3_o,
    output logic [3:0]  p_wr
);

mcs51sv dut (.*);

endmodule
