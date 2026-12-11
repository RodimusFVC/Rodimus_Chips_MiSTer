// Copyright (C) 2026 Rodimus
// ym2413sv: Yamaha YM2413 (OPLL) FM synthesizer, 9 channels x 2 operators, rhythm mode, built-in instrument table.
// Based on MAME ymopl.cpp, ymfm_opl.cpp, ymfm_fm.ipp, ymfm_fm.h (Aaron Giles, BSD-3-Clause)
//
// One output sample per 72 chip clocks (ce). At each sample the 18 operators are computed one after another by one
// shared datapath (131 clk; see README for the clock requirement and the timing contract). Bus events (address /
// data writes, /IC) and sample ticks go through one queue in arrival order, so a register write lands in the first
// sample computed after it. No multipliers, no DSP blocks; the sine / power / increment tables are logic ROMs; the
// instrument table (144 bytes, loadable through inst_wr) and the operator / channel state are small RAMs.

module ym2413sv #(
    parameter int QLOG2 = 4                     // bus event queue depth = 2 ** QLOG2
) (
    input  logic               clk,
    input  logic               rst,             // power-on reset (synchronous, high)
    input  logic               ce,              // chip clock enable (XIN), one pulse per chip clock
    input  logic               cs_n,            // /CS
    input  logic               we_n,            // /WE
    input  logic               a0,              // A0: 0 = address, 1 = data
    input  logic         [7:0] din,             // D7-D0
    input  logic               ic_n,            // /IC: a falling edge resets the chip (registers, voices)
    input  logic               inst_wr,         // instrument table load: byte inst_a (0..143) = inst_d
    input  logic         [7:0] inst_a,
    input  logic         [7:0] inst_d,
    output logic signed [15:0] mo,              // melody output (stream value, full scale 32768)
    output logic signed [15:0] ro,              // rhythm output
    output logic               sample_ce,       // one clk when mo / ro change
    output logic               ovf              // sticky: a bus event was lost (queue full)
);

// ---------------------------------------------------------------------------------------------------------------
// constants
// ---------------------------------------------------------------------------------------------------------------
localparam int QN = 1 << QLOG2;
localparam logic [QLOG2:0] QFULL = {1'b1, {QLOG2{1'b0}}};   // QN as a count

localparam logic [3:0] S_IDLE = 4'd0;
localparam logic [3:0] S_GLB  = 4'd1;
localparam logic [3:0] S_LOAD = 4'd2;
localparam logic [3:0] S_C    = 4'd3;
localparam logic [3:0] S_K    = 4'd4;
localparam logic [3:0] S_E    = 4'd5;
localparam logic [3:0] S_P    = 4'd6;
localparam logic [3:0] S_O1   = 4'd7;
localparam logic [3:0] S_O2   = 4'd8;
localparam logic [3:0] S_O3   = 4'd9;
localparam logic [3:0] S_O4   = 4'd10;
localparam logic [3:0] S_O5   = 4'd11;
localparam logic [3:0] S_FIN  = 4'd12;
localparam logic [3:0] S_FIN2 = 4'd13;

localparam logic [2:0] EG_DP = 3'd0;            // depress (damp before a new attack)
localparam logic [2:0] EG_RL = 3'd4;

// ---------------------------------------------------------------------------------------------------------------
// tables
// ---------------------------------------------------------------------------------------------------------------
// BEGIN GENERATED TABLES (verify/gen_tables.py; do not edit by hand)
// key scale level base per F-number bits 8:5 (block 7 values)
function automatic [5:0] ksl_base(input [3:0] a);
    case (a)
        4'd0: ksl_base = 6'h00;
        4'd1: ksl_base = 6'h18;
        4'd2: ksl_base = 6'h20;
        4'd3: ksl_base = 6'h25;
        4'd4: ksl_base = 6'h28;
        4'd5: ksl_base = 6'h2b;
        4'd6: ksl_base = 6'h2d;
        4'd7: ksl_base = 6'h2f;
        4'd8: ksl_base = 6'h30;
        4'd9: ksl_base = 6'h32;
        4'd10: ksl_base = 6'h33;
        4'd11: ksl_base = 6'h34;
        4'd12: ksl_base = 6'h35;
        4'd13: ksl_base = 6'h36;
        4'd14: ksl_base = 6'h37;
        4'd15: ksl_base = 6'h38;
        default: ksl_base = 6'h0;
    endcase
endfunction

