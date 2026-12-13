// Copyright (C) 2026 Rodimus
// Shadow test: the old fleet mb88 (verify/oracle, module mb88_oracle) and mb88sv side by side on the same pins and the same program ROM; the C++ driver
// compares every output, the ROM address and the core registers every clock (verify/shadow/README.md).
// Parameters: +define+P_STALL3 (IRQ_ENTRY_STALL = 3), +define+P_AFTER (IRQ_AFTER_INSN = 1).
module shadow_tb (
    input  logic        clock, ena, reset_n, ram_clr,
    input  logic [15:0] r_in,
    input  logic [3:0]  k_in,
    input  logic        stby_n, tc_n, irq_n, sc_in_n, si_n,
    output logic [31:0] o_old, o_new,          // r_out[15:0], ol, oh, p, {o_wr, sc_out_n, so_n, to_n}
    output logic [10:0] a_old, a_new,          // rom_addr
    output logic [63:0] s_old, s_new,          // core registers
    output logic [511:0] m_old, m_new          // data RAM
);
`ifdef P_STALL3
localparam int STALL = 3;
`else
localparam int STALL = 0;
`endif
`ifdef P_AFTER
localparam int AFTER = 1;
`else
localparam int AFTER = 0;
`endif
logic [7:0] rom [0:2047];
initial $readmemh("rom.hex", rom);

logic [3:0] r0o, r1o, r2o, r3o, olo, oho, po, r0n, r1n, r2n, r3n, oln, ohn, pn;
logic       owo, sco, soo, too, own, scn, son, ton;

mb88_oracle #(.IRQ_ENTRY_STALL(STALL), .IRQ_AFTER_INSN(AFTER)) u_old (
    .clock(clock), .ena(ena), .reset_n(reset_n), .ram_clr(ram_clr),
    .r0_port_in(r_in[3:0]), .r1_port_in(r_in[7:4]), .r2_port_in(r_in[11:8]), .r3_port_in(r_in[15:12]),
    .r0_port_out(r0o), .r1_port_out(r1o), .r2_port_out(r2o), .r3_port_out(r3o), .k_port_in(k_in),
    .ol_port_out(olo), .oh_port_out(oho), .o_wr(owo), .p_port_out(po), .stby_n(stby_n), .tc_n(tc_n), .irq_n(irq_n),
    .sc_in_n(sc_in_n), .si_n(si_n), .sc_out_n(sco), .so_n(soo), .to_n(too), .rom_addr(a_old), .rom_data(rom[a_old])
);
mb88sv #(.IRQ_ENTRY_STALL(STALL), .IRQ_AFTER_INSN(AFTER)) u_new (
    .clock(clock), .ena(ena), .reset_n(reset_n), .ram_clr(ram_clr),
    .r0_port_in(r_in[3:0]), .r1_port_in(r_in[7:4]), .r2_port_in(r_in[11:8]), .r3_port_in(r_in[15:12]),
    .r0_port_out(r0n), .r1_port_out(r1n), .r2_port_out(r2n), .r3_port_out(r3n), .k_port_in(k_in),
    .ol_port_out(oln), .oh_port_out(ohn), .o_wr(own), .p_port_out(pn), .stby_n(stby_n), .tc_n(tc_n), .irq_n(irq_n),
    .sc_in_n(sc_in_n), .si_n(si_n), .sc_out_n(scn), .so_n(son), .to_n(ton), .rom_addr(a_new), .rom_data(rom[a_new])
);
assign o_old = {r3o, r2o, r1o, r0o, oho, olo, po, owo, sco, soo, too};
assign o_new = {r3n, r2n, r1n, r0n, ohn, oln, pn, own, scn, son, ton};
// registers: A X Y PC PA SI st zf cf vf sf if TH TL SB pio pend in_irq
assign s_old = {u_old.core.A, u_old.core.X, u_old.core.Y, u_old.core.PC, u_old.core.PA, u_old.core.SI,
                u_old.core.st, u_old.core.zf, u_old.core.cf, u_old.core.vf, u_old.core.sf, u_old.core.iflag,
                u_old.core.TH, u_old.core.TL, u_old.core.SB, u_old.core.pio, u_old.core.pending_irq, u_old.core.in_irq, 1'b0};
assign s_new = {u_new.core.acc, u_new.core.xr, u_new.core.yr, u_new.core.pc, u_new.core.pa, u_new.core.sp,
                u_new.core.st, u_new.core.zf, u_new.core.cf, u_new.core.vf, u_new.core.sf, u_new.core.ifl,
                u_new.core.th, u_new.core.tl, u_new.core.sb, u_new.core.pio, u_new.core.pend, u_new.core.in_int, 1'b0};
genvar gi;
generate for (gi = 0; gi < 128; gi++) begin : g_m
    assign m_old[gi*4 +: 4] = u_old.core.ram[gi];
    assign m_new[gi*4 +: 4] = u_new.core.u_ra.m[gi];
end endgenerate
endmodule
