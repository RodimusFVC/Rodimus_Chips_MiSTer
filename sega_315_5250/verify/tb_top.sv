// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        rd,
    input  logic        wr,
    input  logic  [3:0] a,
    input  logic  [1:0] be,
    input  logic [15:0] din,
    output logic [15:0] dout,
    input  logic        exck,
    output logic        irq,
    input  logic        zrd,
    output logic  [7:0] zq,
    output logic        zint
);

sega_315_5250 dut (.*);

endmodule
