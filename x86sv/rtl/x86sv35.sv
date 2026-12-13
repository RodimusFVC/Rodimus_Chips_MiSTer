// Copyright (C) 2026 Rodimus
// x86sv35: NEC V35 (uPD70330) = x86sv V30 execution unit (#(.V35(1))) + V35 bus control unit + on-chip peripherals.
// One core clock; ce = one oscillator clock fX; the chip divides it to the system clock fCLK by PRC.PCK (HW UM 8.2,
// reset fX / 8). Pins as the chip's (HW UM 2.1.2), the multiplexed address given demultiplexed.

module x86sv35 (
    input  logic        clk,
    input  logic        ce,             // one fX (X1) clock per pulse
    input  logic        reset,

    // bus
    output logic [19:0] addr,
    output logic        ube_n,
    output logic        r_w,
    output logic        mreq_n,
    output logic        mstb_n,
    output logic        iostb_n,
    output logic        refrq_n,
    output logic [15:0] dout,
    output logic        d_oe,
    input  logic [15:0] din,

    // ports (shared functions on the same pins, HW UM 2.1)
    input  logic  [7:0] p0_i,
    input  logic  [7:0] p1_i,           // P10 NMI, P11-P13 INTP0-2, P14 POLL / INT, P17 READY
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
    output logic        cts0_o,
    output logic        cts0_oe,

    // opcode decryption (secure part)
    input  logic        sec,
    output logic  [7:0] dec_a,
    input  logic  [7:0] dec_q,
    output logic        dec_sec,

    // debug
    output logic        cpu_ce,         // fCLK enable
    output logic        dbg_pop,        // a byte taken from the queue as opcode / prefix (q_byte = it, before decryption)
    output logic  [7:0] dbg_qb,
    output logic  [2:0] tstate,
    output logic [15:0] dbg_ip,
    output logic [15:0] dbg_flags,
    output logic [7:0][15:0] dbg_r,     // AW CW DW BW SP BP IX IY
    output logic [3:0][15:0] dbg_s      // DS1 PS SS DS0

`ifdef X86SV_TESTLOAD
   ,input  logic        tl_en,
    input  logic [7:0][15:0] tl_r,
    input  logic [3:0][15:0] tl_s,
    input  logic [15:0] tl_ip,
    input  logic [15:0] tl_flags,
    input  logic  [2:0] tl_qlen,
    input  logic [47:0] tl_queue,
    input  logic        tl_fast         // test only: fCLK = fX (divider bypassed)
`endif
);

