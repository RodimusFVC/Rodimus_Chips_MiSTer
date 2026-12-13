// Copyright (C) 2026 Rodimus
// x86sv V35 on-chip peripherals (NEC V25 / V35 hardware UM U13030E): internal data area (special function registers
// IDB:F00-FFF, register banks / internal RAM IDB:E00-EFF), time base counter, refresh timing, ports, clock control.
// The register banks are 16 word slots x 8 banks, one small RAM per slot (async read), so a bank switch moves all
// twelve register slots in one clock; the current bank's registers live in the EU and are served from there.

module x86sv_v35per (
    input  logic        clk,
    input  logic        ce,             // one system clock fCLK (stopped in STOP mode and its wake-up)
    input  logic        ce_tb,          // ... for the time base counter (runs in the STOP wake-up: stabilization time)
    input  logic        clko,           // system clock as a pin level (CLKOUT on P07 with PMC0.7)
    input  logic        tb_clr,         // STOP released by NMI: the time base counts the stabilization time from 0
    output logic        tb_half,        // ... reached: half the PRC.TB interval (the interval tap's first edge from 0)
    input  logic        reset,

    // internal data area (from the BCU)
    input  logic        ia_en,
    input  logic        ia_wr,
    input  logic  [8:0] ia_a,           // E00-FFF offset
    input  logic  [7:0] ia_wd,
    output logic  [7:0] ia_rd,
    output logic  [2:0] ia_w,           // wait states of this access (SFR-specific)
    output logic        ia_hold,        // a bank operation uses the slots this clock: the access waits

    // EU register bank interface
    input  logic  [2:0] rb,             // current register bank (PSW RB)
    input  logic [7:0][15:0] eu_r,      // AW CW DW BW SP BP IX IY
    input  logic [3:0][15:0] eu_s,      // DS1 PS SS DS0
    input  logic        bsw,            // bank switch at this clock: current bank saved, bank bsw_nb loaded
    input  logic  [2:0] bsw_nb,
    output logic [7:0][15:0] ld_r,      // bank bsw_nb (and every clock: the bank on bsw_nb)
    output logic [3:0][15:0] ld_s,
    output logic        xw_en,          // a memory write to the current bank's register slot
    output logic  [3:0] xw_slot,        // 4-15 (bank layout)
    output logic  [1:0] xw_lane,        // byte enables
    output logic [15:0] xw_d,
    input  logic        bp_en,          // EU access to a slot of any bank (save area, MOVSPA / MOVSPB)
    input  logic        bp_wr,
    input  logic  [2:0] bp_bank,
    input  logic  [3:0] bp_slot,
    input  logic [15:0] bp_wd,
    output logic [15:0] bp_rd,
    input  logic  [1:0] eu_f01,         // PSW F1, F0
    output logic        f01_we,         // FLAG register write: PSW F1, F0
    output logic  [1:0] f01_wd,

    // configuration
    output logic  [7:0] idb,
    output logic        ramen,
    output logic [15:0] wtc,
    output logic        rdy_en,
    output logic  [1:0] pck,            // PRC.PCK: fCLK = fX / 2, 4, 8
    output logic        rf_req,         // refresh timing pulse (RFEN applied)
    output logic  [1:0] rfw,
    output logic        tb_irq,         // time base interrupt request (TBF set this clock)

    // interrupt controller (HW UM chapter 4) <-> EU
    output logic        irq,            // a vectored / bank-switching request is ready (taken with IE = 1)
    output logic        irq_bs,         // ... by register bank switching (ENCS)
    output logic  [7:0] irq_vec,        // its vector
    output logic  [2:0] irq_lvl,        // its priority level (= the new register bank)
    output logic        irq_any,        // an unmasked request flag is set (HALT release)
    output logic        nmi_eu,         // NMI pin as a rising edge for the EU (INTM.ESNMI applied)
    input  logic        iack,           // the EU takes the request on irq
    input  logic        fint,           // FINT executed

    // ports
    input  logic  [7:0] p0_i,
    input  logic  [7:0] p1_i,
    input  logic  [7:0] p2_i,
    input  logic  [7:0] pt_i,
    output logic  [7:0] p0_o,
    output logic  [7:0] p0_oe,
    output logic  [7:0] p1_o,
    output logic  [7:0] p1_oe,
    output logic  [7:0] p2_o,
    output logic  [7:0] p2_oe,
    input  logic  [1:0] rxd,
    input  logic  [1:0] cts_i,
    output logic  [1:0] txd,
    output logic        cts0_o,         // CTS0 as reception clock output (I/O interface mode, RSCK = 1)
    output logic        cts0_oe,

    // DMA controller: master port of the bus unit, EU handshake
    output logic        pm_req,
    output logic        pm_wr,
    output logic        pm_word,
    output logic [19:0] pm_addr,
    output logic [15:0] pm_wdata,
    output logic        pm_nod,
    output logic        pm_ext,         // DMA: external only; macro service: SFR / internal RAM by address
    input  logic        pm_wst,         // the master cycle is in a wait state (macro service: t)
    input  logic        pm_rel,
    input  logic [15:0] pm_rdata,
    input  logic        pm_act,
    input  logic        pm_late,
    output logic        dwant,          // stop the EU at its next safe point
    output logic        drun,           // DMA runs (EU stopped, no code fetch)
    input  logic        dsafe,
    input  logic        op_pop,         // the EU takes an instruction's first byte (single-step mode: one instruction)
    input  logic        hldak,          // bus held (HLDAK)
    output logic        hldrq,          // HLDRQ pin (P27 control mode)
    input  logic        intak,          // INT acknowledge cycle (P13 = INTAK, active low, with PMC1.3)
    output logic        int_lv          // INT pin (P14 with PMC1.4), level, active high
);

// ---------------------------------------------------------------- register banks
// slot order (HW UM figure 3-2): 0 reserved, 1 vector PC, 2 PSW save, 3 PC save, 4 DS0, 5 SS, 6 PS, 7 DS1, 8 IY,
// 9 IX, 10 BP, 11 SP, 12 BW, 13 DW, 14 CW, 15 AW
function automatic logic [15:0] eu_slot(input logic [3:0] s, input logic [7:0][15:0] r, input logic [3:0][15:0] g);
    case (s)
        4'd4: eu_slot = g[3];  4'd5: eu_slot = g[2];  4'd6: eu_slot = g[1];  4'd7: eu_slot = g[0];
        4'd8: eu_slot = r[7];  4'd9: eu_slot = r[6];  4'd10: eu_slot = r[5]; 4'd11: eu_slot = r[4];
        4'd12: eu_slot = r[3]; 4'd13: eu_slot = r[2]; 4'd14: eu_slot = r[1]; 4'd15: eu_slot = r[0];
        default: eu_slot = 16'd0;
    endcase
endfunction

