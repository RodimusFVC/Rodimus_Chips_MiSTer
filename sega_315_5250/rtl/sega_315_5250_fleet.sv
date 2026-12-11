// sega_315_5250 on the fleet pool bus types (chip_pool_pkg::sega_315_5250_i_t / _o_t; proposed in
// verify/pool_type_proposal.sv). Fields are assigned one by one (Quartus 17: no whole-struct outputs driven from a
// sub-instance).

module sega_315_5250_fleet (
    input  logic                              clk,
    input  chip_pool_pkg::sega_315_5250_i_t   i,
    output chip_pool_pkg::sega_315_5250_o_t   o
);

logic [15:0] dout;
logic  [7:0] zq;
logic        irq, zint;

sega_315_5250 cmp (
    .clk(clk), .rst(i.rst), .rd(i.rd), .wr(i.wr), .a(i.a), .be(i.be), .din(i.din), .dout(dout),
    .exck(i.exck), .irq(irq), .zrd(i.zrd), .zq(zq), .zint(zint)
);

assign o.dout = dout;
assign o.irq  = irq;
assign o.zq   = zq;
assign o.zint = zint;

endmodule
