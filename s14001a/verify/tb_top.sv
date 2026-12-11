// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        ce,
    input  logic  [5:0] word,
    input  logic        start,
    output logic [11:0] rom_a,
    input  logic  [7:0] rom_q,
    output logic        busy,
    output logic  [3:0] dout,
    output logic        romen
);

s14001a dut (.*);

endmodule
