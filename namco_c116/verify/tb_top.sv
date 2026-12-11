// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        wr,
    input  logic [14:0] a,
    input  logic  [7:0] din,
    output logic  [7:0] dout,
    output logic [12:0] cpu_ram_a,
    output logic  [7:0] cpu_ram_d,
    output logic  [2:0] cpu_ram_we,
    input  logic  [7:0] cpu_ram_q_r,
    input  logic  [7:0] cpu_ram_q_g,
    input  logic  [7:0] cpu_ram_q_b,
    input  logic [12:0] pix_a,
    input  logic  [8:0] x,
    input  logic  [8:0] y,
    output logic [12:0] pix_ram_a,
    input  logic  [7:0] pix_q_r,
    input  logic  [7:0] pix_q_g,
    input  logic  [7:0] pix_q_b,
    output logic  [7:0] r,
    output logic  [7:0] g,
    output logic  [7:0] b,
    output logic  [7:0] irq_line
);

namco_c116 dut (.*);

endmodule