// power-on instrument table (15 melodic + 3 rhythm x 8 bytes)
function automatic [7:0] inst_default(input [7:0] a);
    case (a)
        8'd0: inst_default = 8'h71;
        8'd1: inst_default = 8'h61;
        8'd2: inst_default = 8'h1e;
        8'd3: inst_default = 8'h17;
        8'd4: inst_default = 8'hef;
        8'd5: inst_default = 8'h7f;
        8'd6: inst_default = 8'h00;
        8'd7: inst_default = 8'h17;
        8'd8: inst_default = 8'h13;
        8'd9: inst_default = 8'h41;
        8'd10: inst_default = 8'h1a;
        8'd11: inst_default = 8'h0d;
        8'd12: inst_default = 8'hf8;
        8'd13: inst_default = 8'hf7;
        8'd14: inst_default = 8'h23;
        8'd15: inst_default = 8'h13;
        8'd16: inst_default = 8'h13;
        8'd17: inst_default = 8'h01;
        8'd18: inst_default = 8'h99;
        8'd19: inst_default = 8'h00;
        8'd20: inst_default = 8'hf2;
        8'd21: inst_default = 8'hc4;
        8'd22: inst_default = 8'h11;
        8'd23: inst_default = 8'h23;
        8'd24: inst_default = 8'h31;
        8'd25: inst_default = 8'h61;
        8'd26: inst_default = 8'h0e;
        8'd27: inst_default = 8'h07;
        8'd28: inst_default = 8'h98;
        8'd29: inst_default = 8'h64;
        8'd30: inst_default = 8'h70;
        8'd31: inst_default = 8'h27;
        8'd32: inst_default = 8'h22;
        8'd33: inst_default = 8'h21;
        8'd34: inst_default = 8'h1e;
        8'd35: inst_default = 8'h06;
        8'd36: inst_default = 8'hbf;
        8'd37: inst_default = 8'h76;
        8'd38: inst_default = 8'h00;
        8'd39: inst_default = 8'h28;
        8'd40: inst_default = 8'h31;
        8'd41: inst_default = 8'h22;
        8'd42: inst_default = 8'h16;
        8'd43: inst_default = 8'h05;
        8'd44: inst_default = 8'he0;
        8'd45: inst_default = 8'h71;
        8'd46: inst_default = 8'h0f;
        8'd47: inst_default = 8'h18;
        8'd48: inst_default = 8'h21;
        8'd49: inst_default = 8'h61;
        8'd50: inst_default = 8'h1d;
        8'd51: inst_default = 8'h07;
        8'd52: inst_default = 8'h82;
        8'd53: inst_default = 8'h8f;
        8'd54: inst_default = 8'h10;
        8'd55: inst_default = 8'h07;
        8'd56: inst_default = 8'h23;
        8'd57: inst_default = 8'h21;
        8'd58: inst_default = 8'h2d;
        8'd59: inst_default = 8'h14;
        8'd60: inst_default = 8'hff;
        8'd61: inst_default = 8'h7f;
        8'd62: inst_default = 8'h00;
        8'd63: inst_default = 8'h07;
        8'd64: inst_default = 8'h41;
        8'd65: inst_default = 8'h61;
        8'd66: inst_default = 8'h1b;
        8'd67: inst_default = 8'h06;
        8'd68: inst_default = 8'h64;
        8'd69: inst_default = 8'h65;
        8'd70: inst_default = 8'h10;
        8'd71: inst_default = 8'h17;
        8'd72: inst_default = 8'h61;
        8'd73: inst_default = 8'h61;
        8'd74: inst_default = 8'h0b;
        8'd75: inst_default = 8'h18;
        8'd76: inst_default = 8'h85;
        8'd77: inst_default = 8'hff;
        8'd78: inst_default = 8'h81;
        8'd79: inst_default = 8'h07;
        8'd80: inst_default = 8'h13;
        8'd81: inst_default = 8'h01;
        8'd82: inst_default = 8'h83;
        8'd83: inst_default = 8'h11;
        8'd84: inst_default = 8'hfa;
        8'd85: inst_default = 8'he4;
        8'd86: inst_default = 8'h10;
        8'd87: inst_default = 8'h04;
        8'd88: inst_default = 8'h17;
        8'd89: inst_default = 8'h81;
        8'd90: inst_default = 8'h23;
        8'd91: inst_default = 8'h07;
        8'd92: inst_default = 8'hf8;
        8'd93: inst_default = 8'hf8;
        8'd94: inst_default = 8'h22;
        8'd95: inst_default = 8'h12;
        8'd96: inst_default = 8'h61;
        8'd97: inst_default = 8'h50;
        8'd98: inst_default = 8'h0c;
        8'd99: inst_default = 8'h05;
        8'd100: inst_default = 8'hf2;
        8'd101: inst_default = 8'hf5;
        8'd102: inst_default = 8'h29;
        8'd103: inst_default = 8'h42;
        8'd104: inst_default = 8'h01;
        8'd105: inst_default = 8'h01;
        8'd106: inst_default = 8'h54;
        8'd107: inst_default = 8'h03;
        8'd108: inst_default = 8'hc3;
        8'd109: inst_default = 8'h92;
        8'd110: inst_default = 8'h03;
        8'd111: inst_default = 8'h02;
        8'd112: inst_default = 8'h41;
        8'd113: inst_default = 8'h41;
        8'd114: inst_default = 8'h89;
        8'd115: inst_default = 8'h03;
        8'd116: inst_default = 8'hf1;
        8'd117: inst_default = 8'he5;
        8'd118: inst_default = 8'h11;
        8'd119: inst_default = 8'h13;
        8'd120: inst_default = 8'h01;
        8'd121: inst_default = 8'h01;
        8'd122: inst_default = 8'h18;
        8'd123: inst_default = 8'h0f;
        8'd124: inst_default = 8'hdf;
        8'd125: inst_default = 8'hf8;
        8'd126: inst_default = 8'h6a;
        8'd127: inst_default = 8'h6d;
        8'd128: inst_default = 8'h01;
        8'd129: inst_default = 8'h01;
        8'd130: inst_default = 8'h00;
        8'd131: inst_default = 8'h00;
        8'd132: inst_default = 8'hc8;
        8'd133: inst_default = 8'hd8;
        8'd134: inst_default = 8'ha7;
        8'd135: inst_default = 8'h48;
        8'd136: inst_default = 8'h05;
        8'd137: inst_default = 8'h01;
        8'd138: inst_default = 8'h00;
        8'd139: inst_default = 8'h00;
        8'd140: inst_default = 8'hf8;
        8'd141: inst_default = 8'haa;
        8'd142: inst_default = 8'h59;
        8'd143: inst_default = 8'h55;
        default: inst_default = 8'h0;
    endcase
