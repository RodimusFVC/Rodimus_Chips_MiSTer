// Copyright (C) 2026 Rodimus
// x86sv V35 bus control unit (NEC V25 / V35 hardware UM U13030E, chapter 5): T1 T2 [TAW.. TW..] T3 bus cycles,
// programmable wait states (WTC) and READY, refresh cycle insertion, bus hold, 6-byte queue with word prefetch,
// the internal data area (SFRs, internal RAM) served without an external bus cycle, and a bus port for the on-chip
// DMA controller / macro service. Same EU interface as x86sv_biu16 (#(.NEC(1))).

module x86sv_biu35 (
    input  logic        clk,
    input  logic        ce,             // one V35 system clock (fCLK)
    input  logic        reset,

    // EU requests: held until released (x86sv_biu16 semantics)
    input  logic        eu_req,
    input  logic  [2:0] eu_type,        // S2-S0 meaning: 001 I/O read, 010 I/O write, 011 halt, 101 mem read, 110 mem write
    input  logic        eu_word,
    input  logic        eu_fast,
    input  logic        eu_pre,
    input  logic [15:0] eu_segv,
    input  logic [15:0] eu_off,
    input  logic [15:0] eu_wdata,
    output logic        eu_rel,
    output logic [15:0] eu_rdata,
    input  logic        eu_susp,
    input  logic        eu_flush,
    input  logic [15:0] eu_flush_ip,
    input  logic        eu_fgo,
    output logic        bus_idle,
    output logic        bus_t4,         // last clock of a bus cycle (T3)
    output logic        susp_ok,
    output logic        eu_wait,        // the EU's request waits for the bus, or its cycle is in a wait state
    input  logic        q_pop,
    output logic        q_avail,
    output logic        q_old,
    output logic  [7:0] q_byte,
    output logic  [2:0] q_cnt,
    input  logic [15:0] cs,

    // configuration (special function registers)
    input  logic  [7:0] idb,            // internal data area base: IDB:E00-FFF, IDB register also at FFFFFH
    input  logic        ramen,          // PRC: internal RAM access enabled
    input  logic [15:0] wtc,            // wait control
    input  logic        rdy_en,         // PMC1 bit 7: P17 is READY
    input  logic        rf_req,         // refresh timing (one pulse); RFEN applied by the peripheral block
    input  logic  [1:0] rfw,            // refresh cycle wait states
    input  logic        hold_req,       // HLDRQ (P27 function)
    output logic        hold_ack,       // HLDAK (P26 function)

    // internal data area port (peripheral block): one access per clock, combinational read
    output logic        ia_en,
    output logic        ia_wr,
    output logic  [8:0] ia_a,           // byte offset in E00-FFF (1FF = IDB register)
    output logic  [7:0] ia_wd,
    input  logic  [7:0] ia_rd,
    input  logic  [2:0] ia_w,           // wait states of the addressed register (before the access clock)
    input  logic        ia_hold,        // the internal data area is busy this clock (bank operation)

    // on-chip bus master (DMA / macro service): held until released
    input  logic        pm_req,
    input  logic        pm_io,
    input  logic        pm_wr,
    input  logic        pm_word,
    input  logic [19:0] pm_addr,
    input  logic [15:0] pm_wdata,
    output logic        pm_rel,
    output logic [15:0] pm_rdata,
    input  logic        pm_ext,         // DMA: always an external cycle (never the internal data area, HW UM 6.2)
    input  logic        pm_nod,         // DMA I/O -> memory: a write cycle with the data bus left to the device
    output logic        pm_act,         // a master cycle is on the bus (T1 .. T3): DMAAK window
    output logic        pm_late,        // ... in its TAW / TW / T3 part and its last cycle: TC window (1 + W clocks)
    output logic        pm_wst,         // ... in a wait state (TAW / TW)
    input  logic        pf_blk,         // DMA running: no code fetch starts
    output logic        intak,          // INT acknowledge cycle in T2 .. T3 (INTAK pin, active low outside)

    // pins
    output logic [19:0] addr,           // address of the current cycle (demultiplexed)
    output logic        ube_n,
    output logic        r_w,
    output logic        mreq_n,
    output logic        mstb_n,
    output logic        iostb_n,
    output logic        refrq,          // refresh cycle in progress (the peripheral block forms the REFRQ level)
    output logic [15:0] dout,
    output logic        d_oe,
    input  logic [15:0] din,
    input  logic        ready,
    output logic  [2:0] tstate          // 0 Ti 1 T1 2 T2 3 T3 4 TAW 5 TW 6 hold

`ifdef X86SV_TESTLOAD
   ,input  logic        tl_en,
    input  logic [15:0] tl_ip,
    input  logic  [2:0] tl_qlen,
    input  logic [47:0] tl_queue
`endif
);

