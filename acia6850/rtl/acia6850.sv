//============================================================================
//
//  acia6850.sv — Motorola MC6850 ACIA
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//  Ported from MAME devices/machine/6850acia.cpp (smf, BSD-3-Clause)
//
//  Port mapping: MAME's event interface, one clk = one instant. Within one clk the events are applied in this order:
//  pin levels (cts_n, dcd_n, rxd), bus write, bus read side effects, RxC rising edge, TxC edge.
//    cs/wr/rs/din   write(): rs = 0 control_w, rs = 1 data_w            (wr, rd are one-clock strobes, not together)
//    cs/rd/rs/dout  read():  rs = 0 status_r, rs = 1 data_r. dout is combinational for rs (valid while cs & rd);
//                   the read side effects land on the rd clock.
//    rxc_ce         write_rxc(1): the RxC rising edge (the only RxC edge that does anything), one pulse per edge
//    txc_ce         write_txc(0): the TxC falling edge (the transmitter's active edge), one pulse per edge
//    txc_re         write_txc(1): the TxC rising edge. Optional (tie 0): it only re-evaluates the IRQ line, which
//                   MAME does on every TxC edge; without it a CTS change reaches IRQ at the next falling edge only.
//    cts_n, dcd_n, rxd   write_cts / write_dcd / write_rxd: pin levels, sampled every clk
//    txd, rts_n     MAME's txd / rts handler values (pin levels; rts_n is the RTS pin: high = inactive)
//    irq_n          MAME's m_irq: the IRQ pin, active low; status bit 7 = !irq_n. MAME defers the pin and the status
//                   bit by a scheduler synchronize; here both change with the clk that changed m_irq (see REPORT).
//  The strobes are real clock edges: rxc_ce / txc_re / txc_ce alternate as a pin would (MAME's `m_txc != state` filter
//  is the edge detector; first edge after rst is a rising one).
//  rst = MAME construction + device_start + device_reset (reset state, txd / rts / irq high, rdr / tdr 0).
//  MAME has plain `int` counters that run unbounded when the word format is changed mid-frame; the counters here
//  saturate (7 / 4 bits), which is identical as every compare is against a value <= 64 or <= 9.
//  Datasheet rule (MC6850 data sheet, Motorola 1983, p3-500): "Data Carrier Detect being high also causes RDRF to
//  indicate empty" -> the status read reports RDRF = 0 while the dcd_n pin is high (MAME reports the flag as is).
//
//============================================================================

module acia6850 (
    input        clk,
    input        rst,

    input        cs,
    input        wr,                  // one clock per write cycle
    input        rd,                  // one clock per read cycle (side effects at its end)
    input        rs,                  // 0 control / status, 1 data
    input  [7:0] din,
    output [7:0] dout,

    input        txc_ce,              // TxC falling edge
    input        txc_re,              // TxC rising edge (optional, tie 0)
    input        rxc_ce,              // RxC rising edge

    input        cts_n,
    input        dcd_n,
    input        rxd,
    output       txd,
    output       rts_n,
    output       irq_n
);

localparam [1:0] ST_START = 2'd0, ST_DATA = 2'd1, ST_STOP = 2'd2;
localparam [1:0] DP_NONE = 2'd0, DP_DATA = 2'd1, DP_STATUS = 2'd2;   // m_dcd_irq_pending

// ---- state ----------------------------------------------------------------------------------------------------
reg [7:0] cr;                         // last control byte (MAME keeps it decoded); 8'h03 = master reset
reg [7:0] tdr, rdr;
reg       rdrf, tdre, dcdb, fe, ovrn, pe;       // m_status bits (IRQ bit is !irq, CTS bit is the cts_n pin)
reg       first_mr, ovrn_pend;
reg [1:0] dcd_pend;
reg       rts_q, irq_q, txd_q;

