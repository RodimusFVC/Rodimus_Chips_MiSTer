// Copyright (C) 2026 Rodimus
// upd7759sv on the fleet master bus types (chip_pool_pkg::upd7759_i_t / upd7759_o_t; proposed in
// verify/pool_type_proposal.sv). UPD7756 / START_DELAY as in upd7759sv (Sega System 16B: both 0). Fields are assigned
// one by one (Quartus 17: no whole-struct outputs driven from a sub-instance).

module upd7759sv_fleet #(
    parameter int UPD7756     = 0,
    parameter int START_DELAY = 0
) (
    input  logic                        clk,
    input  chip_pool_pkg::upd7759_i_t   i,
    output chip_pool_pkg::upd7759_o_t   o
);

logic               busy_n, drq, rom_req, sample_ce;
logic [16:0]        rom_a;
logic signed [15:0] sample;

upd7759sv #(.UPD7756(UPD7756), .START_DELAY(START_DELAY)) chip (
    .clk(clk), .rst(i.rst), .ce(i.ce),
    .md(i.md), .reset_n(i.reset_n), .start(i.start), .wr(i.wr), .din(i.din),
    .busy_n(busy_n), .drq(drq),
    .rom_req(rom_req), .rom_a(rom_a), .rom_ack(i.rom_ack), .rom_d(i.rom_d),
    .sample(sample), .sample_ce(sample_ce)
);

assign o.busy_n    = busy_n;
assign o.drq       = drq;
assign o.rom_req   = rom_req;
assign o.rom_a     = rom_a;
assign o.sample    = sample;
assign o.sample_ce = sample_ce;

endmodule
