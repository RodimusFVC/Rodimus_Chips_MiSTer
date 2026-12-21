// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic       clk,
    input  logic       por,
    input  logic       ce_n,
    input  logic       reset,
    input  logic       cs,
    input  logic       clock,
    input  logic       test,
    input  logic       rom_we,
    input  logic [3:0] rom_a,
    input  logic [7:0] rom_d,
    output logic       data,
    output logic       counter
);

rp5h01 dut (.*);

endmodule
