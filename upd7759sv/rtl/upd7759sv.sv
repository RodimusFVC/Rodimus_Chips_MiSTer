// Copyright (C) 2026 Rodimus
// upd7759sv: NEC uPD7759 ADPCM speech processor (UPD7756 = 1: the uPD7756), own design.
// Based on MAME src/devices/sound/upd7759.cpp (Juergen Buchmueller, Mike Balfour, Howie Cohen, Olivier Galibert, Aaron Giles, BSD-3-Clause)
//
// Model (README "Timing contract"):
//   * time is counted in chip clocks (one per ce). The chip is a 13-state machine; each state waits a number of chip
//     clocks (cl), then "advances": it latches a byte (ROM in stand-alone mode, the data port in slave mode), updates
//     the ADPCM decoder, raises DRQ, and picks the next state and its wait. A state that raises DRQ is followed by
//     DROP_DRQ for 21 clocks; the rest of its wait (which can be negative) comes after.
//   * slave mode (/MD low): a one-shot timer drives the advances. /MD falling (idle, not in reset) arms it to fire at the
//     next ce; each firing advances once and re-arms with the new wait taken as an unsigned 32-bit count.
//   * stand-alone mode: every 4th ce is an output sample (160 kHz at 640 kHz). Each output sample adds 4 clocks to a
//     clock pool (pos, 12 bits, wraps) and spends the pool on the waits, advancing as often as the pool allows (a
//     negative wait gives clocks back to the pool). The pool also grows by 4 per output sample in slave mode while busy.
//   * per ce: the timer (slave) first, then the output sample (every 4th ce). Pin changes and data writes are applied
//     between ce's as soon as they arrive (all pending ones in one clk, in the order /MD, /RESET, ST, data), so busy_n
//     follows them at once; while the sequencer works on a ce they wait for it.
//   * the sequencer runs at clk speed: up to 12 clk per ce in normal use, plus ROM waits (README).
//   * ROM (stand-alone): req / ack port. The byte the next advance will read is predicted and fetched ahead (8 chip
//     clocks or more before it is needed), so a slow store only stalls the sequencer if it is slower than that. A
//     stall, or a long burst of advances, makes the chip run behind time without losing a ce (cep counts them); it then
//     catches up, and pin events wait until it has.

module upd7759sv #(
    parameter int UPD7756     = 0,          // 1 = uPD7756: no slave mode, no DRQ, 16-bit sample offsets
    parameter int START_DELAY = 0           // extra chip clocks before the first request (0..65535; Sega C2 uses 250)
) (
    input  logic               clk,
    input  logic               rst,         // power-on state, synchronous, active high
    input  logic               ce,          // chip clock enable (640 kHz standard)

    input  logic               md,          // /MD level: 1 = stand-alone, 0 = slave (falling edge starts a slave sample)
    input  logic               reset_n,     // /RESET level (falling edge resets the chip; held low, ST and /MD are ignored)
    input  logic               start,       // ST level: falling edge starts the sample number on the data port (stand-alone)
    input  logic               wr,          // data port write strobe, one clk per write
    input  logic [7:0]         din,

    output logic               busy_n,      // high = idle
    output logic               drq,         // data request (slave mode)

    // ROM (stand-alone): rom_req rises with rom_a stable and stays high until the first clk with rom_ack = 1, in which
    // rom_d is taken; rom_req then drops for at least one clk. rom_ack is ignored while rom_req is low.
    output logic               rom_req,
    output logic [16:0]        rom_a,
    input  logic               rom_ack,
    input  logic [7:0]         rom_d,

    output logic signed [15:0] sample,      // the chip's output sample: 256 = full scale (see README for scaling)
    output logic               sample_ce    // one clk pulse per output sample (every 4th ce), sample holds the new value
);

