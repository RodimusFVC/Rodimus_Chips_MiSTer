// tb_z80.sv - the fleet Z80 (chips repo t80sv, T80se as the cores use it) next to mc8123, every pin brought out so
// the C++ bench (tb_z80.cpp) plays the board: ROM / key block RAMs or slow ports, RAM, I/O, clock enable.
module tb_z80
#(
    parameter STAGES = 1
)
(
    input             clk,
    input             reset_n,
    input             cen,
    input       [7:0] di,
    output     [15:0] a,
    output      [7:0] dout,
    output            m1_n,
    output            mreq_n,
    output            iorq_n,
    output            rd_n,
    output            wr_n,
    output            rfsh_n,
    input             en,
    input             m1,
    input      [15:0] ca,
    output     [12:0] key_a,
    input       [7:0] key_d,
    input       [7:0] din,
    input             vin,
    output      [7:0] dec,
    output            vout
);

    t80sv_T80se #(.Mode(0), .T2Write(1), .IOWait(1)) u_cpu
    (
        .RESET_n (reset_n),
        .CLK_n   (clk),
        .CLKEN   (cen),
        .WAIT_n  (1'b1),
        .INT_n   (1'b1),
        .NMI_n   (1'b1),
        .BUSRQ_n (1'b1),
        .M1_n    (m1_n),
        .MREQ_n  (mreq_n),
        .IORQ_n  (iorq_n),
        .RD_n    (rd_n),
        .WR_n    (wr_n),
        .RFSH_n  (rfsh_n),
        .HALT_n  (),
        .BUSAK_n (),
        .A       (a),
        .DI      (di),
        .DO      (dout)
    );

    mc8123 #(.STAGES(STAGES)) u_dec
    (
        .clk   (clk),
        .en    (en),
        .m1    (m1),
        .a     (ca),
        .key_a (key_a),
        .key_d (key_d),
        .din   (din),
        .vin   (vin),
        .dout  (dec),
        .vout  (vout)
    );

endmodule
