// Copyright (C) 2026 Rodimus
// Quartus 17 timing / size test for x86sv35 (NEC V35): the CPU on 8 KB of M10K (two byte lanes, mirrored), ce = fX =
// clk / 2 (fCLK = fX / 8 after reset, / 2 once PRC is written), every input pin registered, a 256-entry opcode
// decryption table in LUTs on dec_a -> dec_q (secure part, the timing path of an encrypted V35), I/O writes and bus
// activity registered to output pins so nothing is optimised away.

module x86sv_qtop35 (
    input  logic       clk,             // core clock (x86sv_qtop.sdc: 80 MHz)
    input  logic       reset_pin,
    input  logic [7:0] p1_pin,          // NMI, INTP0-2, POLL, READY
    input  logic       sec_pin,
    output logic [7:0] port_out,        // last byte written to any I/O port
    output logic [7:0] bus_sig,         // XOR of every bus address / data byte and the port pins
    output logic [7:0] p_out
);

logic       reset, sec;
logic [7:0] p1;
logic       ce;
always_ff @(posedge clk) begin
    reset <= reset_pin; p1 <= p1_pin; sec <= sec_pin;
    ce <= ~ce;
end

logic [19:0] addr;
logic        ube_n, r_w, mreq_n, mstb_n, iostb_n, refrq_n, d_oe, dec_sec;
logic [15:0] dout, din;
logic  [7:0] p0_o, p0_oe, p1_o, p1_oe, p2_o, p2_oe, dec_a, dec_q;
logic  [1:0] txd;
logic        cts0_o, cts0_oe;

// a stand-in decryption table: a fixed byte permutation (bit swap + xor), as LUTs
function automatic logic [7:0] tbl(input logic [7:0] a);
    tbl = {a[2], a[5], a[0], a[7], a[3], a[6], a[1], a[4]} ^ 8'h5A ^ {a[6:0] & a[7:1], 1'b0};
endfunction
assign dec_q = tbl(dec_a);

x86sv35 cpu (
    .clk(clk), .ce(ce), .reset(reset),
    .addr(addr), .ube_n(ube_n), .r_w(r_w), .mreq_n(mreq_n), .mstb_n(mstb_n), .iostb_n(iostb_n), .refrq_n(refrq_n),
    .dout(dout), .d_oe(d_oe), .din(din),
    .p0_i(8'hFF), .p1_i(p1), .p2_i(8'hFF), .pt_i(8'h00), .p0_o(p0_o), .p0_oe(p0_oe), .p1_o(p1_o), .p1_oe(p1_oe),
    .p2_o(p2_o), .p2_oe(p2_oe), .rxd(2'b11), .cts_i(2'b00), .txd(txd), .cts0_o(cts0_o), .cts0_oe(cts0_oe),
    .sec(sec), .dec_a(dec_a), .dec_q(dec_q), .dec_sec(dec_sec),
    .cpu_ce(), .dbg_pop(), .dbg_qb(), .tstate(), .dbg_ip(), .dbg_flags(), .dbg_r(), .dbg_s()
);

// 8 KB RAM as two 4 KB byte lanes; read data registered from the address of the current clock, written on the strobe
logic [7:0] ram_lo [4096];
logic [7:0] ram_hi [4096];
logic [7:0] rq_lo, rq_hi;
always_ff @(posedge clk) begin
    if (~mstb_n & ~r_w & ~addr[0]) ram_lo[addr[12:1]] <= dout[7:0];
    if (~mstb_n & ~r_w & ~ube_n) ram_hi[addr[12:1]] <= dout[15:8];
    rq_lo <= ram_lo[addr[12:1]];
    rq_hi <= ram_hi[addr[12:1]];
end
assign din = ~iostb_n ? {addr[7:0], addr[7:0]} : {rq_hi, rq_lo};

always_ff @(posedge clk) begin
    if (~iostb_n & ~r_w) port_out <= dout[7:0] ^ dout[15:8];
    bus_sig <= bus_sig ^ addr[19:12] ^ addr[11:4] ^ dout[7:0] ^ dout[15:8] ^ {ube_n, r_w, mreq_n, refrq_n, d_oe, dec_sec, txd} ^
               p0_o ^ p0_oe ^ p2_o ^ p2_oe ^ {cts0_o, cts0_oe, 6'd0};
    p_out <= p1_o ^ p1_oe;
end

endmodule
