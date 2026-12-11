// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtb_top.h for the primary calling header

#include "Vtb_top.h"
#include "Vtb_top__Syms.h"

#include "verilated_dpi.h"

//==========

VerilatedContext* Vtb_top::contextp() {
    return __VlSymsp->_vm_contextp__;
}

void Vtb_top::eval_step() {
    VL_DEBUG_IF(VL_DBG_MSGF("+++++TOP Evaluate Vtb_top::eval\n"); );
    Vtb_top__Syms* __restrict vlSymsp = this->__VlSymsp;  // Setup global symbol table
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
#ifdef VL_DEBUG
    // Debug assertions
    _eval_debug_assertions();
#endif  // VL_DEBUG
    // Initialize
    if (VL_UNLIKELY(!vlSymsp->__Vm_didInit)) _eval_initial_loop(vlSymsp);
    // Evaluate till stable
    int __VclockLoop = 0;
    QData __Vchange = 1;
    do {
        VL_DEBUG_IF(VL_DBG_MSGF("+ Clock loop\n"););
        _eval(vlSymsp);
        if (VL_UNLIKELY(++__VclockLoop > 100)) {
            // About to fail, so enable debug to see what's not settling.
            // Note you must run make with OPT=-DVL_DEBUG for debug prints.
            int __Vsaved_debug = Verilated::debug();
            Verilated::debug(1);
            __Vchange = _change_request(vlSymsp);
            Verilated::debug(__Vsaved_debug);
            VL_FATAL_MT("/Work/Projects/Rodimus_Chips_MiSTer/mcs51sv/verify/tb_top.sv", 2, "",
                "Verilated model didn't converge\n"
                "- See https://verilator.org/warn/DIDNOTCONVERGE");
        } else {
            __Vchange = _change_request(vlSymsp);
        }
    } while (VL_UNLIKELY(__Vchange));
}

void Vtb_top::_eval_initial_loop(Vtb_top__Syms* __restrict vlSymsp) {
    vlSymsp->__Vm_didInit = true;
    _eval_initial(vlSymsp);
    // Evaluate till stable
    int __VclockLoop = 0;
    QData __Vchange = 1;
    do {
        _eval_settle(vlSymsp);
        _eval(vlSymsp);
        if (VL_UNLIKELY(++__VclockLoop > 100)) {
            // About to fail, so enable debug to see what's not settling.
            // Note you must run make with OPT=-DVL_DEBUG for debug prints.
            int __Vsaved_debug = Verilated::debug();
            Verilated::debug(1);
            __Vchange = _change_request(vlSymsp);
            Verilated::debug(__Vsaved_debug);
            VL_FATAL_MT("/Work/Projects/Rodimus_Chips_MiSTer/mcs51sv/verify/tb_top.sv", 2, "",
                "Verilated model didn't DC converge\n"
                "- See https://verilator.org/warn/DIDNOTCONVERGE");
        } else {
            __Vchange = _change_request(vlSymsp);
        }
    } while (VL_UNLIKELY(__Vchange));
}

VL_INLINE_OPT void Vtb_top::_combo__TOP__2(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_combo__TOP__2\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->tb_top__DOT__clk = vlTOPp->clk;
    vlTOPp->tb_top__DOT__rst = vlTOPp->rst;
    vlTOPp->tb_top__DOT__por = vlTOPp->por;
    vlTOPp->tb_top__DOT__osc_ce = vlTOPp->osc_ce;
    vlTOPp->tb_top__DOT__rom_d = vlTOPp->rom_d;
    vlTOPp->tb_top__DOT__x_di = vlTOPp->x_di;
    vlTOPp->tb_top__DOT__x_ack = vlTOPp->x_ack;
    vlTOPp->tb_top__DOT__p0_i = vlTOPp->p0_i;
    vlTOPp->tb_top__DOT__p1_i = vlTOPp->p1_i;
    vlTOPp->tb_top__DOT__p2_i = vlTOPp->p2_i;
    vlTOPp->tb_top__DOT__p3_i = vlTOPp->p3_i;
    vlTOPp->tb_top__DOT__dut__DOT__clk = vlTOPp->tb_top__DOT__clk;
    vlTOPp->tb_top__DOT__dut__DOT__rst = vlTOPp->tb_top__DOT__rst;
    vlTOPp->tb_top__DOT__dut__DOT__por = vlTOPp->tb_top__DOT__por;
    vlTOPp->tb_top__DOT__dut__DOT__osc_ce = vlTOPp->tb_top__DOT__osc_ce;
    vlTOPp->tb_top__DOT__dut__DOT__rom_d = vlTOPp->tb_top__DOT__rom_d;
    vlTOPp->tb_top__DOT__dut__DOT__x_di = vlTOPp->tb_top__DOT__x_di;
    vlTOPp->tb_top__DOT__dut__DOT__x_ack = vlTOPp->tb_top__DOT__x_ack;
    vlTOPp->tb_top__DOT__dut__DOT__p0_i = vlTOPp->tb_top__DOT__p0_i;
    vlTOPp->tb_top__DOT__dut__DOT__p1_i = vlTOPp->tb_top__DOT__p1_i;
    vlTOPp->tb_top__DOT__dut__DOT__p2_i = vlTOPp->tb_top__DOT__p2_i;
    vlTOPp->tb_top__DOT__dut__DOT__p3_i = vlTOPp->tb_top__DOT__p3_i;
}