wire        ia_ram  = ia_en & ~ia_a[8];
wire  [2:0] ia_bank = ia_a[7:5];
wire  [3:0] ia_slot = ia_a[4:1];
wire        ia_cur  = (ia_bank == rb) & (ia_slot >= 4'd4);           // current bank register: EU flops
// bank port: the EU's, or the DMA controller's while it runs (the EU is stopped then)
logic        d_bpen, d_bpwr;
logic  [3:0] d_bpslot;
logic [15:0] d_bpwd;
wire         bq_en   = drun ? d_bpen : bp_en;
wire         bq_wr   = drun ? d_bpwr : bp_wr;
wire  [2:0]  bq_bank = drun ? d_bpbank : bp_bank;
wire  [3:0]  bq_slot = drun ? d_bpslot : bp_slot;
wire [15:0]  bq_wd   = drun ? d_bpwd : bp_wd;
wire        bq_cur  = (bq_bank == rb) & (bq_slot >= 4'd4);
assign ia_hold = bsw | bq_en;            // the slots' second read / write port is the EU's this clock

logic [15:0] eu_sv [16];                 // the current bank's register slots from the EU
always_comb for (int s = 0; s < 16; s++) eu_sv[s] = eu_slot(s[3:0], eu_r, eu_s);

// one 8 x 16 RAM per slot (async read, MLAB): port A = the bank being loaded (bsw_nb, slots 4-15), port B = the EU's
// bank port or a memory access; one write port: bank switch (old bank), bank port, or a memory byte (read-modify-write)
logic [15:0] sq_a [16];
logic [15:0] sq_b [16];
// read address: while DMA / macro service runs the slots are its own (the EU is stopped; DMA never accesses internal
// RAM; a macro service transfer hands them to the bus unit's internal path), so the select is registered state
logic       d_msx;                       // macro service transfer phase: its memory access may be internal RAM
logic [2:0] d_bpbank;
wire  [2:0] pb_bank = (drun & ~d_msx) ? d_bpbank : bp_en ? bp_bank : ia_bank;
wire  [3:0] pb_slot = (drun & ~d_msx) ? d_bpslot : bp_en ? bp_slot : ia_slot;
genvar g;
generate for (g = 0; g < 16; g++) begin : g_slot
    logic        we;
    logic  [2:0] wa;
    logic [15:0] wd;
    always_comb begin
        we = 1'b0; wa = rb; wd = eu_sv[g];
        if (bsw && g >= 4) begin we = 1'b1; wa = rb; wd = eu_sv[g]; end
        else if (bq_en & bq_wr & ~bq_cur & (bq_slot == g)) begin we = 1'b1; wa = bq_bank; wd = bq_wd; end
        else if (ia_ram & ia_wr & ~ia_cur & ~ia_hold & (ia_slot == g)) begin
            we = 1'b1; wa = ia_bank; wd = ia_a[0] ? {ia_wd, sq_b[g][7:0]} : {sq_b[g][15:8], ia_wd};
        end
    end
    // two copies, one per read port (an MLAB has one write and one read port)
    logic [15:0] qa;
    x86sv_v35slot ua (.clk(clk), .we(ce & we), .wa(wa), .wd(wd), .ra(bsw_nb), .rd(qa));
    x86sv_v35slot ub (.clk(clk), .we(ce & we), .wa(wa), .wd(wd), .ra(pb_bank), .rd(sq_b[g]));
    assign sq_a[g] = (g >= 4) ? qa : 16'd0;
end endgenerate

wire [15:0] ia_word = ia_cur ? eu_slot(ia_slot, eu_r, eu_s) : sq_b[ia_slot];
wire [15:0] bq_rd = bq_cur ? eu_slot(bq_slot, eu_r, eu_s) : sq_b[bq_slot];
assign bp_rd   = bq_rd;
always_comb begin
    for (int i = 0; i < 4; i++) ld_s[i] = sq_a[7 - i];      // DS1 PS SS DS0 = slots 7 6 5 4
    for (int i = 0; i < 8; i++) ld_r[i] = sq_a[15 - i];     // AW CW DW BW SP BP IX IY = 15..8
end

// a DMA service channel write to a current-bank register slot (channel 1 with RB = 0) goes to the EU
wire   d_xw    = drun & d_bpen & d_bpwr & bq_cur;
assign xw_en   = (ce & ia_ram & ia_wr & ia_cur & ~ia_hold) | (ce & d_xw);
assign xw_slot = d_xw ? d_bpslot : ia_slot;
assign xw_lane = d_xw ? 2'b11 : ia_a[0] ? 2'b10 : 2'b01;
assign xw_d    = d_xw ? d_bpwd : {ia_wd, ia_wd};

// ---------------------------------------------------------------- special function registers (HW UM table 3-4)
logic [7:0] r_p0, r_pm0, r_pmc0, r_p1, r_pm1, r_pmc1, r_p2, r_pm2, r_pmc2, r_pmt, r_intm;
logic [7:0] r_ems [3];
logic [7:0] r_exic [3];
logic [7:0] r_srms [2], r_stms [2], r_scm [2], r_scc [2], r_brg [2], r_seic [2], r_sric [2], r_stic [2];
logic [15:0] r_tm [2], r_md [2];
logic [7:0] r_tmc [2];
logic [7:0] r_tmms [3], r_tmic [3];
logic [7:0] r_dmac [2], r_dmam [2], r_dic [2];
logic [7:0] r_rfm, r_prc, r_tbic, r_ispr, r_idb;
logic [7:0] r_stbc = 8'h00;              // not initialized by RESET: 0 only at power-on (UM 12.1)
logic [15:0] r_wtc;

wire        sfr = ia_en & ia_a[8];
wire  [7:0] sa  = ia_a[7:0];
wire        sw  = ce & sfr & ia_wr & ~ia_hold;

// read
// access wait states (HW UM: DIC 6.3.3, TMIC 9.x, TMMS 9.3.2, TBIC 10.3: one each; TMC "up to six", rule not given: 0)
always_comb begin
    ia_w = 3'd0;
    if (ia_a[8]) case (ia_a[7:0])
        8'h94, 8'h95, 8'h96, 8'h9C, 8'h9D, 8'h9E, 8'hAC, 8'hAD, 8'hEC: ia_w = 3'd1;
        default: ia_w = 3'd0;
    endcase
end

always_comb begin
    ia_rd = 8'hFF;
    if (ia_ram) ia_rd = ia_a[0] ? ia_word[15:8] : ia_word[7:0];
    else if (ia_a[8]) case (sa)
        8'h00: ia_rd = (r_p0 & ~r_pm0) | (p0_i & r_pm0);
        8'h01: ia_rd = r_pm0;
        8'h02: ia_rd = r_pmc0;
        8'h08: ia_rd = (r_p1 & ~r_pm1) | (p1_i & r_pm1);
        8'h09: ia_rd = r_pm1;
        8'h0A: ia_rd = r_pmc1;
        8'h10: ia_rd = (r_p2 & ~r_pm2) | (p2_i & r_pm2);
        8'h11: ia_rd = r_pm2;
        8'h12: ia_rd = r_pmc2;
        8'h38: ia_rd = pt_i;
        8'h3B: ia_rd = r_pmt;
        8'h40: ia_rd = r_intm;
        8'h44, 8'h45, 8'h46: ia_rd = r_ems[sa[1:0]];
        8'h4C, 8'h4D, 8'h4E: ia_rd = r_exic[sa[1:0]] | ((sa[1:0] != 2'd0) ? 8'h07 : 8'h00);
        8'h60, 8'h70: ia_rd = s_rxb[sa[4]];
        8'h6B, 8'h7B: ia_rd = s_sce[sa[4]];
        8'h65, 8'h75: ia_rd = r_srms[sa[4]];
        8'h66, 8'h76: ia_rd = r_stms[sa[4]];
        8'h68, 8'h78: ia_rd = r_scm[sa[4]];
        8'h69, 8'h79: ia_rd = r_scc[sa[4]];
        8'h6A, 8'h7A: ia_rd = r_brg[sa[4]];
        8'h6C, 8'h7C: ia_rd = r_seic[sa[4]];
        8'h6D, 8'h7D: ia_rd = r_sric[sa[4]] | 8'h07;
        8'h6E, 8'h7E: ia_rd = r_stic[sa[4]] | 8'h07;
        8'h80: ia_rd = r_tm[0][7:0];  8'h81: ia_rd = r_tm[0][15:8];
        8'h82: ia_rd = r_md[0][7:0];  8'h83: ia_rd = r_md[0][15:8];
        8'h88: ia_rd = r_tm[1][7:0];  8'h89: ia_rd = r_tm[1][15:8];
        8'h8A: ia_rd = r_md[1][7:0];  8'h8B: ia_rd = r_md[1][15:8];
        8'h90, 8'h91: ia_rd = r_tmc[sa[0]];
        8'h94, 8'h95, 8'h96: ia_rd = r_tmms[sa[1:0]];
        8'h9C, 8'h9D, 8'h9E: ia_rd = r_tmic[sa[1:0]] | ((sa[1:0] != 2'd0) ? 8'h07 : 8'h00);
        8'hA0: ia_rd = r_dmac[0]; 8'hA1: ia_rd = r_dmam[0];
        8'hA2: ia_rd = r_dmac[1]; 8'hA3: ia_rd = r_dmam[1];
        8'hAC, 8'hAD: ia_rd = r_dic[sa[0]] | (sa[0] ? 8'h07 : 8'h00);
        8'hE0: ia_rd = r_stbc;
        8'hE1: ia_rd = r_rfm;
        8'hE8: ia_rd = r_wtc[7:0];
        8'hE9: ia_rd = r_wtc[15:8];
        8'hEA: ia_rd = {2'b00, eu_f01[1], 1'b0, eu_f01[0], 3'b000};
        8'hEB: ia_rd = r_prc;
        8'hEC: ia_rd = r_tbic;
        8'hFC: ia_rd = r_ispr;
        8'hFF: ia_rd = r_idb;
        default: ia_rd = 8'hFF;
    endcase
