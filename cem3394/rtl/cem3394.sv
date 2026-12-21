//============================================================================
//
//  cem3394.sv -- Curtis CEM3394 synthesizer voice (VCO + wave shaper + VCF + VCA), VOICES voices time-multiplexed
//  Copyright (C) 2026 Rodimus
//  SPDX-License-Identifier: BSD-3-Clause
//  Ported from MAME devices/sound/cem3394.cpp (Aaron Giles, m1macrophage, BSD-3-Clause) and the va_vco / va_vcf /
//  va_vca / flt_rc devices it is built from (m1macrophage, Olivier Galibert, Derrick Renaud, Couriersud, BSD-3-Clause)
//
//  Port mapping: MAME's set_voltage() CV inputs are the board's DAC writes. wr (one clk) with voice / rsel / dac
//  queues one write; rsel is the Sente 6VB register number (sente6vb.cpp m_dac_register):
//     0 VCO frequency   1 final gain   2 filter resonance   3 filter frequency
//     4 mixer balance   5 modulation amount   6 pulse width   7 wave select
//  dac = 12-bit code, voltage = code * 8/4096 - 4 (the board's DAC scaling). A write takes effect from the next
//  audio frame after its turn in the 32-deep write FIFO (one write is applied per frame); writes with voice >= VOICES
//  are dropped, a write to a full FIFO is dropped and sets the sticky ovf output.
//  ext_in is the chip's external input (+-32768 = +-1.0 of the 0.25 V mixer weight), sampled once per frame.
//
//  The datapath is one 36-bit micro-programmed lane (one 36x36 multiplier) shared by all voices: the programs,
//  constants and tables come from cem3394_gen.sv (verify/gen_cem3394.py). Per-voice state is an inferable RAM.
//  One sample per voice per frame, frame = FS_DIV clk (must equal the generator's CEM_FS_DIV, default 1000).
//  Frame timeline (fc = clk since frame start):  LOAD 3V | audio program | control job | drain 5 | OUT 2V | commit.
//  Outputs voice_out / mono_out / cal_* change only on smp (one clk pulse, the commit clk).
//
//  Calibration (counter-0 path of the board): cal_max = max over voices of CALW (the NCO step word of the voice's
//  VCO or, with filter resonance > 3, filter frequency, zero when its final gain <= 0.1). cal_restart arms a
//  restart; at the next frame start with an empty write FIFO the NCO loads cal_max and runs from phase 0, cal_tick
//  is one clk pulse per period of that frequency (first one a full period later). cal_stop stops it.
//
//============================================================================