// ---------------------------------------------------------------------------------------------------------------
// constants
// ---------------------------------------------------------------------------------------------------------------
localparam logic [3:0] ST_IDLE         = 4'd0;
localparam logic [3:0] ST_DROP_DRQ     = 4'd1;
localparam logic [3:0] ST_START        = 4'd2;
localparam logic [3:0] ST_FIRST_REQ    = 4'd3;
localparam logic [3:0] ST_LAST_SAMPLE  = 4'd4;
localparam logic [3:0] ST_DUMMY1       = 4'd5;
localparam logic [3:0] ST_ADDR_MSB     = 4'd6;
localparam logic [3:0] ST_ADDR_LSB     = 4'd7;
localparam logic [3:0] ST_DUMMY2       = 4'd8;
localparam logic [3:0] ST_BLOCK_HEADER = 4'd9;
localparam logic [3:0] ST_NIBBLE_COUNT = 4'd10;
localparam logic [3:0] ST_NIBBLE_MSN   = 4'd11;
localparam logic [3:0] ST_NIBBLE_LSN   = 4'd12;

localparam logic [2:0] S_IDLE  = 3'd0;      // between ce's: pin events, waiting for ce
localparam logic [2:0] S_ADV   = 3'd1;      // one advance (waits here for a ROM byte if needed)
localparam logic [2:0] S_TPOST = 3'd2;      // after a timer advance: DRQ pin, re-arm
localparam logic [2:0] S_B0    = 3'd3;      // output sample: value, pool += 4
localparam logic [2:0] S_B1    = 3'd4;      // output sample: spend the pool

localparam logic [31:0] CL_START32 = 70 + START_DELAY;
localparam logic        V56        = (UPD7756 != 0);

// ---------------------------------------------------------------------------------------------------------------
// state
// ---------------------------------------------------------------------------------------------------------------
// pin views (the last level applied) and pending pin / data events
logic        m_md, m_reset, m_start;
logic        tog_md, tog_rs, tog_st;
logic        dpend;
logic [7:0]  dval;
logic [7:0]  fifo_in;

// chip
logic        drq_i, drq_pin;
logic [3:0]  state, post_state;
logic signed [17:0] cl, post_cl;
logic [8:0]  nib;
logic [3:0]  rc;
logic [7:0]  req, last, hdr, adata;
logic [6:0]  sr;
logic        fvh;
logic [16:0] off, rep_off;
logic [3:0]  ast;
logic signed [15:0] smp;
logic        mode;                          // 1 = stand-alone
logic [11:0] pos;
logic        tm_act;
logic [31:0] tm_cnt;

// sequencer
logic [2:0]  seq;
logic        ret_bat;                       // S_ADV returns to: 0 = S_TPOST (timer), 1 = S_B1 (output sample)
logic [15:0] cep;                           // ce's not yet processed
logic [1:0]  sph;                           // ce count mod 4: output sample when 0
logic        bat;                           // this step has an output sample
logic        old_drq;
logic [3:0]  old_state;

// ROM prefetch
logic [16:0] pf_addr;
logic [7:0]  pf_data;
logic        pf_valid, pf_busy, pf_stale;

