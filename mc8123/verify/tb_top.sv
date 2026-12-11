// tb_top.sv - thin wrapper so the C++ bench drives the chip's ports directly.
module tb_top
#(
    parameter STAGES = 1
)
(
    input             clk,
    input             en,
    input             m1,
    input      [15:0] a,
    output     [12:0] key_a,
    input       [7:0] key_d,
    input       [7:0] din,
    input             vin,
    output      [7:0] dout,
    output            vout
);

    mc8123 #(.STAGES(STAGES)) u_dut
    (
        .clk   (clk),
        .en    (en),
        .m1    (m1),
        .a     (a),
        .key_a (key_a),
        .key_d (key_d),
        .din   (din),
        .vin   (vin),
        .dout  (dout),
        .vout  (vout)
    );

endmodule
