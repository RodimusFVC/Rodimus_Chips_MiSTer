// sega_315_5248 on the fleet pool bus types (chip_pool_pkg::sega_315_5248_i_t / _o_t; proposed in
// verify/pool_type_proposal.sv). Fields are assigned one by one (Quartus 17: no whole-struct outputs driven from a
// sub-instance).

module sega_315_5248_fleet (
    input  logic                              clk,
    input  chip_pool_pkg::sega_315_5248_i_t   i,
    output chip_pool_pkg::sega_315_5248_o_t   o
);

logic [15:0] dout;

sega_315_5248 mul (
    .clk(clk), .rst(i.rst), .wr(i.wr), .a(i.a), .be(i.be), .din(i.din), .dout(dout)
);

assign o.dout = dout;

endmodule