VL_INLINE_OPT void Vtb_top::_sequent__TOP__4(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_sequent__TOP__4\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Variables
    CData/*6:0*/ __Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v0;
    CData/*0:0*/ __Vdlyvset__tb_top__DOT__dut__DOT__iram__v0;
    CData/*6:0*/ __Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v1;
    CData/*7:0*/ __Vdlyvval__tb_top__DOT__dut__DOT__iram__v1;
    CData/*0:0*/ __Vdlyvset__tb_top__DOT__dut__DOT__iram__v1;
    CData/*3:0*/ __Vdly__tb_top__DOT__dut__DOT__phase;
    CData/*5:0*/ __Vdly__tb_top__DOT__dut__DOT__st;
    CData/*2:0*/ __Vdly__tb_top__DOT__dut__DOT__cyc_left;
    CData/*1:0*/ __Vdly__tb_top__DOT__dut__DOT__act;
    CData/*4:0*/ __Vdly__tb_top__DOT__dut__DOT__delayed;
    CData/*4:0*/ __Vdly__tb_top__DOT__dut__DOT__pre5;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__last_tick;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__t1ovf;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__irq_ent;
    CData/*2:0*/ __Vdly__tb_top__DOT__dut__DOT__irq_src;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__lastjb0;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__lastjb1;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__acc;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__breg;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__sp;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__dpl;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__dph;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__cy;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__tcon;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__scon;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__t0_cnt;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__t1_cnt;
    CData/*0:0*/ __Vdly__tb_top__DOT__dut__DOT__u_txd;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__op;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__b1;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__b2;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__t;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__wd;
    CData/*3:0*/ __Vdly__tb_top__DOT__dut__DOT__dv_cnt;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__dv_a;
    CData/*7:0*/ __Vdly__tb_top__DOT__dut__DOT__dv_r;
    SData/*15:0*/ __Vdly__tb_top__DOT__dut__DOT__pc;
    SData/*15:0*/ __Vdly__tb_top__DOT__dut__DOT__jbfall;
    SData/*15:0*/ __Vdly__tb_top__DOT__dut__DOT__tgt;
    // Body
    __Vdly__tb_top__DOT__dut__DOT__phase = vlTOPp->tb_top__DOT__dut__DOT__phase;
    __Vdlyvset__tb_top__DOT__dut__DOT__iram__v0 = 0U;
    __Vdlyvset__tb_top__DOT__dut__DOT__iram__v1 = 0U;
    __Vdly__tb_top__DOT__dut__DOT__dv_r = vlTOPp->tb_top__DOT__dut__DOT__dv_r;
    __Vdly__tb_top__DOT__dut__DOT__dv_a = vlTOPp->tb_top__DOT__dut__DOT__dv_a;
    __Vdly__tb_top__DOT__dut__DOT__dv_cnt = vlTOPp->tb_top__DOT__dut__DOT__dv_cnt;
    __Vdly__tb_top__DOT__dut__DOT__tgt = vlTOPp->tb_top__DOT__dut__DOT__tgt;
    __Vdly__tb_top__DOT__dut__DOT__jbfall = vlTOPp->tb_top__DOT__dut__DOT__jbfall;
    __Vdly__tb_top__DOT__dut__DOT__lastjb1 = vlTOPp->tb_top__DOT__dut__DOT__lastjb1;
    __Vdly__tb_top__DOT__dut__DOT__lastjb0 = vlTOPp->tb_top__DOT__dut__DOT__lastjb0;
    __Vdly__tb_top__DOT__dut__DOT__irq_src = vlTOPp->tb_top__DOT__dut__DOT__irq_src;
    __Vdly__tb_top__DOT__dut__DOT__irq_ent = vlTOPp->tb_top__DOT__dut__DOT__irq_ent;
    __Vdly__tb_top__DOT__dut__DOT__t1ovf = vlTOPp->tb_top__DOT__dut__DOT__t1ovf;
    __Vdly__tb_top__DOT__dut__DOT__last_tick = vlTOPp->tb_top__DOT__dut__DOT__last_tick;
    __Vdly__tb_top__DOT__dut__DOT__pre5 = vlTOPp->tb_top__DOT__dut__DOT__pre5;
    __Vdly__tb_top__DOT__dut__DOT__cyc_left = vlTOPp->tb_top__DOT__dut__DOT__cyc_left;
    __Vdly__tb_top__DOT__dut__DOT__wd = vlTOPp->tb_top__DOT__dut__DOT__wd;
    __Vdly__tb_top__DOT__dut__DOT__act = vlTOPp->tb_top__DOT__dut__DOT__act;
    __Vdly__tb_top__DOT__dut__DOT__pc = vlTOPp->tb_top__DOT__dut__DOT__pc;
    __Vdly__tb_top__DOT__dut__DOT__b2 = vlTOPp->tb_top__DOT__dut__DOT__b2;
    __Vdly__tb_top__DOT__dut__DOT__breg = vlTOPp->tb_top__DOT__dut__DOT__breg;
    __Vdly__tb_top__DOT__dut__DOT__t1_cnt = vlTOPp->tb_top__DOT__dut__DOT__t1_cnt;
    __Vdly__tb_top__DOT__dut__DOT__t0_cnt = vlTOPp->tb_top__DOT__dut__DOT__t0_cnt;
    __Vdly__tb_top__DOT__dut__DOT__u_txd = vlTOPp->tb_top__DOT__dut__DOT__u_txd;
    __Vdly__tb_top__DOT__dut__DOT__dph = vlTOPp->tb_top__DOT__dut__DOT__dph;
    __Vdly__tb_top__DOT__dut__DOT__dpl = vlTOPp->tb_top__DOT__dut__DOT__dpl;
    __Vdly__tb_top__DOT__dut__DOT__sp = vlTOPp->tb_top__DOT__dut__DOT__sp;
    __Vdly__tb_top__DOT__dut__DOT__t = vlTOPp->tb_top__DOT__dut__DOT__t;
    __Vdly__tb_top__DOT__dut__DOT__st = vlTOPp->tb_top__DOT__dut__DOT__st;
    __Vdly__tb_top__DOT__dut__DOT__cy = vlTOPp->tb_top__DOT__dut__DOT__cy;
    __Vdly__tb_top__DOT__dut__DOT__b1 = vlTOPp->tb_top__DOT__dut__DOT__b1;
    __Vdly__tb_top__DOT__dut__DOT__delayed = vlTOPp->tb_top__DOT__dut__DOT__delayed;
    __Vdly__tb_top__DOT__dut__DOT__acc = vlTOPp->tb_top__DOT__dut__DOT__acc;
    __Vdly__tb_top__DOT__dut__DOT__tcon = vlTOPp->tb_top__DOT__dut__DOT__tcon;
    __Vdly__tb_top__DOT__dut__DOT__op = vlTOPp->tb_top__DOT__dut__DOT__op;
    __Vdly__tb_top__DOT__dut__DOT__scon = vlTOPp->tb_top__DOT__dut__DOT__scon;
    vlTOPp->tb_top__DOT__dut__DOT__pend = (((IData)(vlTOPp->rst) 
                                            | (IData)(vlTOPp->por))
                                            ? 0U : 
                                           (3U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__pend) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__pend_inc)) 
                                                  - (IData)(vlTOPp->tb_top__DOT__dut__DOT__tick_acc))));
    if (((IData)(vlTOPp->rst) | (IData)(vlTOPp->por))) {
        __Vdly__tb_top__DOT__dut__DOT__phase = 0U;
    } else if (vlTOPp->osc_ce) {
        __Vdly__tb_top__DOT__dut__DOT__phase = ((0xbU 
                                                 == (IData)(vlTOPp->tb_top__DOT__dut__DOT__phase))
                                                 ? 0U
                                                 : 
                                                (0xfU 
                                                 & ((IData)(1U) 
                                                    + (IData)(vlTOPp->tb_top__DOT__dut__DOT__phase))));
    }
    if (vlTOPp->por) {
        __Vdlyvset__tb_top__DOT__dut__DOT__iram__v0 = 1U;
        __Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v0 
            = vlTOPp->tb_top__DOT__dut__DOT__por_a;
        vlTOPp->tb_top__DOT__dut__DOT__por_a = (0x7fU 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__por_a)));
    } else if (vlTOPp->tb_top__DOT__dut__DOT__iram_we) {
        __Vdlyvval__tb_top__DOT__dut__DOT__iram__v1 
            = vlTOPp->tb_top__DOT__dut__DOT__iram_wd;
        __Vdlyvset__tb_top__DOT__dut__DOT__iram__v1 = 1U;
        __Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v1 
            = vlTOPp->tb_top__DOT__dut__DOT__iram_wa;
    }
    vlTOPp->tb_top__DOT__dut__DOT__ls_t0 = (1U & ((~ 
                                                   ((IData)(vlTOPp->rst) 
                                                    | (IData)(vlTOPp->por))) 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln) 
                                                     >> 2U)));
    vlTOPp->tb_top__DOT__dut__DOT__ls_t1 = (1U & ((~ 
                                                   ((IData)(vlTOPp->rst) 
                                                    | (IData)(vlTOPp->por))) 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln) 
                                                     >> 3U)));
    vlTOPp->tb_top__DOT__dut__DOT__ls_i1 = (1U & ((~ 
                                                   ((IData)(vlTOPp->rst) 
                                                    | (IData)(vlTOPp->por))) 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln) 
                                                     >> 1U)));
    vlTOPp->tb_top__DOT__dut__DOT__ls_i0 = (1U & ((~ 
                                                   ((IData)(vlTOPp->rst) 
                                                    | (IData)(vlTOPp->por))) 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln)));
    vlTOPp->tb_top__DOT__dut__DOT__p_wr = 0U;
    if (((IData)(vlTOPp->rst) | (IData)(vlTOPp->por))) {
        __Vdly__tb_top__DOT__dut__DOT__st = 5U;
        __Vdly__tb_top__DOT__dut__DOT__pc = 0U;
        __Vdly__tb_top__DOT__dut__DOT__cyc_left = 0U;
        __Vdly__tb_top__DOT__dut__DOT__act = 0U;
        __Vdly__tb_top__DOT__dut__DOT__delayed = 0U;
        __Vdly__tb_top__DOT__dut__DOT__pre5 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__last_tick = 0U;
        __Vdly__tb_top__DOT__dut__DOT__t1ovf = 0U;
        __Vdly__tb_top__DOT__dut__DOT__irq_ent = 0U;
        __Vdly__tb_top__DOT__dut__DOT__irq_src = 0U;
        __Vdly__tb_top__DOT__dut__DOT__lastjb0 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__lastjb1 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__jbfall = 0U;
        __Vdly__tb_top__DOT__dut__DOT__acc = 0U;
        __Vdly__tb_top__DOT__dut__DOT__breg = 0U;
        __Vdly__tb_top__DOT__dut__DOT__sp = 7U;
        __Vdly__tb_top__DOT__dut__DOT__dpl = 0U;
        __Vdly__tb_top__DOT__dut__DOT__dph = 0U;
        __Vdly__tb_top__DOT__dut__DOT__cy = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ac = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__f0 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ov = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__f1 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__rs = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__p0 = 0xffU;
        vlTOPp->tb_top__DOT__dut__DOT__p1 = 0xffU;
        vlTOPp->tb_top__DOT__dut__DOT__p2 = 0xffU;
        vlTOPp->tb_top__DOT__dut__DOT__p3 = 0xffU;
        vlTOPp->tb_top__DOT__dut__DOT__p3_o = 0xffU;
        __Vdly__tb_top__DOT__dut__DOT__tcon = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__tmod = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__tl0 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__th0 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__tl1 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__th1 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__scon = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ie = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ip = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__pcon = 0U;
        __Vdly__tb_top__DOT__dut__DOT__t0_cnt = 0U;
        __Vdly__tb_top__DOT__dut__DOT__t1_cnt = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_dout = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_din = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_txbit = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_rxbit = 0U;
        __Vdly__tb_top__DOT__dut__DOT__u_txd = 1U;
        vlTOPp->tb_top__DOT__dut__DOT__u_rxb8 = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_smod = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_txclk = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__u_rxclk = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ea_ind = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__rom_a = 0U;
        __Vdly__tb_top__DOT__dut__DOT__op = 0U;
        __Vdly__tb_top__DOT__dut__DOT__b1 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__b2 = 0U;
        __Vdly__tb_top__DOT__dut__DOT__t = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ptr = 0U;
        vlTOPp->tb_top__DOT__dut__DOT__ea = 0U;
        __Vdly__tb_top__DOT__dut__DOT__tgt = 0U;
        __Vdly__tb_top__DOT__dut__DOT__wd = 0U;
        __Vdly__tb_top__DOT__dut__DOT__dv_cnt = 0U;
        __Vdly__tb_top__DOT__dut__DOT__dv_a = 0U;
        __Vdly__tb_top__DOT__dut__DOT__dv_r = 0U;
    } else {
        if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 5U;
            } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 5U;
            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 5U;
            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 5U;
            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 5U;
            } else {
                __Vdly__tb_top__DOT__dut__DOT__dv_cnt 
                    = (0xfU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_cnt) 
                               - (IData)(1U)));
                if (((((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                       << 1U) | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                       >> 7U))) >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg))) {
                    __Vdly__tb_top__DOT__dut__DOT__dv_r 
                        = (0xffU & (((0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                                               << 1U)) 
                                     | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                              >> 7U))) 
                                    - (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg)));
                    __Vdly__tb_top__DOT__dut__DOT__dv_a 
                        = (1U | (0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                          << 1U)));
                } else {
                    __Vdly__tb_top__DOT__dut__DOT__dv_r 
                        = ((0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                                     << 1U)) | (1U 
                                                & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                                   >> 7U)));
                    __Vdly__tb_top__DOT__dut__DOT__dv_a 
                        = (0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                    << 1U));
                }
                if ((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_cnt))) {
                    __Vdly__tb_top__DOT__dut__DOT__acc 
                        = (((((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                              << 1U) | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                              >> 7U))) 
                            >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg))
                            ? (1U | (0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                              << 1U)))
                            : (0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                        << 1U)));
                    vlTOPp->tb_top__DOT__dut__DOT__ov = 0U;
                    __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                    __Vdly__tb_top__DOT__dut__DOT__breg 
                        = (0xffU & (((((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                                       << 1U) | (1U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                                    >> 7U))) 
                                     >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg))
                                     ? (((0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                                                   << 1U)) 
                                         | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                                  >> 7U))) 
                                        - (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg))
                                     : ((0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_r) 
                                                  << 1U)) 
                                        | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__dv_a) 
                                                 >> 7U)))));
                }
            }
        } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = vlTOPp->rom_d;
                            __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                        } else {
                            __Vdly__tb_top__DOT__dut__DOT__st = 0x1fU;
                        }
                    } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                        vlTOPp->tb_top__DOT__dut__DOT__rom_a 
                            = (0xffffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                          + ((0x93U 
                                              == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                              ? (((IData)(vlTOPp->tb_top__DOT__dut__DOT__dph) 
                                                  << 8U) 
                                                 | (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl))
                                              : (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc))));
                        __Vdly__tb_top__DOT__dut__DOT__st = 0x1eU;
                    } else if (vlTOPp->x_ack) {
                        if ((1U & (~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                      >> 4U)))) {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = vlTOPp->x_di;
                        }
                        __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                    }
                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                        __Vdly__tb_top__DOT__dut__DOT__sp 
                            = (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sp) 
                                        - (IData)(1U)));
                        __Vdly__tb_top__DOT__dut__DOT__pc 
                            = ((0xff00U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tgt)) 
                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__stk_val));
                        __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                    } else {
                        __Vdly__tb_top__DOT__dut__DOT__st = 0x1bU;
                    }
                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    __Vdly__tb_top__DOT__dut__DOT__sp 
                        = (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sp) 
                                    - (IData)(1U)));
                    __Vdly__tb_top__DOT__dut__DOT__tgt 
                        = ((0xffU & (IData)(__Vdly__tb_top__DOT__dut__DOT__tgt)) 
                           | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__stk_val) 
                              << 8U));
                    __Vdly__tb_top__DOT__dut__DOT__st = 0x1aU;
                } else {
                    __Vdly__tb_top__DOT__dut__DOT__st = 0x19U;
                }
            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                        __Vdly__tb_top__DOT__dut__DOT__sp 
                            = (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sp) 
                                        - (IData)(1U)));
                        __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                    } else {
                        __Vdly__tb_top__DOT__dut__DOT__st 
                            = ((0xd0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                ? 0x17U : 0U);
                        if ((1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                    >> 7U) & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__w_ind))))) {
                            if ((0x80U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((0x10U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 3U)))) {
                                                if (
                                                    (1U 
                                                     & (~ 
                                                        ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                         >> 2U)))) {
                                                    if (
                                                        (1U 
                                                         & (~ 
                                                            ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                             >> 1U)))) {
                                                        if (
                                                            (1U 
                                                             & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                            __Vdly__tb_top__DOT__dut__DOT__breg 
                                                                = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                        }
                                                    }
                                                }
                                            }
                                        } else if (
                                                   (1U 
                                                    & (~ 
                                                       ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                        >> 3U)))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 2U)))) {
                                                if (
                                                    (1U 
                                                     & (~ 
                                                        ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                         >> 1U)))) {
                                                    if (
                                                        (1U 
                                                         & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                        __Vdly__tb_top__DOT__dut__DOT__acc 
                                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                    }
                                                }
                                            }
                                        }
                                    } else if ((0x10U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 3U)))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 2U)))) {
                                                if (
                                                    (1U 
                                                     & (~ 
                                                        ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                         >> 1U)))) {
                                                    if (
                                                        (1U 
                                                         & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                        __Vdly__tb_top__DOT__dut__DOT__cy 
                                                            = 
                                                            (1U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 7U));
                                                        vlTOPp->tb_top__DOT__dut__DOT__ac 
                                                            = 
                                                            (1U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 6U));
                                                        vlTOPp->tb_top__DOT__dut__DOT__f0 
                                                            = 
                                                            (1U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 5U));
                                                        vlTOPp->tb_top__DOT__dut__DOT__rs 
                                                            = 
                                                            (3U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 3U));
                                                        vlTOPp->tb_top__DOT__dut__DOT__ov 
                                                            = 
                                                            (1U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 2U));
                                                        vlTOPp->tb_top__DOT__dut__DOT__f1 
                                                            = 
                                                            (1U 
                                                             & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                                >> 1U));
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 2U)))) {
                                                if (
                                                    (1U 
                                                     & (~ 
                                                        ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                         >> 1U)))) {
                                                    if (
                                                        (1U 
                                                         & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                        vlTOPp->tb_top__DOT__dut__DOT__ip 
                                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                        __Vdly__tb_top__DOT__dut__DOT__delayed = 0x1fU;
                                                    }
                                                }
                                            }
                                        } else if (
                                                   (1U 
                                                    & (~ 
                                                       ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                        >> 2U)))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 1U)))) {
                                                if (
                                                    (1U 
                                                     & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                    vlTOPp->tb_top__DOT__dut__DOT__p3 
                                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                    vlTOPp->tb_top__DOT__dut__DOT__p_wr 
                                                        = 
                                                        (8U 
                                                         | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p_wr));
                                                    vlTOPp->tb_top__DOT__dut__DOT__p3_o 
                                                        = 
                                                        ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txd)
                                                          ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__wd)
                                                          : 
                                                         (0xfdU 
                                                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__wd)));
                                                }
                                            }
                                        }
                                    } else if ((8U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 2U)))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 1U)))) {
                                                if (
                                                    (1U 
                                                     & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                    vlTOPp->tb_top__DOT__dut__DOT__ie 
                                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                    __Vdly__tb_top__DOT__dut__DOT__delayed = 0x1fU;
                                                }
                                            }
                                        }
                                    } else if ((1U 
                                                & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 2U)))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 1U)))) {
                                            if ((1U 
                                                 & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                vlTOPp->tb_top__DOT__dut__DOT__p2 
                                                    = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                vlTOPp->tb_top__DOT__dut__DOT__p_wr 
                                                    = 
                                                    (4U 
                                                     | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p_wr));
                                            }
                                        }
                                    }
                                } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 2U)))) {
                                            if ((1U 
                                                 & (~ 
                                                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                     >> 1U)))) {
                                                if (
                                                    (1U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                                    vlTOPp->tb_top__DOT__dut__DOT__u_dout 
                                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                    vlTOPp->tb_top__DOT__dut__DOT__u_txbit = 2U;
                                                } else {
                                                    __Vdly__tb_top__DOT__dut__DOT__scon 
                                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                    if (
                                                        (1U 
                                                         & ((~ 
                                                             ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                              >> 4U)) 
                                                            & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__wd) 
                                                               >> 4U)))) {
                                                        vlTOPp->tb_top__DOT__dut__DOT__u_rxbit = 0U;
                                                    }
                                                }
                                            }
                                        }
                                    } else if ((1U 
                                                & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 2U)))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 1U)))) {
                                            if ((1U 
                                                 & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr)))) {
                                                vlTOPp->tb_top__DOT__dut__DOT__p1 
                                                    = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                                vlTOPp->tb_top__DOT__dut__DOT__p_wr 
                                                    = 
                                                    (2U 
                                                     | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p_wr));
                                            }
                                        }
                                    }
                                } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (~ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                    >> 1U)))) {
                                            if ((1U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                                vlTOPp->tb_top__DOT__dut__DOT__th1 
                                                    = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                            } else {
                                                vlTOPp->tb_top__DOT__dut__DOT__th0 
                                                    = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                            }
                                        }
                                    } else if ((2U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                            vlTOPp->tb_top__DOT__dut__DOT__tl1 
                                                = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                        } else {
                                            vlTOPp->tb_top__DOT__dut__DOT__tl0 
                                                = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                        }
                                    } else if ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        vlTOPp->tb_top__DOT__dut__DOT__tmod 
                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__tcon 
                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                    }
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                            vlTOPp->tb_top__DOT__dut__DOT__pcon 
                                                = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                        }
                                    }
                                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                        __Vdly__tb_top__DOT__dut__DOT__dph 
                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__dpl 
                                            = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                    }
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr))) {
                                    __Vdly__tb_top__DOT__dut__DOT__sp 
                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                } else {
                                    vlTOPp->tb_top__DOT__dut__DOT__p0 
                                        = vlTOPp->tb_top__DOT__dut__DOT__wd;
                                    vlTOPp->tb_top__DOT__dut__DOT__p_wr 
                                        = (1U | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p_wr));
                                }
                            }
                        }
                    }
                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    __Vdly__tb_top__DOT__dut__DOT__st 
                        = ((0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                            ? 0x16U : 0U);
                    if ((0x80U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                    } else if ((4U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                                = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                        } else if (
                                                   (1U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                                = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                        } else {
                                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                                = (0xffU 
                                                   & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
                                        }
                                    } else if ((2U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__st = 0x1cU;
                                    } else if ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__tgt 
                                            = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                        __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__st = 0x1cU;
                                    }
                                } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__t;
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t)
                                            : ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t)
                                                : 0U));
                                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__st = 0x1cU;
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__pc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__st = 0x1cU;
                                }
                            } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = (0xffU & 
                                           ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                            - (IData)(1U)));
                                    if ((0U != (0xffU 
                                                & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   - (IData)(1U))))) {
                                        __Vdly__tb_top__DOT__dut__DOT__pc 
                                            = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                                    }
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__acc 
                                            = ((0xf0U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)) 
                                               | (0xfU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__t)));
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = ((0xf0U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__t)) 
                                               | (0xfU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
                                    } else if ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = (0xffU 
                                               & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                  - (IData)(1U)));
                                        if ((0U != 
                                             (0xffU 
                                              & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                 - (IData)(1U))))) {
                                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                                = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                                        }
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__acc 
                                            = (0xffU 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__da2));
                                        if ((0x100U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__da2))) {
                                            __Vdly__tb_top__DOT__dut__DOT__cy = 1U;
                                        }
                                    }
                                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__cy = 1U;
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask));
                                    }
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__tgt 
                                        = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                    __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = vlTOPp->tb_top__DOT__dut__DOT__t;
                                }
                            } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__t;
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__t;
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__t;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = ((0xf0U & 
                                            ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                             << 4U)) 
                                           | (0xfU 
                                              & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                 >> 4U)));
                                }
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__cy = 0U;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                           & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask)));
                                }
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = vlTOPp->tb_top__DOT__dut__DOT__t;
                            }
                        } else if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_l) 
                                         != (IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_r))) {
                                        __Vdly__tb_top__DOT__dut__DOT__pc 
                                            = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                                    }
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_l) 
                                           < (IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_r));
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_l) 
                                         != (IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_r))) {
                                        __Vdly__tb_top__DOT__dut__DOT__pc 
                                            = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                                    }
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_l) 
                                           < (IData)(vlTOPp->tb_top__DOT__dut__DOT__cj_r));
                                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__cy 
                                            = (1U & 
                                               (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__cy)));
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask));
                                    }
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__tgt 
                                        = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                    __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                           & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitv)));
                                }
                            } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = vlTOPp->tb_top__DOT__dut__DOT__t;
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = vlTOPp->tb_top__DOT__dut__DOT__t;
                                } else if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__mul_r));
                                    __Vdly__tb_top__DOT__dut__DOT__breg 
                                        = (0xffU & 
                                           ((IData)(vlTOPp->tb_top__DOT__dut__DOT__mul_r) 
                                            >> 8U));
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__mul_r) 
                                                 >> 8U));
                                    __Vdly__tb_top__DOT__dut__DOT__cy = 0U;
                                }
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__dph 
                                        = (0xffU & 
                                           (((IData)(1U) 
                                             + (((IData)(vlTOPp->tb_top__DOT__dut__DOT__dph) 
                                                 << 8U) 
                                                | (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl))) 
                                            >> 8U));
                                    __Vdly__tb_top__DOT__dut__DOT__dpl 
                                        = (0xffU & 
                                           ((IData)(1U) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl)));
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = vlTOPp->tb_top__DOT__dut__DOT__bitv;
                                }
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                             | (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitv))));
                            }
                        } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                 >> 8U));
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                                }
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                 >> 8U));
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                                }
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__st = 0x1dU;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy)
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask))));
                                }
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__tgt 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__dph 
                                    = vlTOPp->tb_top__DOT__dut__DOT__b1;
                                __Vdly__tb_top__DOT__dut__DOT__dpl 
                                    = vlTOPp->tb_top__DOT__dut__DOT__b2;
                            }
                        } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = vlTOPp->tb_top__DOT__dut__DOT__t;
                        } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = vlTOPp->tb_top__DOT__dut__DOT__t;
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = vlTOPp->tb_top__DOT__dut__DOT__t;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__cy = 0U;
                                if ((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg))) {
                                    vlTOPp->tb_top__DOT__dut__DOT__ov = 1U;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__dv_a 
                                        = vlTOPp->tb_top__DOT__dut__DOT__acc;
                                    __Vdly__tb_top__DOT__dut__DOT__dv_r = 0U;
                                    __Vdly__tb_top__DOT__dut__DOT__dv_cnt = 7U;
                                    __Vdly__tb_top__DOT__dut__DOT__st = 0x20U;
                                }
                            }
                        } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__st = 0x1dU;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitv));
                            }
                        } else {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                    ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__aj_tgt)
                                    : (IData)(vlTOPp->tb_top__DOT__dut__DOT__rel_tgt));
                        }
                    } else if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__wd 
                                        = vlTOPp->tb_top__DOT__dut__DOT__b1;
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = vlTOPp->tb_top__DOT__dut__DOT__b1;
                                    } else if ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__wd 
                                            = vlTOPp->tb_top__DOT__dut__DOT__b2;
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__acc 
                                            = vlTOPp->tb_top__DOT__dut__DOT__b1;
                                    }
                                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                        __Vdly__tb_top__DOT__dut__DOT__pc 
                                            = (0xffffU 
                                               & ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__dph) 
                                                    << 8U) 
                                                   | (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl)) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
                                    } else {
                                        __Vdly__tb_top__DOT__dut__DOT__cy 
                                            = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitv));
                                    }
                                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__tgt 
                                        = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                    __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                                } else if ((0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc))) {
                                    __Vdly__tb_top__DOT__dut__DOT__pc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                                }
                            } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                                : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                            : ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                                : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))));
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                            } else if ((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                            }
                        } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = ((0U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                        : ((1U == (3U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U)))
                                            ? ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                                : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                            : ((1U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                                : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                   ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))));
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__tgt 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                            } else if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__cy)))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                            }
                        } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = ((0U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)))
                                    ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                       | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                    : ((1U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                        } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = ((0U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)))
                                    ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                       | (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                    : ((1U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))
                                        : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))));
                        } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = ((0U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)))
                                    ? ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                        ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                        : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                    : ((1U == (3U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                >> 4U)))
                                        ? ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))
                                        : ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2))
                                            : ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                               ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)))));
                        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                        } else if (vlTOPp->tb_top__DOT__dut__DOT__cy) {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                        }
                    } else if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                 >> 8U));
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                                }
                            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                 >> 8U));
                                    vlTOPp->tb_top__DOT__dut__DOT__ac 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                    vlTOPp->tb_top__DOT__dut__DOT__ov 
                                        = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                                }
                            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                    __Vdly__tb_top__DOT__dut__DOT__acc 
                                        = ((0xfeU & 
                                            ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                             << 1U)) 
                                           | (IData)(vlTOPp->tb_top__DOT__dut__DOT__cy));
                                    __Vdly__tb_top__DOT__dut__DOT__cy 
                                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                 >> 7U));
                                } else {
                                    __Vdly__tb_top__DOT__dut__DOT__act 
                                        = ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__act))
                                            ? (1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__act))
                                            : 0U);
                                    __Vdly__tb_top__DOT__dut__DOT__delayed = 0x1fU;
                                    __Vdly__tb_top__DOT__dut__DOT__st = 0x18U;
                                }
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__tgt 
                                    = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                                __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                            } else if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitv)))) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                            }
                        } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                vlTOPp->tb_top__DOT__dut__DOT__ac 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                vlTOPp->tb_top__DOT__dut__DOT__ov 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                             >> 8U));
                                vlTOPp->tb_top__DOT__dut__DOT__ac 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                vlTOPp->tb_top__DOT__dut__DOT__ov 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                            }
                        } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if (vlTOPp->tb_top__DOT__dut__DOT__is_sub) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__diff;
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = vlTOPp->tb_top__DOT__dut__DOT__cy_sub;
                                vlTOPp->tb_top__DOT__dut__DOT__ac 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ac_sub;
                                vlTOPp->tb_top__DOT__dut__DOT__ov 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ov_sub;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sum));
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                             >> 8U));
                                vlTOPp->tb_top__DOT__dut__DOT__ac 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ac_add;
                                vlTOPp->tb_top__DOT__dut__DOT__ov 
                                    = vlTOPp->tb_top__DOT__dut__DOT__ov_add;
                            }
                        } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = ((0xfeU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                 << 1U)) 
                                       | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                >> 7U)));
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__st = 0x18U;
                            }
                        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                        } else if (vlTOPp->tb_top__DOT__dut__DOT__bitv) {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                        }
                    } else if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = (0xffU & ((0x10U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                             ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                - (IData)(1U))
                                             : ((IData)(1U) 
                                                + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                        } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = (0xffU & ((0x10U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                 ? 
                                                ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                 - (IData)(1U))
                                                 : 
                                                ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__wd 
                                    = (0xffU & ((0x10U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                                 ? 
                                                ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                 - (IData)(1U))
                                                 : 
                                                ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                - (IData)(1U)));
                            }
                        } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                                __Vdly__tb_top__DOT__dut__DOT__acc 
                                    = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                        << 7U) | (0x7fU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                     >> 1U)));
                                __Vdly__tb_top__DOT__dut__DOT__cy 
                                    = (1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc));
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__tgt 
                                    = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__b1) 
                                        << 8U) | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2));
                                __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                            }
                        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__tgt 
                                = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                            __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                        } else {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                   & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask)));
                            if (vlTOPp->tb_top__DOT__dut__DOT__bitv) {
                                __Vdly__tb_top__DOT__dut__DOT__pc 
                                    = vlTOPp->tb_top__DOT__dut__DOT__rel_tgt;
                            } else {
                                __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                            }
                        }
                    } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        __Vdly__tb_top__DOT__dut__DOT__wd 
                            = (0xffU & ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                         ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                            - (IData)(1U))
                                         : ((IData)(1U) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                    } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = (0xffU & ((0x10U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                             ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                - (IData)(1U))
                                             : ((IData)(1U) 
                                                + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__wd 
                                = (0xffU & ((0x10U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                             ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                - (IData)(1U))
                                             : ((IData)(1U) 
                                                + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t))));
                        } else {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = (0xffU & ((IData)(1U) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
                        }
                    } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                            __Vdly__tb_top__DOT__dut__DOT__acc 
                                = ((0x80U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                             << 7U)) 
                                   | (0x7fU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               >> 1U)));
                        } else {
                            __Vdly__tb_top__DOT__dut__DOT__pc 
                                = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__b1) 
                                    << 8U) | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2));
                        }
                    } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                        __Vdly__tb_top__DOT__dut__DOT__pc 
                            = vlTOPp->tb_top__DOT__dut__DOT__aj_tgt;
                    }
                } else {
                    __Vdly__tb_top__DOT__dut__DOT__t 
                        = vlTOPp->tb_top__DOT__dut__DOT__rd_val;
                    __Vdly__tb_top__DOT__dut__DOT__st = 0x15U;
                }
            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    vlTOPp->tb_top__DOT__dut__DOT__ea 
                        = vlTOPp->tb_top__DOT__dut__DOT__rd_addr;
                    vlTOPp->tb_top__DOT__dut__DOT__ea_ind 
                        = ((2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd)) 
                           | (4U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd)));
                    __Vdly__tb_top__DOT__dut__DOT__st = 0x14U;
                } else {
                    vlTOPp->tb_top__DOT__dut__DOT__ptr 
                        = vlTOPp->tb_top__DOT__dut__DOT__iram_q;
                    __Vdly__tb_top__DOT__dut__DOT__st 
                        = ((0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                            ? 0x13U : 0x15U);
                }
            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 0x12U;
            } else {
                __Vdly__tb_top__DOT__dut__DOT__pc = 
                    (0xffffU & ((IData)(1U) + ((IData)(vlTOPp->tb_top__DOT__dut__DOT__pc) 
                                               + (IData)(vlTOPp->tb_top__DOT__dut__DOT__len_m1))));
                __Vdly__tb_top__DOT__dut__DOT__cyc_left 
                    = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cyc_left) 
                             + (IData)(vlTOPp->tb_top__DOT__dut__DOT__cyc)));
                __Vdly__tb_top__DOT__dut__DOT__lastjb0 
                    = ((0x20U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                       & (0xb2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)));
                __Vdly__tb_top__DOT__dut__DOT__jbfall 
                    = (0xffffU & ((IData)(3U) + (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc)));
                __Vdly__tb_top__DOT__dut__DOT__st = 
                    ((IData)(vlTOPp->tb_top__DOT__dut__DOT__a_ri)
                      ? 0x11U : ((0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                  ? 0x13U : 0x15U));
                __Vdly__tb_top__DOT__dut__DOT__lastjb1 
                    = ((0x20U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                       & (0xb3U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)));
                if ((0xc0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) {
                    __Vdly__tb_top__DOT__dut__DOT__sp 
                        = vlTOPp->tb_top__DOT__dut__DOT__spp;
                }
            }
        } else if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                        __Vdly__tb_top__DOT__dut__DOT__b2 
                            = vlTOPp->rom_d;
                        __Vdly__tb_top__DOT__dut__DOT__st = 0x10U;
                    } else {
                        __Vdly__tb_top__DOT__dut__DOT__b1 
                            = vlTOPp->rom_d;
                        __Vdly__tb_top__DOT__dut__DOT__st = 0xfU;
                    }
                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    vlTOPp->tb_top__DOT__dut__DOT__rom_a 
                        = (0xffffU & ((IData)(2U) + (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc)));
                    __Vdly__tb_top__DOT__dut__DOT__op 
                        = vlTOPp->rom_d;
                    __Vdly__tb_top__DOT__dut__DOT__st = 0xeU;
                } else {
                    vlTOPp->tb_top__DOT__dut__DOT__rom_a 
                        = (0xffffU & ((IData)(1U) + (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc)));
                    __Vdly__tb_top__DOT__dut__DOT__st = 0xdU;
                }
            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                    vlTOPp->tb_top__DOT__dut__DOT__rom_a 
                        = vlTOPp->tb_top__DOT__dut__DOT__pc;
                    __Vdly__tb_top__DOT__dut__DOT__st = 0xcU;
                } else {
                    __Vdly__tb_top__DOT__dut__DOT__sp 
                        = vlTOPp->tb_top__DOT__dut__DOT__spp;
                    __Vdly__tb_top__DOT__dut__DOT__pc 
                        = vlTOPp->tb_top__DOT__dut__DOT__tgt;
                    if (vlTOPp->tb_top__DOT__dut__DOT__irq_ent) {
                        if ((1U & (~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__irq_src) 
                                      >> 2U)))) {
                            if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__irq_src))) {
                                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__irq_src))) {
                                    __Vdly__tb_top__DOT__dut__DOT__tcon 
                                        = (0x7fU & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
                                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
                                    __Vdly__tb_top__DOT__dut__DOT__tcon 
                                        = (0xf7U & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
                                }
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__irq_src))) {
                                __Vdly__tb_top__DOT__dut__DOT__tcon 
                                    = (0xdfU & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
                            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
                                __Vdly__tb_top__DOT__dut__DOT__tcon 
                                    = (0xfdU & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
                            }
                        }
                        __Vdly__tb_top__DOT__dut__DOT__irq_ent = 0U;
                        __Vdly__tb_top__DOT__dut__DOT__st = 0xbU;
                    } else {
                        __Vdly__tb_top__DOT__dut__DOT__st = 0U;
                    }
                }
            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__sp = vlTOPp->tb_top__DOT__dut__DOT__spp;
                __Vdly__tb_top__DOT__dut__DOT__st = 0xaU;
            } else {
                __Vdly__tb_top__DOT__dut__DOT__delayed = 0U;
                __Vdly__tb_top__DOT__dut__DOT__cyc_left = 0U;
                __Vdly__tb_top__DOT__dut__DOT__irq_ent = 0U;
                __Vdly__tb_top__DOT__dut__DOT__st = 0xbU;
                if (vlTOPp->tb_top__DOT__dut__DOT__take) {
                    __Vdly__tb_top__DOT__dut__DOT__act 
                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__act) 
                           | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__req_prio)
                               ? 2U : 1U));
                    __Vdly__tb_top__DOT__dut__DOT__irq_ent = 1U;
                    __Vdly__tb_top__DOT__dut__DOT__irq_src 
                        = vlTOPp->tb_top__DOT__dut__DOT__sel_i;
                    __Vdly__tb_top__DOT__dut__DOT__cyc_left = 2U;
                    __Vdly__tb_top__DOT__dut__DOT__tgt 
                        = (3U | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sel_i) 
                                 << 3U));
                    if ((((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel_i)) 
                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__lastjb0)) 
                         | ((2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel_i)) 
                            & (IData)(vlTOPp->tb_top__DOT__dut__DOT__lastjb1)))) {
                        __Vdly__tb_top__DOT__dut__DOT__pc 
                            = vlTOPp->tb_top__DOT__dut__DOT__jbfall;
                    }
                    __Vdly__tb_top__DOT__dut__DOT__st = 9U;
                }
            }
        } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 
                    ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                      ? 8U : 7U);
            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
                __Vdly__tb_top__DOT__dut__DOT__st = 6U;
            } else {
                if (vlTOPp->tb_top__DOT__dut__DOT__last_tick) {
                    __Vdly__tb_top__DOT__dut__DOT__delayed 
                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__delayed) 
                           | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__pend5) 
                              & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__pre5))));
                }
                __Vdly__tb_top__DOT__dut__DOT__st = 
                    ((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__cyc_left))
                      ? 5U : 0U);
            }
        } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            __Vdly__tb_top__DOT__dut__DOT__st = ((1U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                  ? 4U
                                                  : 3U);
        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
            __Vdly__tb_top__DOT__dut__DOT__last_tick 
                = (1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__cyc_left));
            __Vdly__tb_top__DOT__dut__DOT__pre5 = vlTOPp->tb_top__DOT__dut__DOT__pend5;
            vlTOPp->tb_top__DOT__dut__DOT__tl0 = vlTOPp->tb_top__DOT__dut__DOT__n_tl0;
            vlTOPp->tb_top__DOT__dut__DOT__th0 = vlTOPp->tb_top__DOT__dut__DOT__n_th0;
            vlTOPp->tb_top__DOT__dut__DOT__tl1 = vlTOPp->tb_top__DOT__dut__DOT__n_tl1;
            vlTOPp->tb_top__DOT__dut__DOT__th1 = vlTOPp->tb_top__DOT__dut__DOT__n_th1;
            if (vlTOPp->tb_top__DOT__dut__DOT__n_tf0) {
                __Vdly__tb_top__DOT__dut__DOT__tcon 
                    = (0x20U | (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
            }
            if (vlTOPp->tb_top__DOT__dut__DOT__take0) {
                __Vdly__tb_top__DOT__dut__DOT__t0_cnt = 0U;
            }
            if (vlTOPp->tb_top__DOT__dut__DOT__take1) {
                __Vdly__tb_top__DOT__dut__DOT__t1_cnt = 0U;
            }
            __Vdly__tb_top__DOT__dut__DOT__t1ovf = vlTOPp->tb_top__DOT__dut__DOT__n_t1ovf;
            __Vdly__tb_top__DOT__dut__DOT__st = 2U;
            __Vdly__tb_top__DOT__dut__DOT__cyc_left 
                = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cyc_left) 
                         - (IData)(1U)));
            if (vlTOPp->tb_top__DOT__dut__DOT__n_tf1) {
                __Vdly__tb_top__DOT__dut__DOT__tcon 
                    = (0x80U | (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
            }
        } else if (vlTOPp->tb_top__DOT__dut__DOT__tick_acc) {
            __Vdly__tb_top__DOT__dut__DOT__st = 1U;
        }
        if ((((2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
              & (IData)(vlTOPp->tb_top__DOT__dut__DOT__t1ovf)) 
             | (3U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)))) {
            vlTOPp->tb_top__DOT__dut__DOT__u_dout = vlTOPp->tb_top__DOT__dut__DOT__n_dout;
            vlTOPp->tb_top__DOT__dut__DOT__u_din = vlTOPp->tb_top__DOT__dut__DOT__n_din;
            vlTOPp->tb_top__DOT__dut__DOT__u_txbit 
                = vlTOPp->tb_top__DOT__dut__DOT__n_txbit;
            vlTOPp->tb_top__DOT__dut__DOT__u_rxbit 
                = vlTOPp->tb_top__DOT__dut__DOT__n_rxbit;
            __Vdly__tb_top__DOT__dut__DOT__u_txd = vlTOPp->tb_top__DOT__dut__DOT__n_txd;
            vlTOPp->tb_top__DOT__dut__DOT__u_rxb8 = vlTOPp->tb_top__DOT__dut__DOT__n_rxb8;
            vlTOPp->tb_top__DOT__dut__DOT__u_smod = vlTOPp->tb_top__DOT__dut__DOT__n_smod;
            vlTOPp->tb_top__DOT__dut__DOT__u_txclk 
                = vlTOPp->tb_top__DOT__dut__DOT__n_txclk;
            vlTOPp->tb_top__DOT__dut__DOT__u_rxclk 
                = vlTOPp->tb_top__DOT__dut__DOT__n_rxclk;
            vlTOPp->tb_top__DOT__dut__DOT__sbuf = vlTOPp->tb_top__DOT__dut__DOT__n_sbuf;
            __Vdly__tb_top__DOT__dut__DOT__scon = (
                                                   (0xf8U 
                                                    & (IData)(__Vdly__tb_top__DOT__dut__DOT__scon)) 
                                                   | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_rb8) 
                                                       << 2U) 
                                                      | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_ti) 
                                                          << 1U) 
                                                         | (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_ri))));
            vlTOPp->tb_top__DOT__dut__DOT__p3 = vlTOPp->tb_top__DOT__dut__DOT__n_p3;
            if (vlTOPp->tb_top__DOT__dut__DOT__p3_ev) {
                vlTOPp->tb_top__DOT__dut__DOT__p3_o 
                    = vlTOPp->tb_top__DOT__dut__DOT__p3_evv;
                vlTOPp->tb_top__DOT__dut__DOT__p_wr 
                    = (8U | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p_wr));
            }
        }
        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_as))) {
            __Vdly__tb_top__DOT__dut__DOT__tcon = (2U 
                                                   | (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
        } else if ((1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_cl) 
                          & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))))) {
            __Vdly__tb_top__DOT__dut__DOT__tcon = (0xfdU 
                                                   & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
        }
        if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_as))) {
            __Vdly__tb_top__DOT__dut__DOT__tcon = (8U 
                                                   | (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
        } else if ((1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_cl) 
                           >> 1U) & (~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                        >> 2U))))) {
            __Vdly__tb_top__DOT__dut__DOT__tcon = (0xf7U 
                                                   & (IData)(__Vdly__tb_top__DOT__dut__DOT__tcon));
        }
        if ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_as) 
              >> 2U) & (IData)(vlTOPp->tb_top__DOT__dut__DOT__run0))) {
            __Vdly__tb_top__DOT__dut__DOT__t0_cnt = 
                (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__take0))
                  ? 1U : (0xffU & ((0xffU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__t0_cnt))
                                    ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t0_cnt)
                                    : ((IData)(1U) 
                                       + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t0_cnt)))));
        }
        if ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__ev_as) 
              >> 3U) & (IData)(vlTOPp->tb_top__DOT__dut__DOT__run1))) {
            __Vdly__tb_top__DOT__dut__DOT__t1_cnt = 
                (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__take1))
                  ? 1U : (0xffU & ((0xffU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__t1_cnt))
                                    ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t1_cnt)
                                    : ((IData)(1U) 
                                       + (IData)(vlTOPp->tb_top__DOT__dut__DOT__t1_cnt)))));
        }
    }
    vlTOPp->tb_top__DOT__dut__DOT__phase = __Vdly__tb_top__DOT__dut__DOT__phase;
    vlTOPp->tb_top__DOT__dut__DOT__cyc_left = __Vdly__tb_top__DOT__dut__DOT__cyc_left;
    vlTOPp->tb_top__DOT__dut__DOT__pre5 = __Vdly__tb_top__DOT__dut__DOT__pre5;
    vlTOPp->tb_top__DOT__dut__DOT__last_tick = __Vdly__tb_top__DOT__dut__DOT__last_tick;
    vlTOPp->tb_top__DOT__dut__DOT__t1ovf = __Vdly__tb_top__DOT__dut__DOT__t1ovf;
    vlTOPp->tb_top__DOT__dut__DOT__irq_ent = __Vdly__tb_top__DOT__dut__DOT__irq_ent;
    vlTOPp->tb_top__DOT__dut__DOT__irq_src = __Vdly__tb_top__DOT__dut__DOT__irq_src;
    vlTOPp->tb_top__DOT__dut__DOT__lastjb0 = __Vdly__tb_top__DOT__dut__DOT__lastjb0;
    vlTOPp->tb_top__DOT__dut__DOT__lastjb1 = __Vdly__tb_top__DOT__dut__DOT__lastjb1;
    vlTOPp->tb_top__DOT__dut__DOT__jbfall = __Vdly__tb_top__DOT__dut__DOT__jbfall;
    vlTOPp->tb_top__DOT__dut__DOT__tgt = __Vdly__tb_top__DOT__dut__DOT__tgt;
    vlTOPp->tb_top__DOT__dut__DOT__dv_cnt = __Vdly__tb_top__DOT__dut__DOT__dv_cnt;
    vlTOPp->tb_top__DOT__dut__DOT__dv_a = __Vdly__tb_top__DOT__dut__DOT__dv_a;
    vlTOPp->tb_top__DOT__dut__DOT__dv_r = __Vdly__tb_top__DOT__dut__DOT__dv_r;
    vlTOPp->tb_top__DOT__dut__DOT__act = __Vdly__tb_top__DOT__dut__DOT__act;
    vlTOPp->tb_top__DOT__dut__DOT__wd = __Vdly__tb_top__DOT__dut__DOT__wd;
    vlTOPp->tb_top__DOT__dut__DOT__pc = __Vdly__tb_top__DOT__dut__DOT__pc;
    vlTOPp->tb_top__DOT__dut__DOT__b2 = __Vdly__tb_top__DOT__dut__DOT__b2;
    vlTOPp->tb_top__DOT__dut__DOT__breg = __Vdly__tb_top__DOT__dut__DOT__breg;
    vlTOPp->tb_top__DOT__dut__DOT__t0_cnt = __Vdly__tb_top__DOT__dut__DOT__t0_cnt;
    vlTOPp->tb_top__DOT__dut__DOT__t1_cnt = __Vdly__tb_top__DOT__dut__DOT__t1_cnt;
    vlTOPp->tb_top__DOT__dut__DOT__u_txd = __Vdly__tb_top__DOT__dut__DOT__u_txd;
    vlTOPp->tb_top__DOT__dut__DOT__dpl = __Vdly__tb_top__DOT__dut__DOT__dpl;
    vlTOPp->tb_top__DOT__dut__DOT__dph = __Vdly__tb_top__DOT__dut__DOT__dph;
    vlTOPp->tb_top__DOT__dut__DOT__sp = __Vdly__tb_top__DOT__dut__DOT__sp;
    vlTOPp->tb_top__DOT__dut__DOT__t = __Vdly__tb_top__DOT__dut__DOT__t;
    vlTOPp->tb_top__DOT__dut__DOT__st = __Vdly__tb_top__DOT__dut__DOT__st;
    vlTOPp->tb_top__DOT__dut__DOT__cy = __Vdly__tb_top__DOT__dut__DOT__cy;
    vlTOPp->tb_top__DOT__dut__DOT__b1 = __Vdly__tb_top__DOT__dut__DOT__b1;
    vlTOPp->tb_top__DOT__dut__DOT__delayed = __Vdly__tb_top__DOT__dut__DOT__delayed;
    vlTOPp->tb_top__DOT__dut__DOT__acc = __Vdly__tb_top__DOT__dut__DOT__acc;
    vlTOPp->tb_top__DOT__dut__DOT__tcon = __Vdly__tb_top__DOT__dut__DOT__tcon;
    vlTOPp->tb_top__DOT__dut__DOT__op = __Vdly__tb_top__DOT__dut__DOT__op;
    vlTOPp->tb_top__DOT__dut__DOT__scon = __Vdly__tb_top__DOT__dut__DOT__scon;
    vlTOPp->tb_top__DOT__p_wr = vlTOPp->tb_top__DOT__dut__DOT__p_wr;
    vlTOPp->tb_top__DOT__p3_o = vlTOPp->tb_top__DOT__dut__DOT__p3_o;
    vlTOPp->tb_top__DOT__rom_a = vlTOPp->tb_top__DOT__dut__DOT__rom_a;
    vlTOPp->tb_top__DOT__dut__DOT__iram_q = vlTOPp->tb_top__DOT__dut__DOT__iram
        [vlTOPp->tb_top__DOT__dut__DOT__ra];
    vlTOPp->tb_top__DOT__dut__DOT__p0_o = vlTOPp->tb_top__DOT__dut__DOT__p0;
    vlTOPp->tb_top__DOT__dut__DOT__p1_o = vlTOPp->tb_top__DOT__dut__DOT__p1;
    vlTOPp->tb_top__DOT__dut__DOT__n_dout = vlTOPp->tb_top__DOT__dut__DOT__u_dout;
    vlTOPp->tb_top__DOT__dut__DOT__p2_o = vlTOPp->tb_top__DOT__dut__DOT__p2;
    vlTOPp->tb_top__DOT__dut__DOT__spp = (0xffU & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp)));
    vlTOPp->tb_top__DOT__dut__DOT__txi = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit) 
                                                - (IData)(3U)));
    vlTOPp->tb_top__DOT__dut__DOT__rxi = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit) 
                                                - (IData)(3U)));
    vlTOPp->tb_top__DOT__dut__DOT__tick_acc = ((0U 
                                                == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                               & (0U 
                                                  != (IData)(vlTOPp->tb_top__DOT__dut__DOT__pend)));
    vlTOPp->tb_top__DOT__dut__DOT__iram_wd = 0U;
    if ((0x16U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_wd = vlTOPp->tb_top__DOT__dut__DOT__wd;
    } else if ((9U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_wd = (0xffU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc));
    } else if ((0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_wd = (0xffU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__pc) 
                                                     >> 8U));
    }
    vlTOPp->tb_top__DOT__dut__DOT__ser_src = (2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st));
    vlTOPp->tb_top__DOT__dut__DOT__bmask = (0xffU & 
                                            ((IData)(1U) 
                                             << (7U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))));
    vlTOPp->tb_top__DOT__dut__DOT__bitbyte = ((0x80U 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))
                                               ? (0xf8U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))
                                               : (0x20U 
                                                  | (0xfU 
                                                     & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__b1) 
                                                        >> 3U))));
    vlTOPp->tb_top__DOT__dut__DOT__mul_r = (0xffffU 
                                            & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               * (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg)));
    vlTOPp->tb_top__DOT__dut__DOT__x_do = vlTOPp->tb_top__DOT__dut__DOT__acc;
    vlTOPp->tb_top__DOT__dut__DOT__da1 = (0x1ffU & 
                                          ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           + (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ac) 
                                               | (9U 
                                                  < 
                                                  (0xfU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc))))
                                               ? 6U
                                               : 0U)));
    vlTOPp->tb_top__DOT__dut__DOT__par = (1U & VL_REDXOR_32((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
    vlTOPp->tb_top__DOT__dut__DOT__take0 = 0U;
    if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
        vlTOPp->tb_top__DOT__dut__DOT__take0 = 1U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__take1 = 0U;
    if ((3U != (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
        if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
            vlTOPp->tb_top__DOT__dut__DOT__take1 = 1U;
        }
    } else {
        vlTOPp->tb_top__DOT__dut__DOT__take1 = 1U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__run0 = (1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                  >> 4U) 
                                                 & (~ 
                                                    (((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                                      >> 3U) 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i0)))));
    vlTOPp->tb_top__DOT__dut__DOT__run1 = (1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                  >> 6U) 
                                                 & (~ 
                                                    (((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                                      >> 7U) 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i1)))));
    vlTOPp->tb_top__DOT__dut__DOT__n_tl0 = vlTOPp->tb_top__DOT__dut__DOT__tl0;
    vlTOPp->tb_top__DOT__dut__DOT__n_th0 = vlTOPp->tb_top__DOT__dut__DOT__th0;
    vlTOPp->tb_top__DOT__dut__DOT__n_tl1 = vlTOPp->tb_top__DOT__dut__DOT__tl1;
    vlTOPp->tb_top__DOT__dut__DOT__n_th1 = vlTOPp->tb_top__DOT__dut__DOT__th1;
    vlTOPp->tb_top__DOT__dut__DOT__n_tf0 = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__n_tf1 = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__n_t1ovf = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__ovf1 = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__d0 = ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod))
                                          ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t0_cnt)
                                          : 1U);
    if ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
          >> 3U) & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i0))) {
        vlTOPp->tb_top__DOT__dut__DOT__d0 = 0U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__d1 = ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod))
                                          ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t1_cnt)
                                          : 1U);
    if ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
          >> 7U) & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i1))) {
        vlTOPp->tb_top__DOT__dut__DOT__d1 = 0U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__s13_0 = (0x3fffU 
                                            & ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__th0) 
                                                 << 5U) 
                                                | (0x1fU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl0))) 
                                               + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d0)));
    vlTOPp->tb_top__DOT__dut__DOT__s16_0 = (0x1ffffU 
                                            & ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__th0) 
                                                 << 8U) 
                                                | (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl0)) 
                                               + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d0)));
    vlTOPp->tb_top__DOT__dut__DOT__s8_0 = (0x1ffU & 
                                           ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tl0) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d0)));
    vlTOPp->tb_top__DOT__dut__DOT__s8r_0 = (0xffU & 
                                            ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0) 
                                             + (IData)(vlTOPp->tb_top__DOT__dut__DOT__th0)));
    vlTOPp->tb_top__DOT__dut__DOT__s13_1 = (0x3fffU 
                                            & ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__th1) 
                                                 << 5U) 
                                                | (0x1fU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1))) 
                                               + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d1)));
    vlTOPp->tb_top__DOT__dut__DOT__s16_1 = (0x1ffffU 
                                            & ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__th1) 
                                                 << 8U) 
                                                | (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1)) 
                                               + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d1)));
    vlTOPp->tb_top__DOT__dut__DOT__s8_1 = (0x1ffU & 
                                           ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__d1)));
    vlTOPp->tb_top__DOT__dut__DOT__s8r_1 = (0xffU & 
                                            ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1) 
                                             + (IData)(vlTOPp->tb_top__DOT__dut__DOT__th1)));
    vlTOPp->tb_top__DOT__dut__DOT__s8h = (0x1ffU & 
                                          ((IData)(1U) 
                                           + (IData)(vlTOPp->tb_top__DOT__dut__DOT__th0)));
    if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
        if ((0U == (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_tf0 = 
                (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_0) 
                       >> 0xdU));
            vlTOPp->tb_top__DOT__dut__DOT__n_th0 = 
                (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_0) 
                          >> 5U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl0 = 
                (0x1fU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_0));
        } else if ((1U == (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_tf0 = 
                (1U & (vlTOPp->tb_top__DOT__dut__DOT__s16_0 
                       >> 0x10U));
            vlTOPp->tb_top__DOT__dut__DOT__n_th0 = 
                (0xffU & (vlTOPp->tb_top__DOT__dut__DOT__s16_0 
                          >> 8U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl0 = 
                (0xffU & vlTOPp->tb_top__DOT__dut__DOT__s16_0);
        } else if ((2U == (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_tf0 = 
                (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0) 
                       >> 8U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl0 = 
                (0xffU & ((0x100U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0))
                           ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8r_0)
                           : (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0)));
        } else {
            vlTOPp->tb_top__DOT__dut__DOT__n_tf0 = 
                (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0) 
                       >> 8U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl0 = 
                (0xffU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_0));
        }
    }
    if ((((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
          >> 6U) & (3U == (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod))))) {
        vlTOPp->tb_top__DOT__dut__DOT__n_th0 = (0xffU 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8h));
        if ((0x100U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8h))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_tf1 = 1U;
        }
    }
    if ((3U != (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
        if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
            if ((0U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                              >> 4U)))) {
                vlTOPp->tb_top__DOT__dut__DOT__ovf1 
                    = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1) 
                             >> 0xdU));
                vlTOPp->tb_top__DOT__dut__DOT__n_th1 
                    = (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1) 
                                >> 5U));
                vlTOPp->tb_top__DOT__dut__DOT__n_tl1 
                    = (0x1fU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1));
            } else if ((1U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                     >> 4U)))) {
                vlTOPp->tb_top__DOT__dut__DOT__ovf1 
                    = (1U & (vlTOPp->tb_top__DOT__dut__DOT__s16_1 
                             >> 0x10U));
                vlTOPp->tb_top__DOT__dut__DOT__n_th1 
                    = (0xffU & (vlTOPp->tb_top__DOT__dut__DOT__s16_1 
                                >> 8U));
                vlTOPp->tb_top__DOT__dut__DOT__n_tl1 
                    = (0xffU & vlTOPp->tb_top__DOT__dut__DOT__s16_1);
            } else if ((2U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                     >> 4U)))) {
                vlTOPp->tb_top__DOT__dut__DOT__ovf1 
                    = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1) 
                             >> 8U));
                vlTOPp->tb_top__DOT__dut__DOT__n_tl1 
                    = (0xffU & ((0x100U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1))
                                 ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8r_1)
                                 : (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1)));
            }
            if (vlTOPp->tb_top__DOT__dut__DOT__ovf1) {
                vlTOPp->tb_top__DOT__dut__DOT__n_tf1 = 1U;
                vlTOPp->tb_top__DOT__dut__DOT__n_t1ovf = 1U;
            }
        }
    } else {
        vlTOPp->tb_top__DOT__dut__DOT__s13_1 = (0x3fffU 
                                                & ((IData)(1U) 
                                                   + 
                                                   (((IData)(vlTOPp->tb_top__DOT__dut__DOT__th1) 
                                                     << 5U) 
                                                    | (0x1fU 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1)))));
        vlTOPp->tb_top__DOT__dut__DOT__s16_1 = (0x1ffffU 
                                                & ((IData)(1U) 
                                                   + 
                                                   (((IData)(vlTOPp->tb_top__DOT__dut__DOT__th1) 
                                                     << 8U) 
                                                    | (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1))));
        vlTOPp->tb_top__DOT__dut__DOT__s8_1 = (0x1ffU 
                                               & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1)));
        vlTOPp->tb_top__DOT__dut__DOT__s8r_1 = (0xffU 
                                                & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__th1)));
        if ((0U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                          >> 4U)))) {
            vlTOPp->tb_top__DOT__dut__DOT__ovf1 = (1U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1) 
                                                      >> 0xdU));
            vlTOPp->tb_top__DOT__dut__DOT__n_th1 = 
                (0xffU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1) 
                          >> 5U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl1 = 
                (0x1fU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s13_1));
        } else if ((1U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                 >> 4U)))) {
            vlTOPp->tb_top__DOT__dut__DOT__ovf1 = (1U 
                                                   & (vlTOPp->tb_top__DOT__dut__DOT__s16_1 
                                                      >> 0x10U));
            vlTOPp->tb_top__DOT__dut__DOT__n_th1 = 
                (0xffU & (vlTOPp->tb_top__DOT__dut__DOT__s16_1 
                          >> 8U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl1 = 
                (0xffU & vlTOPp->tb_top__DOT__dut__DOT__s16_1);
        } else if ((2U == (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod) 
                                 >> 4U)))) {
            vlTOPp->tb_top__DOT__dut__DOT__ovf1 = (1U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1) 
                                                      >> 8U));
            vlTOPp->tb_top__DOT__dut__DOT__n_tl1 = 
                (0xffU & ((0x100U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1))
                           ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8r_1)
                           : (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_1)));
        }
        if (vlTOPp->tb_top__DOT__dut__DOT__ovf1) {
            vlTOPp->tb_top__DOT__dut__DOT__n_t1ovf = 1U;
        }
    }
    vlTOPp->tb_top__DOT__dut__DOT__is_sub = (9U == 
                                             (0xfU 
                                              & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)));
    vlTOPp->tb_top__DOT__dut__DOT__len_m1 = (3U & (
                                                   ((0U 
                                                     == 
                                                     (0x1fU 
                                                      & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                         << 1U)))
                                                     ? 0U
                                                     : 
                                                    (vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[
                                                     ((IData)(1U) 
                                                      + 
                                                      (0x7ffffffU 
                                                       & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                          >> 4U)))] 
                                                     << 
                                                     ((IData)(0x20U) 
                                                      - 
                                                      (0x1fU 
                                                       & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                          << 1U))))) 
                                                   | (vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[
                                                      (0x7ffffffU 
                                                       & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                          >> 4U))] 
                                                      >> 
                                                      (0x1fU 
                                                       & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                          << 1U)))));
    vlTOPp->tb_top__DOT__dut__DOT__cyc = ((0x2ffU >= 
                                           (0x3ffU 
                                            & ((IData)(3U) 
                                               * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))))
                                           ? (7U & 
                                              (((0U 
                                                 == 
                                                 (0x1fU 
                                                  & ((IData)(3U) 
                                                     * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))))
                                                 ? 0U
                                                 : 
                                                (vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[
                                                 ((IData)(1U) 
                                                  + 
                                                  (0x1fU 
                                                   & (((IData)(3U) 
                                                       * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                                                      >> 5U)))] 
                                                 << 
                                                 ((IData)(0x20U) 
                                                  - 
                                                  (0x1fU 
                                                   & ((IData)(3U) 
                                                      * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))))) 
                                               | (vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[
                                                  (0x1fU 
                                                   & (((IData)(3U) 
                                                       * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                                                      >> 5U))] 
                                                  >> 
                                                  (0x1fU 
                                                   & ((IData)(3U) 
                                                      * (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))))))
                                           : 0U);
    vlTOPp->tb_top__DOT__dut__DOT__aj_tgt = ((0xf800U 
                                              & (IData)(vlTOPp->tb_top__DOT__dut__DOT__pc)) 
                                             | ((0x700U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                    << 3U)) 
                                                | (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)));
    vlTOPp->tb_top__DOT__dut__DOT__cj_l = (((0xb4U 
                                             == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                                            | (0xb5U 
                                               == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)
                                            : (IData)(vlTOPp->tb_top__DOT__dut__DOT__t));
    vlTOPp->tb_top__DOT__dut__DOT__cj_r = ((0xb5U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__t)
                                            : (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1));
    vlTOPp->tb_top__DOT__dut__DOT__x_rd = ((0x1cU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                           & (~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)));
    vlTOPp->tb_top__DOT__dut__DOT__x_wr = ((0x1cU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                           & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                              >> 4U));
    vlTOPp->tb_top__DOT__dut__DOT__x_a = ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))
                                           ? (((IData)(vlTOPp->tb_top__DOT__dut__DOT__p2) 
                                               << 8U) 
                                              | (IData)(vlTOPp->tb_top__DOT__dut__DOT__ptr))
                                           : (((IData)(vlTOPp->tb_top__DOT__dut__DOT__dph) 
                                               << 8U) 
                                              | (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl)));
    vlTOPp->tb_top__DOT__dut__DOT__rel2 = (((((0x10U 
                                               == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)) 
                                              | (0x20U 
                                                 == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) 
                                             | (0x30U 
                                                == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) 
                                            | (0xd5U 
                                               == (IData)(vlTOPp->tb_top__DOT__dut__DOT__op))) 
                                           | ((0xbU 
                                               == (0xfU 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                      >> 4U))) 
                                              & (0U 
                                                 != 
                                                 (3U 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                     >> 2U)))));
    vlTOPp->tb_top__DOT__dut__DOT__cin = ((2U != (0xfU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                     >> 4U))) 
                                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__cy));
    vlTOPp->tb_top__DOT__dut__DOT__s_op = ((4U == (0xfU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)
                                            : (IData)(vlTOPp->tb_top__DOT__dut__DOT__t));
    vlTOPp->__Vtableidx1 = vlTOPp->tb_top__DOT__dut__DOT__op;
    vlTOPp->tb_top__DOT__dut__DOT__a_ri = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_ri
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_rd = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_rd
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_wr = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_wr
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_rwm = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_rwm
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__s_mode = (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                   >> 6U));
    vlTOPp->tb_top__DOT__dut__DOT__pend5 = (((IData)(
                                                     (0U 
                                                      != 
                                                      (3U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon)))) 
                                             << 4U) 
                                            | ((8U 
                                                & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                   >> 4U)) 
                                               | ((4U 
                                                   & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                      >> 1U)) 
                                                  | ((2U 
                                                      & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                         >> 4U)) 
                                                     | (1U 
                                                        & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon) 
                                                           >> 1U))))));
    vlTOPp->p_wr = vlTOPp->tb_top__DOT__p_wr;
    vlTOPp->p3_o = vlTOPp->tb_top__DOT__p3_o;
    vlTOPp->rom_a = vlTOPp->tb_top__DOT__rom_a;
    if (__Vdlyvset__tb_top__DOT__dut__DOT__iram__v0) {
        vlTOPp->tb_top__DOT__dut__DOT__iram[__Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v0] = 0U;
    }
    if (__Vdlyvset__tb_top__DOT__dut__DOT__iram__v1) {
        vlTOPp->tb_top__DOT__dut__DOT__iram[__Vdlyvdim0__tb_top__DOT__dut__DOT__iram__v1] 
            = __Vdlyvval__tb_top__DOT__dut__DOT__iram__v1;
    }
    vlTOPp->tb_top__DOT__p0_o = vlTOPp->tb_top__DOT__dut__DOT__p0_o;
    vlTOPp->tb_top__DOT__p1_o = vlTOPp->tb_top__DOT__dut__DOT__p1_o;
    vlTOPp->tb_top__DOT__p2_o = vlTOPp->tb_top__DOT__dut__DOT__p2_o;
    vlTOPp->tb_top__DOT__dut__DOT__bitv = (0U != ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask)));
    vlTOPp->tb_top__DOT__x_do = vlTOPp->tb_top__DOT__dut__DOT__x_do;
    vlTOPp->tb_top__DOT__dut__DOT__da_c = (1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                                  | (9U 
                                                     < 
                                                     (0xfU 
                                                      & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                                         >> 4U)))) 
                                                 | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                                    >> 8U)));
    vlTOPp->tb_top__DOT__dut__DOT__psw = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                           << 7U) | 
                                          (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ac) 
                                            << 6U) 
                                           | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__f0) 
                                               << 5U) 
                                              | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__rs) 
                                                  << 3U) 
                                                 | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ov) 
                                                     << 2U) 
                                                    | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__f1) 
                                                        << 1U) 
                                                       | (IData)(vlTOPp->tb_top__DOT__dut__DOT__par)))))));
    vlTOPp->tb_top__DOT__x_rd = vlTOPp->tb_top__DOT__dut__DOT__x_rd;
    vlTOPp->tb_top__DOT__x_wr = vlTOPp->tb_top__DOT__dut__DOT__x_wr;
    vlTOPp->tb_top__DOT__x_a = vlTOPp->tb_top__DOT__dut__DOT__x_a;
    vlTOPp->tb_top__DOT__dut__DOT__rel = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rel2)
                                           ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2)
                                           : (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1));
    vlTOPp->tb_top__DOT__dut__DOT__ac_sub = ((0xfU 
                                              & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)) 
                                             < (0x1fU 
                                                & ((0xfU 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op)) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__cin))));
    vlTOPp->tb_top__DOT__dut__DOT__sbc = (0x1ffU & 
                                          ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op) 
                                           + (IData)(vlTOPp->tb_top__DOT__dut__DOT__cin)));
    vlTOPp->tb_top__DOT__dut__DOT__s8_7 = (1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op) 
                                                  >> 7U) 
                                                 ^ 
                                                 ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cin) 
                                                  & (0x7fU 
                                                     == 
                                                     (0x7fU 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op))))));
    vlTOPp->tb_top__DOT__dut__DOT__diff = (0xffU & 
                                           (((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                             - (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op)) 
                                            - (IData)(vlTOPp->tb_top__DOT__dut__DOT__cin)));
    vlTOPp->tb_top__DOT__dut__DOT__sum = (0x1ffU & 
                                          (((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                            + (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op)) 
                                           + (IData)(vlTOPp->tb_top__DOT__dut__DOT__cin)));
    vlTOPp->tb_top__DOT__dut__DOT__rd_addr = ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                               ? ((2U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                                   ? 0U
                                                   : 
                                                  ((1U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                                    ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__bitbyte)
                                                    : (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp)))
                                               : ((2U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                                   ? 
                                                  ((1U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                                    ? 
                                                   (((IData)(vlTOPp->tb_top__DOT__dut__DOT__rs) 
                                                     << 3U) 
                                                    | (7U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                                    : (IData)(vlTOPp->tb_top__DOT__dut__DOT__ptr))
                                                   : 
                                                  ((1U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_rd))
                                                    ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)
                                                    : 0U)));
    vlTOPp->tb_top__DOT__dut__DOT__ra = ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                          ? 0U : ((0x10U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                   ? 
                                                  (0x7fU 
                                                   & ((8U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                       ? 
                                                      ((4U 
                                                        & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                        ? 0U
                                                        : 
                                                       ((1U 
                                                         & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                         ? 0U
                                                         : (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp)))
                                                       : 
                                                      ((4U 
                                                        & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                        ? 0U
                                                        : 
                                                       ((2U 
                                                         & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                         ? 
                                                        ((1U 
                                                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                          ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__rd_addr)
                                                          : 0U)
                                                         : 
                                                        ((1U 
                                                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))
                                                          ? 
                                                         (((IData)(vlTOPp->tb_top__DOT__dut__DOT__rs) 
                                                           << 3U) 
                                                          | (1U 
                                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                                          : 0U)))))
                                                   : 0U));
    vlTOPp->tb_top__DOT__dut__DOT__w_ind = (((4U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr)) 
                                             | (6U 
                                                == (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))) 
                                            | ((1U 
                                                == (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr)) 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea_ind)));
    vlTOPp->tb_top__DOT__dut__DOT__waddr = ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                             ? ((2U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                                 ? 
                                                ((1U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                                  ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea)
                                                  : (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp))
                                                 : 
                                                ((1U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                                  ? 
                                                 (((IData)(vlTOPp->tb_top__DOT__dut__DOT__rs) 
                                                   << 3U) 
                                                  | (7U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                                  : (IData)(vlTOPp->tb_top__DOT__dut__DOT__ptr)))
                                             : ((2U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                                 ? 
                                                ((1U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__a_wr))
                                                  ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2)
                                                  : (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))
                                                 : (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea)));
    vlTOPp->tb_top__DOT__dut__DOT__iram_we = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__iram_wa = 0U;
    if ((0x16U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_we = (1U 
                                                  & (~ 
                                                     ((IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr) 
                                                      >> 7U)));
        vlTOPp->tb_top__DOT__dut__DOT__iram_wa = (0x7fU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__waddr));
    } else if ((9U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_we = (1U 
                                                  & (~ 
                                                     ((IData)(vlTOPp->tb_top__DOT__dut__DOT__spp) 
                                                      >> 7U)));
        vlTOPp->tb_top__DOT__dut__DOT__iram_wa = (0x7fU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__spp));
    } else if ((0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) {
        vlTOPp->tb_top__DOT__dut__DOT__iram_we = (1U 
                                                  & (~ 
                                                     ((IData)(vlTOPp->tb_top__DOT__dut__DOT__spp) 
                                                      >> 7U)));
        vlTOPp->tb_top__DOT__dut__DOT__iram_wa = (0x7fU 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__spp));
    }
    vlTOPp->tb_top__DOT__dut__DOT__rwm = vlTOPp->tb_top__DOT__dut__DOT__a_rwm;
    vlTOPp->tb_top__DOT__dut__DOT__ints = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__pend5) 
                                            & ((0x80U 
                                                & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ie))
                                                ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__ie)
                                                : 0U)) 
                                           & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__delayed)));
    vlTOPp->tb_top__DOT__dut__DOT__stk_val = ((0x80U 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp))
                                               ? 0U
                                               : (IData)(vlTOPp->tb_top__DOT__dut__DOT__iram_q));
    vlTOPp->p0_o = vlTOPp->tb_top__DOT__p0_o;
    vlTOPp->p1_o = vlTOPp->tb_top__DOT__p1_o;
    vlTOPp->p2_o = vlTOPp->tb_top__DOT__p2_o;
    vlTOPp->x_do = vlTOPp->tb_top__DOT__x_do;
    vlTOPp->tb_top__DOT__dut__DOT__da2 = (0x1ffU & 
                                          ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                           + ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da_c)
                                               ? 0x60U
                                               : 0U)));
    vlTOPp->x_rd = vlTOPp->tb_top__DOT__x_rd;
    vlTOPp->x_wr = vlTOPp->tb_top__DOT__x_wr;
    vlTOPp->x_a = vlTOPp->tb_top__DOT__x_a;
    vlTOPp->tb_top__DOT__dut__DOT__rel_tgt = (0xffffU 
                                              & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__pc) 
                                                 + 
                                                 ((0xff00U 
                                                   & ((- (IData)(
                                                                 (1U 
                                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rel) 
                                                                     >> 7U)))) 
                                                      << 8U)) 
                                                  | (IData)(vlTOPp->tb_top__DOT__dut__DOT__rel))));
    vlTOPp->tb_top__DOT__dut__DOT__cy_sub = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                             < (IData)(vlTOPp->tb_top__DOT__dut__DOT__sbc));
    vlTOPp->tb_top__DOT__dut__DOT__ov_sub = (((1U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                >> 7U)) 
                                              != (IData)(vlTOPp->tb_top__DOT__dut__DOT__s8_7)) 
                                             & ((1U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__diff) 
                                                    >> 7U)) 
                                                != 
                                                (1U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                    >> 7U))));
    vlTOPp->tb_top__DOT__dut__DOT__ac_add = (1U & (
                                                   (((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                     ^ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op)) 
                                                    >> 4U) 
                                                   ^ 
                                                   ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                    >> 4U)));
    vlTOPp->tb_top__DOT__dut__DOT__ov_add = (((1U & 
                                               ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                >> 7U)) 
                                              == (1U 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s_op) 
                                                     >> 7U))) 
                                             & ((1U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__sum) 
                                                    >> 7U)) 
                                                != 
                                                (1U 
                                                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                                    >> 7U))));
    vlTOPp->tb_top__DOT__dut__DOT__lp = (0xfU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ints) 
                                                 & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__ip))));
    vlTOPp->tb_top__DOT__dut__DOT__hp = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ints) 
                                         & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ip));
    vlTOPp->tb_top__DOT__dut__DOT__req_prio = (0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__hp));
    vlTOPp->tb_top__DOT__dut__DOT__take = ((0U != (IData)(vlTOPp->tb_top__DOT__dut__DOT__ints)) 
                                           & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__req_prio)
                                               ? (~ 
                                                  ((IData)(vlTOPp->tb_top__DOT__dut__DOT__act) 
                                                   >> 1U))
                                               : (0U 
                                                  == (IData)(vlTOPp->tb_top__DOT__dut__DOT__act))));
    vlTOPp->tb_top__DOT__dut__DOT__sel = (0xfU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__req_prio)
                                                   ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__hp)
                                                   : (IData)(vlTOPp->tb_top__DOT__dut__DOT__lp)));
    vlTOPp->tb_top__DOT__dut__DOT__sel_i = ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel))
                                             ? 0U : 
                                            ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel))
                                              ? 1U : 
                                             ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel))
                                               ? 2U
                                               : ((8U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sel))
                                                   ? 3U
                                                   : 4U))));
}

