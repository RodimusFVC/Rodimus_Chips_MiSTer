// pic8259sv lockstep bench top: u0 = pic8259sv (MAME pic8259_device), u1 = FORCE_X86 (MAME v5x_icu_device).
// Both get the same IR lines and operations; the C++ bench (tb_pic8259.cpp) drives one model per instance.
module tb_top (
    input  logic       clk,
    input  logic       rst,
    input  logic       sp,
    input  logic [7:0] ir,
    input  logic       wr,
    input  logic       rd,
    input  logic       a0,
    input  logic [7:0] din,
    input  logic       inta,
    output logic [7:0] dout0, dout1,
    output logic [7:0] inta_d0, inta_d1,
    output logic       ack_slave0, ack_slave1,
    output logic [2:0] ack_level0, ack_level1,
    output logic       int0, int1
);
pic8259sv #(.FORCE_X86(1'b0)) u0 (.clk(clk), .rst(rst), .sp(sp), .ir(ir), .wr(wr), .rd(rd), .a0(a0), .din(din),
    .dout(dout0), .inta(inta), .inta_d(inta_d0), .ack_slave(ack_slave0), .ack_level(ack_level0), .int_o(int0));
pic8259sv #(.FORCE_X86(1'b1)) u1 (.clk(clk), .rst(rst), .sp(sp), .ir(ir), .wr(wr), .rd(rd), .a0(a0), .din(din),
    .dout(dout1), .inta(inta), .inta_d(inta_d1), .ack_slave(ack_slave1), .ack_level(ack_level1), .int_o(int1));
endmodule
