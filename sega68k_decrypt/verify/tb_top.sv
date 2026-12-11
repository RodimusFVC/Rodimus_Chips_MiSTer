// tb_top.sv - the wrapper next to the chips instanced directly, every port on the C++ bench.
//   dut   : sega68k_decrypt (one key port)
//   r94   : fd1094, driven with the same accesses and events as the dut, its own key port
//   r89a/b: fd1089 x 2, ping-pong (a on even clocks, b on odd): each gets its access per the FD1089 contract
//           (a / op in the access clock, din / chip / key byte in the next, op held), its own key port
module tb_top
#(
    parameter EXTRA_STAGE = 0
)
(
    input         clk,

    input   [1:0] chip,
    input         op,
    input  [22:0] a,
    input  [15:0] din,
    input   [7:0] key_d,
    output [12:0] key_a,
    output [15:0] dout,
    output        ready,
    input         ev_reset,
    input         ev_iack,
    input         ev_rte,
    input         ev_cmp,
    input   [2:0] cmp_reg,
    input  [31:0] cmp_imm,
    output  [7:0] st,
    output        irq,

    input         r94_en,
    input   [7:0] r94_kd,
    output [12:0] r94_ka,
    output [15:0] r94_dout,
    output        r94_ready,
    output  [7:0] r94_st,
    output        r94_irq,

    input   [1:0] r89a_chip,
    input         r89a_op,
    input  [22:0] r89a_a,
    input  [15:0] r89a_din,
    input   [7:0] r89a_kd,
    output [12:0] r89a_ka,
    output [15:0] r89a_dout,

    input   [1:0] r89b_chip,
    input         r89b_op,
    input  [22:0] r89b_a,
    input  [15:0] r89b_din,
    input   [7:0] r89b_kd,
    output [12:0] r89b_ka,
    output [15:0] r89b_dout
);

    sega68k_decrypt #(.EXTRA_STAGE(EXTRA_STAGE)) dut
    (
        .clk(clk), .chip(chip), .op(op), .a(a), .din(din), .key_a(key_a), .key_d(key_d), .dout(dout), .ready(ready),
        .ev_reset(ev_reset), .ev_iack(ev_iack), .ev_rte(ev_rte), .ev_cmp(ev_cmp), .cmp_reg(cmp_reg), .cmp_imm(cmp_imm),
        .fd1094_state(st), .fd1094_irq(irq)
    );

    fd1094 #(.EXTRA_STAGE(EXTRA_STAGE)) r94
    (
        .clk(clk), .ev_reset(ev_reset), .ev_iack(ev_iack), .ev_rte(ev_rte), .ev_cmp(ev_cmp), .cmp_reg(cmp_reg),
        .cmp_imm(cmp_imm), .enable(r94_en), .addr(a), .din(din), .opcode(op), .vector_fetch(1'b1),
        .key_addr(r94_ka), .key_data(r94_kd), .dout(r94_dout), .ready(r94_ready), .state_o(r94_st), .irq_o(r94_irq)
    );

    fd1089 #(.STAGES(1 + EXTRA_STAGE)) r89a
    (
        .clk(clk), .chip(r89a_chip), .op(r89a_op), .a(r89a_a), .din(r89a_din), .key_d(r89a_kd), .key_a(r89a_ka),
        .dout(r89a_dout)
    );

    fd1089 #(.STAGES(1 + EXTRA_STAGE)) r89b
    (
        .clk(clk), .chip(r89b_chip), .op(r89b_op), .a(r89b_a), .din(r89b_din), .key_d(r89b_kd), .key_a(r89b_ka),
        .dout(r89b_dout)
    );

endmodule
