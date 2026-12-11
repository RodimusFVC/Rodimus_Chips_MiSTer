// Copyright (C) 2026 Rodimus
// abeq_top: clock-exact A/B equivalence of two m68ksv RTL trees (harness only; verify/abeq_build.sh, tb/abeq.cpp).
// "m68kold" is the reference tree with every m68ksv identifier renamed by the build script (modules, package), "m68ksv"
// the tree under test. Both get the same inputs every clock; ov / nv are every output port of the reference's port list
// (the synthesis port list: no M68KSV_TESTLOAD), concatenated in the same order, so ov != nv is any difference on any
// pin or debug output. The tree under test's FD1094 event outputs are brought out separately (coverage counts only).
// Own code, 2026-11-26.

module abeq_top #(
    parameter int CPU = 68000,
    parameter int RES = 0,
    parameter bit EV  = 1             // 1: the tree under test has the FD1094 event ports (0: an older tree on both sides)
) (
    input  logic        clk,
    input  logic        cen_p,
    input  logic        cen_n,
    input  logic        RESET_n_i,
    input  logic        HALT_n_i,
    input  logic        MODE,
    input  logic [15:0] D_i,
    input  logic        DTACK_n,
    input  logic        BERR_n,
    input  logic        VPA_n,
    input  logic  [2:0] IPL_n,
    input  logic        BR_n,
    input  logic        BGACK_n,
    input  logic  [4:0] dbg_ra,
    input  logic [31:0] D32_i,
    input  logic  [1:0] DSACK_n,
    input  logic        STERM_n,
    input  logic        AVEC_n,
    input  logic        CDIS_n,
    output logic [383:0] ov,
    output logic [383:0] nv,
    // the reference's bus, for the harness's memory model
    output logic [23:1] A,
    output logic        A0,
    output logic        DS_n,
    output logic [15:0] D_o,
    output logic        AS_n,
    output logic        UDS_n,
    output logic        LDS_n,
    output logic        RW,
    output logic  [2:0] FC,
    output logic        BG_n,
    output logic        HALT_n_o,
    output logic [31:0] A32,
    output logic [31:0] D32_o,
    output logic  [1:0] SIZ,
    output logic        dbg_fin,
    output logic [15:0] dbg_ir,
    // tree under test: FD1094 events
    output logic        ev_cmp,
    output logic  [2:0] cmp_reg,
    output logic [31:0] cmp_imm,
    output logic        ev_rte
);