reg [1:0] tx_state;  reg [3:0] tx_bits;  reg [7:0] tx_shift;  reg tx_par;  reg [6:0] tx_cnt;
reg [1:0] rx_state;  reg [3:0] rx_bits;  reg [7:0] rx_shift;  reg rx_par;  reg [6:0] rx_cnt;

assign txd   = txd_q;
assign rts_n = rts_q;
assign irq_n = irq_q;

// ---- decode of the control byte (MAME word_select / counter_divide_select / transmitter_control) ---------------
wire        divon   = (cr[1:0] != 2'b11);                     // m_divide != 0
function [6:0] divide_of(input [1:0] s);                      // m_divide for CR1..0 != 3
    divide_of = (s == 2'd0) ? 7'd1 : (s == 2'd1) ? 7'd16 : 7'd64;
endfunction
function [6:0] half_of(input [1:0] s);                        // m_divide / 2
    half_of = (s == 2'd0) ? 7'd0 : (s == 2'd1) ? 7'd8 : 7'd32;
endfunction
wire cts_hi = cts_n;                   // SR_CTS: the pin level
wire dcd_hi = dcd_n;                   // m_dcd: the pin level

// ---- status / data read (combinational for rs) -----------------------------------------------------------------
wire [7:0] status_rd = { ~irq_q, pe, ovrn, fe, cts_hi, dcdb,
                         tdre & divon & ~cts_hi,                // status_r(): TDRE masked in reset or while CTS is high
                         rdrf & ~dcd_hi };                      // DATASHEET: RDRF reads empty while DCD is high
assign dout = rs ? rdr : status_rd;

// ---- next-state ---------------------------------------------------------------------------------------------------
reg [7:0] n_cr, n_tdr, n_rdr;
reg       n_rdrf, n_tdre, n_dcdb, n_fe, n_ovrn, n_pe, n_first_mr, n_ovrn_pend;
reg [1:0] n_dcd_pend;
reg       n_rts, n_irq, n_txd, upd;
reg [1:0] n_tx_state;  reg [3:0] n_tx_bits;  reg [7:0] n_tx_shift;  reg n_tx_par;  reg [6:0] n_tx_cnt;
reg [1:0] n_rx_state;  reg [3:0] n_rx_bits;  reg [7:0] n_rx_shift;  reg n_rx_par;  reg [6:0] n_rx_cnt;
reg       rts_v, done;
reg [3:0] w_bits, w_stop;                                     // m_bits, m_stopbits
reg       w_par, w_odd;                                       // m_parity != PARITY_NONE, == PARITY_ODD
reg [6:0] dv;

always @* begin
    n_cr = cr; n_tdr = tdr; n_rdr = rdr;
    n_rdrf = rdrf; n_tdre = tdre; n_dcdb = dcdb; n_fe = fe; n_ovrn = ovrn; n_pe = pe;
    n_first_mr = first_mr; n_ovrn_pend = ovrn_pend; n_dcd_pend = dcd_pend;
    n_rts = rts_q; n_txd = txd_q; n_irq = irq_q; upd = 1'b0;
    n_tx_state = tx_state; n_tx_bits = tx_bits; n_tx_shift = tx_shift; n_tx_par = tx_par; n_tx_cnt = tx_cnt;
    n_rx_state = rx_state; n_rx_bits = rx_bits; n_rx_shift = rx_shift; n_rx_par = rx_par; n_rx_cnt = rx_cnt;
    rts_v = 1'b0; done = 1'b0; dv = 7'd1;

    // ---- bus write: control_w / data_w --------------------------------------------------------------------------
    if (cs && wr) begin
        upd = 1'b1;
        if (!rs) begin                                            // control_w
            n_cr  = din;
            rts_v = (din[6:5] == 2'b10);
            if (din[1:0] == 2'b11) begin                          // master reset
                if (n_first_mr) begin rts_v = 1'b1; n_first_mr = 1'b0; end
                n_dcd_pend = DP_NONE; n_ovrn_pend = 1'b0;
                n_rx_state = ST_START; n_rx_cnt = 7'd0;
                n_tx_state = ST_START; n_txd = 1'b1;
                n_tdre = 1'b1;                                    // m_status &= SR_CTS | SR_TDRE
                n_rdrf = 1'b0; n_fe = 1'b0; n_ovrn = 1'b0; n_pe = 1'b0;
                n_dcdb = dcd_hi;
            end
            n_rts = rts_v;
        end else if (n_cr[1:0] != 2'b11) begin                    // data_w (ignored while in reset)
            n_tdr = din; n_tdre = 1'b0;
        end
    end

    // word format as MAME decodes it from the control byte (word_select[CR4..CR2])
    w_bits = n_cr[4] ? 4'd8 : 4'd7;
    w_par  = !n_cr[4] || n_cr[3];                                 // all but 8N2 / 8N1
    w_odd  = w_par && n_cr[2];
    w_stop = (n_cr[4:2] == 3'd0 || n_cr[4:2] == 3'd1 || n_cr[4:2] == 3'd4) ? 4'd2 : 4'd1;

    // ---- bus read side effects: status_r / data_r ---------------------------------------------------------------
    if (cs && rd) begin
        if (!rs) begin
            if (n_dcd_pend == DP_STATUS) n_dcd_pend = DP_DATA;
        end else begin
            upd = 1'b1;
            if (n_ovrn_pend) begin n_ovrn = 1'b1; n_ovrn_pend = 1'b0; end
            else begin n_ovrn = 1'b0; n_rdrf = 1'b0; end
            if (n_dcd_pend == DP_DATA) n_dcd_pend = DP_NONE;
        end
    end

    // ---- RxC rising edge: write_rxc(1) ---------------------------------------------------------------------------
    if (rxc_ce && n_cr[1:0] != 2'b11) begin
        upd = 1'b1;
        dv  = divide_of(n_cr[1:0]);
        if (dcd_hi) begin
            if (!n_dcdb) begin n_dcdb = 1'b1; n_dcd_pend = DP_STATUS; end
            n_rx_state = ST_START; n_rx_cnt = 7'd0;
        end else begin
            if (n_dcd_pend == DP_NONE) n_dcdb = 1'b0;
            if (n_rx_cnt != 7'd127) n_rx_cnt = n_rx_cnt + 7'd1;
            case (n_rx_state)
            ST_START:
                if (!rxd) begin
                    if (n_rx_cnt >= half_of(n_cr[1:0])) begin
                        n_rx_state = ST_DATA; n_rx_cnt = 7'd0; n_rx_shift = 8'd0; n_rx_par = 1'b0; n_rx_bits = 4'd0;
                    end
                end else n_rx_cnt = 7'd0;
            ST_DATA:
                if (n_rx_cnt == dv) begin
                    n_rx_cnt = 7'd0;
                    if (rxd && n_rx_bits < 4'd8) n_rx_shift[n_rx_bits[2:0]] = 1'b1;
                    if (n_rx_bits != 4'd15) n_rx_bits = n_rx_bits + 4'd1;
                    n_rx_par = n_rx_par ^ rxd;
                    done = (!w_par && n_rx_bits == w_bits) ||
                           ( w_par && n_rx_bits == w_bits + 4'd1);
                    if (done) begin
                        if (n_rdrf) n_ovrn_pend = 1'b1;
                        else begin
                            if (w_odd) n_rx_par = !n_rx_par;
                            if (w_par && n_rx_par) n_pe = 1'b1;
                            else n_pe = 1'b0;
                            n_rdr = (w_bits == 4'd7 && w_par) ? {1'b0, n_rx_shift[6:0]} : n_rx_shift;
                            n_rdrf = 1'b1;
                        end
                        n_rx_state = ST_STOP;
                    end
                end
            default:                                              // ST_STOP
                if (n_rx_cnt == dv) begin
                    n_rx_cnt = 7'd0;
                    n_fe = !rxd;
                    n_rx_state = ST_START;
                end
            endcase
        end
    end

    // ---- TxC edge: write_txc(0) acts, write_txc(1) only re-evaluates the IRQ --------------------------------------
    if (txc_ce || txc_re) upd = 1'b1;
    if (txc_ce && n_cr[1:0] != 2'b11) begin
        dv = divide_of(n_cr[1:0]);
        if (n_tx_cnt != 7'd127) n_tx_cnt = n_tx_cnt + 7'd1;
        case (n_tx_state)
        ST_START: begin
            n_tx_cnt = 7'd0;
            if (!n_tdre && !cts_hi) begin
                n_tx_state = ST_DATA; n_tx_shift = n_tdr; n_tx_bits = 4'd0; n_tx_par = 1'b0;
                n_tdre = 1'b1;
                n_txd = 1'b0;
            end else n_txd = ~(n_cr[6:5] == 2'b11);               // !m_brk
        end
        ST_DATA:
            if (n_tx_cnt == dv) begin
                n_tx_cnt = 7'd0;
                if (n_tx_bits < w_bits) begin
                    n_txd = n_tx_shift[n_tx_bits[2:0]];
                    n_tx_bits = n_tx_bits + 4'd1;
                    n_tx_par = n_tx_par ^ n_txd;
                end else if (n_tx_bits == w_bits && w_par) begin
                    n_tx_bits = n_tx_bits + 4'd1;
                    if (w_odd) n_tx_par = !n_tx_par;
                    n_txd = n_tx_par;
                end else begin
                    n_tx_state = ST_STOP; n_tx_bits = 4'd0; n_txd = 1'b1;
                end
            end
        default:                                                  // ST_STOP
            if (n_tx_cnt == dv) begin
                n_tx_cnt = 7'd0;
                if (n_tx_bits != 4'd15) n_tx_bits = n_tx_bits + 4'd1;
                if (n_tx_bits == w_stop) n_tx_state = ST_START;
            end
        endcase
    end

    // ---- update_irq(): after the last event that calls it (the later events never change its inputs) -------------
    if (upd)
        n_irq = !((n_cr[6:5] == 2'b01) && (n_cr[1:0] != 2'b11) && n_tdre && !cts_hi) &&
                !( n_cr[7]             && (n_cr[1:0] != 2'b11) && (n_rdrf || n_dcd_pend != DP_NONE));
end

always @(posedge clk) begin
    if (rst) begin
        cr <= 8'h03; tdr <= 8'd0; rdr <= 8'd0;
        rdrf <= 1'b0; tdre <= 1'b1; dcdb <= 1'b0; fe <= 1'b0; ovrn <= 1'b0; pe <= 1'b0;
        first_mr <= 1'b1; ovrn_pend <= 1'b0; dcd_pend <= DP_NONE;
        rts_q <= 1'b1; irq_q <= 1'b1; txd_q <= 1'b1;
        tx_state <= ST_START; tx_bits <= 4'd0; tx_shift <= 8'd0; tx_par <= 1'b0; tx_cnt <= 7'd0;
        rx_state <= ST_START; rx_bits <= 4'd0; rx_shift <= 8'd0; rx_par <= 1'b0; rx_cnt <= 7'd0;
    end else begin
        cr <= n_cr; tdr <= n_tdr; rdr <= n_rdr;
        rdrf <= n_rdrf; tdre <= n_tdre; dcdb <= n_dcdb; fe <= n_fe; ovrn <= n_ovrn; pe <= n_pe;
        first_mr <= n_first_mr; ovrn_pend <= n_ovrn_pend; dcd_pend <= n_dcd_pend;
        rts_q <= n_rts; irq_q <= n_irq; txd_q <= n_txd;
        tx_state <= n_tx_state; tx_bits <= n_tx_bits; tx_shift <= n_tx_shift; tx_par <= n_tx_par; tx_cnt <= n_tx_cnt;
        rx_state <= n_rx_state; rx_bits <= n_rx_bits; rx_shift <= n_rx_shift; rx_par <= n_rx_par; rx_cnt <= n_rx_cnt;
    end
end

endmodule
