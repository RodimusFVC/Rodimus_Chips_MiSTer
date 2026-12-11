// tb_top: thin wrapper so the C++ bench reaches the core's state as tb_top.dut.* (Verilator --public-flat-rw).
// R3 = 1 (Verilator -GR3=1'b1): the MC68705R3 build (12-bit ROM address, 8-bit port C, port D, A/D inputs).
module tb_top #(
    parameter bit R3  = 1'b0,
    parameter int AW  = R3 ? 12 : 11,
    parameter int PCW = R3 ? 8 : 4
) (
    input  logic          clk,
    input  logic          ce_4m,
    input  logic          reset,
    input  logic          irq_n,
    input  logic [7:0]    pa_in,
    output logic [7:0]    pa_out,
    output logic [7:0]    pa_latch_out,
    output logic          pa_wr_stb,
    input  logic [7:0]    pb_in,
    output logic [7:0]    pb_out,
    output logic [7:0]    pb_ddr,
    input  logic [PCW-1:0] pc_in,
    output logic [PCW-1:0] pc_out,
    output logic [PCW-1:0] pc_ddr,
    input  logic          rom_wr,
    input  logic [AW-1:0] rom_addr,
    input  logic [7:0]    rom_data,
    input  logic [7:0]    pd_in,
    input  logic [31:0]   an_in
);

mc68705p3 #(.R3(R3)) dut (.*);

endmodule