endfunction
// END GENERATED TABLES

// frequency multiple as a x.1 value: 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 12, 15, 15
function automatic [4:0] mult_x(input [3:0] m);
    case (m)
        4'd0:  mult_x = 5'd1;
        4'd1:  mult_x = 5'd2;
        4'd2:  mult_x = 5'd4;
        4'd3:  mult_x = 5'd6;
        4'd4:  mult_x = 5'd8;
        4'd5:  mult_x = 5'd10;
        4'd6:  mult_x = 5'd12;
        4'd7:  mult_x = 5'd14;
        4'd8:  mult_x = 5'd16;
        4'd9:  mult_x = 5'd18;
        4'd10: mult_x = 5'd20;
        4'd11: mult_x = 5'd20;
        4'd12: mult_x = 5'd24;
        4'd13: mult_x = 5'd24;
        default: mult_x = 5'd30;
    endcase
endfunction

// vibrato step per eighth of the PM cycle
function automatic signed [4:0] pm_step(input [2:0] a);
    case (a)
        3'd0: pm_step = 5'sd8;
        3'd1: pm_step = 5'sd4;
        3'd2: pm_step = 5'sd0;
        3'd3: pm_step = -5'sd4;
        3'd4: pm_step = -5'sd8;
        3'd5: pm_step = -5'sd4;
        3'd6: pm_step = 5'sd0;
        default: pm_step = 5'sd4;
    endcase
endfunction