VL_INLINE_OPT void Vtb_top::_combo__TOP__5(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_combo__TOP__5\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->tb_top__DOT__dut__DOT__cur_ln = (0xfU & 
                                             (~ ((IData)(vlTOPp->p3_i) 
                                                 >> 2U)));
    vlTOPp->tb_top__DOT__dut__DOT__wrap = ((IData)(vlTOPp->osc_ce) 
                                           & (0xbU 
                                              == (IData)(vlTOPp->tb_top__DOT__dut__DOT__phase)));
    vlTOPp->tb_top__DOT__dut__DOT__n_din = vlTOPp->tb_top__DOT__dut__DOT__u_din;
    vlTOPp->tb_top__DOT__dut__DOT__n_sbuf = vlTOPp->tb_top__DOT__dut__DOT__sbuf;
    vlTOPp->tb_top__DOT__dut__DOT__n_p3 = vlTOPp->tb_top__DOT__dut__DOT__p3;
    vlTOPp->tb_top__DOT__dut__DOT__p3_evv = vlTOPp->tb_top__DOT__dut__DOT__p3;
    vlTOPp->tb_top__DOT__dut__DOT__n_txbit = vlTOPp->tb_top__DOT__dut__DOT__u_txbit;
    vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = vlTOPp->tb_top__DOT__dut__DOT__u_rxbit;
    vlTOPp->tb_top__DOT__dut__DOT__n_txd = vlTOPp->tb_top__DOT__dut__DOT__u_txd;
    vlTOPp->tb_top__DOT__dut__DOT__n_rxb8 = vlTOPp->tb_top__DOT__dut__DOT__u_rxb8;
    vlTOPp->tb_top__DOT__dut__DOT__n_smod = vlTOPp->tb_top__DOT__dut__DOT__u_smod;
    vlTOPp->tb_top__DOT__dut__DOT__n_ti = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                 >> 1U));
    vlTOPp->tb_top__DOT__dut__DOT__n_ri = (1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon));
    vlTOPp->tb_top__DOT__dut__DOT__n_rb8 = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                  >> 2U));
    vlTOPp->tb_top__DOT__dut__DOT__n_txclk = vlTOPp->tb_top__DOT__dut__DOT__u_txclk;
    vlTOPp->tb_top__DOT__dut__DOT__n_rxclk = vlTOPp->tb_top__DOT__dut__DOT__u_rxclk;
    vlTOPp->tb_top__DOT__dut__DOT__p3_ev = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__s_skip = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__s_data = (1U & (IData)(vlTOPp->p3_i));
    vlTOPp->tb_top__DOT__dut__DOT__tx_call = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__tx_val = 0U;
    if (vlTOPp->tb_top__DOT__dut__DOT__ser_src) {
        vlTOPp->tb_top__DOT__dut__DOT__n_smod = (1U 
                                                 & ((~ 
                                                     ((IData)(vlTOPp->tb_top__DOT__dut__DOT__pcon) 
                                                      >> 7U)) 
                                                    & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_smod))));
    }
    if ((0U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode))) {
        if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__ser_src)))) {
            if ((2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                vlTOPp->tb_top__DOT__dut__DOT__n_p3 
                    = (3U | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3));
                vlTOPp->tb_top__DOT__dut__DOT__p3_ev = 1U;
                vlTOPp->tb_top__DOT__dut__DOT__p3_evv 
                    = vlTOPp->tb_top__DOT__dut__DOT__n_p3;
                vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 3U;
            } else if ((0xcU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                vlTOPp->tb_top__DOT__dut__DOT__n_p3 
                    = (3U | (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3));
                vlTOPp->tb_top__DOT__dut__DOT__p3_ev = 1U;
                vlTOPp->tb_top__DOT__dut__DOT__p3_evv 
                    = vlTOPp->tb_top__DOT__dut__DOT__n_p3;
                vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 0U;
            } else if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                        & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                vlTOPp->tb_top__DOT__dut__DOT__n_p3 
                    = ((0xfcU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3)) 
                       | (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi))));
                vlTOPp->tb_top__DOT__dut__DOT__p3_ev = 1U;
                vlTOPp->tb_top__DOT__dut__DOT__p3_evv 
                    = vlTOPp->tb_top__DOT__dut__DOT__n_p3;
                if ((0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                    vlTOPp->tb_top__DOT__dut__DOT__n_ti = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 0xcU;
                } else {
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                        = (0xfU & ((IData)(1U) + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)));
                }
            }
        }
        vlTOPp->tb_top__DOT__dut__DOT__s_skip = 1U;
    } else if (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                | (3U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)))) {
        if (vlTOPp->tb_top__DOT__dut__DOT__ser_src) {
            vlTOPp->tb_top__DOT__dut__DOT__n_txclk 
                = (0x1fU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txclk) 
                            + (1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_smod)))));
            vlTOPp->tb_top__DOT__dut__DOT__n_rxclk 
                = (0x1fU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxclk) 
                            + (1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_smod)))));
        }
    } else if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__ser_src)))) {
        vlTOPp->tb_top__DOT__dut__DOT__n_rxclk = (0x1fU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxclk) 
                                                     + 
                                                     ((0x80U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__pcon))
                                                       ? 6U
                                                       : 3U)));
        vlTOPp->tb_top__DOT__dut__DOT__n_txclk = (0x1fU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txclk) 
                                                     + 
                                                     ((0x80U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__pcon))
                                                       ? 6U
                                                       : 3U)));
    }
    if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_skip)))) {
        if ((0x10U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_txclk))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_txclk 
                = (0xfU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_txclk));
            if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                    if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                        if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                             & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                            vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                            vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                                = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                         >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                            vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                                = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                    & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                                    ? 0xcU : (0xfU 
                                              & ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                        }
                    } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                        if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                             & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                            vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                            vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                                = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                         >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                            vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                                = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                    & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                                    ? 0xcU : (0xfU 
                                              & ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                        }
                    } else {
                        vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__tx_val = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__n_ti = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 0U;
                    }
                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                        vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                            = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                     >> 3U));
                        vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 0xcU;
                    } else if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                                & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                        vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                            = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                     >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                        vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                            = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                                ? 0xcU : (0xfU & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                    }
                } else if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                            & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                    vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                 >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                        = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                            & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                            ? 0xcU : (0xfU & ((IData)(1U) 
                                              + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                }
            } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                     & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                    vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                 >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                        = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                            & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                            ? 0xcU : (0xfU & ((IData)(1U) 
                                              + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                }
            } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                    if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                         & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                        vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                        vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                            = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                     >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                        vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                            = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                                ? 0xcU : (0xfU & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                    }
                } else {
                    vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__tx_val = 0U;
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit = 3U;
                }
            } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))) {
                if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)) 
                     & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))) {
                    vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__tx_val 
                        = (1U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_dout) 
                                 >> (IData)(vlTOPp->tb_top__DOT__dut__DOT__txi)));
                    vlTOPp->tb_top__DOT__dut__DOT__n_txbit 
                        = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                            & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit)))
                            ? 0xcU : (0xfU & ((IData)(1U) 
                                              + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit))));
                }
            } else {
                vlTOPp->tb_top__DOT__dut__DOT__tx_call = 1U;
                vlTOPp->tb_top__DOT__dut__DOT__tx_val = 1U;
            }
            if (((IData)(vlTOPp->tb_top__DOT__dut__DOT__tx_call) 
                 & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txd) 
                    != (IData)(vlTOPp->tb_top__DOT__dut__DOT__tx_val)))) {
                vlTOPp->tb_top__DOT__dut__DOT__n_txd 
                    = vlTOPp->tb_top__DOT__dut__DOT__tx_val;
                if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3))) {
                    vlTOPp->tb_top__DOT__dut__DOT__p3_ev = 1U;
                    vlTOPp->tb_top__DOT__dut__DOT__p3_evv 
                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__tx_val)
                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3)
                            : (0xfdU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3)));
                }
            }
        }
        if (((0x10U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_rxclk)) 
             | (2U > (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
            vlTOPp->tb_top__DOT__dut__DOT__n_rxclk 
                = (0xfU & (IData)(vlTOPp->tb_top__DOT__dut__DOT__n_rxclk));
            if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon))) {
                if ((8U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                    if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                        if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                            if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                                 & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                                    vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                           | (0xffU 
                                              & ((IData)(1U) 
                                                 << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                                }
                                vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                                    = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                        & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                        ? 0xcU : (0xfU 
                                                  & ((IData)(1U) 
                                                     + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                            }
                        } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                            if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                                 & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                                if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                                    vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                        = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                           | (0xffU 
                                              & ((IData)(1U) 
                                                 << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                                }
                                vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                                    = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                        & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                        ? 0xcU : (0xfU 
                                                  & ((IData)(1U) 
                                                     + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                            }
                        } else {
                            if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon)))) {
                                if ((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode))) {
                                    vlTOPp->tb_top__DOT__dut__DOT__n_sbuf 
                                        = vlTOPp->tb_top__DOT__dut__DOT__u_din;
                                    if ((0x20U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon))) {
                                        if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                                            vlTOPp->tb_top__DOT__dut__DOT__n_ri = 1U;
                                        }
                                    } else {
                                        vlTOPp->tb_top__DOT__dut__DOT__n_rb8 
                                            = vlTOPp->tb_top__DOT__dut__DOT__s_data;
                                        vlTOPp->tb_top__DOT__dut__DOT__n_ri = 1U;
                                    }
                                } else {
                                    vlTOPp->tb_top__DOT__dut__DOT__n_sbuf 
                                        = vlTOPp->tb_top__DOT__dut__DOT__u_din;
                                    vlTOPp->tb_top__DOT__dut__DOT__n_rb8 
                                        = vlTOPp->tb_top__DOT__dut__DOT__u_rxb8;
                                    if ((1U & ((~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                   >> 5U)) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxb8)))) {
                                        vlTOPp->tb_top__DOT__dut__DOT__n_ri = 1U;
                                    }
                                }
                            }
                            vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                                = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__s_data)
                                    ? 1U : 0U);
                        }
                    } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                        if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                            vlTOPp->tb_top__DOT__dut__DOT__n_rxb8 
                                = vlTOPp->tb_top__DOT__dut__DOT__s_data;
                            vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = 0xcU;
                        } else if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                                    & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                            if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                                vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                    = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                       | (0xffU & ((IData)(1U) 
                                                   << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                            }
                            vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                                = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                    & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                    ? 0xcU : (0xfU 
                                              & ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                        }
                    } else if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                                & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                        if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                            vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                   | (0xffU & ((IData)(1U) 
                                               << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                        }
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                            = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                ? 0xcU : (0xfU & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                    }
                } else if ((4U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                    if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                         & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                        if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                            vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                   | (0xffU & ((IData)(1U) 
                                               << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                        }
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                            = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                ? 0xcU : (0xfU & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                    }
                } else if ((2U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                    if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                        if (((3U <= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)) 
                             & (0xaU >= (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))) {
                            if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                                vlTOPp->tb_top__DOT__dut__DOT__n_din 
                                    = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__n_din) 
                                       | (0xffU & ((IData)(1U) 
                                                   << (IData)(vlTOPp->tb_top__DOT__dut__DOT__rxi))));
                            }
                            vlTOPp->tb_top__DOT__dut__DOT__n_rxbit 
                                = (((1U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_mode)) 
                                    & (0xaU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit)))
                                    ? 0xcU : (0xfU 
                                              & ((IData)(1U) 
                                                 + (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))));
                        }
                    } else if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = 1U;
                    } else {
                        vlTOPp->tb_top__DOT__dut__DOT__n_din = 0U;
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = 3U;
                    }
                } else if ((1U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit))) {
                    if ((1U & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__s_data)))) {
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = 2U;
                        vlTOPp->tb_top__DOT__dut__DOT__n_rxclk = 8U;
                    }
                } else if (vlTOPp->tb_top__DOT__dut__DOT__s_data) {
                    vlTOPp->tb_top__DOT__dut__DOT__n_rxbit = 1U;
                }
            }
        }
    }
    vlTOPp->tb_top__DOT__dut__DOT__sfr_q = ((0x80U 
                                             & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                             ? ((0x40U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                 ? 
                                                ((0x20U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                  ? 
                                                 ((0x10U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                   ? 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg)))))
                                                   : 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc))))))
                                                  : 
                                                 ((0x10U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                   ? 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__psw)))))
                                                   : 0U))
                                                 : 
                                                ((0x20U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                  ? 
                                                 ((0x10U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                   ? 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__ip))))
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : 
                                                      ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rwm)
                                                        ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__p3)
                                                        : 
                                                       (((IData)(vlTOPp->tb_top__DOT__dut__DOT__p3) 
                                                         & (IData)(vlTOPp->p3_i)) 
                                                        & (~ 
                                                           (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_t1) 
                                                             << 5U) 
                                                            | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_t0) 
                                                                << 4U) 
                                                               | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i1) 
                                                                   << 3U) 
                                                                  | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i0) 
                                                                     << 2U)))))))))))
                                                   : 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__ie))))
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : 
                                                      ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rwm)
                                                        ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__p2)
                                                        : 
                                                       ((IData)(vlTOPp->tb_top__DOT__dut__DOT__p2) 
                                                        & (IData)(vlTOPp->p2_i))))))))
                                                  : 
                                                 ((0x10U 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                   ? 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__sbuf)
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__scon))))
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 0U
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? 0U
                                                       : 
                                                      ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rwm)
                                                        ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__p1)
                                                        : 
                                                       ((IData)(vlTOPp->tb_top__DOT__dut__DOT__p1) 
                                                        & (IData)(vlTOPp->p1_i)))))))
                                                   : 
                                                  ((8U 
                                                    & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                    ? 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 0U
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__th1)
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__th0)))
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl1)
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__tl0))
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))))
                                                    : 
                                                   ((4U 
                                                     & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__pcon)
                                                       : 0U)
                                                      : 0U)
                                                     : 
                                                    ((2U 
                                                      & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__dph)
                                                       : (IData)(vlTOPp->tb_top__DOT__dut__DOT__dpl))
                                                      : 
                                                     ((1U 
                                                       & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                                       ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp)
                                                       : 
                                                      ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rwm)
                                                        ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__p0)
                                                        : 
                                                       ((IData)(vlTOPp->tb_top__DOT__dut__DOT__p0) 
                                                        & (IData)(vlTOPp->p0_i))))))))))
                                             : 0U);
    vlTOPp->tb_top__DOT__dut__DOT__ev_cl = ((~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln)) 
                                            & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i1) 
                                                << 1U) 
                                               | (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i0)));
    vlTOPp->tb_top__DOT__dut__DOT__ev_as = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__cur_ln) 
                                            & (~ (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_t1) 
                                                   << 3U) 
                                                  | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_t0) 
                                                      << 2U) 
                                                     | (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i1) 
                                                         << 1U) 
                                                        | (IData)(vlTOPp->tb_top__DOT__dut__DOT__ls_i0))))));
    vlTOPp->tb_top__DOT__dut__DOT__pend_inc = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__wrap) 
                                                & (0x1cU 
                                                   != (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) 
                                               & (3U 
                                                  != (IData)(vlTOPp->tb_top__DOT__dut__DOT__pend)));
    vlTOPp->tb_top__DOT__dut__DOT__rd_val = ((0x80U 
                                              & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                              ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ea_ind)
                                                  ? 0U
                                                  : (IData)(vlTOPp->tb_top__DOT__dut__DOT__sfr_q))
                                              : (IData)(vlTOPp->tb_top__DOT__dut__DOT__iram_q));
}

