// Copyright (C) 2026 Rodimus
// Quartus 17 size / timing test: the old mb88 (revision mb88_qtop_old) or mb88sv (mb88_qtop_new, MB88_NEW). The program
// byte comes from registered pins (no ROM image in the repo, nothing for synthesis to fold), ena = clk / 4, every input
// pin registered, every output and the ROM address folded into a registered signature so nothing is optimised away. Both revisions: IRQ_ENTRY_STALL = 3 (the
// widest configuration in use).
module mb88_qtop (
    input  logic        clk,
    input  logic        reset_pin,
    input  logic        ram_clr_pin,
    input  logic [23:0] pin_in,         // R0-R3, K, IRQ, TC, SI, standby, SC
    input  logic [7:0]  rom_pin,        // program byte
    output logic [7:0]  sig_out
);
logic        reset_n, ram_clr;
logic [7:0]  rom_q;
logic [23:0] pin;
logic [1:0]  div;
logic        ena;
always_ff @(posedge clk) begin
    reset_n <= ~reset_pin; ram_clr <= ram_clr_pin; pin <= pin_in; rom_q <= rom_pin;
    div <= div + 2'd1;
    ena <= div == 2'd3;
end

logic [10:0] rom_addr;
logic [3:0]  r0, r1, r2, r3, ol, oh, p;
logic        o_wr, sc_out_n, so_n, to_n;

`ifdef MB88_NEW
mb88sv #(.IRQ_ENTRY_STALL(3)) u (
`else
mb88_oracle #(.IRQ_ENTRY_STALL(3)) u (
`endif
    .clock(clk), .ena(ena), .reset_n(reset_n), .ram_clr(ram_clr),
    .r0_port_in(pin[3:0]), .r1_port_in(pin[7:4]), .r2_port_in(pin[11:8]), .r3_port_in(pin[15:12]),
    .r0_port_out(r0), .r1_port_out(r1), .r2_port_out(r2), .r3_port_out(r3), .k_port_in(pin[19:16]),
    .ol_port_out(ol), .oh_port_out(oh), .o_wr(o_wr), .p_port_out(p),
    .stby_n(pin[23]), .tc_n(pin[21]), .irq_n(pin[20]), .sc_in_n(pin[23]), .si_n(pin[22]),
    .sc_out_n(sc_out_n), .so_n(so_n), .to_n(to_n), .rom_addr(rom_addr), .rom_data(rom_q)
);

always_ff @(posedge clk)
    sig_out <= sig_out ^ {r1, r0} ^ {r3, r2} ^ {oh, ol} ^ {p, o_wr, sc_out_n, so_n, to_n} ^ rom_addr[10:3] ^ {rom_addr[2:0], 5'd0};
endmodule