end
assign f01_we = sw & (sa == 8'hEA);
assign f01_wd = {ia_wd[5], ia_wd[3]};

assign idb    = r_idb;
assign ramen  = r_prc[6];
assign wtc    = r_wtc;
assign rdy_en = r_pmc1[7];
assign pck    = r_prc[1:0];
assign rfw    = r_rfm[3:2];

// ports (phase 2: port latches and modes; shared functions in later phases)
assign p0_o  = {r_pmc0[7] ? clko : r_p0[7], r_p0[6:0]};
assign p0_oe = (~r_pm0 & ~r_pmc0) | {r_pmc0[7], 7'd0};          // P07 control mode: CLKOUT
assign p1_o  = {r_p1[7], r_pmc1[6] ? s_sck0 : r_p1[6], r_pmc1[5] ? tout : r_p1[5], r_p1[4], r_pmc1[3] ? ~intak : r_p1[3],
                 r_p1[2:0]};
// P10-P13 input only in port mode; control outputs P13 INTAK, P15 TOUT, P16 SCK0
assign p1_oe = (~r_pm1 & ~r_pmc1 & 8'hF0) | {1'b0, r_pmc1[6], r_pmc1[5], 1'b0, r_pmc1[3], 3'd0};
assign int_lv = r_pmc1[4] & p1_i[4];
// P2 control mode (PMC2n = 1): P21 DMAAK0, P22 TC0, P24 DMAAK1, P25 TC1, P26 HLDAK out; P20 / P23 DMARQ, P27 HLDRQ in
logic [7:0] p2_ctl;
assign p2_o  = (r_p2 & ~r_pmc2) | (p2_ctl & r_pmc2);
assign p2_oe = (~r_pm2 & ~r_pmc2) | (r_pmc2 & 8'b0111_0110);
assign hldrq = r_pmc2[7] & p2_i[7];


// time base counter value (chapter 10; used by the timers' fCLK / 128)
logic [19:0] tbc;
wire  [19:0] tbn  = tbc + 20'd1;
wire  [19:0] tbup = ~tbc & tbn;                 // bits rising this clock (tap 2^(n+1) = bit n)

// ---------------------------------------------------------------- interrupt controller (HW UM chapter 4)
// sources (table 4-1): group (inter-group order for equal levels), vector, request control register
//   1 timer: INTTU0 28 TMIC0, INTTU1 29 TMIC1, INTTU2 30 TMIC2   2 DMA: INTD0 20 DIC0, INTD1 21 DIC1
//   3 external: INTP0 24 EXIC0, INTP1 25 EXIC1, INTP2 26 EXIC2   4 serial 0: INTSER0 12 SEIC0, INTSR0 13, INTST0 14
//   5 serial 1: INTSER1 16, INTSR1 17, INTST1 18                  6 time base: INTTB 31 TBIC (level fixed 7)
// IC register: IF 7, IMK 6, MS/INT 5, ENCS 4, PR 2-0 (PR only in the group's first register; others read 7)
localparam int NS = 15;
logic [7:0] icr [NS];
always_comb begin
    icr[0] = r_tmic[0]; icr[1] = r_tmic[1]; icr[2] = r_tmic[2]; icr[3] = r_dic[0]; icr[4] = r_dic[1];
    icr[5] = r_exic[0]; icr[6] = r_exic[1]; icr[7] = r_exic[2]; icr[8] = r_seic[0]; icr[9] = r_sric[0];
    icr[10] = r_stic[0]; icr[11] = r_seic[1]; icr[12] = r_sric[1]; icr[13] = r_stic[1]; icr[14] = r_tbic;
end
localparam logic [7:0] VEC [NS] = '{8'd28, 8'd29, 8'd30, 8'd20, 8'd21, 8'd24, 8'd25, 8'd26, 8'd12, 8'd13, 8'd14,
                                    8'd16, 8'd17, 8'd18, 8'd31};
wire  [2:0] lv_tu = r_tmic[0][2:0], lv_d = r_dic[0][2:0], lv_p = r_exic[0][2:0], lv_s0 = r_seic[0][2:0], lv_s1 = r_seic[1][2:0];
// highest priority in service: the lowest set ISPR bit (8 = none)
logic [3:0] hp;
always_comb begin
    hp = 4'd8;
    for (int i = 7; i >= 0; i--) if (r_ispr[i]) hp = i[3:0];
end
// selection: lowest level number among unmasked requests above the level in service; ties: table order (group,
// then source). Parallel form (timing): per group the first requesting source; per level the groups requesting at
// it; one priority encoder over the levels, then the first group at that level.
localparam int NG = 6;
localparam int GBASE [NG] = '{0, 3, 5, 8, 11, 14};
localparam int GLEN  [NG] = '{3, 2, 3, 3, 3, 1};
logic [NS-1:0] rq;
logic [NG-1:0] g_req;
logic  [3:0]   g_src [NG];
logic  [2:0]   g_lvl [NG];
always_comb begin
    for (int i = 0; i < NS; i++) rq[i] = icr[i][7] & ~icr[i][6];
    irq_any_c = 1'b0;                    // HALT release: not by a request for macro service (it returns to HALT)
    for (int i = 0; i < NS; i++) if (rq[i] & ~icr[i][5]) irq_any_c = 1'b1;
    g_lvl[0] = lv_tu; g_lvl[1] = lv_d; g_lvl[2] = lv_p; g_lvl[3] = lv_s0; g_lvl[4] = lv_s1; g_lvl[5] = 3'd7;
    for (int gi = 0; gi < NG; gi++) begin
        g_req[gi] = 1'b0; g_src[gi] = GBASE[gi][3:0];
        for (int k = GLEN[gi] - 1; k >= 0; k--) if (rq[GBASE[gi] + k]) begin g_req[gi] = 1'b1; g_src[gi] = 4'(GBASE[gi] + k); end
    end
end
logic [7:0] lv_hit;
logic [2:0] lv_grp [8];                 // first group requesting at each level
always_comb begin
    for (int l = 0; l < 8; l++) begin
        lv_hit[l] = 1'b0; lv_grp[l] = 3'd0;
        for (int gi = NG - 1; gi >= 0; gi--) if (g_req[gi] && g_lvl[gi] == l[2:0]) begin lv_hit[l] = 1'b1; lv_grp[l] = gi[2:0]; end
    end
end
logic       sel_v;
logic [3:0] sel_i;
logic [2:0] sel_l;
always_comb begin
    sel_v = 1'b0; sel_l = 3'd7; sel_i = 4'd0;
    for (int l = 7; l >= 0; l--) if (lv_hit[l]) begin sel_l = l[2:0]; sel_i = g_src[lv_grp[l]]; end
    sel_v = (|lv_hit) && ({1'b0, sel_l} < hp);
end
// the selection is registered (part of the acknowledge latency below)
logic       sel_vq;
logic [3:0] sel_iq;
logic [2:0] sel_lq;

// acknowledge latency: the request reaches the CPU 11 clocks after it is selected (UM 4.16.4 "11 to 27 + N", the
// lower bound; inferred)
logic [3:0] lat;
logic [3:0] lat_i;
wire        ms_sel = sel_vq & icr[sel_iq][5];       // macro service request (not delivered to the CPU as a vector)
logic       ms_q;                                   // ... ready for the macro service controller (same latency as irq)
logic [3:0] ms_i_q;
logic       ms_take, ms_end, ms_fin;                // accepted / done (fin: MSC = 0 or match: MS/INT cleared, IF kept)
// registered towards the CPU: selection register + 9 counted + this register = 11 clocks
logic       irq_q, irq_bs_q, irq_any_q;
logic [7:0] irq_vec_q;
logic [2:0] irq_lvl_q;
logic [3:0] irq_i_q;
logic       irq_any_c;
assign irq     = irq_q;
assign irq_bs  = irq_bs_q;
assign irq_vec = irq_vec_q;
assign irq_lvl = irq_lvl_q;
assign irq_any = irq_any_q;

// NMI (P10) and INTP0-2 (P11-P13): edge per INTM (ESNMI 0, ES0 2, ES1 4, ES2 6; 1 = rising); INTPn sets its
// request flag 6 clocks after the edge (UM 4.16.4); NMI to the EU as a rising edge (its acknowledge latency, 18
// clocks in UM 4.16.5, is not modelled)
assign nmi_eu = r_intm[0] ? p1_i[0] : ~p1_i[0];
logic [5:0] ip_d [3];
logic [2:0] ip_q;
wire  [2:0] ip_lv = {r_intm[6] ? p1_i[3] : ~p1_i[3], r_intm[4] ? p1_i[2] : ~p1_i[2], r_intm[2] ? p1_i[1] : ~p1_i[1]};
wire  [2:0] ip_set = {ip_d[2][5] & ~ip_q[2], ip_d[1][5] & ~ip_q[1], ip_d[0][5] & ~ip_q[0]};

// ---------------------------------------------------------------- timer unit (HW UM chapter 9)
// interval mode: TMn <- MDn at TSn = 1 (write), count down at fCLK / 6 or / 128, at 0 reload and set the flag
// (count value = setting value + 1; MAME counts MDn); timer 0 -> TMF0, timer 1 -> TMF1 and TMF2.
// one-shot (TMC0 MOD = 01): TM0 / MD0 count down at fCLK / 12 or / 128 from their value, stop at 0 (TS0 / MS0 cleared),
// TM0 -> TMF0, MD0 -> TMF1. Prescalers free-running from reset (phase inferred).
logic [2:0] pre6;
logic [3:0] pre12;
wire        tk6 = pre6 == 3'd5, tk12 = pre12 == 4'd11, tk128 = tbup[6];
wire        os0 = r_tmc[0][1:0] == 2'b01;
wire        t0k = os0 ? (r_tmc[0][6] ? tk128 : tk12) : (r_tmc[0][6] ? tk128 : tk6);
wire        m0k = r_tmc[0][4] ? tk128 : tk12;
wire        t1k = r_tmc[1][6] ? tk128 : tk6;
logic       tmf0, tmf1, tmf2, tout;
always_comb begin
    tmf0 = r_tmc[0][7] & t0k & (r_tm[0] == 16'd0);
    tmf1 = (os0 & r_tmc[0][5] & m0k & (r_md[0] == 16'd0)) | (r_tmc[1][7] & t1k & (r_tm[1] == 16'd0));
    tmf2 = r_tmc[1][7] & t1k & (r_tm[1] == 16'd0);
end


// ---------------------------------------------------------------- DMA controller (HW UM chapter 6)
// Two channels: DMAM / DMAC (SFR), DIC (interrupt controller), service channel in bank 0 slots 4c .. 4c + 3 (SAR, DAR,
// SARH : DARH, TC; UM 6.4). A request (DMARQ rising edge, TDMA with EDMA; demand release: DMARQ level) is seen 14
// clocks later (UM 6.6.2: 14 + N clocks to the microprogram); the controller then stops the EU at a safe point
// (instruction boundary, REP element, HALT), counts the microprogram, runs the bus cycles on the master port (always
// external, UM 6.2) and the internal clocks after them, and releases the EU. Counts from UM 6.6.2 (W = the cycles' own
// waits): microprogram 13 (one transfer 15, last 14); after the cycles single-step 4 (last 7), burst 6 between / 8
// last, one transfer 0 (last 4), demand release 11 between (DMARQ still high) / 4 last. No MAME model: inferred from
// the UM, flagged in REPORT. Channel 0 before channel 1.
localparam logic [2:0] DS_IDLE = 3'd0, DS_WANT = 3'd1, DS_MP = 3'd2, DS_BUS = 3'd3, DS_GAP = 3'd4, DS_MS = 3'd5;
// request seen -> ready count: edge sampled (1) + DLAT + IDLE (1) = 14 to the microprogram's first clock, which is the
// WANT clock in which the EU stops at its safe point (the EU loses exactly the microprogram + transfer clocks)
localparam logic [3:0] DLAT = 4'd13;
logic [2:0]  d_st;
logic        d_ch;                       // channel of the current run
logic [1:0]  drq_q;
wire  [1:0]  drq_in = {r_pmc2[3] & p2_i[3], r_pmc2[0] & p2_i[0]};   // port mode: the request reads low
logic [3:0]  ddl [2];                    // request latency (0 idle, 1 .. DLAT = ready)
logic [1:0]  d_ssw;                      // single-step: next transfer after one instruction
logic [4:0]  d_ec;                       // microprogram / gap clock count
logic [15:0] d_sar, d_dar, d_tc, d_wd;
logic  [7:0] d_sh, d_dh;
logic        d_ph;                       // memory to memory: 0 read, 1 write
logic        d_req;                      // master request outstanding
logic  [1:0] d_wb;                       // service channel write-back step (0 .. 2, 3 = done)
logic        d_cont;                     // demand release: DMARQ still high at the end of the transfer
// macro service (HW UM 4.5.3, 4.5.4; times UM p.130): the same controller, started by the interrupt controller
logic        d_ms;                       // this run is a macro service
logic  [3:0] d_msi;                      // its interrupt source
logic  [7:0] d_mctl;                     // its macro service control register (MSM2-0, DIR, 0, CH2-0)
logic  [7:0] d_msc, d_sfrp, d_schr;
logic [15:0] d_msp, d_mss;
logic  [5:0] d_mec;                      // macro service clock count (paused in memory wait states: + t)
function automatic logic [7:0] msctl(input logic [3:0] i, input logic [7:0] tm0, input logic [7:0] tm1, input logic [7:0] tm2,
                                     input logic [7:0] e0, input logic [7:0] e1, input logic [7:0] e2, input logic [7:0] sr0,
                                     input logic [7:0] st0, input logic [7:0] sr1, input logic [7:0] st1);
    case (i)
        4'd0: msctl = tm0; 4'd1: msctl = tm1; 4'd2: msctl = tm2; 4'd5: msctl = e0; 4'd6: msctl = e1; 4'd7: msctl = e2;
        4'd9: msctl = sr0; 4'd10: msctl = st0; 4'd12: msctl = sr1; 4'd13: msctl = st1; default: msctl = 8'h00;
    endcase
endfunction
wire         m_dir  = d_mctl[4];                                         // 1: SFR -> memory
wire         m_wd   = d_mctl[7:5] == 3'b001;                             // normal mode, 16-bit
wire         m_chr  = d_mctl[7];                                         // character search (100)
wire  [19:0] m_mem  = {d_mss, 4'h0} + {4'h0, d_msp};
wire  [19:0] m_sfr  = {r_idb, 4'hF, d_sfrp};
wire  [7:0]  m_nmsc = d_msc - 8'd1;
wire         m_fin  = (m_nmsc == 8'd0) | (m_chr & (d_wd[7:0] == d_schr));
wire  [5:0]  m_tot  = m_chr ? (m_dir ? (r_prc[6] ? 6'd38 : 6'd35) : 6'd28) :
                              (m_dir ? (r_prc[6] ? 6'd22 : 6'd21) : (r_prc[6] ? 6'd25 : 6'd20));
wire  [2:0]  d_md   = r_dmam[d_ch][7:5];
wire         d_w    = r_dmam[d_ch][4];
wire         d_mm   = (d_md == 3'd0) | (d_md == 3'd4);                   // single-step / burst: memory to memory
wire         d_iom  = (d_md == 3'd1) | (d_md == 3'd5);                   // I/O to memory: one write cycle, bus to the device
wire         d_last = d_tc == 16'd1;
wire  [15:0] d_stp  = d_w ? 16'd2 : 16'd1;
function automatic logic [15:0] dupd(input logic [15:0] a, input logic [1:0] m, input logic [15:0] st);
    dupd = (m == 2'b01) ? a + st : (m == 2'b10) ? a - st : a;
endfunction
wire  [15:0] n_sar  = dupd(d_sar, r_dmac[d_ch][1:0], d_stp);
wire  [15:0] n_dar  = dupd(d_dar, r_dmac[d_ch][5:4], d_stp);
wire  [15:0] n_tc   = d_tc - 16'd1;
wire  [19:0] a_src  = {d_sh, 12'h000} + {4'h0, d_sar};
wire  [19:0] a_dst  = {d_dh, 12'h000} + {4'h0, d_dar};
wire         d_chn  = ~d_ms & d_mm & ~d_ph;                              // the read's release starts the write
wire         d_done = (d_st == DS_BUS) & d_req & pm_rel & ~d_chn;        // the transfer's last cycle releases
wire  [4:0]  d_mpn  = ((d_md == 3'd5) | (d_md == 3'd6)) ? (d_last ? 5'd14 : 5'd15) : 5'd13;
logic [4:0]  d_gap;
always_comb case (d_md)
    3'd0:       d_gap = d_last ? 5'd7 : 5'd4;
    3'd4:       d_gap = d_last ? 5'd8 : 5'd6;
    3'd5, 3'd6: d_gap = d_last ? 5'd4 : 5'd0;
    default:    d_gap = d_last ? 5'd4 : (drq_in[d_ch] ? 5'd11 : 5'd0);
endcase
logic [1:0]  d_rdy;
always_comb for (int c = 0; c < 2; c++)
    d_rdy[c] = (ddl[c] == DLAT) & r_dmam[c][3] & (r_dmam[c][7:5] != 3'd3) & (r_dmam[c][7:5] != 3'd7);
assign dwant    = (d_st == DS_WANT);
assign drun     = (d_st == DS_MP) | (d_st == DS_BUS) | (d_st == DS_GAP) | (d_st == DS_MS);
assign pm_req   = d_req & ~(pm_rel & ~d_chn);
assign pm_wr    = d_ms ? d_ph : (d_ph | (pm_rel & d_chn) | d_iom);
assign pm_addr  = d_ms ? ((d_ph ^ m_dir) ? m_sfr : m_mem) : (d_ph | (pm_rel & d_chn) | d_iom) ? a_dst : a_src;
assign pm_wdata = d_ph ? d_wd : pm_rdata;
assign pm_word  = d_ms ? m_wd : d_w;
assign pm_nod   = ~d_ms & d_iom;
assign pm_ext   = ~d_ms;
assign ms_take  = (d_st == DS_IDLE) & ms_q;
assign ms_end   = (d_st == DS_MS) & (d_mec >= m_tot) & ~d_req & (d_wb == 2'd3) & d_msx;
assign ms_fin   = m_fin;
always_comb begin
    d_bpen = 1'b0; d_bpwr = 1'b0; d_bpslot = {1'b0, d_ch, 2'b00}; d_bpwd = 16'd0;
    if (d_st == DS_MS) begin                 // channel CH: bank CH2, slots CH1-0 x 4 (MSC/SFRP, SCHR, MSP, MSS)
        d_bpslot = {d_mctl[1:0], 2'b00};
        if (d_mec >= 6'd2 && d_mec <= 6'd5) begin d_bpen = 1'b1; d_bpslot = {d_mctl[1:0], d_mec[1:0] - 2'd2}; end
        else if (d_msx & ~d_req & (d_wb != 2'd3)) begin
            d_bpen = 1'b1; d_bpwr = 1'b1;
            if (d_wb == 2'd0) begin d_bpslot = {d_mctl[1:0], 2'd0}; d_bpwd = {d_sfrp, m_nmsc}; end
            else begin d_bpslot = {d_mctl[1:0], 2'd2}; d_bpwd = d_msp + (m_wd ? 16'd2 : 16'd1); end
        end
    end
    else if (d_st == DS_MP && d_ec >= 5'd2 && d_ec <= 5'd5) begin d_bpen = 1'b1; d_bpslot = {1'b0, d_ch, d_ec[1:0] - 2'd2}; end
    else if (d_st == DS_BUS && d_wb != 2'd3) begin
        d_bpen = 1'b1; d_bpwr = 1'b1;
        case (d_wb)
            2'd0: begin d_bpslot = {1'b0, d_ch, 2'd0}; d_bpwd = n_sar; end
            2'd1: begin d_bpslot = {1'b0, d_ch, 2'd1}; d_bpwd = n_dar; end
            default: begin d_bpslot = {1'b0, d_ch, 2'd3}; d_bpwd = n_tc; end
        endcase
    end
end
// pins: DMAAK during an I/O <-> memory cycle, TC in the last transfer's last cycle (TAW / TW / T3: 1 + W clocks)
always_comb begin
    p2_ctl = 8'hFF;
    p2_ctl[1] = ~((d_st == DS_BUS) & ~d_mm & pm_act & ~d_ch);   // (DS_BUS is DMA only)
    p2_ctl[4] = ~((d_st == DS_BUS) & ~d_mm & pm_act & d_ch);
    p2_ctl[2] = ~((d_st == DS_BUS) & d_last & (d_ph | ~d_mm) & pm_late & ~d_ch);
    p2_ctl[5] = ~((d_st == DS_BUS) & d_last & (d_ph | ~d_mm) & pm_late & d_ch);
    p2_ctl[6] = ~hldak;
end
logic [1:0] d_fin;                       // TC reached 0 on channel c: EDMA cleared, DF set
wire        d_end = (d_done & (d_gap == 5'd0)) | ((d_st == DS_GAP) & (d_ec == 5'd1));
always_ff @(posedge clk) begin
    if (reset) begin
        d_st <= DS_IDLE; d_ch <= 1'b0; drq_q <= 2'b00; ddl[0] <= 4'd0; ddl[1] <= 4'd0; d_ssw <= 2'b00; d_ec <= 5'd0;
        d_sar <= 16'd0; d_dar <= 16'd0; d_tc <= 16'd0; d_wd <= 16'd0; d_sh <= 8'd0; d_dh <= 8'd0; d_ph <= 1'b0; d_req <= 1'b0;
        d_wb <= 2'd3; d_cont <= 1'b0; d_fin <= 2'b00;
        d_ms <= 1'b0; d_msi <= 4'd0; d_mctl <= 8'd0; d_msc <= 8'd0; d_sfrp <= 8'd0; d_schr <= 8'd0; d_msp <= 16'd0;
        d_mss <= 16'd0; d_mec <= 6'd0; d_msx <= 1'b0; d_bpbank <= 3'd0;
    end else if (ce) begin
        drq_q <= drq_in;
        d_fin <= 2'b00;
        for (int c = 0; c < 2; c++) begin
            // a start: DMARQ rising edge (every mode), TDMA (single-step / burst, written with EDMA = 1)
            if (sw & (sa == (c[0] ? 8'hA3 : 8'hA1)) & ia_wd[3] & ia_wd[2] & ~ia_wd[5] & ~ia_wd[6]) ddl[c] <= 4'd1;
            else if (~r_dmam[c][3]) begin ddl[c] <= 4'd0; d_ssw[c] <= 1'b0; end   // EDMA = 0: requests are not held
            else if (drq_in[c] & ~drq_q[c] & ~(drun & (d_ch == c[0]))) ddl[c] <= 4'd1;
            else if (d_ssw[c] & op_pop) begin d_ssw[c] <= 1'b0; ddl[c] <= DLAT; end
            else if (ddl[c] != 4'd0 && ddl[c] != DLAT) ddl[c] <= ddl[c] + 4'd1;
        end
        case (d_st)
            // a macro service (an interrupt service microprogram) goes before a DMA request (UM 6.6.2 caution 2)
            DS_IDLE: if (ms_q) begin
                         d_ms <= 1'b1; d_msi <= ms_i_q; d_st <= DS_WANT; d_bpbank <= 3'd0;
                         d_mctl <= msctl(ms_i_q, r_tmms[0], r_tmms[1], r_tmms[2], r_ems[0], r_ems[1], r_ems[2],
                                         r_srms[0], r_stms[0], r_srms[1], r_stms[1]);
                     end
                     else if (d_rdy[0]) begin d_ms <= 1'b0; d_ch <= 1'b0; d_st <= DS_WANT; d_bpbank <= 3'd0; end
                     else if (d_rdy[1]) begin d_ms <= 1'b0; d_ch <= 1'b1; d_st <= DS_WANT; d_bpbank <= 3'd0; end
            DS_WANT: if (d_ms) begin
                         d_bpbank <= {2'b00, d_mctl[2]};
                         if (dsafe) begin d_st <= DS_MS; d_mec <= 6'd2; d_msx <= 1'b0; d_wb <= 2'd0; end
                     end
                     else if (~d_rdy[d_ch]) d_st <= DS_IDLE;
                     else if (dsafe) begin d_st <= DS_MP; d_ec <= 5'd2; ddl[d_ch] <= 4'd0; end   // this clock = 1
            DS_MS: begin
                if (~(pm_wst & d_req & ((d_ph ^ m_dir) == 1'b0))) d_mec <= d_mec + 6'd1;   // memory waits: + t
                case (d_mec)
                    6'd2: begin d_msc <= bq_rd[7:0]; d_sfrp <= bq_rd[15:8]; end
                    6'd3: d_schr <= bq_rd[7:0];
                    6'd4: d_msp <= bq_rd;
                    6'd5: begin d_mss <= bq_rd; d_req <= 1'b1; d_ph <= 1'b0; d_msx <= 1'b1; end
                    default: ;
                endcase
                if (d_req & pm_rel) begin
                    if (~d_ph) begin d_ph <= 1'b1; d_wd <= pm_rdata; end                  // source read -> write
                    else begin d_req <= 1'b0; d_ph <= 1'b0; end
                end
                if (d_msx & ~d_req & (d_wb != 2'd3)) d_wb <= d_wb + 2'd1;              // MSC / SFRP, MSP
                if (ms_end) begin d_st <= DS_IDLE; d_ms <= 1'b0; d_msx <= 1'b0; d_bpbank <= 3'd0; end
            end
            DS_MP: begin
                d_ec <= d_ec + 5'd1;
                case (d_ec)
                    5'd2: d_sar <= bq_rd;
                    5'd3: d_dar <= bq_rd;
                    5'd4: begin d_dh <= bq_rd[7:0]; d_sh <= bq_rd[15:8]; end
                    5'd5: d_tc <= bq_rd;
                    default: ;
                endcase
                // the request is up in the last microprogram clock, so T1 is the first clock after it
                if (d_ec >= 5'd6 && d_ec + 5'd1 == d_mpn) d_req <= 1'b1;
                if (d_ec >= 5'd6 && d_ec == d_mpn) begin d_st <= DS_BUS; d_ph <= 1'b0; d_wb <= 2'd0; end
            end
            DS_BUS: begin
                if (d_wb != 2'd3) d_wb <= d_wb + 2'd1;
                if (d_req & pm_rel) begin
                    if (d_chn) begin d_ph <= 1'b1; d_wd <= pm_rdata; end
                    else begin
                        d_req <= 1'b0; d_ph <= 1'b0;
                        d_sar <= n_sar; d_dar <= n_dar; d_tc <= n_tc;
                        d_cont <= drq_in[d_ch];
                        if (d_gap != 5'd0) begin d_st <= DS_GAP; d_ec <= d_gap; end
                    end
                end
            end
            DS_GAP: begin
                d_ec <= d_ec - 5'd1;
                // a following transfer's request is up in the last gap clock
                if ((d_ec == 5'd2) & (d_tc != 16'd0) & ((d_md == 3'd4) | (((d_md == 3'd1) | (d_md == 3'd2)) & d_cont)))
                    d_req <= 1'b1;
            end
            default: d_st <= DS_IDLE;
        endcase
        // end of a transfer (after its internal clocks): finish, next transfer, or release the EU
        if (d_end) begin
            if (d_done ? d_last : (d_tc == 16'd0)) begin d_fin[d_ch] <= 1'b1; d_st <= DS_IDLE; end
            else if (~d_done & ((d_md == 3'd4) | (((d_md == 3'd1) | (d_md == 3'd2)) & d_cont))) begin
                d_st <= DS_BUS; d_ph <= 1'b0; d_wb <= 2'd0;                   // request already up (last gap clock)
            end else begin
                d_st <= DS_IDLE;
                if (d_md == 3'd0) d_ssw[d_ch] <= 1'b1;
            end
        end
    end
end


// ---------------------------------------------------------------- serial interface (HW UM chapter 11)
logic [7:0] s_rxb [2], s_sce [2];
logic [1:0] s_stf, s_srf, s_sef, s_tskc;
logic       s_sck0, s_sck1, s_rck_o, s_rck_oe, s_rck1_o, s_rck1_oe;
wire        sr_rd  = ce & sfr & ~ia_wr & ~ia_hold;
function automatic logic stap(input logic [3:0] n, input logic [19:0] up);
    stap = up[(n > 4'd8) ? 5'd8 : {1'b0, n}];   // BRG input clock fCLK / 2^(n + 1) = time base bit n (SCC PRS3-0)
endfunction
x86sv_v35sio #(.IOM(1'b1)) u_sio0 (
    .clk(clk), .ce(ce), .reset(reset), .scm(r_scm[0]), .brg(r_brg[0]), .tick(stap(r_scc[0][3:0], tbup)),
    .txb_we(sw & (sa == 8'h62)), .txb_d(ia_wd), .rxb_re(sr_rd & (sa == 8'h60)), .scc_we(sw & (sa == 8'h69)),
    .tsk_we(sw & (sa == 8'h68) & (ia_wd[1:0] == 2'b00) & ia_wd[3] & ia_wd[2]), .rxd(rxd[0]), .cts(cts_i[0]), .txd(txd[0]), .sck(s_sck0),
    .rck_o(s_rck_o), .rck_oe(s_rck_oe), .stf_set(s_stf[0]), .srf_set(s_srf[0]), .sef_set(s_sef[0]), .tsk_clr(s_tskc[0]),
    .rxb(s_rxb[0]), .sce(s_sce[0])
);
x86sv_v35sio #(.IOM(1'b0)) u_sio1 (
    .clk(clk), .ce(ce), .reset(reset), .scm(r_scm[1]), .brg(r_brg[1]), .tick(stap(r_scc[1][3:0], tbup)),
    .txb_we(sw & (sa == 8'h72)), .txb_d(ia_wd), .rxb_re(sr_rd & (sa == 8'h70)), .scc_we(1'b0),
    .tsk_we(1'b0), .rxd(rxd[1]), .cts(cts_i[1]), .txd(txd[1]), .sck(s_sck1),
    .rck_o(s_rck1_o), .rck_oe(s_rck1_oe), .stf_set(s_stf[1]), .srf_set(s_srf[1]), .sef_set(s_sef[1]), .tsk_clr(s_tskc[1]),
    .rxb(s_rxb[1]), .sce(s_sce[1])
);
assign cts0_o  = s_rck_o;
assign cts0_oe = s_rck_oe;

// ---------------------------------------------------------------- time base counter (HW UM chapter 10)
logic [1:0]  tb_sel;
always_comb case (r_prc[3:2])
    2'd0: tb_sel = 2'd0; 2'd1: tb_sel = 2'd1; 2'd2: tb_sel = 2'd2; default: tb_sel = 2'd3;
endcase
wire tb_tap = (tb_sel == 2'd0) ? tbup[9] : (tb_sel == 2'd1) ? tbup[12] : (tb_sel == 2'd2) ? tbup[15] : tbup[19];
assign tb_irq  = ce & tb_tap;
assign tb_half = tb_tap;
always_ff @(posedge clk) begin
    if (reset) tbc <= 20'd0;
    else if (ce_tb) tbc <= tb_clr ? 20'd0 : tbn;
end
assign rf_req  = ce & r_rfm[4] & tbup[3 + r_rfm[1:0]];      // refresh interval 2^(4 + RFT) / fCLK

always_ff @(posedge clk) begin
    if (reset) begin
        r_p0 <= 8'h00; r_pm0 <= 8'hFF; r_pmc0 <= 8'h00; r_p1 <= 8'h00; r_pm1 <= 8'hFF; r_pmc1 <= 8'h00;
        r_p2 <= 8'h00; r_pm2 <= 8'hFF; r_pmc2 <= 8'h00; r_pmt <= 8'h00; r_intm <= 8'h00;
        for (int i = 0; i < 3; i++) begin r_ems[i] <= 8'h00; r_exic[i] <= 8'h47; r_tmms[i] <= 8'h00; r_tmic[i] <= 8'h47; end
        for (int i = 0; i < 2; i++) begin
            r_srms[i] <= 8'h00; r_stms[i] <= 8'h00; r_scm[i] <= 8'h00; r_scc[i] <= 8'h00; r_brg[i] <= 8'h00;
            r_seic[i] <= 8'h47; r_sric[i] <= 8'h47; r_stic[i] <= 8'h47; r_tm[i] <= 16'd0; r_md[i] <= 16'd0;
            r_tmc[i] <= 8'h00; r_dmac[i] <= 8'h00; r_dmam[i] <= 8'h00; r_dic[i] <= 8'h47;
        end
        tout <= 1'b0;
        r_rfm <= 8'hFC; r_wtc <= 16'hFFFF; r_prc <= 8'h4E; r_tbic <= 8'h47; r_ispr <= 8'h00;
        r_idb <= 8'hFF;
        lat <= 4'd0; lat_i <= 4'd0; ip_q <= 3'd0; irq_q <= 1'b0; irq_bs_q <= 1'b0; irq_vec_q <= 8'd0; irq_lvl_q <= 3'd0;
        irq_i_q <= 4'd0; irq_any_q <= 1'b0; ms_q <= 1'b0; ms_i_q <= 4'd0; sel_vq <= 1'b0; sel_iq <= 4'd0; sel_lq <= 3'd7; for (int i = 0; i < 3; i++) ip_d[i] <= 6'd0;
        pre6 <= 3'd0; pre12 <= 4'd0;
    end else if (ce) begin
        if (tb_tap) r_tbic[7] <= 1'b1;
        // interrupt controller
        sel_vq <= sel_v & ~iack; sel_iq <= sel_i; sel_lq <= sel_l;
        if (!sel_vq || lat_i != sel_iq) begin lat <= 4'd0; lat_i <= sel_iq; end
        else if (lat != 4'd9) lat <= lat + 4'd1;
        irq_q <= sel_vq & ~ms_sel & (lat == 4'd9) & (lat_i == sel_iq) & ~iack;
        ms_q <= sel_vq & ms_sel & (lat == 4'd9) & (lat_i == sel_iq) & ~ms_take & ~ms_q & ~d_ms;
        ms_i_q <= sel_iq;
        if (ms_take | ms_end) begin lat <= 4'd0; ms_q <= 1'b0; end
        if (ms_end) case (d_msi)
            4'd0: if (ms_fin) r_tmic[0][5] <= 1'b0; else r_tmic[0][7] <= 1'b0;
            4'd1: if (ms_fin) r_tmic[1][5] <= 1'b0; else r_tmic[1][7] <= 1'b0;
            4'd2: if (ms_fin) r_tmic[2][5] <= 1'b0; else r_tmic[2][7] <= 1'b0;
            4'd5: if (ms_fin) r_exic[0][5] <= 1'b0; else r_exic[0][7] <= 1'b0;
            4'd6: if (ms_fin) r_exic[1][5] <= 1'b0; else r_exic[1][7] <= 1'b0;
            4'd7: if (ms_fin) r_exic[2][5] <= 1'b0; else r_exic[2][7] <= 1'b0;
            4'd9: if (ms_fin) r_sric[0][5] <= 1'b0; else r_sric[0][7] <= 1'b0;
            4'd10: if (ms_fin) r_stic[0][5] <= 1'b0; else r_stic[0][7] <= 1'b0;
            4'd12: if (ms_fin) r_sric[1][5] <= 1'b0; else r_sric[1][7] <= 1'b0;
            4'd13: if (ms_fin) r_stic[1][5] <= 1'b0; else r_stic[1][7] <= 1'b0;
            default: ;
        endcase
        irq_bs_q <= icr[sel_iq][4]; irq_vec_q <= VEC[sel_iq]; irq_lvl_q <= sel_lq; irq_i_q <= sel_iq;
        irq_any_q <= irq_any_c;
        for (int i = 0; i < 3; i++) ip_d[i] <= {ip_d[i][4:0], ip_lv[i]};
        ip_q <= {ip_d[2][5], ip_d[1][5], ip_d[0][5]};
        for (int i = 0; i < 3; i++) if (ip_set[i]) r_exic[i][7] <= 1'b1;
        if (iack) begin
            r_ispr[irq_lvl_q] <= 1'b1;
            lat <= 4'd0;
            case (irq_i_q)
                4'd0: r_tmic[0][7] <= 1'b0;  4'd1: r_tmic[1][7] <= 1'b0;  4'd2: r_tmic[2][7] <= 1'b0;
                4'd3: r_dic[0][7] <= 1'b0;   4'd4: r_dic[1][7] <= 1'b0;
                4'd5: r_exic[0][7] <= 1'b0;  4'd6: r_exic[1][7] <= 1'b0;  4'd7: r_exic[2][7] <= 1'b0;
                4'd8: r_seic[0][7] <= 1'b0;  4'd9: r_sric[0][7] <= 1'b0;  4'd10: r_stic[0][7] <= 1'b0;
                4'd11: r_seic[1][7] <= 1'b0; 4'd12: r_sric[1][7] <= 1'b0; 4'd13: r_stic[1][7] <= 1'b0;
                default: r_tbic[7] <= 1'b0;
            endcase
        end
        if (fint) for (int i = 7; i >= 0; i--) if (r_ispr[i] && (r_ispr & ((8'd1 << i) - 8'd1)) == 8'd0) r_ispr[i] <= 1'b0;
        // timers
        pre6 <= tk6 ? 3'd0 : pre6 + 3'd1;
        pre12 <= tk12 ? 4'd0 : pre12 + 4'd1;
        if (r_tmc[0][7] & t0k) begin
            if (r_tm[0] != 16'd0) r_tm[0] <= r_tm[0] - 16'd1;
            else if (os0) r_tmc[0][7] <= 1'b0;
            else r_tm[0] <= r_md[0];
        end
        if (os0 & r_tmc[0][5] & m0k) begin
            if (r_md[0] != 16'd0) r_md[0] <= r_md[0] - 16'd1;
            else r_tmc[0][5] <= 1'b0;
        end
        if (r_tmc[1][7] & t1k) r_tm[1] <= (r_tm[1] != 16'd0) ? r_tm[1] - 16'd1 : r_md[1];
        if (tmf0) begin r_tmic[0][7] <= 1'b1; if (r_tmc[0][3]) tout <= ~tout; end
        if (tmf1) r_tmic[1][7] <= 1'b1;
        if (tmf2) r_tmic[2][7] <= 1'b1;
        for (int c = 0; c < 2; c++) if (d_fin[c]) begin r_dmam[c][3] <= 1'b0; r_dic[c][7] <= 1'b1; end
        for (int c = 0; c < 2; c++) begin
            if (s_stf[c]) r_stic[c][7] <= 1'b1;
            if (s_srf[c]) r_sric[c][7] <= 1'b1;
            if (s_sef[c]) r_seic[c][7] <= 1'b1;
        end
        if (sw) case (sa)
            8'h00: r_p0 <= ia_wd;   8'h01: r_pm0 <= ia_wd;  8'h02: r_pmc0 <= ia_wd;
            8'h08: r_p1 <= ia_wd;   8'h09: r_pm1 <= ia_wd;  8'h0A: r_pmc1 <= ia_wd;
            8'h10: r_p2 <= ia_wd;   8'h11: r_pm2 <= ia_wd;  8'h12: r_pmc2 <= ia_wd;
            8'h3B: r_pmt <= ia_wd;
            8'h40: r_intm <= ia_wd;
            8'h44, 8'h45, 8'h46: r_ems[sa[1:0]] <= ia_wd;
            8'h4C, 8'h4D, 8'h4E: r_exic[sa[1:0]] <= {ia_wd[7:4], 1'b0, (sa[1:0] == 2'd0) ? ia_wd[2:0] : 3'd7};
            8'h65, 8'h75: r_srms[sa[4]] <= ia_wd;
            8'h66, 8'h76: r_stms[sa[4]] <= ia_wd;
            8'h68, 8'h78: r_scm[sa[4]] <= sa[4] ? ia_wd : {ia_wd[7:4], 1'b0, ia_wd[2:0]} | {4'd0, ia_wd[3] & (ia_wd[1:0] != 2'b00), 3'd0};
            8'h69, 8'h79: r_scc[sa[4]] <= ia_wd;
            8'h6A, 8'h7A: r_brg[sa[4]] <= ia_wd;
            8'h6C, 8'h7C: r_seic[sa[4]] <= {ia_wd[7:6], 1'b0, ia_wd[4], 1'b0, ia_wd[2:0]};   // no MS/INT bit
            8'h6D, 8'h7D: r_sric[sa[4]] <= {ia_wd[7:4], 4'b0111};
            8'h6E, 8'h7E: r_stic[sa[4]] <= {ia_wd[7:4], 4'b0111};
            8'h80: r_tm[0][7:0] <= ia_wd;  8'h81: r_tm[0][15:8] <= ia_wd;
            8'h82: r_md[0][7:0] <= ia_wd;  8'h83: r_md[0][15:8] <= ia_wd;
            8'h88: r_tm[1][7:0] <= ia_wd;  8'h89: r_tm[1][15:8] <= ia_wd;
            8'h8A: r_md[1][7:0] <= ia_wd;  8'h8B: r_md[1][15:8] <= ia_wd;
            8'h90: begin
                r_tmc[0] <= ia_wd;
                if (ia_wd[7] & (ia_wd[1:0] == 2'b00)) r_tm[0] <= r_md[0];          // interval: TS0 = 1 loads MD0
                if (~ia_wd[3]) tout <= ia_wd[2];                                    // ENTO = 0: TOUT inactive (ALV)
                else if (ia_wd[7] & (ia_wd[1:0] == 2'b01)) tout <= ~ia_wd[2];      // one-shot start
            end
            8'h91: begin r_tmc[1] <= {ia_wd[7:6], 6'd0}; if (ia_wd[7]) r_tm[1] <= r_md[1]; end
            8'h94, 8'h95, 8'h96: r_tmms[sa[1:0]] <= ia_wd;
            8'h9C, 8'h9D, 8'h9E: r_tmic[sa[1:0]] <= {ia_wd[7:4], 1'b0, (sa[1:0] == 2'd0) ? ia_wd[2:0] : 3'd7};
            8'hA0: r_dmac[0] <= ia_wd & 8'h33; 8'hA1: r_dmam[0] <= {ia_wd[7:3], 3'b000};   // TDMA reads 0
            8'hA2: r_dmac[1] <= ia_wd & 8'h33; 8'hA3: r_dmam[1] <= {ia_wd[7:3], 3'b000};
            8'hAC, 8'hAD: r_dic[sa[0]] <= {ia_wd[7:6], 1'b0, ia_wd[4], 1'b0, sa[0] ? 3'd7 : ia_wd[2:0]};   // no MS/INT
            8'hE0: r_stbc <= {7'd0, r_stbc[0] | ia_wd[0]};       // SBF: set by an instruction only (UM 12.1)
            8'hE1: r_rfm <= ia_wd;
            8'hE8: r_wtc[7:0] <= ia_wd;
            8'hE9: r_wtc[15:8] <= ia_wd;
            8'hEB: r_prc <= {1'b0, ia_wd[6], 2'b00, ia_wd[3:0]};
            8'hEC: r_tbic <= {ia_wd[7:6], 3'b000, 3'b111};
            8'hFF: r_idb <= ia_wd;
            default: ;
        endcase
    end
end

endmodule

// one register slot over the eight banks: 8 x 16, asynchronous read (MLAB)
module x86sv_v35slot (
    input  logic        clk,
    input  logic        we,
    input  logic  [2:0] wa,
    input  logic [15:0] wd,
    input  logic  [2:0] ra,
    output logic [15:0] rd
);
(* ramstyle = "MLAB, no_rw_check" *) logic [15:0] m [8];
always_ff @(posedge clk) if (we) m[wa] <= wd;
assign rd = m[ra];
endmodule

// one serial channel (HW UM chapter 11): asynchronous mode (start, 7 / 8 data LSB first, parity none / 0 / odd / even,
// 1 / 2 stop) and, channel 0 only (IOM), the I/O interface mode (8 bits MSB first, SCK0 shift clock out, reception
// clock external on CTS0 or internal with TSK). Bit timing from the baud rate generator: its input clock is a time base
// tap (tick, fCLK / 2^(n+1), SCC), one shift clock half = G ticks (BRG; 0 = 256), one bit = 2G ticks.
// STF: TxB moved to the shift register (UM 11.2.2), or transmission enabled with TxB empty (11.4). Reception: falling
// edge seen at a tick, start bit checked G ticks later, then a sample every 2G ticks; at the stop bit RxB, SRF, and SEF
// with SCE on a parity / framing / overrun error (UM 11.2.4, 11.7, 11.9: both flags, SEF has priority). Inferred (no
// NEC rule): the baud rate generator counts from the frame start; a frame starts at a tick (TxB load).
module x86sv_v35sio #(
    parameter bit IOM = 1'b0
) (
    input  logic       clk,
    input  logic       ce,
    input  logic       reset,
    input  logic [7:0] scm,
    input  logic [7:0] brg,
    input  logic       tick,            // baud rate generator input clock (time base tap) this clock
    input  logic       txb_we,
    input  logic [7:0] txb_d,
    input  logic       rxb_re,          // RxB read: the buffer is free again
    input  logic       scc_we,          // I/O interface mode: SCC write clears the serial register
    input  logic       tsk_we,          // TSK written as 1 (I/O interface mode, internal reception clock)
    input  logic       rxd,
    input  logic       cts,             // async: CTS (low = clear to send); I/O mode: external reception clock
    output logic       txd,
    output logic       sck,             // I/O mode: SCK0 shift clock (idles high)
    output logic       rck_o,           // I/O mode, internal reception clock: CTS0 output
    output logic       rck_oe,
    output logic       stf_set,
    output logic       srf_set,
    output logic       sef_set,
    output logic       tsk_clr,
    output logic [7:0] rxb,
    output logic [7:0] sce
);
wire        iom    = IOM & (scm[1:0] == 2'b00);
wire        asy    = scm[1:0] == 2'b01;
wire        tx_en  = iom ? scm[7] : (asy & scm[7] & ~cts);
wire        rx_en  = (iom | asy) & scm[6];
wire  [8:0] g      = (brg == 8'd0) ? 9'd256 : {1'b0, brg};
wire        cl8    = iom | scm[3];
wire  [1:0] prty   = scm[5:4];

// ---- transmitter
logic        txb_full, tx_busy, tx_en_q;
logic  [7:0] txb;
logic [11:0] tx_sh;
logic  [3:0] tx_cnt;
logic  [9:0] tx_gc;                      // ticks into the current bit (0 .. 2G - 1)
function automatic logic par(input logic [1:0] m, input logic [7:0] d);
    par = (m == 2'b11) ? ^d : (m == 2'b10) ? ~^d : 1'b0;
endfunction
wire  [7:0] txm    = cl8 ? txb : {1'b0, txb[6:0]};
logic [11:0] frame;
logic  [3:0] flen;
always_comb begin
    frame = 12'hFFF; flen = 4'd0;
    if (iom) begin frame = {4'hF, txb[0], txb[1], txb[2], txb[3], txb[4], txb[5], txb[6], txb[7]}; flen = 4'd8; end
    else if (cl8) begin
        if (prty == 2'b00) begin frame = {3'b111, txm, 1'b0}; flen = 4'd10 + {3'd0, scm[2]}; end
        else begin frame = {2'b11, par(prty, txm), txm, 1'b0}; flen = 4'd11 + {3'd0, scm[2]}; end
    end else begin
        if (prty == 2'b00) begin frame = {4'b1111, txm[6:0], 1'b0}; flen = 4'd9 + {3'd0, scm[2]}; end
        else begin frame = {3'b111, par(prty, txm), txm[6:0], 1'b0}; flen = 4'd10 + {3'd0, scm[2]}; end
    end
end
wire        tx_bit = tx_busy & tick & (tx_gc == {g, 1'b0} - 10'd1);      // the current bit ends with this tick
wire        tx_last = tx_bit & (tx_cnt == 4'd1);
wire        tx_load = tick & tx_en & txb_full & (~tx_busy | tx_last);   // frames start on a shift clock edge (UM 11.2.1)
assign stf_set = ce & (tx_load | (tx_en & ~tx_en_q & ~txb_full & ~tx_busy));
assign txd = tx_busy ? tx_sh[0] : 1'b1;
// I/O mode shift clock: low for the first G ticks of each bit (data changes on the falling edge), high for the rest
assign sck = ~(iom & tx_busy & (tx_gc < {1'b0, g}));
always_ff @(posedge clk) begin
    if (reset) begin
        txb_full <= 1'b0; tx_busy <= 1'b0; tx_en_q <= 1'b0; txb <= 8'd0; tx_sh <= 12'hFFF; tx_cnt <= 4'd0; tx_gc <= 10'd0;
    end else if (ce) begin
        tx_en_q <= tx_en;
        if (tick & tx_busy) tx_gc <= (tx_gc == {g, 1'b0} - 10'd1) ? 10'd0 : tx_gc + 10'd1;
        if (tx_bit) begin tx_sh <= {1'b1, tx_sh[11:1]}; tx_cnt <= tx_cnt - 4'd1; if (tx_last) tx_busy <= 1'b0; end
        if (tx_load) begin
            tx_sh <= frame; tx_cnt <= flen; tx_busy <= 1'b1; tx_gc <= 10'd0; txb_full <= 1'b0;
        end
        if (txb_we) begin txb <= txb_d; txb_full <= 1'b1; end
        if (scc_we & iom) begin tx_busy <= 1'b0; tx_sh <= 12'hFFF; end  // serial register clear (UM 11.3.5)
    end
end

// ---- receiver
logic        rx_on, rx_chk, rxd_t, rx_full;
logic  [9:0] rx_gc;
logic  [3:0] rx_n;                       // samples taken after the start bit
logic [10:0] rx_sh;
logic  [7:0] r_rxb, r_sce;
wire  [3:0] rx_len  = (iom ? 4'd8 : (cl8 ? 4'd8 : 4'd7) + ((prty != 2'b00) ? 4'd1 : 4'd0) + 4'd1);   // + stop
// I/O mode reception clock: external (CTS0, RSCK = 0) or internal (RSCK = 1: 8 clocks after TSK, low G / high G ticks)
logic        rck_q, irck_on;
logic  [3:0] irck_n;
logic  [9:0] irck_gc;
wire         irck   = ~(irck_on & (irck_gc < {1'b0, g}));
wire         rck    = scm[2] ? irck : cts;
wire         rck_up = rck & ~rck_q;
assign rck_o   = irck;
assign rck_oe  = iom & scm[2];
assign tsk_clr = ce & tsk_we;
wire         rx_samp = asy ? (rx_on & ~rx_chk & tick & (rx_gc == {g, 1'b0} - 10'd1)) : (iom & rx_en & rck_up);
wire         rx_done = rx_samp & (rx_n == rx_len - 4'd1);
wire  [7:0]  rx_d8   = iom ? rx_sh[7:0] : cl8 ? rx_sh[7:0] : {1'b0, rx_sh[6:0]};
wire         rx_pb   = cl8 ? rx_sh[8] : rx_sh[7];
wire         ro_err  = rx_full;
wire         rf_err  = ~iom & ~rxd;                                       // the stop sample is this clock's RxD
wire         rp_err  = ~iom & prty[1] & (rx_pb != par(prty, rx_d8));
assign srf_set = ce & rx_done;
assign sef_set = ce & rx_done & (ro_err | rf_err | rp_err);
assign rxb = r_rxb;
assign sce = {rxd, 4'd0, r_sce[2:0]};
always_ff @(posedge clk) begin
    if (reset) begin
        rx_on <= 1'b0; rx_chk <= 1'b0; rxd_t <= 1'b1; rx_full <= 1'b0; rx_gc <= 10'd0; rx_n <= 4'd0; rx_sh <= 11'd0;
        r_rxb <= 8'd0; r_sce <= 8'd0; rck_q <= 1'b1; irck_on <= 1'b0; irck_n <= 4'd0; irck_gc <= 10'd0;
    end else if (ce) begin
        rck_q <= rck;
        if (tick) rxd_t <= rxd;
        if (asy) begin
            if (~rx_en) begin rx_on <= 1'b0; rx_chk <= 1'b0; end
            else if (~rx_on) begin
                if (tick & rxd_t & ~rxd) begin                    // falling edge seen at a tick
                    rx_on <= 1'b1; rx_chk <= 1'b1; rx_gc <= 10'd1; rx_n <= 4'd0; rx_sh <= 11'd0;
                end
            end else if (tick) begin
                if (rx_chk) begin
                    rx_gc <= rx_gc + 10'd1;
                    if (rx_gc == {1'b0, g}) begin                 // G ticks after the edge: still low = a start bit
                        if (rxd) rx_on <= 1'b0;
                        else begin rx_chk <= 1'b0; rx_gc <= 10'd0; end
                    end
                end else rx_gc <= (rx_gc == {g, 1'b0} - 10'd1) ? 10'd0 : rx_gc + 10'd1;
            end
        end
        if (rx_samp) begin
            rx_sh <= iom ? {rx_sh[9:0], rxd} : rx_sh | ({10'd0, rxd} << rx_n);   // I/O: MSB first; async: LSB first
            rx_n <= rx_n + 4'd1;
        end
        if (rx_done) begin
            rx_on <= 1'b0; rx_n <= 4'd0; rx_full <= 1'b1;
            r_rxb <= iom ? {rx_sh[6:0], rxd} : rx_d8;
            r_sce <= {5'd0, rp_err, rf_err, ro_err};
        end
        if (rxb_re) rx_full <= 1'b0;
        // internal reception clock (I/O mode, RSCK = 1): eight clocks after TSK
        if (tsk_we) begin irck_on <= 1'b1; irck_n <= 4'd0; irck_gc <= 10'd0; end
        else if (irck_on & tick) begin
            irck_gc <= (irck_gc == {g, 1'b0} - 10'd1) ? 10'd0 : irck_gc + 10'd1;
            if (irck_gc == {g, 1'b0} - 10'd1) begin irck_n <= irck_n + 4'd1; if (irck_n == 4'd7) irck_on <= 1'b0; end
        end
        if (scc_we & iom) begin rx_n <= 4'd0; rx_sh <= 11'd0; end      // serial register clear (UM 11.3.5)
    end
end
endmodule
