// tb_top: flat ports around namco_cus30 for the C++ bench (Verilator).
module tb_top (
    input  logic        clk,
    input  logic        rst,
    input  logic        cen,
    input  logic        stereo,
    input  logic        clk24,
    input  logic        cs,
    input  logic        rnw,
    input  logic  [9:0] addr,
    input  logic  [7:0] din,
    output logic  [7:0] dout,
    output logic        sample,
    output logic [12:0] snd_l,
    output logic [12:0] snd_r
);

chip_pool_pkg::namco_cus30_i_t ci;
chip_pool_pkg::namco_cus30_o_t co;

assign ci.rst    = rst;
assign ci.cen    = cen;
assign ci.stereo = stereo;
assign ci.clk24  = clk24;
assign ci.cs     = cs;
assign ci.rnw    = rnw;
assign ci.addr   = addr;
assign ci.din    = din;

assign dout   = co.dout;
assign sample = co.sample;
assign snd_l  = co.snd_l;
assign snd_r  = co.snd_r;

namco_cus30 dut (.clk(clk), .i(ci), .o(co));

endmodule
