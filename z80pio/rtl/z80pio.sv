//============================================================================
//
//  z80pio.sv — Z80 PIO (Z8420)
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//  Checked against MAME src/devices/machine/z80pio.cpp (license:BSD-3-Clause, copyright-holders: Curt Coder)
//
//  Written from the Z80 PIO technical manual, checked against MAME devices/machine/z80pio.cpp.
//  Register select as MAME: ba_sel = A0 (0 = port A, 1 = port B), cd_sel = A1 (0 = data, 1 = control).
//  Modes 0 (output), 1 (input), 2 (port A bidirectional: the output side and ARDY / ASTB; the input handshake on
//  port B's lines is not modelled) and 3 (bit control).
//
//  RDY (port A only is brought out): an output- or bidirectional-mode data write drops RDY and raises it again; the
//  rising edge of /STB clears it; selecting output mode raises it. A write holds RDY low for RDY_LOW clocks so a
//  consumer sampling on a slower clock enable (Z80 NMI, sampled per T-state) always sees the edge.
//
//  Interrupts (Z80 mode 2, daisy chain), MAME z80pio.cpp behaviour, lockstep-verified against it (verify/):
//   * vector register per port (control word with D0 = 0; not cleared by reset), interrupt control word
//     (x7: enable / AND-OR / high-low / mask follows), enable flip-flop word (x3), mask register.
//   * sources: /ASTB, /BSTB rising edge in mode 0 (while RDY) and mode 1; port A mode 2 (while ARDY), port B
//     strobe while A is in mode 2 (while the internal BRDY); mode 3 logic-equation match, rising edge, evaluated
//     every clock (MAME: on every port input write). IP is set even while IE is low (MAME).
//   * INT = no port under service and some port with IE and IP, gated by IEI. MAME has no nesting inside the PIO:
//     a port under service blocks both ports.
//   * IEO = IEI and no port under service, and low during inta while this PIO requests (it answers that one).
//   * inta (one clock, M1 + IORQ began): if IEI and INT: the first port with IP (A before B; IE not checked, as
//     MAME) goes IP -> under service, ack_vector <= its vector, ack_oe <= 1; otherwise ack_oe <= 0.
//   * reti (one clock, ED 4D fetched): if IEI, the first port under service leaves service.
//   * inta / reti act on the state before the clock; a strobe or match in the same clock lands after them.
//  New pins tied inactive (bstb_n = 1, iei = 1, inta = 0, reti = 0): every original output is unchanged.
//  Not modelled (as before): control register read (reads FF; MAME returns ICW bits), the input-mode latch and the
//  RDY handshake on reads (dout follows the pins), BRDY, port B mode 2 (port B takes the mode word; MAME ignores it).
//
//============================================================================