`define ABEQ_PORTS(P) \
    .clk(clk), .cen_p(cen_p), .cen_n(cen_n), .RESET_n_i(RESET_n_i), .RESET_n_o(P``_reset_n_o), .HALT_n_i(HALT_n_i), \
    .HALT_n_o(P``_halt_n_o), .A(P``_a), .A0(P``_a0), .DS_n(P``_ds_n), .MODE(MODE), .D_i(D_i), .D_o(P``_d_o), \
    .D_oe(P``_d_oe), .AS_n(P``_as_n), .UDS_n(P``_uds_n), .LDS_n(P``_lds_n), .RW(P``_rw), .FC(P``_fc), \
    .DTACK_n(DTACK_n), .BERR_n(BERR_n), .VPA_n(VPA_n), .VMA_n(P``_vma_n), .E(P``_e), .IPL_n(IPL_n), .BR_n(BR_n), \
    .BG_n(P``_bg_n), .BGACK_n(BGACK_n), .dbg_fin(P``_dbg_fin), .dbg_upc(P``_dbg_upc), .dbg_pc(P``_dbg_pc), \
    .dbg_sr(P``_dbg_sr), .dbg_ir(P``_dbg_ir), .dbg_irc(P``_dbg_irc), .dbg_ra(dbg_ra), .dbg_rd(P``_dbg_rd), \
    .dbg_vbr(P``_dbg_vbr), .dbg_sfc(P``_dbg_sfc), .dbg_dfc(P``_dbg_dfc), .A32(P``_a32), .D32_i(D32_i), \
    .D32_o(P``_d32_o), .SIZ(P``_siz), .DSACK_n(DSACK_n), .STERM_n(STERM_n), .AVEC_n(AVEC_n), .CDIS_n(CDIS_n), \
    .RMC_n(P``_rmc_n), .ECS_n(P``_ecs_n), .OCS_n(P``_ocs_n), .DBEN_n(P``_dben_n), .IPEND_n(P``_ipend_n), \
    .dbg_cacr(P``_dbg_cacr), .dbg_caar(P``_dbg_caar)

`define ABEQ_DECL(P) \
    logic        P``_reset_n_o, P``_halt_n_o, P``_a0, P``_ds_n, P``_d_oe, P``_as_n, P``_uds_n, P``_lds_n, P``_rw; \
    logic        P``_vma_n, P``_e, P``_bg_n, P``_dbg_fin, P``_rmc_n, P``_ecs_n, P``_ocs_n, P``_dben_n, P``_ipend_n; \
    logic [23:1] P``_a; \
    logic [15:0] P``_d_o, P``_dbg_sr, P``_dbg_ir, P``_dbg_irc; \
    logic  [2:0] P``_fc, P``_dbg_sfc, P``_dbg_dfc; \
    logic [10:0] P``_dbg_upc; \
    logic [31:0] P``_dbg_pc, P``_dbg_rd, P``_dbg_vbr, P``_a32, P``_d32_o, P``_dbg_caar; \
    logic  [1:0] P``_siz, P``_dbg_cacr;

`define ABEQ_VEC(P) \
    {P``_reset_n_o, P``_halt_n_o, P``_a, P``_a0, P``_ds_n, P``_d_o, P``_d_oe, P``_as_n, P``_uds_n, P``_lds_n, P``_rw, \
     P``_fc, P``_vma_n, P``_e, P``_bg_n, P``_dbg_fin, P``_dbg_upc, P``_dbg_pc, P``_dbg_sr, P``_dbg_ir, P``_dbg_irc, \
     P``_dbg_rd, P``_dbg_vbr, P``_dbg_sfc, P``_dbg_dfc, P``_a32, P``_d32_o, P``_siz, P``_rmc_n, P``_ecs_n, P``_ocs_n, \
     P``_dben_n, P``_ipend_n, P``_dbg_cacr, P``_dbg_caar}

`ABEQ_DECL(o)
`ABEQ_DECL(n)

m68kold #(.CPU(CPU), .RES(RES)) u_old (`ABEQ_PORTS(o));
generate
if (EV) begin : g_ev
    m68ksv #(.CPU(CPU), .RES(RES)) u_new (`ABEQ_PORTS(n), .ev_cmp(ev_cmp), .cmp_reg(cmp_reg), .cmp_imm(cmp_imm), .ev_rte(ev_rte));
end else begin : g_noev
    m68ksv #(.CPU(CPU), .RES(RES)) u_new (`ABEQ_PORTS(n));
    assign ev_cmp = 1'b0; assign cmp_reg = 3'd0; assign cmp_imm = 32'd0; assign ev_rte = 1'b0;
end
endgenerate

// ABEQ_VEC is 321 bits (zero-extended to 384)
assign ov = {63'd0, `ABEQ_VEC(o)};
assign nv = {63'd0, `ABEQ_VEC(n)};

assign A = o_a; assign A0 = o_a0; assign DS_n = o_ds_n; assign D_o = o_d_o; assign AS_n = o_as_n; assign UDS_n = o_uds_n;
assign LDS_n = o_lds_n; assign RW = o_rw; assign FC = o_fc; assign BG_n = o_bg_n; assign HALT_n_o = o_halt_n_o;
assign A32 = o_a32; assign D32_o = o_d32_o; assign SIZ = o_siz; assign dbg_fin = o_dbg_fin; assign dbg_ir = o_dbg_ir;

endmodule