// ---------------------------------------------------------------- system clock fCLK = fX / 2, / 4, / 8 (PRC.PCK)
logic [1:0] pck;
logic [2:0] div;
wire        cdone = (pck == 2'd0) ? (div[0] == 1'b1) : (pck == 2'd1) ? (div[1:0] == 2'd3) : (div == 3'd7);
`ifdef X86SV_TESTLOAD
assign cpu_ce = ce & (cdone | tl_fast);
`else
assign cpu_ce = ce & cdone;
`endif
always_ff @(posedge clk) begin
    if (reset) div <= 3'd0;
    else if (ce) div <= cdone ? 3'd0 : div + 3'd1;
end

// CLKOUT: fCLK as a level at fX resolution, high in the first half of each system clock (held in STOP)
logic clko;
always_ff @(posedge clk) begin
    if (reset) clko <= 1'b0;
    else if (ce & ~stby) clko <= (pck == 2'd0) ? ~div[0] : (pck == 2'd1) ? (div[1:0] < 2'd1) | (div[1:0] == 2'd3) :
                                                                   (div < 3'd3) | (div == 3'd7);
end

// ---------------------------------------------------------------- STOP mode (HW UM 12.3)
// every clock stops until a valid NMI edge; then the time base counts the oscillation stabilization time (half the
// PRC.TB interval; its interrupt is not requested) with the CPU still stopped; then the NMI is serviced
logic       stby, wake, nmi_pq, tb_half, stop;
logic [1:0] nmi_wk;                      // NMI seen in STOP, held for the EU two clocks after it runs again
logic       nmi_eu;
wire        ce_core = cpu_ce & ~stby & ~wake;
wire        ce_tb   = cpu_ce & ~stby;
always_ff @(posedge clk) begin
    if (reset) begin stby <= 1'b0; wake <= 1'b0; nmi_pq <= 1'b0; nmi_wk <= 2'd0; end
    else if (cpu_ce) begin
        nmi_pq <= nmi_eu;
        if (ce_core & stop) stby <= 1'b1;
        if (stby & nmi_eu & ~nmi_pq) begin stby <= 1'b0; wake <= 1'b1; nmi_wk <= 2'd3; end
        if (wake & tb_half) wake <= 1'b0;
        if (ce_core & (nmi_wk != 2'd0)) nmi_wk <= nmi_wk - 2'd1;
    end
end

// ---------------------------------------------------------------- units
logic        q_avail, q_old, q_pop, q_first;
logic  [7:0] q_byte;
logic  [2:0] q_cnt;
logic        req, req_fast, req_pre, req_int, req_word, fgo, bus_idle, bus_t4, rel, susp, flush, susp_ok, if_flag, emu, lock_eu;
logic  [2:0] req_type;
logic  [1:0] req_sidx;
logic [15:0] req_segv, req_off, req_wdata, req_corr, rdata, flush_ip, cs;
logic        eu_wait;
logic  [7:0] idb;
logic        ramen, rdy_en, rf_req, hold_ack, refrq;
logic [15:0] wtc;
logic  [1:0] rfw;
logic        ia_en, ia_wr, ia_hold;
logic  [8:0] ia_a;
logic  [7:0] ia_wd, ia_rd;
logic  [2:0] ia_w;
logic  [2:0] rb, nb;
logic        bsw, xw_en, bp_en, bp_wr, f01_we, fint, mf, tb_irq;
logic        irq, irq_bs, irq_any, iack;
logic        pm_req, pm_wr, pm_word, pm_nod, pm_ext, pm_wst, pm_rel, pm_act, pm_late, dwant, drun, dsafe, hldrq;
logic        intak, int_lv;
logic [19:0] pm_addr;
logic [15:0] pm_wdata, pm_rdata;
logic  [7:0] irq_vec;
logic  [2:0] irq_lvl;
logic [7:0][15:0] ld_r;
logic [3:0][15:0] ld_s;
logic  [3:0] xw_slot, bp_slot;
logic  [1:0] xw_lane, f01, f01_wd;
logic [15:0] xw_d, bp_wd, bp_rd;
logic  [2:0] bp_bank;

x86sv_biu35 bcu (
    .clk(clk), .ce(ce_core), .reset(reset),
    .eu_req(req), .eu_type(req_type), .eu_word(req_word), .eu_fast(req_fast), .eu_pre(req_pre), .eu_segv(req_segv),
    .eu_off(req_off), .eu_wdata(req_wdata), .eu_rel(rel), .eu_rdata(rdata), .eu_susp(susp), .eu_flush(flush),
    .eu_flush_ip(flush_ip), .eu_fgo(fgo), .bus_idle(bus_idle), .bus_t4(bus_t4), .susp_ok(susp_ok), .eu_wait(eu_wait),
    .q_pop(q_pop), .q_avail(q_avail), .q_old(q_old), .q_byte(q_byte), .q_cnt(q_cnt), .cs(cs),
    .idb(idb), .ramen(ramen), .wtc(wtc), .rdy_en(rdy_en), .rf_req(rf_req), .rfw(rfw), .hold_req(hldrq), .hold_ack(hold_ack),
    .ia_en(ia_en), .ia_wr(ia_wr), .ia_a(ia_a), .ia_wd(ia_wd), .ia_rd(ia_rd), .ia_w(ia_w), .ia_hold(ia_hold),
    .pm_req(pm_req), .pm_io(1'b0), .pm_wr(pm_wr), .pm_word(pm_word), .pm_addr(pm_addr), .pm_wdata(pm_wdata), .pm_rel(pm_rel),
    .pm_rdata(pm_rdata), .pm_ext(pm_ext), .pm_nod(pm_nod), .pm_act(pm_act), .pm_late(pm_late), .pm_wst(pm_wst), .pf_blk(drun), .intak(intak),
    .addr(addr), .ube_n(ube_n), .r_w(r_w), .mreq_n(mreq_n), .mstb_n(mstb_n), .iostb_n(iostb_n), .refrq(refrq),
    .dout(dout), .d_oe(d_oe), .din(din), .ready(p1_i[7]), .tstate(tstate)
`ifdef X86SV_TESTLOAD
   ,.tl_en(tl_en), .tl_ip(tl_ip), .tl_qlen(tl_qlen), .tl_queue(tl_queue)
`endif
);

x86sv_eu #(.BUS16(1'b1), .NEC(1'b1), .NEC8080(1'b0), .V35(1'b1)) eu (
    .clk(clk), .ce(ce_core), .reset(reset),
    .q_avail(q_avail), .q_old(q_old), .q_byte(q_byte), .q_pop(q_pop), .q_first(q_first),
    .req(req), .req_fast(req_fast), .req_pre(req_pre), .req_type(req_type), .req_int(req_int), .req_word(req_word), .req_sidx(req_sidx), .req_segv(req_segv),
    .req_off(req_off), .req_wdata(req_wdata), .req_corr(req_corr), .rel(rel), .rdata(rdata),
    .susp(susp), .flush(flush), .flush_ip(flush_ip), .fgo(fgo), .bus_idle(bus_idle), .bus_t4(bus_t4), .susp_ok(susp_ok), .cs(cs), .if_flag(if_flag), .lock(lock_eu), .emu(emu),
    .intr(int_lv), .nmi(nmi_eu | (nmi_wk != 2'd0)), .test_n(p1_i[4]),
    .dbg_ip(dbg_ip), .dbg_flags(dbg_flags), .dbg_r(dbg_r), .dbg_s(dbg_s),
    .v5_sec(sec), .v5_dec_q(dec_q), .v5_ramen(ramen), .v5_idb(idb), .v5_wait(eu_wait), .v5_rb(rb), .v5_bsw(bsw), .v5_nb(nb),
    .v5_ld_r(ld_r), .v5_ld_s(ld_s), .v5_xw_en(xw_en), .v5_xw_slot(xw_slot), .v5_xw_lane(xw_lane), .v5_xw_d(xw_d),
    .v5_bp_en(bp_en), .v5_bp_wr(bp_wr), .v5_bp_bank(bp_bank), .v5_bp_slot(bp_slot), .v5_bp_wd(bp_wd), .v5_bp_rd(bp_rd),
    .v5_f01(f01), .v5_f01_we(f01_we), .v5_f01_wd(f01_wd), .v5_fint(fint), .v5_stop(stop), .v5_mf(mf),
    .v5_irq(irq), .v5_irq_bs(irq_bs), .v5_ivec(irq_vec), .v5_ilvl(irq_lvl), .v5_irq_any(irq_any), .v5_iack(iack),
    .v5_dwant(dwant), .v5_drun(drun), .v5_dsafe(dsafe)
`ifdef X86SV_TESTLOAD
   ,.tl_en(tl_en), .tl_r(tl_r), .tl_s(tl_s), .tl_ip(tl_ip), .tl_flags(tl_flags), .tl_md(1'b1), .tl_mdwe(1'b0),
    .dbg_mdwe()
`endif
);

x86sv_v35per per (
    .clk(clk), .ce(ce_core), .reset(reset), .ce_tb(ce_tb | (cpu_ce & stby & nmi_eu & ~nmi_pq)),
    .tb_clr(stby & nmi_eu & ~nmi_pq), .tb_half(tb_half), .clko(clko),
    .ia_en(ia_en), .ia_wr(ia_wr), .ia_a(ia_a), .ia_wd(ia_wd), .ia_rd(ia_rd), .ia_w(ia_w), .ia_hold(ia_hold),
    .rb(rb), .eu_r(dbg_r), .eu_s(dbg_s), .bsw(bsw), .bsw_nb(nb), .ld_r(ld_r), .ld_s(ld_s),
    .xw_en(xw_en), .xw_slot(xw_slot), .xw_lane(xw_lane), .xw_d(xw_d),
    .bp_en(bp_en), .bp_wr(bp_wr), .bp_bank(bp_bank), .bp_slot(bp_slot), .bp_wd(bp_wd), .bp_rd(bp_rd),
    .eu_f01(f01), .f01_we(f01_we), .f01_wd(f01_wd),
    .idb(idb), .ramen(ramen), .wtc(wtc), .rdy_en(rdy_en), .pck(pck), .rf_req(rf_req), .rfw(rfw), .tb_irq(tb_irq),
    .irq(irq), .irq_bs(irq_bs), .irq_vec(irq_vec), .irq_lvl(irq_lvl), .irq_any(irq_any), .nmi_eu(nmi_eu), .iack(iack),
    .fint(fint),
    .p0_i(p0_i), .p1_i(p1_i), .p2_i(p2_i), .pt_i(pt_i), .p0_o(p0_o), .p0_oe(p0_oe), .p1_o(p1_o), .p1_oe(p1_oe),
    .p2_o(p2_o), .p2_oe(p2_oe),
    .pm_req(pm_req), .pm_wr(pm_wr), .pm_word(pm_word), .pm_addr(pm_addr), .pm_wdata(pm_wdata), .pm_nod(pm_nod),
    .pm_ext(pm_ext), .pm_wst(pm_wst), .pm_rel(pm_rel), .pm_rdata(pm_rdata), .pm_act(pm_act), .pm_late(pm_late), .dwant(dwant), .drun(drun), .dsafe(dsafe),
    .op_pop(q_first & q_pop), .hldak(hold_ack), .hldrq(hldrq), .intak(intak), .int_lv(int_lv),
    .rxd(rxd), .cts_i(cts_i), .txd(txd), .cts0_o(cts0_o), .cts0_oe(cts0_oe)
);

assign refrq_n = ~refrq;
assign dec_a   = q_byte;
assign dbg_pop = q_first & q_pop & ~stby & ~wake;     // taken only in a clock the core runs (STOP mode)
assign dbg_qb  = q_byte;
assign dec_sec = sec & ~mf;

endmodule
