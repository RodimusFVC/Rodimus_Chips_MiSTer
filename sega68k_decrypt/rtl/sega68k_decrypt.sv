//============================================================================
//
//  sega68k_decrypt.sv - one decrypt stage for Sega's encrypted 68000s: FD1089A / FD1089B / FD1094
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//
//  A wrapper around the chips repo's fd1089 and fd1094 modules (both instanced here, not copied; a core lists
//  fd1089.sv, fd1094.sv, fd1094_mask.sv and this file). One interface for every Sega 68000 board with these chips:
//    chip  : 0 = not encrypted (pass-through), 1 = FD1089A, 2 = FD1089B, 3 = FD1094
//    op    : 1 = program-space access (FC[1:0] == 2'b10)
//    a     : word address = CPU byte address bits [23:1] (relative to the encrypted ROM's start)
//    din   : the encrypted word from the ROM store
//    key_a : byte address into the game's 8 KB key region ("maincpu:key"), combinational
//    key_d : the key byte of the previous clock's key_a (the caller's ROM port, one clock of latency)
//    dout  : the decrypted word, LATENCY clocks after the access, the same for every chip value
//    ready : 1 once the FD1094 has fetched key[0..3] after ev_reset (6 clocks); for every chip value no access may
//            be presented while it is 0 (the key port belongs to that fetch)
//  Events (FD1094 only, passed through; the other chips ignore them): ev_reset = CPU reset and power-up reset (give
//  it once after power-up), ev_iack = interrupt acknowledge cycle, ev_rte = RTE executed, ev_cmp = CMPI.L #imm,Dn
//  executed with cmp_reg / cmp_imm. fd1094_state / fd1094_irq = the FD1094's state() and IRQ mode.
//
//  Timing (EXTRA_STAGE = 0: LATENCY 2; EXTRA_STAGE = 1: LATENCY 3, a register inside each chip's decode):
//    clock n          : chip, op, a, din presented (the access); key_a = f(a, op) or the FD1094 key fetch
//    clock n+1        : key_d = the key byte; op still that of clock n (FD1089 decodes with op in this clock too:
//                       hold op for one clock after the access, as the 68000 holds FC for the whole bus cycle)
//    clock n+LATENCY  : dout
//  FD1094 path: the chip's own timing. FD1089 path: din and chip are registered once so they meet key_d (the
//  FD1089 expects the ROM word in the key byte's clock), STAGES = 1 + EXTRA_STAGE. The output select follows the
//  access's chip value down a LATENCY-deep pipeline, so chip may change on any clock.
//
//============================================================================

module sega68k_decrypt
#(
    parameter EXTRA_STAGE = 0                   // 0: LATENCY 2, 1: LATENCY 3 (shorter paths in both chips)
)
(
    input         clk,
    input   [1:0] chip,                         // 0 none, 1 FD1089A, 2 FD1089B, 3 FD1094
    input         op,                           // program-space access (FC[1:0] == 2'b10)
    input  [22:0] a,                            // CPU byte address [23:1]
    input  [15:0] din,                          // encrypted word from the ROM store
    output [12:0] key_a,                        // key region byte address (combinational)
    input   [7:0] key_d,                        // key byte of the previous clock's key_a
    output [15:0] dout,                         // decrypted word, LATENCY clocks after the access
    output        ready,                        // key[0..3] fetched: accesses may be presented

    input         ev_reset,                     // FD1094 events, one-clock strobes (ev_reset: pulse or level)
    input         ev_iack,
    input         ev_rte,
    input         ev_cmp,
    input   [2:0] cmp_reg,
    input  [31:0] cmp_imm,
    output  [7:0] fd1094_state,
    output        fd1094_irq
);

    localparam LATENCY = 2 + EXTRA_STAGE;

    wire is_94 = chip == 2'd3;

    //------------------------------------------------------------------------
    // FD1094: the access as presented
    //------------------------------------------------------------------------
    wire [12:0] k94_a;
    wire [15:0] d94;

    fd1094 #(.EXTRA_STAGE(EXTRA_STAGE)) u_fd1094
    (
        .clk(clk), .ev_reset(ev_reset), .ev_iack(ev_iack), .ev_rte(ev_rte), .ev_cmp(ev_cmp), .cmp_reg(cmp_reg),
        .cmp_imm(cmp_imm), .enable(is_94), .addr(a), .din(din), .opcode(op), .vector_fetch(1'b1),
        .key_addr(k94_a), .key_data(key_d), .dout(d94), .ready(ready), .state_o(fd1094_state), .irq_o(fd1094_irq)
    );

    //------------------------------------------------------------------------
    // FD1089: key address from the access, ROM word and chip one clock later (with key_d)
    //------------------------------------------------------------------------
    reg  [15:0] din_q  = 16'd0;
    reg   [1:0] chip_q = 2'd0;                  // FD1094 accesses reach the FD1089 as "not encrypted"
    wire [12:0] k89_a;
    wire [15:0] d89;

    always @(posedge clk) begin
        din_q  <= din;
        chip_q <= is_94 ? 2'd0 : chip;
    end

    fd1089 #(.STAGES(1 + EXTRA_STAGE)) u_fd1089
    (
        .clk(clk), .chip(chip_q), .op(op), .a(a), .din(din_q), .key_d(key_d), .key_a(k89_a), .dout(d89)
    );

    //------------------------------------------------------------------------
    // one key port: the FD1094's while it fetches key[0..3] or the access is an FD1094 one, else the FD1089's
    //------------------------------------------------------------------------
    assign key_a = (is_94 || !ready) ? k94_a : k89_a;

    //------------------------------------------------------------------------
    // output select: the access's chip value, LATENCY clocks later
    //------------------------------------------------------------------------
    reg [LATENCY-1:0] sel94 = {LATENCY{1'b0}};

    always @(posedge clk)
        sel94 <= {sel94[LATENCY-2:0], is_94};

    assign dout = sel94[LATENCY-1] ? d94 : d89;

endmodule