void Vtb_top::_eval(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_eval\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->_combo__TOP__2(vlSymsp);
    if (((IData)(vlTOPp->clk) & (~ (IData)(vlTOPp->__Vclklast__TOP__clk)))) {
        vlTOPp->_sequent__TOP__4(vlSymsp);
    }
    vlTOPp->_combo__TOP__5(vlSymsp);
    // Final
    vlTOPp->__Vclklast__TOP__clk = vlTOPp->clk;
}

VL_INLINE_OPT QData Vtb_top::_change_request(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_change_request\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    return (vlTOPp->_change_request_1(vlSymsp));
}

VL_INLINE_OPT QData Vtb_top::_change_request_1(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_change_request_1\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    // Change detection
    QData __req = false;  // Logically a bool
    return __req;
}

#ifdef VL_DEBUG
void Vtb_top::_eval_debug_assertions() {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_eval_debug_assertions\n"); );
    // Body
    if (VL_UNLIKELY((clk & 0xfeU))) {
        Verilated::overWidthError("clk");}
    if (VL_UNLIKELY((rst & 0xfeU))) {
        Verilated::overWidthError("rst");}
    if (VL_UNLIKELY((por & 0xfeU))) {
        Verilated::overWidthError("por");}
    if (VL_UNLIKELY((osc_ce & 0xfeU))) {
        Verilated::overWidthError("osc_ce");}
    if (VL_UNLIKELY((x_ack & 0xfeU))) {
        Verilated::overWidthError("x_ack");}
}
#endif  // VL_DEBUG