module z80pio #(
    parameter int RDY_LOW = 48
)(
    input             clk,
    input             reset,

    input             cs,             // one-clock write / read strobe qualifier
    input             wr,             // write strobe (one clock)
    input             ba_sel,
    input             cd_sel,
    input       [7:0] din,
    output reg  [7:0] dout,

    input       [7:0] pa_in,
    input       [7:0] pb_in,
    output      [7:0] pa_out,
    output      [7:0] pb_out,
    output reg        pa_upd,         // one clock: port A output value written (MAME out_pa_cb)
    output reg        pb_upd,         // one clock: port B output value written (MAME out_pb_cb)

    input             astb_n,         // port A strobe from the peripheral
    output            ardy,
    input             bstb_n,         // port B strobe from the peripheral (tie 1 when unused)

    input             iei,            // daisy chain: 1 = no higher-priority device under service (tie 1 = chain top)
    output            ieo,            // daisy chain out, to the next device's iei
    output            int_n,          // /INT (open drain on the chip: AND the chain's int_n)
    input             inta,           // one clock: interrupt acknowledge (M1 + IORQ) began (tie 0 when unused)
    input             reti,           // one clock: RETI (ED 4D) fetched (tie 0 when unused)
    output reg  [7:0] ack_vector,     // vector of the last acknowledge this PIO answered
    output reg        ack_oe          // 1: this PIO answered the last inta; drive ack_vector during that INTA cycle
);

    localparam [1:0] M_OUT = 2'd0, M_IN = 2'd1, M_BIDIR = 2'd2, M_BIT = 2'd3;
    localparam [1:0] NX_ANY = 2'd0, NX_IOR = 2'd1, NX_MASK = 2'd2;

    reg  [1:0] mode [2];
    reg  [1:0] next [2];
    reg  [7:0] outr [2];
    reg  [7:0] ior  [2];
    reg  [1:0][7:0] icw = 16'h0000;   // bits 6:0 survive reset (MAME)
    reg        rdy_a = 1'b0;
    reg  [7:0] rdy_hold = 8'd0;
    reg        astb_d = 1'b1;

    // interrupt state, bit p = port p
    reg  [1:0]      ie_r    = 2'b00;  // interrupt enable flip-flop
    reg  [1:0]      ip_r    = 2'b00;  // interrupt pending
    reg  [1:0]      ius_r   = 2'b00;  // interrupt under service
    reg  [1:0]      match_r = 2'b00;  // mode 3 logic equation (previous value)
    reg  [1:0][7:0] vec     = 16'h0000;
    reg  [1:0][7:0] mask    = 16'hFFFF;
    reg             rdy_b   = 1'b0;   // internal BRDY (MAME m_rdy of port B)
    reg             bstb_d  = 1'b1;

    wire [7:0] po_a = (mode[0] == M_BIT) ? (ior[0] | (outr[0] & ~ior[0])) : outr[0];
    wire [7:0] po_b = (mode[1] == M_BIT) ? (ior[1] | (outr[1] & ~ior[1])) : outr[1];
    assign pa_out = po_a;
    assign pb_out = po_b;
    assign ardy   = rdy_a & (rdy_hold == 8'd0);

    wire p = ba_sel;

    // reads
    always_comb begin
        if (cd_sel) dout = 8'hFF;   // control register reads are not defined on the Z8420
        else case (mode[p])
            M_OUT:   dout = outr[p];
            M_BIDIR: dout = p ? 8'hFF : pa_in;
            M_BIT:   dout = ((p ? pb_in : pa_in) & ior[p]) | (outr[p] & ~ior[p]);
            default: dout = p ? pb_in : pa_in;
        endcase
    end

    // daisy chain
    wire       any_ius   = |ius_r;
    wire       int_state = !any_ius && ((ie_r & ip_r) != 2'b00);
    assign int_n = ~(iei & int_state);
    assign ieo   = iei & ~any_ius & ~(inta & int_state);
    wire       ack_go  = inta & iei & int_state;
    wire       ack_p   = ~ip_r[0];                       // first port with IP
    wire       reti_go = reti & iei & any_ius;
    wire       reti_p  = ~ius_r[0];                      // first port under service
    wire [1:0] ack_set = ack_go  ? (ack_p  ? 2'b10 : 2'b01) : 2'b00;
    wire [1:0] reti_clr = reti_go ? (reti_p ? 2'b10 : 2'b01) : 2'b00;
    wire [1:0] ius_eff = (ius_r & ~reti_clr) | ack_set;  // under service after this clock's inta / reti

    // mode 3 logic equation: input bits from the pins, output bits from the output register, masked
    wire [7:0] bit_a = ((pa_in & ior[0]) | (outr[0] & ~ior[0])) & ~mask[0];
    wire [7:0] bit_b = ((pb_in & ior[1]) | (outr[1] & ~ior[1])) & ~mask[1];
    reg  [1:0] match_now;
    always_comb begin
        case (icw[0][6:5])
            2'd0:    match_now[0] = bit_a != ~mask[0];   // OR, active low
            2'd1:    match_now[0] = bit_a != 8'h00;      // OR, active high
            2'd2:    match_now[0] = bit_a == 8'h00;      // AND, active low
            default: match_now[0] = bit_a == ~mask[0];   // AND, active high
        endcase
        case (icw[1][6:5])
            2'd0:    match_now[1] = bit_b != ~mask[1];
            2'd1:    match_now[1] = bit_b != 8'h00;
            2'd2:    match_now[1] = bit_b == 8'h00;
            default: match_now[1] = bit_b == ~mask[1];
        endcase
    end

    always_ff @(posedge clk) begin
        pa_upd <= 1'b0;
        pb_upd <= 1'b0;
        astb_d <= astb_n;
        bstb_d <= bstb_n;
        if (rdy_hold != 8'd0) rdy_hold <= rdy_hold - 8'd1;

        if (reset) begin
            mode[0] <= M_IN;    mode[1] <= M_IN;
            next[0] <= NX_ANY;  next[1] <= NX_ANY;
            outr[0] <= 8'h00;   outr[1] <= 8'h00;
            ior[0]  <= 8'h00;   ior[1]  <= 8'h00;
            icw[0]  <= icw[0] & 8'h7F;   icw[1] <= icw[1] & 8'h7F;   // MAME: only the enable bit is cleared
            rdy_a   <= 1'b0;    rdy_hold <= 8'd0;
            ie_r    <= 2'b00;   ip_r <= 2'b00;   ius_r <= 2'b00;   match_r <= 2'b00;
            mask    <= 16'hFFFF;
            rdy_b   <= 1'b0;
            ack_oe  <= 1'b0;    ack_vector <= 8'h00;
        end
        else begin
            // acknowledge / RETI: the state before this clock
            if (inta) ack_oe <= ack_go;
            if (ack_go) begin
                ip_r[ack_p]  <= 1'b0;
                ius_r[ack_p] <= 1'b1;
                ack_vector   <= vec[ack_p];
            end
            if (reti_go) ius_r[reti_p] <= 1'b0;

            // /ASTB rising edge: clears RDY in output / bidirectional mode; transfer interrupt
            if (astb_n && !astb_d) begin
                if ((mode[0] == M_OUT || mode[0] == M_BIDIR) && rdy_a) begin
                    rdy_a   <= 1'b0;
                    ip_r[0] <= 1'b1;
                end
                else if (mode[0] == M_IN) ip_r[0] <= 1'b1;
            end

            // /BSTB rising edge
            if (bstb_n && !bstb_d) begin
                if (mode[0] == M_BIDIR || mode[1] == M_OUT) begin
                    if (rdy_b) begin
                        rdy_b   <= 1'b0;
                        ip_r[1] <= 1'b1;
                    end
                end
                else if (mode[1] == M_IN) begin
                    ip_r[1] <= 1'b1;
                    rdy_b   <= 1'b0;
                end
            end

            // mode 3: interrupt on the rising edge of the logic equation, not while the port is under service
            if (mode[0] == M_BIT) begin
                match_r[0] <= match_now[0];
                if (!match_r[0] && match_now[0] && !ius_eff[0]) ip_r[0] <= 1'b1;
            end
            if (mode[1] == M_BIT) begin
                match_r[1] <= match_now[1];
                if (!match_r[1] && match_now[1] && !ius_eff[1]) ip_r[1] <= 1'b1;
            end

            if (cs && wr) begin
                if (!cd_sel) begin
                    outr[p] <= din;
                    if (mode[p] == M_OUT || mode[p] == M_BIT || (!p && mode[0] == M_BIDIR)) begin
                        if (p) pb_upd <= 1'b1; else pa_upd <= 1'b1;
                    end
                    if (!p && (mode[0] == M_OUT || mode[0] == M_BIDIR)) begin
                        rdy_a    <= 1'b1;
                        rdy_hold <= RDY_LOW[7:0];
                    end
                    if (p && mode[1] == M_OUT) rdy_b <= 1'b1;
                end
                else case (next[p])
                    NX_IOR: begin
                        ior[p] <= din; next[p] <= NX_ANY;
                        if (p) pb_upd <= 1'b1; else pa_upd <= 1'b1;
                        ie_r[p] <= icw[p][7];
                    end
                    NX_MASK: begin
                        mask[p] <= din; next[p] <= NX_ANY;
                        ie_r[p] <= icw[p][7];
                    end
                    default:
                        if (!din[0]) vec[p] <= din;      // interrupt vector
                        else case (din[3:0])
                            4'hF: begin
                                mode[p] <= din[7:6];
                                if (din[7:6] == M_OUT) begin
                                    if (p) begin pb_upd <= 1'b1; rdy_b <= 1'b1; end
                                    else begin pa_upd <= 1'b1; rdy_a <= 1'b1; end
                                end
                                if (din[7:6] == M_BIT) begin
                                    next[p]    <= NX_IOR;
                                    ie_r[p]    <= 1'b0;  // until IOR is written
                                    match_r[p] <= 1'b0;
                                    if (!p) rdy_a <= 1'b0;
                                    else if (mode[0] != M_BIDIR) rdy_b <= 1'b0;
                                end
                            end
                            4'h7: begin
                                icw[p] <= din;
                                if (din[4]) begin        // mask follows: disabled, pending cleared until the mask
                                    next[p]    <= NX_MASK;
                                    ie_r[p]    <= 1'b0;
                                    ip_r[p]    <= 1'b0;
                                    match_r[p] <= 1'b0;
                                end
                                else ie_r[p] <= din[7];
                            end
                            4'h3: begin
                                icw[p]  <= {din[7], icw[p][6:0]};
                                ie_r[p] <= din[7];
                            end
                            default: ;
                        endcase
                endcase
            end
        end
    end

    wire unused = &{1'b0, icw[0][4:0], icw[1][4:0]};

endmodule
