// tb_top.sv — thin wrapper so the C++ bench drives the chip's ports directly.
module tb_top
#(
    parameter STAGES = 1
)
(
    input             clk,
    input       [1:0] chip,
    input             op,
    input      [22:0] a,
    input      [15:0] din,
    input       [7:0] key_d,
    output     [12:0] key_a,
    output     [15:0] dout
);

    fd1089 #(.STAGES(STAGES)) u_dut
    (
        .clk   (clk),
        .chip  (chip),
        .op    (op),
        .a     (a),
        .din   (din),
        .key_d (key_d),
        .key_a (key_a),
        .dout  (dout)
    );

endmodule