module cem3394 #(
    parameter VOICES = 6,              // 1..6
    parameter FS_DIV = 1000            // clk per output sample; the generated tables assume the same value
)(
    input                        clk,
    input                        rst,

    input                        wr,           // one clk: queue a DAC write
    input      [2:0]             voice,
    input      [2:0]             rsel,
    input      [11:0]            dac,
    input signed [15:0]          ext_in,

    input                        cal_restart,
    input                        cal_stop,

    output reg                   smp,          // one clk pulse: voice_out / mono_out / cal_max are new
    output reg [VOICES*16-1:0]   voice_out,    // signed 16-bit per voice, voice v = [16*v +: 16]
    output reg signed [15:0]     mono_out,     // sat16(sum(out) >> 16): the board's 0.5 mono route
    output reg [35:0]            cal_max,      // NCO step word of the fastest calibration source
    output reg                   cal_tick,
    output reg                   cal_active,
    output reg                   ovf           // sticky: a write was dropped (FIFO full)
);
    localparam P = 6;                          // slots per micro-instruction (>= pipeline depth 5 + 1)
    localparam [10:0] RCLR = 11'd1024;         // RAM clear: 8 voice slots x 128 regs
    localparam NCO_BITS = 39;
    localparam IW = $clog2(VOICES * 16);          // index width of the per-voice output slices

    // ------------------------------------------------------------------------------------------ write FIFO
    reg [17:0] fifo [0:31];                    // {voice, rsel, dac}
    reg [4:0]  fhead, ftail;
    reg [5:0]  fcnt;
    wire [17:0] fhead_w = fifo[fhead];

    // ------------------------------------------------------------------------------------------ sequencing
    reg [10:0] cyc;                            // clear counter (0..1024)
    reg [9:0]  fc;                             // clk since frame start
    reg        cleared;                        // RAM clear done
    reg [5:0]  init_n;                         // init jobs issued (8 per voice)
    reg [63:0] xs;
    reg        cal_pend;
    reg [NCO_BITS-1:0] nco_acc;
    reg [35:0] nco_step;

    // frame state machine
    localparam [2:0] ST_IDLE = 3'd0, ST_LOAD = 3'd1, ST_PROG = 3'd2, ST_DRAIN = 3'd3, ST_OUT = 3'd4, ST_WAIT = 3'd5, ST_COMMIT = 3'd6;
    reg [2:0]  st;
    reg        job_valid;
    reg [2:0]  job_v, job_r;
    reg [11:0] job_code;
    reg signed [15:0] ext_l;
    reg [3:0]  ld_v;                           // LOAD: voice
    reg [1:0]  ld_k;                           // LOAD: 0 EXT, 1 NSE, 2 CODE
    reg        in_ctrl;                        // PROG: running the control job
    reg [7:0]  pc0;
    reg [2:0]  s0;                             // slot = voice index
    reg [2:0]  dr;                             // drain count
    reg [4:0]  oc;                             // OUT: read counter (2 per voice)
    reg        ov1;                            // OUT: data valid next clk
    reg [2:0]  ov1_v;
    reg        ov1_cal;

    wire fifo_empty_pre = (fcnt == 6'd0);
    localparam [5:0] NINIT = 6'(VOICES * 8);
    wire init_active    = (init_n < NINIT);

    // ------------------------------------------------------------------------------------------ RAM (3 read copies)
    reg [35:0] ramA [0:1023];
    reg [35:0] ramB [0:1023];
    reg [35:0] ramC [0:1023];
    reg [35:0] rdA, rdB, rdC;
    reg [9:0]  ra_a, ra_b, ra_c;               // read addresses (comb, below)
    reg        we;
    reg [9:0]  wa;
    reg [35:0] wd;
    always @(posedge clk) begin
        if (we) begin
            ramA[wa] <= wd;
            ramB[wa] <= wd;
            ramC[wa] <= wd;
        end
        rdA <= ramA[ra_a];
        rdB <= ramB[ra_b];
        rdC <= ramC[ra_c];
    end

    // ------------------------------------------------------------------------------------------ micro-code pipeline
    // S0 pc0/s0 -> S1 word valid, RAM read issued -> S2 RAM data, operands muxed -> S3 operand regs: multiply / ALU /
    // table address -> S4 product, table data, ALU result: shift + accumulate -> S5 result register -> RAM write
    wire [61:0] uw;
    wire [7:0]  entry_pc;
    wire [35:0] k2a, k2b, k2c, shq, trq;
    reg [67:0]  prod;
    reg [2:0]   v1;
    reg         act1;
    reg [7:0]   ka2, kb2, kc2;                 // S2: operand fields (bit 7 = constant)
    reg [3:0]   op2;
    reg [5:0]   bm2;
    reg [26:0]  rest2;                         // pd, shc, asel, w32, tab, tsh, tb
    reg [2:0]   v2;
    reg         act2;
    reg [35:0]  opA, opB, opC;                 // S3
    reg [3:0]   op3;
    reg [26:0]  rest3;
    reg [2:0]   v3;
    reg         act3;
    reg [35:0]  alu4, c4;                      // S4
    reg [3:0]   op4;
    reg [9:0]   rest4;                         // {shc, pd}
    reg [2:0]   v4;
    reg         act4;
    reg [35:0]  res5;                          // S5
    reg [6:0]   pd5;
    reg [2:0]   v5;
    reg         act5;

    wire        w_last = uw[0];
    wire [35:0] bmask   = (36'd1 << bm2) - 36'd1;
    wire        b_mask_en = (op2 == 4'd2) && (bm2 != 6'd0);   // MAC with a B mask
    wire [35:0] b_sel   = kb2[7] ? k2b : rdB;

    // S3 datapath
    wire [1:0]  asel3 = rest3[11:10];
    wire        w32_3 = rest3[12];
    wire [35:0] a_sh  = (asel3 == 2'd1) ? {opA[34:0], 1'b0} : (asel3 == 2'd2) ? {opA[35], opA[35:1]} : opA;
    wire [35:0] sum_ab = a_sh + opB;
    wire [35:0] dif_ab = a_sh - opB;
    wire [35:0] neg_a  = 36'd0 - opA;
    wire        a_lt_b = $signed(opA) < $signed(opB);
    reg [35:0] alu;
    always @* begin
        case (op3)
            4'd3:    alu = w32_3 ? {4'd0, sum_ab[31:0]} : sum_ab;
            4'd4:    alu = w32_3 ? {4'd0, dif_ab[31:0]} : dif_ab;
            4'd5:    alu = opA & opB;
            4'd6:    alu = opA | opB;
            4'd7:    alu = opC[35] ? opA : opB;
            4'd8:    alu = a_lt_b ? {36{1'b1}} : 36'd0;
            4'd9:    alu = opA[35] ? neg_a : opA;
            4'd10:   alu = a_lt_b ? opA : opB;
            4'd11:   alu = a_lt_b ? opB : opA;
            default: alu = 36'd0;
        endcase
    end
    always @(posedge clk) begin
        prod <= 68'($signed(opA) * $signed(opB));
        alu4 <= alu;
        c4   <= opC;
    end

    cem3394_gen u_gen (
        .clk(clk), .pc(pc0), .uw(uw), .job_r(job_r), .entry_pc(entry_pc),
        .ka_i(ka2[6:0]), .kb_i(kb2[6:0]), .kc_i(kc2[6:0]), .ka_q(k2a), .kb_q(k2b), .kc_q(k2c),
        .prod(prod), .sc(rest4[9:7]), .shq(shq),
        .ta(opA), .tab(rest3[16:13]), .tsh(rest3[22:17]), .tb(rest3[26:23]), .delta(op3 == 4'd13), .trq(trq)
    );
    wire [35:0] macq = shq + ((op4 == 4'd2) ? c4 : 36'd0);

    // ------------------------------------------------------------------------------------------ noise / load data
    wire [63:0] xs_n1 = xs ^ (xs << 13);
    wire [63:0] xs_n2 = xs_n1 ^ (xs_n1 >> 7);
    wire [63:0] xs_n3 = xs_n2 ^ (xs_n2 << 17);
    wire [10:0] nse11 = 11'(xs >> {ld_v[2:0], 3'd0});
    wire [35:0] nse_w = {{25{nse11[10]}}, nse11};

    // ------------------------------------------------------------------------------------------ voice outputs
    reg [VOICES*16-1:0] pv;
    reg [39:0] osum;
    reg [35:0] ocal;
    wire signed [39:0] rA40 = {{4{rdA[35]}}, rdA};
    wire signed [39:0] rA15 = rA40 >>> 15;
    wire [15:0] ov_s16 = (rA15 > 40'sd32767) ? 16'h7FFF : (rA15 < -40'sd32768) ? 16'h8000 : rA15[15:0];
    wire signed [39:0] msh = $signed(osum) >>> 16;
    wire [15:0] mono_s16 = (msh > 40'sd32767) ? 16'h7FFF : (msh < -40'sd32768) ? 16'h8000 : msh[15:0];

    // NCO
    wire [NCO_BITS:0] nco_sum = {1'b0, nco_acc} + {{(NCO_BITS-35){1'b0}}, nco_step};

    // ------------------------------------------------------------------------------------------ main sequencer
    wire        t_start    = cleared && (fc == 10'd0);
    wire        pop        = t_start && !init_active && !fifo_empty_pre;
    wire        push_ok    = wr && (voice < 3'(VOICES)) && !(fcnt == 6'd32 && !pop);
    wire        iss_now    = (st == ST_PROG) && (in_ctrl ? (s0 == job_v) : (s0 < 3'(VOICES)));
    wire        do_load_nco = t_start && cal_pend && fifo_empty_pre && !init_active;

    always @* begin
        // RAM read addresses: pipeline S1, or the OUT phase on copy A
        ra_a = {v1, uw[11:5]};
        ra_b = {v1, uw[19:13]};
        ra_c = {v1, uw[27:21]};
        if (st == ST_OUT) ra_a = {oc[3:1], (oc[0] ? 7'd41 : 7'd12)};
        // RAM write: clear / LOAD / pipeline
        we = 1'b0; wa = 10'd0; wd = 36'd0;
        if (!cleared) begin
            we = 1'b1; wa = cyc[9:0]; wd = 36'd0;
        end else if (st == ST_LOAD) begin
            we = 1'b1;
            wa = {ld_v[2:0], (ld_k == 2'd0) ? 7'd10 : (ld_k == 2'd1) ? 7'd11 : 7'd9};
            wd = (ld_k == 2'd0) ? {{5{ext_l[15]}}, ext_l, 15'd0} : (ld_k == 2'd1) ? nse_w : {24'd0, job_code};
        end else begin
            we = act5; wa = {v5, pd5}; wd = res5;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            cyc <= 11'd0; fc <= 10'd0; cleared <= 1'b0; init_n <= 6'd0;
            xs <= 64'h9E3779B97F4A7C15;
            fhead <= 5'd0; ftail <= 5'd0; fcnt <= 6'd0; ovf <= 1'b0;
            st <= ST_IDLE; cal_pend <= 1'b0; nco_acc <= {NCO_BITS{1'b0}}; nco_step <= 36'd0;
            smp <= 1'b0; voice_out <= {VOICES*16{1'b0}}; mono_out <= 16'sd0; cal_max <= 36'd0;
            cal_tick <= 1'b0; cal_active <= 1'b0; job_valid <= 1'b0;
            act1 <= 1'b0; act2 <= 1'b0; act3 <= 1'b0; act4 <= 1'b0; act5 <= 1'b0;
            ov1 <= 1'b0; pv <= {VOICES*16{1'b0}}; osum <= 40'd0; ocal <= 36'd0;
            job_v <= 3'd0; job_r <= 3'd0; job_code <= 12'd2048; ext_l <= 16'sd0;
            ld_v <= 4'd0; ld_k <= 2'd0; in_ctrl <= 1'b0; pc0 <= 8'd0; s0 <= 3'd0; dr <= 3'd0; oc <= 5'd0;
            ov1_v <= 3'd0; ov1_cal <= 1'b0; v1 <= 3'd0; v2 <= 3'd0; v3 <= 3'd0; v4 <= 3'd0; v5 <= 3'd0;
        end else begin
            smp <= 1'b0;
            cal_tick <= 1'b0;

            // ---- clear / frame counter
            if (!cleared) begin
                cyc <= cyc + 11'd1;
                if (cyc == RCLR - 11'd1) begin cleared <= 1'b1; fc <= 10'd0; end
            end else begin
                fc <= (fc == 10'(FS_DIV - 1)) ? 10'd0 : fc + 10'd1;
            end

            // ---- frame start: job select, load, noise
            if (t_start) begin
                st <= ST_LOAD; ld_v <= 4'd0; ld_k <= 2'd0; in_ctrl <= 1'b0;
                ext_l <= ext_in;
                xs <= xs_n3;
                if (init_active) begin
                    job_valid <= 1'b1; job_v <= init_n[5:3]; job_r <= init_n[2:0]; job_code <= 12'd2048;
                    init_n <= init_n + 6'd1;
                end else if (!fifo_empty_pre) begin
                    job_valid <= 1'b1; job_v <= fhead_w[17:15]; job_r <= fhead_w[14:12]; job_code <= fhead_w[11:0];
                end else begin
                    job_valid <= 1'b0; job_code <= 12'd2048;
                end
                if (!init_active && !fifo_empty_pre) fhead <= fhead + 5'd1;
            end

            // ---- LOAD writes (fc = 1 .. 3V), then program issue starts the clk after the last write
            if (st == ST_LOAD) begin
                if (ld_k == 2'd2) begin
                    ld_k <= 2'd0; ld_v <= ld_v + 4'd1;
                    if (ld_v == 4'(VOICES - 1)) begin
                        st <= ST_PROG; pc0 <= 8'd0; s0 <= 3'd0; in_ctrl <= 1'b0;
                    end
                end else ld_k <= ld_k + 2'd1;
            end

            // ---- program issue: P slots per bundle
            if (st == ST_PROG) begin
                if (s0 == 3'(P - 1)) begin
                    s0 <= 3'd0;
                    if (w_last) begin
                        if (!in_ctrl && job_valid) begin
                            in_ctrl <= 1'b1; pc0 <= entry_pc;
                        end else begin
                            st <= ST_DRAIN; dr <= 3'd5;
                        end
                    end else pc0 <= pc0 + 8'd1;
                end else s0 <= s0 + 3'd1;
            end

            // ---- drain, then OUT reads
            if (st == ST_DRAIN) begin
                dr <= dr - 3'd1;
                if (dr == 3'd1) begin st <= ST_OUT; oc <= 5'd0; osum <= 40'd0; ocal <= 36'd0; end
            end
            ov1 <= 1'b0;
            if (st == ST_OUT) begin
                ov1 <= 1'b1; ov1_v <= oc[3:1]; ov1_cal <= oc[0];
                oc <= oc + 5'd1;
                if (oc == 5'(2 * VOICES - 1)) st <= ST_WAIT;
            end
            if (st == ST_WAIT) begin
                st <= ST_COMMIT;
            end
            if (ov1) begin
                if (ov1_cal) begin
                    if ($signed(rdA) > $signed(ocal)) ocal <= rdA;
                end else begin
                    if (ov1_v < 3'(VOICES)) pv[IW'({ov1_v, 4'd0}) +: 16] <= ov_s16;
                    osum <= osum + {{4{rdA[35]}}, rdA};
                end
            end
            if (st == ST_COMMIT) begin
                st <= ST_IDLE;
                voice_out <= pv; mono_out <= mono_s16; cal_max <= ocal; smp <= 1'b1;
            end

            // ---- pipeline stage registers
            v1 <= s0; act1 <= iss_now;
            ka2 <= uw[12:5]; kb2 <= uw[20:13]; kc2 <= uw[28:21]; op2 <= uw[4:1]; bm2 <= uw[61:56];
            rest2 <= uw[55:29]; v2 <= v1; act2 <= act1;
            opA <= ka2[7] ? k2a : rdA;
            opB <= b_mask_en ? (b_sel & bmask) : b_sel;
            opC <= kc2[7] ? k2c : rdC;
            op3 <= op2; rest3 <= rest2; v3 <= v2; act3 <= act2;
            op4 <= op3; rest4 <= rest3[9:0]; v4 <= v3; act4 <= act3;
            res5 <= (op4 == 4'd1 || op4 == 4'd2) ? macq : (op4 == 4'd12 || op4 == 4'd13) ? trq : alu4;
            pd5 <= rest4[6:0]; v5 <= v4; act5 <= act4;

            // ---- write FIFO
            if (push_ok) begin
                fifo[ftail] <= {voice, rsel, dac};
                ftail <= ftail + 5'd1;
            end
            fcnt <= fcnt + {5'd0, push_ok} - {5'd0, pop};
            if (wr && (voice < 3'(VOICES)) && (fcnt == 6'd32) && !pop) ovf <= 1'b1;

            // ---- calibration NCO (registered tick)
            if (cal_active) begin
                cal_tick <= nco_sum[NCO_BITS];
                nco_acc  <= nco_sum[NCO_BITS-1:0];
            end
            if (do_load_nco) begin
                nco_step <= cal_max; nco_acc <= {NCO_BITS{1'b0}};
                cal_active <= (cal_max != 36'd0); cal_pend <= 1'b0;
            end
            if (cal_stop) begin cal_active <= 1'b0; cal_pend <= 1'b0; end
            else if (cal_restart) cal_pend <= 1'b1;
        end
    end
endmodule