// ---------------------------------------------------------------------------------------------------------------
// ADPCM step table
// ---------------------------------------------------------------------------------------------------------------
// step magnitude for (adpcm state, nibble[2:0]); nibble[3] = sign (generated by verify/gen_tables.py)
function automatic logic [7:0] step_mag(input logic [3:0] s, input logic [2:0] n);
    case ({s, n})
        7'd0: step_mag = 8'd0; 7'd1: step_mag = 8'd0; 7'd2: step_mag = 8'd1; 7'd3: step_mag = 8'd2; 7'd4: step_mag = 8'd3; 7'd5: step_mag = 8'd5; 7'd6: step_mag = 8'd7; 7'd7: step_mag = 8'd10;
        7'd8: step_mag = 8'd0; 7'd9: step_mag = 8'd1; 7'd10: step_mag = 8'd2; 7'd11: step_mag = 8'd3; 7'd12: step_mag = 8'd4; 7'd13: step_mag = 8'd6; 7'd14: step_mag = 8'd8; 7'd15: step_mag = 8'd13;
        7'd16: step_mag = 8'd0; 7'd17: step_mag = 8'd1; 7'd18: step_mag = 8'd2; 7'd19: step_mag = 8'd4; 7'd20: step_mag = 8'd5; 7'd21: step_mag = 8'd7; 7'd22: step_mag = 8'd10; 7'd23: step_mag = 8'd15;
        7'd24: step_mag = 8'd0; 7'd25: step_mag = 8'd1; 7'd26: step_mag = 8'd3; 7'd27: step_mag = 8'd4; 7'd28: step_mag = 8'd6; 7'd29: step_mag = 8'd9; 7'd30: step_mag = 8'd13; 7'd31: step_mag = 8'd19;
        7'd32: step_mag = 8'd0; 7'd33: step_mag = 8'd2; 7'd34: step_mag = 8'd3; 7'd35: step_mag = 8'd5; 7'd36: step_mag = 8'd8; 7'd37: step_mag = 8'd11; 7'd38: step_mag = 8'd15; 7'd39: step_mag = 8'd23;
        7'd40: step_mag = 8'd0; 7'd41: step_mag = 8'd2; 7'd42: step_mag = 8'd4; 7'd43: step_mag = 8'd7; 7'd44: step_mag = 8'd10; 7'd45: step_mag = 8'd14; 7'd46: step_mag = 8'd19; 7'd47: step_mag = 8'd29;
        7'd48: step_mag = 8'd0; 7'd49: step_mag = 8'd3; 7'd50: step_mag = 8'd5; 7'd51: step_mag = 8'd8; 7'd52: step_mag = 8'd12; 7'd53: step_mag = 8'd16; 7'd54: step_mag = 8'd22; 7'd55: step_mag = 8'd33;
        7'd56: step_mag = 8'd1; 7'd57: step_mag = 8'd4; 7'd58: step_mag = 8'd7; 7'd59: step_mag = 8'd10; 7'd60: step_mag = 8'd15; 7'd61: step_mag = 8'd20; 7'd62: step_mag = 8'd29; 7'd63: step_mag = 8'd43;
        7'd64: step_mag = 8'd1; 7'd65: step_mag = 8'd4; 7'd66: step_mag = 8'd8; 7'd67: step_mag = 8'd13; 7'd68: step_mag = 8'd18; 7'd69: step_mag = 8'd25; 7'd70: step_mag = 8'd35; 7'd71: step_mag = 8'd53;
        7'd72: step_mag = 8'd1; 7'd73: step_mag = 8'd6; 7'd74: step_mag = 8'd10; 7'd75: step_mag = 8'd16; 7'd76: step_mag = 8'd22; 7'd77: step_mag = 8'd31; 7'd78: step_mag = 8'd43; 7'd79: step_mag = 8'd64;
        7'd80: step_mag = 8'd2; 7'd81: step_mag = 8'd7; 7'd82: step_mag = 8'd12; 7'd83: step_mag = 8'd19; 7'd84: step_mag = 8'd27; 7'd85: step_mag = 8'd37; 7'd86: step_mag = 8'd51; 7'd87: step_mag = 8'd76;
        7'd88: step_mag = 8'd2; 7'd89: step_mag = 8'd9; 7'd90: step_mag = 8'd16; 7'd91: step_mag = 8'd24; 7'd92: step_mag = 8'd34; 7'd93: step_mag = 8'd46; 7'd94: step_mag = 8'd64; 7'd95: step_mag = 8'd96;
        7'd96: step_mag = 8'd3; 7'd97: step_mag = 8'd11; 7'd98: step_mag = 8'd19; 7'd99: step_mag = 8'd29; 7'd100: step_mag = 8'd41; 7'd101: step_mag = 8'd57; 7'd102: step_mag = 8'd79; 7'd103: step_mag = 8'd117;
        7'd104: step_mag = 8'd4; 7'd105: step_mag = 8'd13; 7'd106: step_mag = 8'd24; 7'd107: step_mag = 8'd36; 7'd108: step_mag = 8'd50; 7'd109: step_mag = 8'd69; 7'd110: step_mag = 8'd96; 7'd111: step_mag = 8'd143;
        7'd112: step_mag = 8'd4; 7'd113: step_mag = 8'd16; 7'd114: step_mag = 8'd29; 7'd115: step_mag = 8'd44; 7'd116: step_mag = 8'd62; 7'd117: step_mag = 8'd85; 7'd118: step_mag = 8'd118; 7'd119: step_mag = 8'd175;
        7'd120: step_mag = 8'd6; 7'd121: step_mag = 8'd20; 7'd122: step_mag = 8'd36; 7'd123: step_mag = 8'd54; 7'd124: step_mag = 8'd76; 7'd125: step_mag = 8'd104; 7'd126: step_mag = 8'd144; 7'd127: step_mag = 8'd214;
        default: step_mag = 8'd0;
    endcase
