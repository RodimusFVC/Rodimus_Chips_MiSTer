// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top #(
    parameter int CH = 4,
    parameter int W  = 18
) (
    input  logic            clk,
    input  logic            rst,
    input  logic [CH*4-1:0] vol,
    input  logic [CH*W-1:0] snd_in,
    output logic [CH*W-1:0] snd_out
);

ta7630 #(.CH(CH), .W(W)) dut (.*);

endmodule