localparam logic [2:0] TI = 3'd0, T1 = 3'd1, T2 = 3'd2, T3 = 3'd3, TA = 3'd4, TW = 3'd5, TH = 3'd6;
localparam logic [2:0] S_INTA = 3'b000, S_IOR = 3'b001, S_IOW = 3'b010, S_HALT = 3'b011, S_MEMR = 3'b101, S_MEMW = 3'b110;
localparam logic [1:0] M_EU = 2'd0, M_CODE = 2'd1, M_PM = 2'd2, M_RF = 2'd3;

logic  [2:0] ts;
logic  [1:0] c_m;                       // owner of the current cycle
logic        c_wr, c_io, c_word, c_hi;
logic [19:0] c_base;                    // address of the first byte
logic [15:0] c_seg, c_off;              // EU / code cycles: segment and offset (the second byte wraps in the segment)
logic        c_phy;                     // master (DMA) cycle: physical address, no segment wrap
logic [15:0] c_wdata;
logic  [1:0] c_wn;                      // programmed wait states left
logic        c_rdy;                     // READY-controlled block
logic        c_rlo;                     // READY sampled low in the first TAW
logic        c_ta1;                     // first TAW
logic        eu_cyc, pm_cyc;            // EU / master cycle accepted and not yet released
logic        c_nod;                     // this cycle leaves the data bus to the device (DMA I/O -> memory)
logic        c_inta;                    // INT acknowledge pair (the vector on D7-D0 of the second cycle)
logic  [7:0] q0, q1, q2, q3, q4, q5;
logic  [7:0] qn [6];
logic  [2:0] qcnt;
logic        qhn;
logic [15:0] pf_ip;
logic        susp, disc, go_p;
logic  [7:0] rlo;
logic        rf_pend;
logic        hold;
logic  [8:0] rf_addr;
// internal data area access in progress (EU or master): two clocks per byte, the second performs it
logic        ia_go, ia_hi, ia_m;
logic  [2:0] ia_wc;                     // wait states left for this byte
logic        ia_wl;                     // ia_wc loaded for this byte