endfunction

// state index change for nibble[2:0]: -1, -1, 0, 0, 1, 2, 2, 3 (6-bit two's complement)
function automatic logic [5:0] state_delta(input logic [2:0] n);
    case (n)
        3'd0, 3'd1: state_delta = 6'h3f;
        3'd2, 3'd3: state_delta = 6'h00;
        3'd4:       state_delta = 6'h01;
        3'd5, 3'd6: state_delta = 6'h02;
        default:    state_delta = 6'h03;
    endcase
endfunction

// ---------------------------------------------------------------------------------------------------------------
// advance: next-state logic of one advance, from the current registers and the latched byte
// ---------------------------------------------------------------------------------------------------------------
logic        rd_need, rd_hit, adv_go;
logic [16:0] need_addr, bh_off;
logic [7:0]  rbyte;
logic [3:0]  adp_nib;
logic        adp_do;
logic [7:0]  adp_mag;
logic [15:0] adp_step;
logic [5:0]  adp_st;
logic [6:0]  hdr_p1;
logic [3:0]  n_state, n_post_state, n_rc, n_ast;
logic signed [17:0] n_cl, n_post_cl;
logic        n_drq, n_fvh;
logic [8:0]  n_nib;
logic [7:0]  n_req, n_last, n_hdr, n_adata;
logic [6:0]  n_sr;
logic [16:0] n_off, n_rep_off;
logic signed [15:0] n_smp;

