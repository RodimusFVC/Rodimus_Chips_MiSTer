// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic       clk,
    input  logic       rst,
    input  logic       cnt_wr,
    input  logic       data_wr,
    input  logic [7:0] din,
    output logic [7:0] dout
);

mb14241 dut (.*);

endmodule