// ---------------------------------------------------------------- address decode
wire [19:0] eu_addr = {eu_segv, 4'd0} + {4'd0, eu_off};
function automatic logic is_ia(input logic [19:0] a, input logic io);
    is_ia = ~io & (((a[19:12] == idb) & (a[11:9] == 3'b111) & (a[8] | ramen)) | (a == 20'hFFFFF));
endfunction
function automatic logic [8:0] ia_ofs(input logic [19:0] a);
    ia_ofs = (a == 20'hFFFFF) ? 9'h1FF : a[8:0];
endfunction
wire eu_io   = (eu_type == S_IOR) | (eu_type == S_IOW);
wire eu_wrq  = (eu_type == S_MEMW) | (eu_type == S_IOW);
wire eu_halt = eu_type == S_HALT;
wire req_new = eu_req & ~eu_cyc;
// EU contract (x86sv_biu16): a request's address is taken at least one clock after it rises (Ti -> Td -> T1, or
// pending at T4). The V30's fast start (at T4, still a clock after a write's release) has no V35 equivalent: a V35
// cycle boundary is T3, so every EU request waits one clock (timing comes from the Table 2-8 count)
logic req_q;
wire  req_ok  = req_new & req_q;
// a master request may start an external cycle in the last T3 of the previous master cycle (DMA read -> write back to
// back); an internal-area access waits for pm_cyc to clear
wire pm_free = ~pm_cyc | ((ts == T3) & (c_m == M_PM) & c_last);
wire pm_new  = pm_req & pm_free;
wire eu_ia   = is_ia(eu_addr, eu_io) & (eu_type != S_INTA);
wire pm_ia   = is_ia(pm_addr, pm_io) & ~pm_ext;

// wait states of an external cycle: WTC field of the 128 KB block (blocks 6, 7 share bits 13-12) or I/O (15-14)
function automatic logic [1:0] wfld(input logic [19:0] a, input logic io);
    if (io) wfld = wtc[15:14];
    else case (a[19:17])
        3'd0: wfld = wtc[1:0];   3'd1: wfld = wtc[3:2];   3'd2: wfld = wtc[5:4];   3'd3: wfld = wtc[7:6];
        3'd4: wfld = wtc[9:8];   3'd5: wfld = wtc[11:10]; default: wfld = wtc[13:12];
    endcase
endfunction
function automatic logic [1:0] wn_of(input logic [1:0] f);      // TAW count: 11 = two TAW, then READY
    wn_of = (f == 2'd3) ? 2'd2 : f;
endfunction

// ---------------------------------------------------------------- queue (head in q0, fetched bytes land behind)
wire        c_odd   = c_base[0];
wire        c_code  = c_m == M_CODE;
wire [15:0] c_offx  = c_off + {15'd0, c_hi};
wire [19:0] c_addr  = c_phy ? (c_base + {19'd0, c_hi}) : ({c_seg, 4'd0} + {4'd0, c_offx});
wire        c_split = (c_word & c_odd & ~c_code) | c_inta;              // odd word / INTA: two byte cycles
wire        c_wide  = c_word & ~c_odd & ~c_inta;
wire  [1:0] c_nb    = c_odd ? 2'd1 : 2'd2;
wire        last_t  = (ts == T3);
wire        q_fw    = last_t & c_code & ~eu_flush & ~disc;
wire  [7:0] fb0     = c_odd ? din[15:8] : din[7:0];
wire  [7:0] fb1     = din[15:8];
wire  [7:0] qv [6];
assign qv[0] = q0; assign qv[1] = q1; assign qv[2] = q2; assign qv[3] = q3; assign qv[4] = q4; assign qv[5] = q5;
logic [3:0] qi;
always_comb begin
    for (int i = 0; i < 6; i++) begin
        qi = i[3:0] + {3'd0, q_pop};
        if (q_fw & ({1'b0, qcnt} == qi)) qn[i] = fb0;
        else if (q_fw & ~c_odd & ({1'b0, qcnt} + 4'd1 == qi)) qn[i] = fb1;
        else if (q_pop) qn[i] = (i < 5) ? qv[(i + 1) % 6] : q5;
        else qn[i] = qv[i];
    end
`ifdef X86SV_TESTLOAD
    if (tl_en) for (int i = 0; i < 6; i++) qn[i] = tl_queue[8*i +: 8];
`endif
end
assign q_avail = qcnt != 3'd0;
assign q_old   = q_avail & ~qhn;
assign q_byte  = q0;
assign q_cnt   = qcnt;

// prefetch room (inferred: a word needs two free bytes, a byte at an odd address one; HW UM 3.1.3 "one or more")
wire [15:0] pf_nx  = pf_ip + (q_fw ? {14'd0, c_nb} : 16'd0);          // fetch pointer after this clock's push
wire [2:0] q_after = qcnt - {2'd0, q_pop} + (q_fw ? {1'b0, c_nb} : 3'd0);
wire       room    = pf_nx[0] ? (q_after < 3'd6) : (q_after < 3'd5);
// forced prefetch (HW UM 3.1.4): with one byte or less in the queue a code fetch goes before an EU data cycle
wire       forced  = (q_after < 3'd2) & ~susp & ~eu_susp & ~eu_flush;

// ---------------------------------------------------------------- release / data
wire c_last = ~c_split | c_hi;
wire ext_rd_done = (ts == T3) & ~c_wr & c_last;
// writes: posted (released at T2) with internal RAM access disabled, released at T3 with it enabled (UM fig. 3-1)
wire ext_wr_done = (ts == T3) & c_wr & c_last & ((c_m != M_EU) | ramen);
wire ext_wr_post = (ts == T2) & c_wr & c_last & (c_m == M_EU) & ~ramen;
wire [15:0] rd_word = c_split ? {din[7:0], rlo} : c_wide ? din : {8'd0, c_odd ? din[15:8] : din[7:0]};
// internal data area: byte steps
wire ia_cur_eu = ia_go & ~ia_m;
logic [15:0] ia_wd16;
logic [19:0] ia_base;
logic        ia_word, ia_wrq;
logic [15:0] ia_acc;
wire         ia_last = ~ia_word | ia_hi;
wire         ia_do   = ia_go & ~ia_hold & (ia_wl ? (ia_wc == 3'd0) : (ia_w == 3'd0));   // the access clock
wire  [7:0]  ia_rdb  = ia_rd;
assign ia_en = ia_do;
assign ia_wr = ia_wrq;
assign ia_a  = ia_ofs(ia_base + {19'd0, ia_hi});
assign ia_wd = ia_hi ? ia_wd16[15:8] : ia_wd16[7:0];
wire [15:0] ia_word_rd = ia_word ? {ia_rdb, ia_acc[7:0]} : {8'd0, ia_rdb};

assign eu_rel   = (ia_do & ia_last & ~ia_m) | (eu_cyc & (c_m == M_EU) & (ext_rd_done | ext_wr_done | ext_wr_post)) |
                  (eu_cyc & eu_halt);
assign eu_rdata = (ia_go & ~ia_m) ? ia_word_rd : rd_word;
assign pm_rel   = (ia_do & ia_last & ia_m) | (pm_cyc & (c_m == M_PM) & (ext_rd_done | ext_wr_done));
assign pm_rdata = (ia_go & ia_m) ? ia_word_rd : rd_word;
wire   cyc_end  = (ts == TI) | ((ts == T3) & ~(c_split & ~c_hi));          // a new cycle may start next clock
wire   eu_start = (cyc_end & ~hold & ~(hold_req & ~hold) & st_go & (st_m == M_EU)) | (req_new & ~req_q);
wire   ia_start = ~ia_go & ~(pm_req & ~pm_cyc & pm_ia);
assign eu_wait  = (req_new & ~eu_halt & ~eu_ia & ~eu_start) | (req_new & eu_ia & req_ok & ~ia_start) |
                  (eu_cyc & (c_m == M_EU) & ((ts == TA) | (ts == TW))) | (ia_go & ~ia_m & ~ia_do);

assign susp_ok  = ~((ts == T1) | (ts == T2) | (ts == TA) | (ts == TW)) | ~c_code;
assign bus_idle = (ts == TI);
assign bus_t4   = last_t;
assign hold_ack = hold;
assign tstate   = hold ? TH : ts;

logic        st_go;
logic  [1:0] st_m;

// ---------------------------------------------------------------- pins
wire c_ext_rd = ~c_wr & (c_m != M_RF);
assign addr    = (c_m == M_RF) ? {11'd0, rf_addr} : c_addr;
assign ube_n   = (c_m == M_RF) ? 1'b1 : ~(c_wide | (c_odd & ~c_hi));
assign r_w     = ~c_wr;
assign mreq_n  = ~((ts != TI) & ~hold & ~c_io & ~c_inta & (c_m != M_RF));
assign iostb_n = ~((ts == T2 | ts == TA | ts == TW | ts == T3) & c_io);
assign mstb_n  = ~((ts == T2 | ts == TA | ts == TW | ts == T3) & ~c_io & ~c_inta & (c_m != M_RF) & (c_ext_rd | (ts != T2)));
assign intak   = (ts == T2 | ts == TA | ts == TW | ts == T3) & c_inta & ~hold;
assign refrq   = (c_m == M_RF) & (ts != TI);
assign dout    = c_odd ? {c_wdata[7:0], c_wdata[15:8]} : c_wdata;
assign d_oe    = c_wr & (ts != TI) & (ts != T1) & ~hold & ~c_nod;
assign pm_act  = (c_m == M_PM) & (ts != TI) & ~hold;
assign pm_wst  = (c_m == M_PM) & ((ts == TA) | (ts == TW)) & ~hold;
assign pm_late = (c_m == M_PM) & ((ts == TA) | (ts == TW) | (ts == T3)) & c_last & ~hold;

// ---------------------------------------------------------------- cycle start selection at a cycle boundary
// priority (inferred, flagged): refresh, forced prefetch, master (DMA / macro service), EU, prefetch. A code fetch never
// starts in the clock of a flush (a far jump loads CS with it): the target fetch waits one clock (go_p).
always_comb begin
    st_go = 1'b0; st_m = M_CODE;
    if (rf_pend) begin st_go = 1'b1; st_m = M_RF; end
    else if (forced & (go_p | ~susp) & ~eu_flush & ~eu_fgo & ~pf_blk) begin st_go = 1'b1; st_m = M_CODE; end
    else if (pm_new & ~pm_ia) begin st_go = 1'b1; st_m = M_PM; end
    else if (req_ok & ~eu_ia & ~eu_halt) begin st_go = 1'b1; st_m = M_EU; end
    else if ((go_p | (room & ~susp & ~eu_susp)) & ~eu_flush & ~eu_fgo & ~pf_blk) begin st_go = 1'b1; st_m = M_CODE; end
end

always_ff @(posedge clk) begin
    if (reset) begin
        ts <= TI; c_m <= M_CODE; c_wr <= 1'b0; c_io <= 1'b0; c_word <= 1'b0; c_hi <= 1'b0; c_base <= 20'd0;
        c_wdata <= 16'd0; c_seg <= 16'd0; c_off <= 16'd0; c_phy <= 1'b0; c_wn <= 2'd0; c_rdy <= 1'b0; c_rlo <= 1'b0; c_ta1 <= 1'b0; eu_cyc <= 1'b0; pm_cyc <= 1'b0; c_nod <= 1'b0; c_inta <= 1'b0;
        q0 <= 8'd0; q1 <= 8'd0; q2 <= 8'd0; q3 <= 8'd0; q4 <= 8'd0; q5 <= 8'd0; qcnt <= 3'd0; qhn <= 1'b0;
        pf_ip <= 16'd0; susp <= 1'b0; disc <= 1'b0; go_p <= 1'b0; rlo <= 8'd0; rf_pend <= 1'b0; hold <= 1'b0;
        rf_addr <= 9'd0; ia_go <= 1'b0; ia_hi <= 1'b0; ia_m <= 1'b0; ia_wd16 <= 16'd0; ia_base <= 20'd0;
        ia_word <= 1'b0; ia_wrq <= 1'b0; ia_acc <= 16'd0; req_q <= 1'b0;
        ia_wc <= 3'd0; ia_wl <= 1'b0;
    end else if (ce) begin
        if (rf_req) rf_pend <= 1'b1;
        req_q <= req_new;

        // internal data area: accept an EU or master access (one at a time), then one byte per clock
        if (ia_go & ~ia_do) begin
            if (~ia_hold) begin
                ia_wl <= 1'b1;
                ia_wc <= ia_wl ? ia_wc - 3'd1 : ia_w - 3'd1;
            end
        end else if (ia_go) begin
            ia_wl <= 1'b0;
            if (~ia_hi) ia_acc[7:0] <= ia_rdb;
            if (ia_last) begin
                ia_go <= 1'b0;
                if (ia_m) pm_cyc <= 1'b0; else eu_cyc <= 1'b0;
            end else ia_hi <= 1'b1;
        end else if (pm_req & ~pm_cyc & pm_ia) begin
            ia_go <= 1'b1; ia_m <= 1'b1; ia_hi <= 1'b0; ia_base <= pm_addr; ia_word <= pm_word; ia_wrq <= pm_wr;
            ia_wd16 <= pm_wdata; pm_cyc <= 1'b1;
        end else if (req_ok & eu_ia & ~eu_halt) begin
            ia_go <= 1'b1; ia_m <= 1'b0; ia_hi <= 1'b0; ia_base <= eu_addr; ia_word <= eu_word; ia_wrq <= eu_wrq;
            ia_wd16 <= eu_wdata; eu_cyc <= 1'b1;
        end
        // HALT: no bus cycle, released at once
        if (req_new & eu_halt) eu_cyc <= 1'b1;
        else if (eu_cyc & eu_halt) eu_cyc <= 1'b0;

        // external bus cycles
        case (ts)
            TI, T3: begin
                if ((ts == T3) & (c_m == M_EU) & c_last) eu_cyc <= 1'b0;
                if ((ts == T3) & (c_m == M_PM) & c_last) pm_cyc <= 1'b0;
                if ((ts == T3) & c_split & ~c_hi) begin
                    ts <= T1; c_hi <= 1'b1; rlo <= din[15:8];
                end else if (hold_req & ~hold & ~((c_m == M_EU) & eu_cyc & ~c_last)) begin
                    ts <= TI; hold <= 1'b1;
                end else if (hold) begin
                    ts <= TI;
                    if (~hold_req) hold <= 1'b0;
                end else if (st_go) begin
                    ts <= T1; c_m <= st_m; c_hi <= 1'b0; c_rlo <= 1'b0; c_nod <= 1'b0; c_inta <= 1'b0;
                    case (st_m)
                        M_RF: begin
                            rf_pend <= 1'b0; c_wr <= 1'b0; c_io <= 1'b0; c_word <= 1'b0; c_base <= 20'd0; c_phy <= 1'b1;
                        end
                        M_PM: begin
                            pm_cyc <= 1'b1; c_wr <= pm_wr; c_io <= pm_io; c_word <= pm_word; c_base <= pm_addr; c_phy <= 1'b1;
                            c_wdata <= pm_wdata; c_nod <= pm_nod;
                        end
                        M_EU: begin
                            eu_cyc <= 1'b1; c_wr <= eu_wrq; c_io <= eu_io; c_word <= eu_word; c_base <= eu_addr;
                            c_inta <= eu_type == S_INTA;
                            c_seg <= eu_io ? 16'd0 : eu_segv; c_off <= eu_off; c_phy <= 1'b0;
                            c_wdata <= eu_wdata;
                        end
                        default: begin
                            c_wr <= 1'b0; c_io <= 1'b0; c_word <= 1'b1;
                            // the fetch that ends this clock advances the pointer with it (bytes being pushed)
                            c_base <= {cs, 4'd0} + {4'd0, pf_nx}; c_seg <= cs; c_off <= pf_nx; c_phy <= 1'b0;
                        end
                    endcase
                end else ts <= TI;
                if ((ts == T3) & (c_m == M_RF)) rf_addr <= rf_addr + 9'd1;
            end
            T1: begin                       // wait states of this cycle, from its registered address (used from T2)
                ts <= T2;
                // (INTA: the I/O field, inferred)
                c_wn  <= (c_m == M_RF) ? wn_of(rfw) : wn_of(wfld(c_addr, c_io | c_inta));
                c_rdy <= (c_m != M_RF) & (wfld(c_addr, c_io | c_inta) == 2'd3) & rdy_en;
            end
            T2: begin
                if (ext_wr_post) eu_cyc <= 1'b0;
                if (c_wn != 2'd0) begin ts <= TA; c_ta1 <= 1'b1; end else ts <= T3;
            end
            TA: begin                       // READY sampled in the first TAW (HW UM 5.1)
                c_ta1 <= 1'b0;
                if (c_ta1 & c_rdy) c_rlo <= ~ready;
                c_wn <= c_wn - 2'd1;
                if (c_wn == 2'd1) ts <= (c_rdy & (c_ta1 ? ~ready : c_rlo)) ? TW : T3;
            end
            TW: if (ready) ts <= T3;
            default: ts <= TI;
        endcase

        // queue
        begin
            logic [2:0] cnt;
            cnt = qcnt - {2'd0, q_pop};
            qhn <= q_fw & (cnt == 3'd0);
            if (q_fw) begin
                cnt = cnt + {1'b0, c_nb};
                pf_ip <= pf_ip + {14'd0, c_nb};
            end
            if (eu_flush) begin
                cnt = 3'd0;
                pf_ip <= eu_flush_ip;
            end
            qcnt <= cnt;
            q0 <= qn[0]; q1 <= qn[1]; q2 <= qn[2]; q3 <= qn[3]; q4 <= qn[4]; q5 <= qn[5];
        end
        if (eu_susp) susp <= 1'b1;
        if (eu_fgo) susp <= 1'b0;
        // a flush while a code fetch runs discards its bytes
        if (eu_flush & c_code & (ts != TI) & ~last_t) disc <= 1'b1;
        else if (last_t) disc <= 1'b0;
        go_p <= (go_p | eu_fgo) & ~(((ts == TI) | last_t) & st_go & (st_m == M_CODE));

`ifdef X86SV_TESTLOAD
        if (tl_en) begin
            ts <= TI; eu_cyc <= 1'b0; pm_cyc <= 1'b0; susp <= 1'b0; disc <= 1'b0; go_p <= 1'b0; ia_go <= 1'b0;
            qcnt <= tl_qlen; pf_ip <= tl_ip + {13'd0, tl_qlen}; qhn <= 1'b0; rf_pend <= 1'b0; hold <= 1'b0; req_q <= 1'b0;
        end
`endif
    end
end

endmodule