// key scale attenuation (0.75 dB units): base(fnum bits 8:5) - 8 * (7 - block), not below 0
function automatic [5:0] ksl_att(input [2:0] blk, input [3:0] f4);
    logic [6:0] b, s;
    b = {1'b0, ksl_base(f4)};
    s = {1'b0, ~blk, 3'b000};
    ksl_att = (b > s) ? (b[5:0] - s[5:0]) : 6'd0;
endfunction

// channel processing order: 0..6, 8, 7 (channel 8's carrier phase is needed by channel 7's rhythm voices)
function automatic [3:0] ch_order(input [3:0] n);
    case (n)
        4'd7:    ch_order = 4'd8;
        4'd8:    ch_order = 4'd7;
        default: ch_order = n;
    endcase
endfunction

// 128 * r / 9 for r = 0..8
function automatic [6:0] div9_frac(input [3:0] r);
    case (r)
        4'd0: div9_frac = 7'd0;
        4'd1: div9_frac = 7'd14;
        4'd2: div9_frac = 7'd28;
        4'd3: div9_frac = 7'd42;
        4'd4: div9_frac = 7'd56;
        4'd5: div9_frac = 7'd71;
        4'd6: div9_frac = 7'd85;
        4'd7: div9_frac = 7'd99;
        default: div9_frac = 7'd113;
    endcase
endfunction


// ---------------------------------------------------------------------------------------------------------------
// bus capture: a write happens when the /CS + /WE strobe ends, with A0 / D from its last clk
// ---------------------------------------------------------------------------------------------------------------
logic       stb, stb_q, a0_h, ic_q;
logic [7:0] d_h;
logic       ev_wr, ev_rs, ev_tk, push, pop, qacc;
logic [6:0] cecnt;
logic [11:0] qmem [0:QN-1];
logic [QLOG2-1:0] qw, qr;
logic [QLOG2:0]   qcnt;
logic [11:0] qhead;
logic [3:0]  st;

assign stb   = ~cs_n & ~we_n;
assign ev_wr = stb_q & ~stb;
assign ev_rs = ic_q & ~ic_n;
assign ev_tk = ce & (cecnt == 7'd71);
assign push  = ev_wr | ev_rs | ev_tk;
assign pop   = (st == S_IDLE) && (qcnt != 0);
assign qacc  = push && ((qcnt != QFULL) || pop);
assign qhead = qmem[qr];

always_ff @(posedge clk) begin
    if (rst) begin
        stb_q <= 1'b0;
        ic_q  <= 1'b1;
        a0_h  <= 1'b0;
        d_h   <= 8'd0;
        cecnt <= 7'd0;
        qw    <= '0;
        qr    <= '0;
        qcnt  <= '0;
        ovf   <= 1'b0;
    end else begin
        stb_q <= stb;
        ic_q  <= ic_n;
        if (stb) begin
            a0_h <= a0;
            d_h  <= din;
        end
        if (ce)
            cecnt <= (cecnt == 7'd71) ? 7'd0 : cecnt + 7'd1;
        if (qacc) begin
            qmem[qw] <= {ev_rs, ev_wr, a0_h, d_h, ev_tk};
            qw <= qw + 1'b1;
        end else if (push)
            ovf <= 1'b1;
        if (pop)
            qr <= qr + 1'b1;
        if (qacc && !pop)
            qcnt <= qcnt + 1'b1;
        else if (!qacc && pop)
            qcnt <= qcnt - 1'b1;
    end
end

// ---------------------------------------------------------------------------------------------------------------
// state
// ---------------------------------------------------------------------------------------------------------------
// registers (only the bits the synthesizer uses are kept)
logic [7:0] cust [0:7];                          // 00-07 user instrument
logic [5:0] r0e;                                 // 0E rhythm enable + keys
logic [7:0] r10 [0:8];                           // 10-18 F-number low
logic [5:0] r20 [0:8];                           // 20-28 sustain, key, block, F-number bit 8
logic [7:0] r30 [0:8];                           // 30-38 instrument, volume
logic [7:0] addr;                                // address latch

// globals
logic [13:0] egcnt;                              // envelope counter (sample count)
logic [23:0] lfsr;                               // noise
logic [13:0] amc;                                // AM LFO counter, 0..13439
logic [12:0] pmc;                                // PM LFO counter
logic [5:0]  lfo_am;
logic signed [4:0] lfo_pm;
logic        modified;                           // a register was written since the last prepare
logic [12:0] pcount;                             // samples since the last prepare
logic [8:0]  active;                             // channels that produce output
logic        prep;                               // this sample prepares (key changes, active mask)

// instrument RAM
(* ramstyle = "MLAB, no_rw_check" *) logic [7:0] imem [0:143];
logic [7:0] ird_a, ird_q;

initial begin
    for (int i = 0; i < 144; i++)
        imem[i] = inst_default(i[7:0]);
end

always_ff @(posedge clk) begin
    if (inst_wr && (inst_a < 8'd144))
        imem[inst_a] <= inst_d;
    ird_q <= imem[ird_a];
end

// operator RAM: phase (20) | attenuation (10) | envelope state (3) | key (1)
(* ramstyle = "MLAB, no_rw_check" *) logic [33:0] opmem [0:17];
logic [4:0]  op_ra, op_wa;
logic [33:0] op_rq, op_wd;
logic        op_we, op_rf;
logic [17:0] opflag;                             // 1 = entry holds its reset value

always_ff @(posedge clk) begin
    if (op_we)
        opmem[op_wa] <= op_wd;
    op_rq <= opmem[op_ra];
end

// channel RAM: feedback[1] (14) | feedback_in (14); feedback[0] is always the previous sample's feedback[1]
(* ramstyle = "MLAB, no_rw_check" *) logic [27:0] chmem [0:8];
logic [3:0]  ch_ra, ch_wa;
logic [27:0] ch_rq, ch_wd;
logic        ch_we, ch_rf;
logic [8:0]  chflag;

always_ff @(posedge clk) begin
    if (ch_we)
        chmem[ch_wa] <= ch_wd;
    ch_rq <= chmem[ch_ra];
end

// sequencer
logic [3:0]  chs;                                // channels done this sample
logic [3:0]  ch_cur;
logic        opi;                                // 0 = modulator, 1 = carrier
logic        wbp;                                // channel state write-back pending
logic [7:0]  ib [0:7];                           // instrument bytes of the current channel
logic [8:0]  act_new;
logic [1:0]  actb;
logic signed [12:0] acc0, acc1;

// prefetch of the next channel's instrument bytes
logic [7:0]  nb [0:7];
logic        nb_v, pf_run;
logic [3:0]  pf_chs, pf_k;
logic [3:0]  pch;
logic        pf_rhy, pf_cust;
logic [4:0]  pf_tidx;

// working operator
logic [19:0] w_ph;
logic [9:0]  w_att;
logic [2:0]  w_st;
logic        w_key;

// cached operator values
logic [19:0] c_step;
logic [9:0]  c_tl;
logic [3:0]  c_sl4;
logic [5:0]  c_ar, c_dr, c_sr, c_rr;
logic        c_am, c_ws;
logic [2:0]  c_fb;

// channel feedback values (after this sample's shift)
logic signed [13:0] f0n, f1n, fin;

// per-operator values for the output stage
logic [9:0]  o_att0, o_att1, o_ph0, o_ph1, o_tl0, o_tl1;
logic        o_am0, o_am1, o_ws0, o_ws1;
logic [2:0]  p13;                                // channel 6 carrier phase bits 7, 3, 2
logic        psel;
logic signed [8:0]  va_r;                        // first rhythm voice / 32

// operator output (fmsv_op: two clks after its inputs)
logic signed [13:0] v2;

// ---------------------------------------------------------------------------------------------------------------
// prefetch address
// ---------------------------------------------------------------------------------------------------------------
always_comb begin
    pch     = ch_order(pf_chs);
    pf_rhy  = r0e[5] && (pch >= 4'd6);
    pf_cust = !pf_rhy && (r30[pch][7:4] == 4'd0);
    if (pf_rhy)
        pf_tidx = {1'b0, pch} + 5'd9;            // rhythm instruments 15, 16, 17
    else
        pf_tidx = {1'b0, r30[pch][7:4]} - 5'd1;
    ird_a = {pf_tidx, pf_k[2:0]};
end

// ---------------------------------------------------------------------------------------------------------------
// operator cache: everything the instrument / channel registers decide
// ---------------------------------------------------------------------------------------------------------------
logic        rhy;
logic [7:0]  cb0, cb4, cb6;
logic [1:0]  cksl;
logic        cws;
logic [11:0] cbf;
logic [2:0]  cblk;
logic [8:0]  cfn;
logic [3:0]  ckc, cksr, cvol;
logic [4:0]  cmx;
logic signed [4:0] cpm;
logic signed [7:0] cpm8, cpmf, cpmh;
logic [11:0] cf12;
logic [16:0] cps;
logic [19:0] cps20, cprod;
logic [3:0]  cmk;
logic [19:0] cstep;
logic [5:0]  ctl6, cka;
logic [9:0]  ctl;
logic [3:0]  csl4;
logic [5:0]  car, cdr, crrv, csr, crl;

always_comb begin
    rhy  = r0e[5];
    cb0  = opi ? ib[1] : ib[0];
    cksl = opi ? ib[3][7:6] : ib[2][7:6];
    cb4  = opi ? ib[5] : ib[4];
    cb6  = opi ? ib[7] : ib[6];
    cws  = opi ? ib[3][4] : ib[3][3];
    cbf  = {r20[ch_cur][3:0], r10[ch_cur]};
    cblk = cbf[11:9];
    cfn  = cbf[8:0];
    ckc  = cbf[11:8];
    cmx  = mult_x(cb0[3:0]);
    // phase step
    cpm  = cb0[6] ? lfo_pm : 5'sd0;
    cpm8 = {{3{cpm[4]}}, cpm};
    cpmf = (cfn[6] ? cpm8 : 8'sd0) + (cfn[7] ? (cpm8 <<< 1) : 8'sd0) + (cfn[8] ? (cpm8 <<< 2) : 8'sd0);
    cpmh = cpmf >>> 1;
    cf12 = {cfn, 3'b000} + {{4{cpmh[7]}}, cpmh};
    case (cblk)                                  // (f12 << block) >> 2
        3'd0:    cps = {7'd0, cf12[11:2]};
        3'd1:    cps = {6'd0, cf12[11:1]};
        3'd2:    cps = {5'd0, cf12};
        3'd3:    cps = {4'd0, cf12, 1'b0};
        3'd4:    cps = {3'd0, cf12, 2'b00};
        3'd5:    cps = {2'd0, cf12, 3'b000};
        3'd6:    cps = {1'b0, cf12, 4'b0000};
        default: cps = {cf12, 5'b00000};
    endcase
    // step = (ps * multiple) >> 1: ps / 2 for multiple 1 (x0.5), else ps * multiple / 2
    cps20 = {3'd0, cps};
    cmk   = cmx[4:1];
    cprod = (cmk[0] ? cps20 : 20'd0) + (cmk[1] ? (cps20 << 1) : 20'd0) + (cmk[2] ? (cps20 << 2) : 20'd0)
          + (cmk[3] ? (cps20 << 3) : 20'd0);
    cstep = (cmx == 5'd1) ? {4'd0, cps[16:1]} : cprod;
    // total level: carrier and rhythm voices 7 / 8 use 4 x volume, the modulator the instrument's level
    cvol = opi ? r30[ch_cur][3:0] : r30[ch_cur][7:4];
    if (opi || (rhy && (ch_cur >= 4'd7)))
        ctl6 = {cvol, 2'b00};
    else
        ctl6 = ib[2][5:0];
    cka = ksl_att(cblk, cfn[8:5]);
    if (cksl == 2'd0)
        ctl = {1'b0, ctl6, 3'b000};
    else
        ctl = {1'b0, ctl6, 3'b000} + ({4'd0, cka} << cksl);
    // sustain level (fmsv_eg: 15 means 31), key-scale rate
    csl4 = cb6[7:4];
    cksr = cb0[4] ? ckc : {2'b00, ckc[3:2]};
end

// rates: register rate x 4 + the key-scale rate (fmsv_rate); sustained tone (EG type) holds the sustain level; release
// is 20 with the channel's sustain bit, else the instrument's RR (EG type) or 28
fmsv_rate u_rar (.raw({cb4[7:4], 2'b00}), .ksr({1'b0, cksr}), .rate(car));
fmsv_rate u_rdr (.raw({cb4[3:0], 2'b00}), .ksr({1'b0, cksr}), .rate(cdr));
fmsv_rate u_rrr (.raw({cb6[3:0], 2'b00}), .ksr({1'b0, cksr}), .rate(crrv));

assign csr = cb0[5] ? 6'd0 : crrv;
assign crl = r20[ch_cur][5] ? 6'd20 : (cb0[5] ? crrv : 6'd28);

// ---------------------------------------------------------------------------------------------------------------
// key state (applied only on a prepare; S_K) and envelope step (S_E): fmsv_eg with the depress state, the cached rates
// held from S_C. OPLL states (0 depress, 1 attack .. 4 release) map to fmsv's dp flag + 2-bit state (attack 0 ..).
// ---------------------------------------------------------------------------------------------------------------
logic [4:0]  opn;
logic        rk, kon;
logic [1:0]  g_st, e_st2;
logic        g_dp;
logic        k_key, k_phz, k_act;
logic [9:0]  e_att;
logic [2:0]  e_st;
logic        e_dpn, e_phz2, e_invn;

always_comb begin
    opn = {ch_cur, opi};
    case (opn)
        5'd12, 5'd13: rk = r0e[4];
        5'd14:        rk = r0e[0];
        5'd15:        rk = r0e[3];
        5'd16:        rk = r0e[2];
        5'd17:        rk = r0e[1];
        default:      rk = 1'b0;
    endcase
    kon  = r20[ch_cur][4] | (r0e[5] & rk);
    g_dp = (w_st == EG_DP);
    g_st = w_st[1:0] - 2'd1;                     // attack 1 .. release 4 -> 0 .. 3 (don't-care in depress)
end

fmsv_eg #(.HELD(1), .DEPRESS(1)) u_eg (
    .clk(clk), .att(w_att), .st(g_st), .key(w_key), .inv(1'b0), .dp(g_dp), .prep(prep), .keyin(kon), .ar(c_ar),
    .dr(c_dr), .sr(c_sr), .rr(c_rr), .sl4(c_sl4), .ssg(4'd0), .key_n(k_key), .phz(k_phz), .act(k_act), .egclk(1'b1),
    .egc(egcnt), .att_n(e_att), .st_n(e_st2), .inv_n(e_invn), .dp_n(e_dpn), .phz2(e_phz2)
);

assign e_st = e_dpn ? EG_DP : ({1'b0, e_st2} + 3'd1);

// ---------------------------------------------------------------------------------------------------------------
// output datapath: the operator index, envelope inputs and waveform per output state, into fmsv_op
// ---------------------------------------------------------------------------------------------------------------
logic        vsel;
logic [9:0]  vidx;
logic [9:0]  vatt, vtl;
logic        vam, vws;
logic [9:0]  vam10;
logic signed [14:0] fsum;
logic [9:0]  fmod10;
logic [9:0]  h1n10, hv210;
logic        md_b, md_r;

always_comb begin
    md_b = rhy && (ch_cur == 4'd6);
    md_r = rhy && (ch_cur >= 4'd7);
    // modulator self-feedback
    fsum = {f0n[13], f0n} + {f1n[13], f1n};
    case (c_fb)                                  // (f0 + f1) >> (10 - feedback), low 10 bits
        3'd1:    fmod10 = {{4{fsum[14]}}, fsum[14:9]};
        3'd2:    fmod10 = {{3{fsum[14]}}, fsum[14:8]};
        3'd3:    fmod10 = {{2{fsum[14]}}, fsum[14:7]};
        3'd4:    fmod10 = {fsum[14], fsum[14:6]};
        3'd5:    fmod10 = fsum[14:5];
        3'd6:    fmod10 = fsum[13:4];
        3'd7:    fmod10 = fsum[12:3];
        default: fmod10 = 10'd0;
    endcase
    h1n10 = f1n[10:1];                           // carrier input: last sample's modulator value / 2
    hv210 = v2[10:1];                            // bass drum carrier input: this sample's modulator / 2
    vsel = 1'b0;
    vidx = o_ph0 + fmod10;
    case (st)
        S_O1: begin
            vsel = 1'b0;
            if (md_r && ch_cur == 4'd7)          // high hat
                vidx = {psel, ((lfsr[23] ^ psel) ? 9'h034 : 9'h0d0)};
            else if (md_r)                       // tom
                vidx = o_ph0;
            else
                vidx = o_ph0 + fmod10;
        end
        S_O2: begin
            vsel = 1'b1;
            if (md_r && ch_cur == 4'd7)          // snare drum
                vidx = (o_ph0[8] ? 10'h200 : 10'h100) ^ {1'b0, lfsr[23], 8'h00};
            else if (md_r)                       // top cymbal
                vidx = {psel, 9'h100};
            else
                vidx = o_ph1 + h1n10;
        end
        default: begin                           // S_O3 (bass drum carrier)
            vsel = 1'b1;
            vidx = o_ph1 + hv210;
        end
    endcase
    vatt = vsel ? o_att1 : o_att0;
    vtl  = vsel ? o_tl1 : o_tl0;
    vam  = vsel ? o_am1 : o_am0;
    vws  = vsel ? o_ws1 : o_ws0;
    vam10 = vam ? {4'd0, lfo_am} : 10'd0;
end

// half sine (ws 1) = fmsv_op waveform 1
fmsv_op u_op (
    .clk(clk), .idx(vidx), .ws({1'b0, vws}), .att(vatt), .inv(1'b0), .tl(vtl), .am(vam10), .noise(1'b0), .nst(1'b0),
    .val(v2)
);

// value / 32 (and rhythm sums, clamped to -257..256, then doubled), widened to the accumulators
logic signed [8:0]  t2, ta;
logic signed [9:0]  tsum;
logic signed [9:0]  tcl;
logic signed [12:0] add_n, add_b, add_r;

always_comb begin
    t2    = v2[13:5];
    ta    = va_r;
    tsum  = {t2[8], t2} + {ta[8], ta};
    if (tsum < -10'sd257)
        tcl = -10'sd257;
    else if (tsum > 10'sd256)
        tcl = 10'sd256;
    else
        tcl = tsum;
    add_n = {{4{t2[8]}}, t2};
    add_b = {{3{t2[8]}}, t2, 1'b0};
    add_r = {{2{tcl[9]}}, tcl, 1'b0};
end

// output scaling: s * 128 / 9, rounded towards zero (|s| <= 2304); one scaler, melody then rhythm
logic signed [12:0] sc_in;
logic [12:0] sc_m;
logic [24:0] sc_m25, sc_p;
logic [8:0]  sc_q1;
logic [3:0]  sc_r;
logic [15:0] sc_q;
logic signed [15:0] sc_out;
logic        unused_bits;

always_comb begin
    sc_in  = (st == S_FIN) ? acc0 : acc1;
    sc_m   = sc_in[12] ? (13'd0 - sc_in) : sc_in;
    sc_m25 = {12'd0, sc_m};
    sc_p   = (sc_m25 << 13) - (sc_m25 << 10) + (sc_m25 << 7) - (sc_m25 << 4) + (sc_m25 << 1);   // m * 7282
    sc_q1  = sc_p[24:16];                                                                       // m / 9
    sc_r   = sc_m[3:0] - {sc_q1[0], 3'b000} - sc_q1[3:0];                                      // m mod 9
    sc_q   = {sc_q1, 7'd0} + {9'd0, div9_frac(sc_r)};
    sc_out = sc_in[12] ? (16'sd0 - sc_q) : sc_q;
end

// bits computed but not needed (the low bits of the reciprocal product and of the feedback sum)
assign unused_bits = ^{sc_p[15:0], fsum[2:0], e_invn};

// ---------------------------------------------------------------------------------------------------------------
// RAM ports
// ---------------------------------------------------------------------------------------------------------------
logic [19:0] p_ph;

always_comb begin
    p_ph  = w_ph + c_step;
    op_ra = {ch_order(chs), 1'b0};
    if (st == S_P)
        op_ra = {ch_cur, 1'b1};
    op_we = (st == S_P);
    op_wa = {ch_cur, opi};
    op_wd = {p_ph, w_att, w_st, w_key};
    ch_ra = ch_order(chs);
    ch_we = (st == S_LOAD) && wbp;
    ch_wa = ch_cur;
    ch_wd = {f1n, fin};
end

// ---------------------------------------------------------------------------------------------------------------
// sequencer
// ---------------------------------------------------------------------------------------------------------------
always_ff @(posedge clk) begin
    sample_ce <= 1'b0;
    if (rst) begin
        st       <= S_IDLE;
        for (int i = 0; i < 8; i++)
            cust[i] <= 8'd0;
        for (int i = 0; i < 9; i++) begin
            r10[i] <= 8'd0;
            r20[i] <= 6'd0;
            r30[i] <= 8'd0;
        end
        r0e      <= 6'd0;
        addr     <= 8'd0;
        egcnt    <= 14'd0;
        lfsr     <= 24'd1;
        amc      <= 14'd0;
        pmc      <= 13'd0;
        lfo_am   <= 6'd0;
        lfo_pm   <= 5'sd0;
        modified <= 1'b1;
        pcount   <= 13'd0;
        active   <= 9'h1ff;
        prep     <= 1'b0;
        opflag   <= 18'h3ffff;
        chflag   <= 9'h1ff;
        nb_v     <= 1'b0;
        pf_run   <= 1'b0;
        pf_chs   <= 4'd0;
        pf_k     <= 4'd0;
        chs      <= 4'd0;
        wbp      <= 1'b0;
        mo       <= 16'sd0;
        ro       <= 16'sd0;
    end else begin
        // instrument prefetch
        if (st == S_GLB) begin
            pf_chs <= 4'd0;
            pf_k   <= 4'd0;
            pf_run <= 1'b1;
            nb_v   <= 1'b0;
        end else if (pf_run && !nb_v) begin
            if (pf_cust) begin
                for (int i = 0; i < 8; i++)
                    nb[i] <= cust[i];
                nb_v   <= 1'b1;
                pf_chs <= pf_chs + 4'd1;
                if (pf_chs == 4'd8)
                    pf_run <= 1'b0;
            end else begin
                if (pf_k != 4'd0)
                    nb[pf_k[2:0] - 3'd1] <= ird_q;
                if (pf_k == 4'd8) begin
                    nb_v   <= 1'b1;
                    pf_k   <= 4'd0;
                    pf_chs <= pf_chs + 4'd1;
                    if (pf_chs == 4'd8)
                        pf_run <= 1'b0;
                end else
                    pf_k <= pf_k + 4'd1;
            end
        end

        if (op_we)
            opflag[op_wa] <= 1'b0;
        if (ch_we)
            chflag[ch_wa] <= 1'b0;
        op_rf <= opflag[op_ra];
        ch_rf <= chflag[ch_ra];

        case (st)
            S_IDLE: begin
                if (pop) begin
                    if (qhead[11]) begin                 // /IC: registers and voices reset
                        for (int i = 0; i < 8; i++)
                            cust[i] <= 8'd0;
                        for (int i = 0; i < 9; i++) begin
                            r10[i] <= 8'd0;
                            r20[i] <= 6'd0;
                            r30[i] <= 8'd0;
                        end
                        r0e      <= 6'd0;
                        opflag   <= 18'h3ffff;
                        chflag   <= 9'h1ff;
                        modified <= 1'b1;
                    end
                    if (qhead[10]) begin                 // bus write
                        if (!qhead[9])
                            addr <= qhead[8:1];
                        else begin
                            modified <= 1'b1;
                            if (addr < 8'h08)
                                cust[addr[2:0]] <= qhead[8:1];
                            else if (addr == 8'h0e)
                                r0e <= qhead[6:1];
                            else if (addr[7:4] == 4'h1 && addr[3:0] < 4'd9)
                                r10[addr[3:0]] <= qhead[8:1];
                            else if (addr[7:4] == 4'h2 && addr[3:0] < 4'd9)
                                r20[addr[3:0]] <= qhead[6:1];
                            else if (addr[7:4] == 4'h3 && addr[3:0] < 4'd9)
                                r30[addr[3:0]] <= qhead[8:1];
                        end
                    end
                    if (qhead[0])                        // sample tick
                        st <= S_GLB;
                end
            end

            S_GLB: begin
                prep     <= modified || (pcount >= 13'd4096);
                pcount   <= (modified || (pcount >= 13'd4096)) ? 13'd0 : pcount + 13'd1;
                modified <= 1'b0;
                egcnt    <= egcnt + 14'd1;
                lfsr     <= {lfsr[22:0], lfsr[22] ^ lfsr[8] ^ lfsr[7] ^ lfsr[0]};
                amc      <= (amc >= 14'd13439) ? 14'd0 : amc + 14'd1;
                lfo_am   <= (amc < 14'd6720) ? amc[12:7] : (6'd41 - amc[12:7] - {5'd0, amc[6]});   // (13503 - amc) >> 7
                pmc      <= pmc + 13'd1;
                lfo_pm   <= pm_step(pmc[12:10]);
                acc0     <= 13'sd0;
                acc1     <= 13'sd0;
                chs      <= 4'd0;
                wbp      <= 1'b0;
                st       <= S_LOAD;
            end

            S_LOAD: begin
                wbp <= 1'b0;
                if (chs == 4'd9)
                    st <= S_FIN;
                else if (nb_v) begin
                    for (int i = 0; i < 8; i++)
                        ib[i] <= nb[i];
                    nb_v   <= 1'b0;
                    ch_cur <= ch_order(chs);
                    opi    <= 1'b0;
                    st     <= S_C;
                end
            end

            S_C: begin
                if (op_rf) begin
                    w_ph  <= 20'd0;
                    w_att <= 10'h3ff;
                    w_st  <= EG_RL;
                    w_key <= 1'b0;
                end else begin
                    w_ph  <= op_rq[33:14];
                    w_att <= op_rq[13:4];
                    w_st  <= op_rq[3:1];
                    w_key <= op_rq[0];
                end
                c_step <= cstep;
                c_tl   <= ctl;
                c_sl4  <= csl4;
                c_ar   <= car;
                c_dr   <= cdr;
                c_sr   <= csr;
                c_rr   <= crl;
                c_am   <= cb0[7];
                c_ws   <= cws;
                if (!opi) begin
                    c_fb <= ib[3][2:0];
                    if (ch_rf) begin
                        f0n <= 14'sd0;
                        f1n <= 14'sd0;
                        fin <= 14'sd0;
                    end else begin
                        f0n <= ch_rq[27:14];            // feedback[0] = old feedback[1]
                        f1n <= ch_rq[13:0];             // feedback[1] = old feedback_in
                        fin <= ch_rq[13:0];
                    end
                end
                st <= S_K;
            end

            S_K: begin                                   // key state (fmsv_eg stage 1)
                if (k_phz)
                    w_ph <= 20'd0;
                w_key <= k_key;
                actb[opi] <= k_act;
                st <= S_E;
            end

            S_E: begin                                   // envelope step (fmsv_eg stage 2)
                if (e_phz2)
                    w_ph <= 20'd0;
                w_att <= e_att;
                w_st  <= e_st;
                st    <= S_P;
            end

            S_P: begin
                if (!opi) begin
                    o_att0 <= w_att;
                    o_ph0  <= p_ph[19:10];
                    o_tl0  <= c_tl;
                    o_am0  <= c_am;
                    o_ws0  <= c_ws;
                    opi    <= 1'b1;
                    st     <= S_C;
                end else begin
                    o_att1 <= w_att;
                    o_ph1  <= p_ph[19:10];
                    o_tl1  <= c_tl;
                    o_am1  <= c_am;
                    o_ws1  <= c_ws;
                    if (ch_cur == 4'd6)
                        p13 <= {p_ph[17], p_ph[13], p_ph[12]};
                    if (ch_cur == 4'd8)
                        psel <= (p13[0] ^ p13[2]) | p13[1] | (p_ph[15] ^ p_ph[13]);
                    act_new[ch_cur] <= actb[0] | actb[1];
                    if (prep ? (actb[0] | actb[1]) : active[ch_cur])
                        st <= S_O1;
                    else begin
                        chs <= chs + 4'd1;
                        wbp <= 1'b1;
                        st  <= S_LOAD;
                    end
                end
            end

            S_O1: st <= S_O2;
            S_O2: st <= S_O3;

            S_O3: begin
                if (md_r)
                    va_r <= v2[13:5];
                else
                    fin <= v2;
                st <= S_O4;
            end

            S_O4: begin
                if (md_b)
                    st <= S_O5;
                else begin
                    if (md_r)
                        acc1 <= acc1 + add_r;
                    else
                        acc0 <= acc0 + add_n;
                    chs <= chs + 4'd1;
                    wbp <= 1'b1;
                    st  <= S_LOAD;
                end
            end

            S_O5: begin
                acc1 <= acc1 + add_b;
                chs  <= chs + 4'd1;
                wbp  <= 1'b1;
                st   <= S_LOAD;
            end

            S_FIN: begin
                mo <= sc_out;
                st <= S_FIN2;
            end

            S_FIN2: begin
                ro        <= sc_out;
                sample_ce <= 1'b1;
                if (prep)
                    active <= act_new;
                st <= S_IDLE;
            end

            default: st <= S_IDLE;
        endcase
    end
end

endmodule
