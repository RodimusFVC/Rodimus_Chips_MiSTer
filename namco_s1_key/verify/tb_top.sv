// tb_top: thin wrapper so the C++ bench reaches the chip as tb_top.dut.* (Verilator --public-flat-rw).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic  [1:0] cfg_type,
    input  logic  [7:0] cfg_id,
    input  logic  [3:0] cfg_reg,
    input  logic  [3:0] cfg_rng,
    input  logic  [3:0] cfg_swap4_arg,
    input  logic  [3:0] cfg_swap4,
    input  logic  [3:0] cfg_bottom4,
    input  logic  [3:0] cfg_top4,
    input  logic        rd,
    input  logic        wr,
    input  logic [12:0] a,
    input  logic  [7:0] din,
    output logic  [7:0] dout,
    output logic        busy
);

namco_s1_key dut (.*);

endmodule