assign bh_off = (rc != 4'd0) ? rep_off : off;

always_comb begin
    case (state)
        ST_ADDR_MSB:                  need_addr = {8'd0, req, 1'b0} + 17'd5;
        ST_ADDR_LSB:                  need_addr = {8'd0, req, 1'b0} + 17'd6;
        ST_BLOCK_HEADER:              need_addr = bh_off;
        ST_NIBBLE_COUNT, ST_NIBBLE_MSN: need_addr = off;
        default:                      need_addr = 17'd0;
    endcase
end

assign rd_need = mode && ((state == ST_LAST_SAMPLE) || (state == ST_ADDR_MSB) || (state == ST_ADDR_LSB) ||
                          (state == ST_BLOCK_HEADER) || (state == ST_NIBBLE_COUNT) || (state == ST_NIBBLE_MSN));
assign rd_hit  = pf_valid && (pf_addr == need_addr);
assign rbyte   = mode ? pf_data : fifo_in;
assign adv_go  = (seq == S_ADV) && !(rd_need && !rd_hit);

// ADPCM: sample += step(state, nibble), state += delta(nibble) clamped to 0..15
assign adp_mag  = step_mag(ast, adp_nib[2:0]);
assign adp_step = adp_nib[3] ? (16'd0 - {8'd0, adp_mag}) : {8'd0, adp_mag};
assign adp_st   = {2'b00, ast} + state_delta(adp_nib[2:0]);
assign hdr_p1   = {1'b0, rbyte[5:0]} + 7'd1;

always_comb begin
    n_state = state;       n_post_state = post_state;  n_cl = cl;      n_post_cl = post_cl;
    n_drq = drq_i;         n_fvh = fvh;                n_nib = nib;    n_rc = rc;
    n_req = req;           n_last = last;              n_hdr = hdr;    n_adata = adata;
    n_sr = sr;             n_off = off;                n_rep_off = rep_off;
    n_ast = ast;           n_smp = smp;
    adp_nib = 4'd0;        adp_do = 1'b0;

    case (state)
        ST_IDLE: n_cl = 18'sd4;

        ST_DROP_DRQ: begin
            n_drq = 1'b0;
            n_cl = post_cl;
            n_state = post_state;
        end

        ST_START: begin
            n_req = mode ? fifo_in : 8'h10;
            n_cl = $signed(CL_START32[17:0]);
            n_state = ST_FIRST_REQ;
        end

        ST_FIRST_REQ: begin
            n_drq = 1'b1;
            n_cl = 18'sd44;
            n_state = ST_LAST_SAMPLE;
        end

        ST_LAST_SAMPLE: begin
            n_last = rbyte;
            n_drq = 1'b1;
            n_cl = 18'sd28;
            n_state = (req > rbyte) ? ST_IDLE : ST_DUMMY1;
        end

        ST_DUMMY1: begin
            n_drq = 1'b1;
            n_cl = 18'sd32;
            n_state = ST_ADDR_MSB;
        end

        ST_ADDR_MSB: begin
            n_off = V56 ? {1'b0, rbyte, 8'd0} : {rbyte, 9'd0};
            n_drq = 1'b1;
            n_cl = 18'sd44;
            n_state = ST_ADDR_LSB;
        end

        ST_ADDR_LSB: begin
            n_off = off | (V56 ? {9'd0, rbyte} : {8'd0, rbyte, 1'b0});
            n_drq = 1'b1;
            n_cl = 18'sd36;
            n_state = ST_DUMMY2;
        end

        ST_DUMMY2: begin
            n_off = off + 17'd1;
            n_fvh = 1'b0;
            n_drq = 1'b1;
            n_cl = 18'sd36;
            n_state = ST_BLOCK_HEADER;
        end

        ST_BLOCK_HEADER: begin
            if (rc != 4'd0) n_rc = rc - 4'd1;
            n_off = mode ? bh_off + 17'd1 : bh_off;
            n_hdr = rbyte;
            n_drq = 1'b1;
            case (rbyte[7:6])
                2'b00: begin                                    // silence (0x00 after a valid header: end)
                    n_cl = $signed({1'b0, hdr_p1, 10'd0});
                    n_state = ((rbyte == 8'd0) && fvh) ? ST_IDLE : ST_BLOCK_HEADER;
                    n_smp = 16'sd0;
                    n_ast = 4'd0;
                end
                2'b01: begin                                    // 256 nibbles
                    n_sr = hdr_p1;
                    n_nib = 9'd256;
                    n_cl = 18'sd36;
                    n_state = ST_NIBBLE_MSN;
                end
                2'b10: begin                                    // n nibbles (count byte follows)
                    n_sr = hdr_p1;
                    n_cl = 18'sd36;
                    n_state = ST_NIBBLE_COUNT;
                end
                default: begin                                  // repeat the following blocks r + 1 times
                    n_rc = {1'b0, rbyte[2:0]} + 4'd1;
                    n_rep_off = mode ? bh_off + 17'd1 : bh_off;
                    n_cl = 18'sd36;
                    n_state = ST_BLOCK_HEADER;
                end
            endcase
            if (rbyte != 8'd0) n_fvh = 1'b1;
        end

        ST_NIBBLE_COUNT: begin
            n_nib = {1'b0, rbyte} + 9'd1;
            if (mode) n_off = off + 17'd1;
            n_drq = 1'b1;
            n_cl = 18'sd36;
            n_state = ST_NIBBLE_MSN;
        end

        ST_NIBBLE_MSN: begin
            n_adata = rbyte;
            if (mode) n_off = off + 17'd1;
            adp_nib = rbyte[7:4];
            adp_do = 1'b1;
            n_drq = 1'b1;
            n_cl = $signed({9'd0, sr, 2'b00});
            n_nib = nib - 9'd1;
            n_state = (nib == 9'd1) ? ST_BLOCK_HEADER : ST_NIBBLE_LSN;
        end

        ST_NIBBLE_LSN: begin
            adp_nib = adata[3:0];
            adp_do = 1'b1;
            n_cl = $signed({9'd0, sr, 2'b00});
            n_nib = nib - 9'd1;
            n_state = (nib == 9'd1) ? ST_BLOCK_HEADER : ST_NIBBLE_MSN;
        end

        default: ;
    endcase

    if (adp_do) begin
        n_smp = smp + $signed(adp_step);
        n_ast = adp_st[5] ? 4'd0 : adp_st[4] ? 4'd15 : adp_st[3:0];
    end

    if (n_drq) begin
        n_post_state = n_state;
        n_post_cl = n_cl - 18'sd21;
        n_state = ST_DROP_DRQ;
        n_cl = 18'sd21;
    end
end

// ---------------------------------------------------------------------------------------------------------------
// ROM prefetch: fetch the byte the next reading advance will need
// ---------------------------------------------------------------------------------------------------------------
logic [3:0]  pred_s;
logic [16:0] pred_a, want_a;
logic        pred_en, want_en, inval;

assign pred_s = (state == ST_DROP_DRQ) ? post_state : state;

always_comb begin
    pred_en = 1'b1;
    case (pred_s)
        ST_START, ST_FIRST_REQ, ST_LAST_SAMPLE: pred_a = 17'd0;
        ST_DUMMY1, ST_ADDR_MSB:                 pred_a = {8'd0, req, 1'b0} + 17'd5;
        ST_ADDR_LSB:                            pred_a = {8'd0, req, 1'b0} + 17'd6;
        ST_DUMMY2:                              pred_a = (rc != 4'd0) ? rep_off : off + 17'd1;
        ST_BLOCK_HEADER:                        pred_a = bh_off;
        ST_NIBBLE_COUNT, ST_NIBBLE_MSN:         pred_a = off;
        ST_NIBBLE_LSN:                          pred_a = (nib == 9'd1) ? bh_off : off;
        default: begin pred_a = 17'd0; pred_en = 1'b0; end
    endcase
end

assign want_a  = ((seq == S_ADV) && rd_need) ? need_addr : pred_a;
assign want_en = mode && (((seq == S_ADV) && rd_need) || pred_en);

assign rom_req = pf_busy;
assign rom_a   = pf_addr;

// ---------------------------------------------------------------------------------------------------------------
// pin events and the sequencer
// ---------------------------------------------------------------------------------------------------------------
// Pending events are applied together in one clk, in the order /MD, /RESET, ST, data (each pin write flips its view;
// a pin that pulsed while the sequencer was busy gets its second write in the next clk). A ce that is already pending
// goes first, so an event that arrives after a ce is applied after that ce's step.
logic ev_md, ev_rs, ev_st, ev_dw, ev_any, ap_ev, step_go;
logic ap_md, ap_rs, ap_st, ap_dw;
logic md_fall, md_rise, rs_fire, st_accept, reset_1;
logic [3:0] state_1, state_2, state_3;
logic mode_1, mode_2;
logic [15:0] cep_inc;

assign ev_md   = !V56 && (tog_md || (md != m_md));
assign ev_rs   = tog_rs || (reset_n != m_reset);
assign ev_st   = tog_st || (start != m_start);
assign ev_dw   = dpend || wr;
assign ev_any  = ev_md || ev_rs || ev_st || ev_dw;

assign ap_ev   = (seq == S_IDLE) && (cep == 16'd0) && ev_any;
assign step_go = (seq == S_IDLE) && ((cep != 16'd0) || (ce && !ev_any));
assign ap_md   = ap_ev && ev_md;
assign ap_rs   = ap_ev && ev_rs;
assign ap_st   = ap_ev && ev_st;
assign ap_dw   = ap_ev && ev_dw;

// /MD write (idle, not in reset): falling starts a slave sample, rising selects stand-alone
assign md_fall   = ap_md && m_md && (state == ST_IDLE) && m_reset;
assign md_rise   = ap_md && !m_md && (state == ST_IDLE) && m_reset;
assign state_1   = md_fall ? ST_START : state;
assign mode_1    = md_fall ? 1'b0 : md_rise ? 1'b1 : mode;
// /RESET write: falling resets the chip
assign rs_fire   = ap_rs && m_reset;
assign reset_1   = ap_rs ? !m_reset : m_reset;
assign state_2   = rs_fire ? ST_IDLE : state_1;
assign mode_2    = rs_fire ? 1'b1 : mode_1;
// ST write: falling while idle, stand-alone and not in reset starts a sample
assign st_accept = ap_st && m_start && (state_2 == ST_IDLE) && mode_2 && reset_1;
assign state_3   = st_accept ? ST_START : state_2;
assign inval     = rs_fire || st_accept;

assign cep_inc = (ce && (cep != 16'hffff)) ? 16'd1 : 16'd0;

always_ff @(posedge clk) begin
    sample_ce <= 1'b0;

    if (rst) begin
        m_md <= 1'b1; m_reset <= 1'b1; m_start <= 1'b1;
        tog_md <= 1'b0; tog_rs <= 1'b0; tog_st <= 1'b0;
        dpend <= 1'b0; dval <= 8'd0; fifo_in <= 8'd0;
        drq_i <= 1'b0; drq_pin <= 1'b0;
        state <= ST_IDLE; post_state <= ST_IDLE; cl <= 18'sd0; post_cl <= 18'sd0;
        nib <= 9'd0; rc <= 4'd0; req <= 8'd0; last <= 8'd0; hdr <= 8'd0; adata <= 8'd0; sr <= 7'd0; fvh <= 1'b0;
        off <= 17'd0; rep_off <= 17'd0; ast <= 4'd0; smp <= 16'sd0; mode <= 1'b1; pos <= 12'd0;
        tm_act <= 1'b0; tm_cnt <= 32'd0;
        seq <= S_IDLE; ret_bat <= 1'b0; cep <= 16'd0; sph <= 2'd0; bat <= 1'b0; old_drq <= 1'b0; old_state <= ST_IDLE;
        sample <= 16'sd0;
    end else begin
        // pending pin / data events
        tog_md <= ap_md ? (md != !m_md)       : (tog_md || (md != m_md));
        tog_rs <= ap_rs ? (reset_n != !m_reset) : (tog_rs || (reset_n != m_reset));
        tog_st <= ap_st ? (start != !m_start) : (tog_st || (start != m_start));
        if (ap_dw) dpend <= 1'b0;
        else if (wr) begin dpend <= 1'b1; dval <= din; end

        cep <= cep + cep_inc - (step_go ? 16'd1 : 16'd0);

        // pin / data events
        if (ap_ev) begin
            if (ap_md) m_md <= !m_md;
            if (ap_rs) m_reset <= !m_reset;
            if (ap_st) m_start <= !m_start;
            if (ap_dw) fifo_in <= wr ? din : dval;
            state <= state_3;
            mode <= mode_2;
            if (rs_fire) begin                      // chip reset
                pos <= 12'd0; cl <= 18'sd0; nib <= 9'd0; rc <= 4'd0;
                post_state <= ST_IDLE; post_cl <= 18'sd0; req <= 8'd0; last <= 8'd0; hdr <= 8'd0; sr <= 7'd0;
                fvh <= 1'b0; off <= 17'd0; rep_off <= 17'd0; ast <= 4'd0; adata <= 8'd0; smp <= 16'sd0;
                tm_act <= 1'b0;
                drq_i <= 1'b0;
                if (drq_i && !V56) drq_pin <= 1'b0;
            end else if (md_fall) begin             // slave sample: the timer fires at the next ce
                tm_act <= 1'b1;
                tm_cnt <= 32'd1;
            end
        end

        // step start: timer first, then the output sample
        if (step_go) begin
            sph <= sph + 2'd1;
            bat <= (sph == 2'd0);
            if (tm_act && tm_cnt == 32'd1) begin
                tm_act <= 1'b0;
                old_drq <= drq_i;
                old_state <= state;
                ret_bat <= 1'b0;
                seq <= S_ADV;
            end else begin
                if (tm_act) tm_cnt <= tm_cnt - 32'd1;
                seq <= S_B0;
            end
        end

        case (seq)
            S_ADV: if (adv_go) begin
                state <= n_state;  post_state <= n_post_state;  post_cl <= n_post_cl;
                drq_i <= n_drq;    fvh <= n_fvh;   nib <= n_nib;   rc <= n_rc;
                req <= n_req;      last <= n_last; hdr <= n_hdr;   adata <= n_adata;
                sr <= n_sr;        off <= n_off;   rep_off <= n_rep_off;
                ast <= n_ast;      smp <= n_smp;
                if (ret_bat) begin
                    if (n_state == ST_IDLE) begin   // the pool loop ends with its count at 0
                        cl <= 18'sd0;
                        seq <= S_IDLE;
                    end else begin
                        cl <= n_cl;
                        seq <= S_B1;
                    end
                end else begin
                    cl <= n_cl;
                    seq <= S_TPOST;
                end
            end

            S_TPOST: begin
                if (drq_i != old_drq && !V56) drq_pin <= drq_i;
                if (state != ST_IDLE || old_state != ST_IDLE) begin
                    tm_cnt <= {{14{cl[17]}}, cl};
                    if (cl == 18'sd0) begin         // zero wait: fires again in this step
                        old_drq <= drq_i;
                        old_state <= state;
                        seq <= S_ADV;
                    end else begin
                        tm_act <= 1'b1;
                        seq <= S_B0;
                    end
                end else begin
                    seq <= S_B0;
                end
            end

            S_B0: begin
                if (!bat) begin
                    seq <= S_IDLE;
                end else begin
                    sample_ce <= 1'b1;
                    if (state == ST_IDLE) begin
                        sample <= 16'sd0;
                        seq <= S_IDLE;
                    end else begin
                        sample <= smp;
                        pos <= pos + 12'd4;
                        seq <= mode ? S_B1 : S_IDLE;
                    end
                end
            end

            S_B1: begin
                if (pos == 12'd0) begin
                    seq <= S_IDLE;
                end else if ($signed({6'd0, pos}) >= cl) begin
                    pos <= pos - cl[11:0];
                    cl <= 18'sd0;
                    ret_bat <= 1'b1;
                    seq <= S_ADV;
                end else begin
                    cl <= cl - $signed({6'd0, pos});
                    pos <= 12'd0;
                    seq <= S_IDLE;
                end
            end

            default: ;
        endcase
    end
end

// ROM prefetch port
always_ff @(posedge clk) begin
    if (rst) begin
        pf_busy <= 1'b0; pf_valid <= 1'b0; pf_stale <= 1'b0; pf_addr <= 17'd0; pf_data <= 8'd0;
    end else if (pf_busy) begin
        if (rom_ack) begin
            pf_busy <= 1'b0;
            pf_data <= rom_d;
            pf_valid <= !pf_stale && !inval;
            pf_stale <= 1'b0;
        end else if (inval) begin
            pf_stale <= 1'b1;
        end
    end else if (inval) begin
        pf_valid <= 1'b0;
    end else if (want_en && !(pf_valid && pf_addr == want_a)) begin
        pf_busy <= 1'b1;
        pf_addr <= want_a;
        pf_valid <= 1'b0;
    end
end

assign busy_n = (state == ST_IDLE);
assign drq    = drq_pin;

endmodule
