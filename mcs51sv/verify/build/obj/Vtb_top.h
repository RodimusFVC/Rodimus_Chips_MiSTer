// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Primary design header
//
// This header should be included by all source files instantiating the design.
// The class here is then constructed to instantiate the design.
// See the Verilator manual for examples.

#ifndef VERILATED_VTB_TOP_H_
#define VERILATED_VTB_TOP_H_  // guard

#include "verilated_heavy.h"
#include "Vtb_top__Dpi.h"

//==========

class Vtb_top__Syms;

//----------

VL_MODULE(Vtb_top) {
  public:

    // PORTS
    // The application code writes and reads these signals to
    // propagate new values into/out from the Verilated model.
    VL_IN8(clk,0,0);
    VL_IN8(rst,0,0);
    VL_IN8(por,0,0);
    VL_IN8(osc_ce,0,0);
    VL_IN8(rom_d,7,0);
    VL_OUT8(x_do,7,0);
    VL_IN8(x_di,7,0);
    VL_OUT8(x_rd,0,0);
    VL_OUT8(x_wr,0,0);
    VL_IN8(x_ack,0,0);
    VL_IN8(p0_i,7,0);
    VL_IN8(p1_i,7,0);
    VL_IN8(p2_i,7,0);
    VL_IN8(p3_i,7,0);
    VL_OUT8(p0_o,7,0);
    VL_OUT8(p1_o,7,0);
    VL_OUT8(p2_o,7,0);
    VL_OUT8(p3_o,7,0);
    VL_OUT8(p_wr,3,0);
    VL_OUT16(rom_a,15,0);
    VL_OUT16(x_a,15,0);

    // LOCAL SIGNALS
    // Internals; generally not touched by application code
    // Anonymous structures to workaround compiler member-count bugs
    struct {
        CData/*0:0*/ tb_top__DOT__clk;
        CData/*0:0*/ tb_top__DOT__rst;
        CData/*0:0*/ tb_top__DOT__por;
        CData/*0:0*/ tb_top__DOT__osc_ce;
        CData/*7:0*/ tb_top__DOT__rom_d;
        CData/*7:0*/ tb_top__DOT__x_do;
        CData/*7:0*/ tb_top__DOT__x_di;
        CData/*0:0*/ tb_top__DOT__x_rd;
        CData/*0:0*/ tb_top__DOT__x_wr;
        CData/*0:0*/ tb_top__DOT__x_ack;
        CData/*7:0*/ tb_top__DOT__p0_i;
        CData/*7:0*/ tb_top__DOT__p1_i;
        CData/*7:0*/ tb_top__DOT__p2_i;
        CData/*7:0*/ tb_top__DOT__p3_i;
        CData/*7:0*/ tb_top__DOT__p0_o;
        CData/*7:0*/ tb_top__DOT__p1_o;
        CData/*7:0*/ tb_top__DOT__p2_o;
        CData/*7:0*/ tb_top__DOT__p3_o;
        CData/*3:0*/ tb_top__DOT__p_wr;
        CData/*0:0*/ tb_top__DOT__dut__DOT__clk;
        CData/*0:0*/ tb_top__DOT__dut__DOT__rst;
        CData/*0:0*/ tb_top__DOT__dut__DOT__por;
        CData/*0:0*/ tb_top__DOT__dut__DOT__osc_ce;
        CData/*7:0*/ tb_top__DOT__dut__DOT__rom_d;
        CData/*7:0*/ tb_top__DOT__dut__DOT__x_do;
        CData/*7:0*/ tb_top__DOT__dut__DOT__x_di;
        CData/*0:0*/ tb_top__DOT__dut__DOT__x_rd;
        CData/*0:0*/ tb_top__DOT__dut__DOT__x_wr;
        CData/*0:0*/ tb_top__DOT__dut__DOT__x_ack;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p0_i;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p1_i;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p2_i;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p3_i;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p0_o;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p1_o;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p2_o;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p3_o;
        CData/*3:0*/ tb_top__DOT__dut__DOT__p_wr;
        CData/*5:0*/ tb_top__DOT__dut__DOT__st;
        CData/*7:0*/ tb_top__DOT__dut__DOT__op;
        CData/*7:0*/ tb_top__DOT__dut__DOT__b1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__b2;
        CData/*7:0*/ tb_top__DOT__dut__DOT__t;
        CData/*7:0*/ tb_top__DOT__dut__DOT__ptr;
        CData/*7:0*/ tb_top__DOT__dut__DOT__ea;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ea_ind;
        CData/*7:0*/ tb_top__DOT__dut__DOT__wd;
        CData/*2:0*/ tb_top__DOT__dut__DOT__cyc_left;
        CData/*3:0*/ tb_top__DOT__dut__DOT__phase;
        CData/*1:0*/ tb_top__DOT__dut__DOT__pend;
        CData/*0:0*/ tb_top__DOT__dut__DOT__last_tick;
        CData/*0:0*/ tb_top__DOT__dut__DOT__t1ovf;
        CData/*0:0*/ tb_top__DOT__dut__DOT__irq_ent;
        CData/*4:0*/ tb_top__DOT__dut__DOT__pre5;
        CData/*4:0*/ tb_top__DOT__dut__DOT__delayed;
        CData/*2:0*/ tb_top__DOT__dut__DOT__irq_src;
        CData/*1:0*/ tb_top__DOT__dut__DOT__act;
        CData/*0:0*/ tb_top__DOT__dut__DOT__lastjb0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__lastjb1;
        CData/*3:0*/ tb_top__DOT__dut__DOT__dv_cnt;
        CData/*7:0*/ tb_top__DOT__dut__DOT__dv_a;
        CData/*7:0*/ tb_top__DOT__dut__DOT__dv_r;
        CData/*7:0*/ tb_top__DOT__dut__DOT__acc;
        CData/*7:0*/ tb_top__DOT__dut__DOT__breg;
    };
    struct {
        CData/*7:0*/ tb_top__DOT__dut__DOT__sp;
        CData/*7:0*/ tb_top__DOT__dut__DOT__dpl;
        CData/*7:0*/ tb_top__DOT__dut__DOT__dph;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p2;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p3;
        CData/*7:0*/ tb_top__DOT__dut__DOT__tcon;
        CData/*7:0*/ tb_top__DOT__dut__DOT__tmod;
        CData/*7:0*/ tb_top__DOT__dut__DOT__tl0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__th0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__tl1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__th1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__scon;
        CData/*7:0*/ tb_top__DOT__dut__DOT__sbuf;
        CData/*7:0*/ tb_top__DOT__dut__DOT__ie;
        CData/*7:0*/ tb_top__DOT__dut__DOT__ip;
        CData/*7:0*/ tb_top__DOT__dut__DOT__pcon;
        CData/*0:0*/ tb_top__DOT__dut__DOT__cy;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ac;
        CData/*0:0*/ tb_top__DOT__dut__DOT__f0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ov;
        CData/*0:0*/ tb_top__DOT__dut__DOT__f1;
        CData/*1:0*/ tb_top__DOT__dut__DOT__rs;
        CData/*7:0*/ tb_top__DOT__dut__DOT__t0_cnt;
        CData/*7:0*/ tb_top__DOT__dut__DOT__t1_cnt;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ls_i0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ls_i1;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ls_t0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ls_t1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__u_dout;
        CData/*7:0*/ tb_top__DOT__dut__DOT__u_din;
        CData/*3:0*/ tb_top__DOT__dut__DOT__u_txbit;
        CData/*3:0*/ tb_top__DOT__dut__DOT__u_rxbit;
        CData/*0:0*/ tb_top__DOT__dut__DOT__u_txd;
        CData/*0:0*/ tb_top__DOT__dut__DOT__u_rxb8;
        CData/*0:0*/ tb_top__DOT__dut__DOT__u_smod;
        CData/*4:0*/ tb_top__DOT__dut__DOT__u_txclk;
        CData/*4:0*/ tb_top__DOT__dut__DOT__u_rxclk;
        CData/*0:0*/ tb_top__DOT__dut__DOT__par;
        CData/*7:0*/ tb_top__DOT__dut__DOT__psw;
        CData/*1:0*/ tb_top__DOT__dut__DOT__len_m1;
        CData/*2:0*/ tb_top__DOT__dut__DOT__cyc;
        CData/*0:0*/ tb_top__DOT__dut__DOT__a_ri;
        CData/*0:0*/ tb_top__DOT__dut__DOT__a_rwm;
        CData/*2:0*/ tb_top__DOT__dut__DOT__a_rd;
        CData/*2:0*/ tb_top__DOT__dut__DOT__a_wr;
        CData/*7:0*/ tb_top__DOT__dut__DOT__bitbyte;
        CData/*7:0*/ tb_top__DOT__dut__DOT__bmask;
        CData/*0:0*/ tb_top__DOT__dut__DOT__bitv;
        CData/*0:0*/ tb_top__DOT__dut__DOT__rel2;
        CData/*7:0*/ tb_top__DOT__dut__DOT__rel;
        CData/*7:0*/ tb_top__DOT__dut__DOT__s_op;
        CData/*7:0*/ tb_top__DOT__dut__DOT__spp;
        CData/*2:0*/ tb_top__DOT__dut__DOT__txi;
        CData/*2:0*/ tb_top__DOT__dut__DOT__rxi;
        CData/*0:0*/ tb_top__DOT__dut__DOT__is_sub;
        CData/*0:0*/ tb_top__DOT__dut__DOT__cin;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ac_add;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ov_add;
        CData/*0:0*/ tb_top__DOT__dut__DOT__cy_sub;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ac_sub;
        CData/*7:0*/ tb_top__DOT__dut__DOT__diff;
        CData/*0:0*/ tb_top__DOT__dut__DOT__s8_7;
    };
    struct {
        CData/*0:0*/ tb_top__DOT__dut__DOT__ov_sub;
        CData/*0:0*/ tb_top__DOT__dut__DOT__da_c;
        CData/*7:0*/ tb_top__DOT__dut__DOT__cj_l;
        CData/*7:0*/ tb_top__DOT__dut__DOT__cj_r;
        CData/*7:0*/ tb_top__DOT__dut__DOT__iram_q;
        CData/*6:0*/ tb_top__DOT__dut__DOT__ra;
        CData/*6:0*/ tb_top__DOT__dut__DOT__iram_wa;
        CData/*7:0*/ tb_top__DOT__dut__DOT__iram_wd;
        CData/*0:0*/ tb_top__DOT__dut__DOT__iram_we;
        CData/*6:0*/ tb_top__DOT__dut__DOT__por_a;
        CData/*7:0*/ tb_top__DOT__dut__DOT__rd_addr;
        CData/*7:0*/ tb_top__DOT__dut__DOT__waddr;
        CData/*0:0*/ tb_top__DOT__dut__DOT__w_ind;
        CData/*7:0*/ tb_top__DOT__dut__DOT__sfr_q;
        CData/*0:0*/ tb_top__DOT__dut__DOT__rwm;
        CData/*7:0*/ tb_top__DOT__dut__DOT__rd_val;
        CData/*7:0*/ tb_top__DOT__dut__DOT__stk_val;
        CData/*4:0*/ tb_top__DOT__dut__DOT__pend5;
        CData/*4:0*/ tb_top__DOT__dut__DOT__ints;
        CData/*4:0*/ tb_top__DOT__dut__DOT__hp;
        CData/*3:0*/ tb_top__DOT__dut__DOT__lp;
        CData/*0:0*/ tb_top__DOT__dut__DOT__req_prio;
        CData/*3:0*/ tb_top__DOT__dut__DOT__sel;
        CData/*2:0*/ tb_top__DOT__dut__DOT__sel_i;
        CData/*0:0*/ tb_top__DOT__dut__DOT__take;
        CData/*3:0*/ tb_top__DOT__dut__DOT__cur_ln;
        CData/*3:0*/ tb_top__DOT__dut__DOT__ev_as;
        CData/*1:0*/ tb_top__DOT__dut__DOT__ev_cl;
        CData/*0:0*/ tb_top__DOT__dut__DOT__run0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__run1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_tl0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_th0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_tl1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_th1;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_tf0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_tf1;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_t1ovf;
        CData/*0:0*/ tb_top__DOT__dut__DOT__take0;
        CData/*0:0*/ tb_top__DOT__dut__DOT__take1;
        CData/*7:0*/ tb_top__DOT__dut__DOT__s8r_0;
        CData/*7:0*/ tb_top__DOT__dut__DOT__s8r_1;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ovf1;
        CData/*0:0*/ tb_top__DOT__dut__DOT__ser_src;
        CData/*1:0*/ tb_top__DOT__dut__DOT__s_mode;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_dout;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_din;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_sbuf;
        CData/*7:0*/ tb_top__DOT__dut__DOT__n_p3;
        CData/*7:0*/ tb_top__DOT__dut__DOT__p3_evv;
        CData/*3:0*/ tb_top__DOT__dut__DOT__n_txbit;
        CData/*3:0*/ tb_top__DOT__dut__DOT__n_rxbit;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_txd;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_rxb8;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_smod;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_ti;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_ri;
        CData/*0:0*/ tb_top__DOT__dut__DOT__n_rb8;
        CData/*0:0*/ tb_top__DOT__dut__DOT__p3_ev;
        CData/*0:0*/ tb_top__DOT__dut__DOT__s_skip;
        CData/*0:0*/ tb_top__DOT__dut__DOT__s_data;
        CData/*0:0*/ tb_top__DOT__dut__DOT__tx_call;
        CData/*0:0*/ tb_top__DOT__dut__DOT__tx_val;
        CData/*4:0*/ tb_top__DOT__dut__DOT__n_txclk;
        CData/*4:0*/ tb_top__DOT__dut__DOT__n_rxclk;
    };
    struct {
        CData/*0:0*/ tb_top__DOT__dut__DOT__tick_acc;
        CData/*0:0*/ tb_top__DOT__dut__DOT__wrap;
        CData/*0:0*/ tb_top__DOT__dut__DOT__pend_inc;
        SData/*15:0*/ tb_top__DOT__rom_a;
        SData/*15:0*/ tb_top__DOT__x_a;
        SData/*15:0*/ tb_top__DOT__dut__DOT__rom_a;
        SData/*15:0*/ tb_top__DOT__dut__DOT__x_a;
        SData/*15:0*/ tb_top__DOT__dut__DOT__pc;
        SData/*15:0*/ tb_top__DOT__dut__DOT__tgt;
        SData/*15:0*/ tb_top__DOT__dut__DOT__jbfall;
        SData/*15:0*/ tb_top__DOT__dut__DOT__rel_tgt;
        SData/*15:0*/ tb_top__DOT__dut__DOT__aj_tgt;
        SData/*8:0*/ tb_top__DOT__dut__DOT__sum;
        SData/*8:0*/ tb_top__DOT__dut__DOT__sbc;
        SData/*8:0*/ tb_top__DOT__dut__DOT__da1;
        SData/*8:0*/ tb_top__DOT__dut__DOT__da2;
        SData/*15:0*/ tb_top__DOT__dut__DOT__mul_r;
        SData/*8:0*/ tb_top__DOT__dut__DOT__d0;
        SData/*8:0*/ tb_top__DOT__dut__DOT__d1;
        SData/*13:0*/ tb_top__DOT__dut__DOT__s13_0;
        SData/*13:0*/ tb_top__DOT__dut__DOT__s13_1;
        SData/*8:0*/ tb_top__DOT__dut__DOT__s8_0;
        SData/*8:0*/ tb_top__DOT__dut__DOT__s8_1;
        SData/*8:0*/ tb_top__DOT__dut__DOT__s8h;
        VlWide<24>/*767:0*/ tb_top__DOT__dut__DOT__CYC_TAB;
        VlWide<16>/*511:0*/ tb_top__DOT__dut__DOT__LEN_TAB;
        IData/*16:0*/ tb_top__DOT__dut__DOT__s16_0;
        IData/*16:0*/ tb_top__DOT__dut__DOT__s16_1;
        VlUnpacked<CData/*7:0*/, 128> tb_top__DOT__dut__DOT__iram;
    };

    // LOCAL VARIABLES
    // Internals; generally not touched by application code
    CData/*7:0*/ __Vtableidx1;
    CData/*0:0*/ __Vclklast__TOP__clk;
    static VlUnpacked<CData/*0:0*/, 256> __Vtable1_tb_top__DOT__dut__DOT__a_ri;
    static VlUnpacked<CData/*2:0*/, 256> __Vtable1_tb_top__DOT__dut__DOT__a_rd;
    static VlUnpacked<CData/*2:0*/, 256> __Vtable1_tb_top__DOT__dut__DOT__a_wr;
    static VlUnpacked<CData/*0:0*/, 256> __Vtable1_tb_top__DOT__dut__DOT__a_rwm;

    // INTERNAL VARIABLES
    // Internals; generally not touched by application code
    Vtb_top__Syms* __VlSymsp;  // Symbol table

    // PARAMETERS
    // Parameters marked /*verilator public*/ for use by application code
    enum _IDatatb_top__DOT__dut__DOT__S_BURN { tb_top__DOT__dut__DOT__S_BURN = 0U};
    static const IData var_tb_top__DOT__dut__DOT__S_BURN;
    enum _IDatatb_top__DOT__dut__DOT__S_TK0 { tb_top__DOT__dut__DOT__S_TK0 = 1U};
    static const IData var_tb_top__DOT__dut__DOT__S_TK0;
    enum _IDatatb_top__DOT__dut__DOT__S_TK1 { tb_top__DOT__dut__DOT__S_TK1 = 2U};
    static const IData var_tb_top__DOT__dut__DOT__S_TK1;
    enum _IDatatb_top__DOT__dut__DOT__S_TK2 { tb_top__DOT__dut__DOT__S_TK2 = 3U};
    static const IData var_tb_top__DOT__dut__DOT__S_TK2;
    enum _IDatatb_top__DOT__dut__DOT__S_TK3 { tb_top__DOT__dut__DOT__S_TK3 = 4U};
    static const IData var_tb_top__DOT__dut__DOT__S_TK3;
    enum _IDatatb_top__DOT__dut__DOT__S_POLL0 { tb_top__DOT__dut__DOT__S_POLL0 = 5U};
    static const IData var_tb_top__DOT__dut__DOT__S_POLL0;
    enum _IDatatb_top__DOT__dut__DOT__S_POLL1 { tb_top__DOT__dut__DOT__S_POLL1 = 6U};
    static const IData var_tb_top__DOT__dut__DOT__S_POLL1;
    enum _IDatatb_top__DOT__dut__DOT__S_POLL2 { tb_top__DOT__dut__DOT__S_POLL2 = 7U};
    static const IData var_tb_top__DOT__dut__DOT__S_POLL2;
    enum _IDatatb_top__DOT__dut__DOT__S_POLL3 { tb_top__DOT__dut__DOT__S_POLL3 = 8U};
    static const IData var_tb_top__DOT__dut__DOT__S_POLL3;
    enum _IDatatb_top__DOT__dut__DOT__S_PU0 { tb_top__DOT__dut__DOT__S_PU0 = 9U};
    static const IData var_tb_top__DOT__dut__DOT__S_PU0;
    enum _IDatatb_top__DOT__dut__DOT__S_PU1 { tb_top__DOT__dut__DOT__S_PU1 = 0xaU};
    static const IData var_tb_top__DOT__dut__DOT__S_PU1;
    enum _IDatatb_top__DOT__dut__DOT__S_F0 { tb_top__DOT__dut__DOT__S_F0 = 0xbU};
    static const IData var_tb_top__DOT__dut__DOT__S_F0;
    enum _IDatatb_top__DOT__dut__DOT__S_F1 { tb_top__DOT__dut__DOT__S_F1 = 0xcU};
    static const IData var_tb_top__DOT__dut__DOT__S_F1;
    enum _IDatatb_top__DOT__dut__DOT__S_F2 { tb_top__DOT__dut__DOT__S_F2 = 0xdU};
    static const IData var_tb_top__DOT__dut__DOT__S_F2;
    enum _IDatatb_top__DOT__dut__DOT__S_F3 { tb_top__DOT__dut__DOT__S_F3 = 0xeU};
    static const IData var_tb_top__DOT__dut__DOT__S_F3;
    enum _IDatatb_top__DOT__dut__DOT__S_F4 { tb_top__DOT__dut__DOT__S_F4 = 0xfU};
    static const IData var_tb_top__DOT__dut__DOT__S_F4;
    enum _IDatatb_top__DOT__dut__DOT__S_DEC { tb_top__DOT__dut__DOT__S_DEC = 0x10U};
    static const IData var_tb_top__DOT__dut__DOT__S_DEC;
    enum _IDatatb_top__DOT__dut__DOT__S_RI0 { tb_top__DOT__dut__DOT__S_RI0 = 0x11U};
    static const IData var_tb_top__DOT__dut__DOT__S_RI0;
    enum _IDatatb_top__DOT__dut__DOT__S_RI1 { tb_top__DOT__dut__DOT__S_RI1 = 0x12U};
    static const IData var_tb_top__DOT__dut__DOT__S_RI1;
    enum _IDatatb_top__DOT__dut__DOT__S_RD0 { tb_top__DOT__dut__DOT__S_RD0 = 0x13U};
    static const IData var_tb_top__DOT__dut__DOT__S_RD0;
    enum _IDatatb_top__DOT__dut__DOT__S_RD1 { tb_top__DOT__dut__DOT__S_RD1 = 0x14U};
    static const IData var_tb_top__DOT__dut__DOT__S_RD1;
    enum _IDatatb_top__DOT__dut__DOT__S_EX { tb_top__DOT__dut__DOT__S_EX = 0x15U};
    static const IData var_tb_top__DOT__dut__DOT__S_EX;
    enum _IDatatb_top__DOT__dut__DOT__S_WR { tb_top__DOT__dut__DOT__S_WR = 0x16U};
    static const IData var_tb_top__DOT__dut__DOT__S_WR;
    enum _IDatatb_top__DOT__dut__DOT__S_POP2 { tb_top__DOT__dut__DOT__S_POP2 = 0x17U};
    static const IData var_tb_top__DOT__dut__DOT__S_POP2;
    enum _IDatatb_top__DOT__dut__DOT__S_RT0 { tb_top__DOT__dut__DOT__S_RT0 = 0x18U};
    static const IData var_tb_top__DOT__dut__DOT__S_RT0;
    enum _IDatatb_top__DOT__dut__DOT__S_RT1 { tb_top__DOT__dut__DOT__S_RT1 = 0x19U};
    static const IData var_tb_top__DOT__dut__DOT__S_RT1;
    enum _IDatatb_top__DOT__dut__DOT__S_RT2 { tb_top__DOT__dut__DOT__S_RT2 = 0x1aU};
    static const IData var_tb_top__DOT__dut__DOT__S_RT2;
    enum _IDatatb_top__DOT__dut__DOT__S_RT3 { tb_top__DOT__dut__DOT__S_RT3 = 0x1bU};
    static const IData var_tb_top__DOT__dut__DOT__S_RT3;
    enum _IDatatb_top__DOT__dut__DOT__S_MX { tb_top__DOT__dut__DOT__S_MX = 0x1cU};
    static const IData var_tb_top__DOT__dut__DOT__S_MX;
    enum _IDatatb_top__DOT__dut__DOT__S_MC0 { tb_top__DOT__dut__DOT__S_MC0 = 0x1dU};
    static const IData var_tb_top__DOT__dut__DOT__S_MC0;
    enum _IDatatb_top__DOT__dut__DOT__S_MC1 { tb_top__DOT__dut__DOT__S_MC1 = 0x1eU};
    static const IData var_tb_top__DOT__dut__DOT__S_MC1;
    enum _IDatatb_top__DOT__dut__DOT__S_MC2 { tb_top__DOT__dut__DOT__S_MC2 = 0x1fU};
    static const IData var_tb_top__DOT__dut__DOT__S_MC2;
    enum _IDatatb_top__DOT__dut__DOT__S_DV { tb_top__DOT__dut__DOT__S_DV = 0x20U};
    static const IData var_tb_top__DOT__dut__DOT__S_DV;
    enum _IDatatb_top__DOT__dut__DOT__RD_NONE { tb_top__DOT__dut__DOT__RD_NONE = 0U};
    static const IData var_tb_top__DOT__dut__DOT__RD_NONE;
    enum _IDatatb_top__DOT__dut__DOT__RD_DIR { tb_top__DOT__dut__DOT__RD_DIR = 1U};
    static const IData var_tb_top__DOT__dut__DOT__RD_DIR;
    enum _IDatatb_top__DOT__dut__DOT__RD_IND { tb_top__DOT__dut__DOT__RD_IND = 2U};
    static const IData var_tb_top__DOT__dut__DOT__RD_IND;
    enum _IDatatb_top__DOT__dut__DOT__RD_REG { tb_top__DOT__dut__DOT__RD_REG = 3U};
    static const IData var_tb_top__DOT__dut__DOT__RD_REG;
    enum _IDatatb_top__DOT__dut__DOT__RD_STK { tb_top__DOT__dut__DOT__RD_STK = 4U};
    static const IData var_tb_top__DOT__dut__DOT__RD_STK;
    enum _IDatatb_top__DOT__dut__DOT__RD_BIT { tb_top__DOT__dut__DOT__RD_BIT = 5U};
    static const IData var_tb_top__DOT__dut__DOT__RD_BIT;
    enum _IDatatb_top__DOT__dut__DOT__WR_NONE { tb_top__DOT__dut__DOT__WR_NONE = 0U};
    static const IData var_tb_top__DOT__dut__DOT__WR_NONE;
    enum _IDatatb_top__DOT__dut__DOT__WR_EA { tb_top__DOT__dut__DOT__WR_EA = 1U};
    static const IData var_tb_top__DOT__dut__DOT__WR_EA;
    enum _IDatatb_top__DOT__dut__DOT__WR_B1 { tb_top__DOT__dut__DOT__WR_B1 = 2U};
    static const IData var_tb_top__DOT__dut__DOT__WR_B1;
    enum _IDatatb_top__DOT__dut__DOT__WR_B2 { tb_top__DOT__dut__DOT__WR_B2 = 3U};
    static const IData var_tb_top__DOT__dut__DOT__WR_B2;
    enum _IDatatb_top__DOT__dut__DOT__WR_PTR { tb_top__DOT__dut__DOT__WR_PTR = 4U};
    static const IData var_tb_top__DOT__dut__DOT__WR_PTR;
    enum _IDatatb_top__DOT__dut__DOT__WR_REG { tb_top__DOT__dut__DOT__WR_REG = 5U};
    static const IData var_tb_top__DOT__dut__DOT__WR_REG;
    enum _IDatatb_top__DOT__dut__DOT__WR_SP { tb_top__DOT__dut__DOT__WR_SP = 6U};
    static const IData var_tb_top__DOT__dut__DOT__WR_SP;
    enum _IDatatb_top__DOT__dut__DOT__SIO_IDLE { tb_top__DOT__dut__DOT__SIO_IDLE = 0U};
    static const IData var_tb_top__DOT__dut__DOT__SIO_IDLE;
    enum _IDatatb_top__DOT__dut__DOT__SIO_START_LE { tb_top__DOT__dut__DOT__SIO_START_LE = 1U};
    static const IData var_tb_top__DOT__dut__DOT__SIO_START_LE;
    enum _IDatatb_top__DOT__dut__DOT__SIO_START { tb_top__DOT__dut__DOT__SIO_START = 2U};
    static const IData var_tb_top__DOT__dut__DOT__SIO_START;
    enum _IDatatb_top__DOT__dut__DOT__SIO_DATA0 { tb_top__DOT__dut__DOT__SIO_DATA0 = 3U};
    static const IData var_tb_top__DOT__dut__DOT__SIO_DATA0;
    enum _IDatatb_top__DOT__dut__DOT__SIO_DATA7 { tb_top__DOT__dut__DOT__SIO_DATA7 = 0xaU};
    static const IData var_tb_top__DOT__dut__DOT__SIO_DATA7;
    enum _IDatatb_top__DOT__dut__DOT__SIO_DATA8 { tb_top__DOT__dut__DOT__SIO_DATA8 = 0xbU};
    static const IData var_tb_top__DOT__dut__DOT__SIO_DATA8;
    enum _IDatatb_top__DOT__dut__DOT__SIO_STOP { tb_top__DOT__dut__DOT__SIO_STOP = 0xcU};
    static const IData var_tb_top__DOT__dut__DOT__SIO_STOP;

    // CONSTRUCTORS
  private:
    VL_UNCOPYABLE(Vtb_top);  ///< Copying not allowed
  public:
    /// Construct the model; called by application code
    /// If contextp is null, then the model will use the default global context
    /// If name is "", then makes a wrapper with a
    /// single model invisible with respect to DPI scope names.
    Vtb_top(VerilatedContext* contextp, const char* name = "TOP");
    Vtb_top(const char* name = "TOP")
      : Vtb_top(nullptr, name) {}
    /// Destroy the model; called (often implicitly) by application code
    ~Vtb_top();

    // API METHODS
    /// Return current simulation context for this model.
    /// Used to get to e.g. simulation time via contextp()->time()
    VerilatedContext* contextp();
    /// Evaluate the model.  Application must call when inputs change.
    void eval() { eval_step(); }
    /// Evaluate when calling multiple units/models per time step.
    void eval_step();
    /// Evaluate at end of a timestep for tracing, when using eval_step().
    /// Application must call after all eval() and before time changes.
    void eval_end_step() {}
    /// Simulation complete, run final blocks.  Application must call on completion.
    void final();

    // INTERNAL METHODS
    static void _eval_initial_loop(Vtb_top__Syms* __restrict vlSymsp);
    void __Vconfigure(Vtb_top__Syms* symsp, bool first);
  private:
    static QData _change_request(Vtb_top__Syms* __restrict vlSymsp);
    static QData _change_request_1(Vtb_top__Syms* __restrict vlSymsp);
  public:
    static void _combo__TOP__2(Vtb_top__Syms* __restrict vlSymsp);
    static void _combo__TOP__5(Vtb_top__Syms* __restrict vlSymsp);
  private:
    static void _ctor_var_reset(Vtb_top* self) VL_ATTR_COLD;
  public:
    static void _eval(Vtb_top__Syms* __restrict vlSymsp);
  private:
#ifdef VL_DEBUG
    void _eval_debug_assertions();
#endif  // VL_DEBUG
  public:
    static void _eval_initial(Vtb_top__Syms* __restrict vlSymsp) VL_ATTR_COLD;
    static void _eval_settle(Vtb_top__Syms* __restrict vlSymsp) VL_ATTR_COLD;
    static void _initial__TOP__1(Vtb_top__Syms* __restrict vlSymsp) VL_ATTR_COLD;
    static void _sequent__TOP__4(Vtb_top__Syms* __restrict vlSymsp);
    static void _settle__TOP__3(Vtb_top__Syms* __restrict vlSymsp) VL_ATTR_COLD;
} VL_ATTR_ALIGNED(VL_CACHE_LINE_BYTES);

//----------


#endif  // guard
