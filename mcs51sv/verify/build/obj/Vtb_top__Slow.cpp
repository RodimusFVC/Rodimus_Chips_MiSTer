// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtb_top.h for the primary calling header

#include "Vtb_top.h"
#include "Vtb_top__Syms.h"

#include "verilated_dpi.h"

//==========
VlUnpacked<CData/*0:0*/, 256> Vtb_top::__Vtable1_tb_top__DOT__dut__DOT__a_ri;
VlUnpacked<CData/*2:0*/, 256> Vtb_top::__Vtable1_tb_top__DOT__dut__DOT__a_rd;
VlUnpacked<CData/*2:0*/, 256> Vtb_top::__Vtable1_tb_top__DOT__dut__DOT__a_wr;
VlUnpacked<CData/*0:0*/, 256> Vtb_top::__Vtable1_tb_top__DOT__dut__DOT__a_rwm;

const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_BURN(0U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_TK0(1U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_TK1(2U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_TK2(3U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_TK3(4U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_POLL0(5U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_POLL1(6U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_POLL2(7U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_POLL3(8U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_PU0(9U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_PU1(0xaU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_F0(0xbU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_F1(0xcU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_F2(0xdU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_F3(0xeU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_F4(0xfU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_DEC(0x10U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RI0(0x11U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RI1(0x12U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RD0(0x13U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RD1(0x14U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_EX(0x15U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_WR(0x16U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_POP2(0x17U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RT0(0x18U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RT1(0x19U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RT2(0x1aU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_RT3(0x1bU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_MX(0x1cU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_MC0(0x1dU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_MC1(0x1eU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_MC2(0x1fU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__S_DV(0x20U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_NONE(0U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_DIR(1U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_IND(2U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_REG(3U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_STK(4U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__RD_BIT(5U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_NONE(0U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_EA(1U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_B1(2U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_B2(3U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_PTR(4U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_REG(5U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__WR_SP(6U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_IDLE(0U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_START_LE(1U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_START(2U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_DATA0(3U);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_DATA7(0xaU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_DATA8(0xbU);
const IData Vtb_top::var_tb_top__DOT__dut__DOT__SIO_STOP(0xcU);

Vtb_top::Vtb_top(VerilatedContext* _vcontextp__, const char* _vcname__)
    : VerilatedModule{_vcname__}
 {
    Vtb_top__Syms* __restrict vlSymsp = __VlSymsp = new Vtb_top__Syms(_vcontextp__, this, name());
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Reset internal values

    // Reset structure values
    _ctor_var_reset(this);
}

void Vtb_top::__Vconfigure(Vtb_top__Syms* vlSymsp, bool first) {
    if (false && first) {}  // Prevent unused
    this->__VlSymsp = vlSymsp;
    if (false && this->__VlSymsp) {}  // Prevent unused
    vlSymsp->_vm_contextp__->timeunit(-12);
    vlSymsp->_vm_contextp__->timeprecision(-12);
}

Vtb_top::~Vtb_top() {
    VL_DO_CLEAR(delete __VlSymsp, __VlSymsp = nullptr);
}

void Vtb_top::_initial__TOP__1(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_initial__TOP__1\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0U] = 0x49249291U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[1U] = 0x92922492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[2U] = 0x24924924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[3U] = 0x49249292U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[4U] = 0x92922492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[5U] = 0x24924924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[6U] = 0x49249452U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[7U] = 0x94522492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[8U] = 0x24924924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[9U] = 0x49249452U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xaU] = 0x14922492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xbU] = 0x24924925U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xcU] = 0x92494492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xdU] = 0x94924924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xeU] = 0x24924924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0xfU] = 0x9248c452U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x10U] = 0x22524924U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x11U] = 0x49249249U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x12U] = 0x49249252U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x13U] = 0x12522492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x14U] = 0x49249225U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x15U] = 0x49249492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x16U] = 0x94922492U;
    vlTOPp->tb_top__DOT__dut__DOT__CYC_TAB[0x17U] = 0x24924924U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0U] = 0x424U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[1U] = 0x426U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[2U] = 0x506U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[3U] = 0x506U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[4U] = 0x595U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[5U] = 0x595U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[6U] = 0x595U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[7U] = 0x55555915U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[8U] = 0x55555815U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[9U] = 0x516U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xaU] = 0x55555015U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xbU] = 0xaaaaaa15U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xcU] = 0x415U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xdU] = 0x55550815U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xeU] = 0x404U;
    vlTOPp->tb_top__DOT__dut__DOT__LEN_TAB[0xfU] = 0x404U;
    vlTOPp->tb_top__DOT__dut__DOT__sbuf = 0U;
    vlTOPp->tb_top__DOT__dut__DOT__por_a = 0U;
}

void Vtb_top::_settle__TOP__3(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_settle__TOP__3\n"); );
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
    vlTOPp->tb_top__DOT__dut__DOT__cur_ln = (0xfU & 
                                             (~ ((IData)(vlTOPp->p3_i) 
                                                 >> 2U)));
    vlTOPp->tb_top__DOT__dut__DOT__is_sub = (9U == 
                                             (0xfU 
                                              & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)));
    vlTOPp->tb_top__DOT__dut__DOT__take0 = 0U;
    if ((0x10U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
        vlTOPp->tb_top__DOT__dut__DOT__take0 = 1U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__n_dout = vlTOPp->tb_top__DOT__dut__DOT__u_dout;
    vlTOPp->tb_top__DOT__dut__DOT__mul_r = (0xffffU 
                                            & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                               * (IData)(vlTOPp->tb_top__DOT__dut__DOT__breg)));
    vlTOPp->tb_top__DOT__dut__DOT__take1 = 0U;
    if ((3U != (3U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tmod)))) {
        if ((0x40U & (IData)(vlTOPp->tb_top__DOT__dut__DOT__tcon))) {
            vlTOPp->tb_top__DOT__dut__DOT__take1 = 1U;
        }
    } else {
        vlTOPp->tb_top__DOT__dut__DOT__take1 = 1U;
    }
    vlTOPp->tb_top__DOT__dut__DOT__tick_acc = ((0U 
                                                == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                               & (0U 
                                                  != (IData)(vlTOPp->tb_top__DOT__dut__DOT__pend)));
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
    vlTOPp->tb_top__DOT__rom_a = vlTOPp->tb_top__DOT__dut__DOT__rom_a;
    vlTOPp->tb_top__DOT__p3_o = vlTOPp->tb_top__DOT__dut__DOT__p3_o;
    vlTOPp->tb_top__DOT__p_wr = vlTOPp->tb_top__DOT__dut__DOT__p_wr;
    vlTOPp->tb_top__DOT__dut__DOT__bmask = (0xffU & 
                                            ((IData)(1U) 
                                             << (7U 
                                                 & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))));
    vlTOPp->tb_top__DOT__dut__DOT__wrap = ((IData)(vlTOPp->osc_ce) 
                                           & (0xbU 
                                              == (IData)(vlTOPp->tb_top__DOT__dut__DOT__phase)));
    vlTOPp->tb_top__DOT__dut__DOT__p0_o = vlTOPp->tb_top__DOT__dut__DOT__p0;
    vlTOPp->tb_top__DOT__dut__DOT__p1_o = vlTOPp->tb_top__DOT__dut__DOT__p1;
    vlTOPp->tb_top__DOT__dut__DOT__p2_o = vlTOPp->tb_top__DOT__dut__DOT__p2;
    vlTOPp->tb_top__DOT__dut__DOT__x_do = vlTOPp->tb_top__DOT__dut__DOT__acc;
    vlTOPp->tb_top__DOT__dut__DOT__x_rd = ((0x1cU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                           & (~ ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                 >> 4U)));
    vlTOPp->tb_top__DOT__dut__DOT__x_wr = ((0x1cU == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st)) 
                                           & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                              >> 4U));
    vlTOPp->tb_top__DOT__dut__DOT__bitbyte = ((0x80U 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))
                                               ? (0xf8U 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1))
                                               : (0x20U 
                                                  | (0xfU 
                                                     & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__b1) 
                                                        >> 3U))));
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
    vlTOPp->tb_top__DOT__dut__DOT__spp = (0xffU & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp)));
    vlTOPp->tb_top__DOT__dut__DOT__da1 = (0x1ffU & 
                                          ((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc) 
                                           + (((IData)(vlTOPp->tb_top__DOT__dut__DOT__ac) 
                                               | (9U 
                                                  < 
                                                  (0xfU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__acc))))
                                               ? 6U
                                               : 0U)));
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
    vlTOPp->tb_top__DOT__dut__DOT__txi = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_txbit) 
                                                - (IData)(3U)));
    vlTOPp->tb_top__DOT__dut__DOT__rxi = (7U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__u_rxbit) 
                                                - (IData)(3U)));
    vlTOPp->tb_top__DOT__dut__DOT__ser_src = (2U == (IData)(vlTOPp->tb_top__DOT__dut__DOT__st));
    vlTOPp->tb_top__DOT__dut__DOT__s_mode = (3U & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__scon) 
                                                   >> 6U));
    vlTOPp->tb_top__DOT__dut__DOT__cin = ((2U != (0xfU 
                                                  & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__op) 
                                                     >> 4U))) 
                                          & (IData)(vlTOPp->tb_top__DOT__dut__DOT__cy));
    vlTOPp->tb_top__DOT__dut__DOT__s_op = ((4U == (0xfU 
                                                   & (IData)(vlTOPp->tb_top__DOT__dut__DOT__op)))
                                            ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1)
                                            : (IData)(vlTOPp->tb_top__DOT__dut__DOT__t));
    vlTOPp->tb_top__DOT__dut__DOT__par = (1U & VL_REDXOR_32((IData)(vlTOPp->tb_top__DOT__dut__DOT__acc)));
    vlTOPp->__Vtableidx1 = vlTOPp->tb_top__DOT__dut__DOT__op;
    vlTOPp->tb_top__DOT__dut__DOT__a_ri = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_ri
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_rd = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_rd
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_wr = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_wr
        [vlTOPp->__Vtableidx1];
    vlTOPp->tb_top__DOT__dut__DOT__a_rwm = vlTOPp->__Vtable1_tb_top__DOT__dut__DOT__a_rwm
        [vlTOPp->__Vtableidx1];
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
    vlTOPp->tb_top__DOT__dut__DOT__stk_val = ((0x80U 
                                               & (IData)(vlTOPp->tb_top__DOT__dut__DOT__sp))
                                               ? 0U
                                               : (IData)(vlTOPp->tb_top__DOT__dut__DOT__iram_q));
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
    vlTOPp->rom_a = vlTOPp->tb_top__DOT__rom_a;
    vlTOPp->p3_o = vlTOPp->tb_top__DOT__p3_o;
    vlTOPp->p_wr = vlTOPp->tb_top__DOT__p_wr;
    vlTOPp->tb_top__DOT__dut__DOT__bitv = (0U != ((IData)(vlTOPp->tb_top__DOT__dut__DOT__t) 
                                                  & (IData)(vlTOPp->tb_top__DOT__dut__DOT__bmask)));
    vlTOPp->tb_top__DOT__dut__DOT__pend_inc = (((IData)(vlTOPp->tb_top__DOT__dut__DOT__wrap) 
                                                & (0x1cU 
                                                   != (IData)(vlTOPp->tb_top__DOT__dut__DOT__st))) 
                                               & (3U 
                                                  != (IData)(vlTOPp->tb_top__DOT__dut__DOT__pend)));
    vlTOPp->tb_top__DOT__p0_o = vlTOPp->tb_top__DOT__dut__DOT__p0_o;
    vlTOPp->tb_top__DOT__p1_o = vlTOPp->tb_top__DOT__dut__DOT__p1_o;
    vlTOPp->tb_top__DOT__p2_o = vlTOPp->tb_top__DOT__dut__DOT__p2_o;
    vlTOPp->tb_top__DOT__x_do = vlTOPp->tb_top__DOT__dut__DOT__x_do;
    vlTOPp->tb_top__DOT__x_rd = vlTOPp->tb_top__DOT__dut__DOT__x_rd;
    vlTOPp->tb_top__DOT__x_wr = vlTOPp->tb_top__DOT__dut__DOT__x_wr;
    vlTOPp->tb_top__DOT__x_a = vlTOPp->tb_top__DOT__dut__DOT__x_a;
    vlTOPp->tb_top__DOT__dut__DOT__rel = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__rel2)
                                           ? (IData)(vlTOPp->tb_top__DOT__dut__DOT__b2)
                                           : (IData)(vlTOPp->tb_top__DOT__dut__DOT__b1));
    vlTOPp->tb_top__DOT__dut__DOT__da_c = (1U & (((IData)(vlTOPp->tb_top__DOT__dut__DOT__cy) 
                                                  | (9U 
                                                     < 
                                                     (0xfU 
                                                      & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                                         >> 4U)))) 
                                                 | ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                                    >> 8U)));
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
    vlTOPp->p0_o = vlTOPp->tb_top__DOT__p0_o;
    vlTOPp->p1_o = vlTOPp->tb_top__DOT__p1_o;
    vlTOPp->p2_o = vlTOPp->tb_top__DOT__p2_o;
    vlTOPp->x_do = vlTOPp->tb_top__DOT__x_do;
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
    vlTOPp->tb_top__DOT__dut__DOT__da2 = (0x1ffU & 
                                          ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da1) 
                                           + ((IData)(vlTOPp->tb_top__DOT__dut__DOT__da_c)
                                               ? 0x60U
                                               : 0U)));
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
    vlTOPp->tb_top__DOT__dut__DOT__lp = (0xfU & ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ints) 
                                                 & (~ (IData)(vlTOPp->tb_top__DOT__dut__DOT__ip))));
    vlTOPp->tb_top__DOT__dut__DOT__hp = ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ints) 
                                         & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ip));
    vlTOPp->tb_top__DOT__dut__DOT__rd_val = ((0x80U 
                                              & (IData)(vlTOPp->tb_top__DOT__dut__DOT__ea))
                                              ? ((IData)(vlTOPp->tb_top__DOT__dut__DOT__ea_ind)
                                                  ? 0U
                                                  : (IData)(vlTOPp->tb_top__DOT__dut__DOT__sfr_q))
                                              : (IData)(vlTOPp->tb_top__DOT__dut__DOT__iram_q));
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

void Vtb_top::_eval_initial(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_eval_initial\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->_initial__TOP__1(vlSymsp);
    vlTOPp->__Vclklast__TOP__clk = vlTOPp->clk;
}

void Vtb_top::final() {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::final\n"); );
    // Variables
    Vtb_top__Syms* __restrict vlSymsp = this->__VlSymsp;
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
}

void Vtb_top::_eval_settle(Vtb_top__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_eval_settle\n"); );
    Vtb_top* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->_settle__TOP__3(vlSymsp);
}

void Vtb_top::_ctor_var_reset(Vtb_top* self) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtb_top::_ctor_var_reset\n"); );
    // Body
    if (false && self) {}  // Prevent unused
    self->clk = VL_RAND_RESET_I(1);
    self->rst = VL_RAND_RESET_I(1);
    self->por = VL_RAND_RESET_I(1);
    self->osc_ce = VL_RAND_RESET_I(1);
    self->rom_a = VL_RAND_RESET_I(16);
    self->rom_d = VL_RAND_RESET_I(8);
    self->x_a = VL_RAND_RESET_I(16);
    self->x_do = VL_RAND_RESET_I(8);
    self->x_di = VL_RAND_RESET_I(8);
    self->x_rd = VL_RAND_RESET_I(1);
    self->x_wr = VL_RAND_RESET_I(1);
    self->x_ack = VL_RAND_RESET_I(1);
    self->p0_i = VL_RAND_RESET_I(8);
    self->p1_i = VL_RAND_RESET_I(8);
    self->p2_i = VL_RAND_RESET_I(8);
    self->p3_i = VL_RAND_RESET_I(8);
    self->p0_o = VL_RAND_RESET_I(8);
    self->p1_o = VL_RAND_RESET_I(8);
    self->p2_o = VL_RAND_RESET_I(8);
    self->p3_o = VL_RAND_RESET_I(8);
    self->p_wr = VL_RAND_RESET_I(4);
    self->tb_top__DOT__clk = VL_RAND_RESET_I(1);
    self->tb_top__DOT__rst = VL_RAND_RESET_I(1);
    self->tb_top__DOT__por = VL_RAND_RESET_I(1);
    self->tb_top__DOT__osc_ce = VL_RAND_RESET_I(1);
    self->tb_top__DOT__rom_a = VL_RAND_RESET_I(16);
    self->tb_top__DOT__rom_d = VL_RAND_RESET_I(8);
    self->tb_top__DOT__x_a = VL_RAND_RESET_I(16);
    self->tb_top__DOT__x_do = VL_RAND_RESET_I(8);
    self->tb_top__DOT__x_di = VL_RAND_RESET_I(8);
    self->tb_top__DOT__x_rd = VL_RAND_RESET_I(1);
    self->tb_top__DOT__x_wr = VL_RAND_RESET_I(1);
    self->tb_top__DOT__x_ack = VL_RAND_RESET_I(1);
    self->tb_top__DOT__p0_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p1_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p2_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p3_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p0_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p1_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p2_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p3_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__p_wr = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__clk = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rst = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__por = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__osc_ce = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rom_a = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__rom_d = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__x_a = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__x_do = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__x_di = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__x_rd = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__x_wr = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__x_ack = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__p0_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p1_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p2_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p3_i = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p0_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p1_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p2_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p3_o = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p_wr = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__CYC_TAB[0] = 1227133585U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[1] = 2459051154U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[2] = 613566756U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[3] = 1227133586U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[4] = 2459051154U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[5] = 613566756U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[6] = 1227134034U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[7] = 2488411282U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[8] = 613566756U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[9] = 1227134034U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[10] = 345121938U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[11] = 613566757U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[12] = 2454275218U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[13] = 2492614948U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[14] = 613566756U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[15] = 2454242386U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[16] = 575818020U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[17] = 1227133513U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[18] = 1227133522U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[19] = 307373202U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[20] = 1227133477U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[21] = 1227134098U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[22] = 2492605586U;
    self->tb_top__DOT__dut__DOT__CYC_TAB[23] = 613566756U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[0] = 1060U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[1] = 1062U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[2] = 1286U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[3] = 1286U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[4] = 1429U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[5] = 1429U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[6] = 1429U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[7] = 1431656725U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[8] = 1431656469U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[9] = 1302U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[10] = 1431654421U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[11] = 2863311381U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[12] = 1045U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[13] = 1431635989U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[14] = 1028U;
    self->tb_top__DOT__dut__DOT__LEN_TAB[15] = 1028U;
    self->tb_top__DOT__dut__DOT__st = VL_RAND_RESET_I(6);
    self->tb_top__DOT__dut__DOT__pc = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__op = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__b1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__b2 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__t = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ptr = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ea = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ea_ind = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__tgt = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__wd = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__cyc_left = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__phase = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__pend = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__last_tick = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__t1ovf = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__irq_ent = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__pre5 = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__delayed = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__irq_src = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__act = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__lastjb0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__lastjb1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__jbfall = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__dv_cnt = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__dv_a = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__dv_r = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__acc = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__breg = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__sp = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__dpl = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__dph = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p2 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p3 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__tcon = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__tmod = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__tl0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__th0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__tl1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__th1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__scon = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__sbuf = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ie = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ip = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__pcon = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__cy = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ac = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__f0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ov = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__f1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rs = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__t0_cnt = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__t1_cnt = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ls_i0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ls_i1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ls_t0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ls_t1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__u_dout = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__u_din = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__u_txbit = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__u_rxbit = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__u_txd = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__u_rxb8 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__u_smod = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__u_txclk = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__u_rxclk = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__par = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__psw = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__len_m1 = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__cyc = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__a_ri = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__a_rwm = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__a_rd = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__a_wr = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__bitbyte = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__bmask = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__bitv = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rel2 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rel = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__rel_tgt = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__aj_tgt = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__s_op = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__spp = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__txi = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__rxi = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__is_sub = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__cin = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__sum = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__ac_add = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ov_add = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__sbc = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__cy_sub = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ac_sub = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__diff = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__s8_7 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ov_sub = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__da1 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__da_c = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__da2 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__mul_r = VL_RAND_RESET_I(16);
    self->tb_top__DOT__dut__DOT__cj_l = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__cj_r = VL_RAND_RESET_I(8);
    for (int __Vi0=0; __Vi0<128; ++__Vi0) {
        self->tb_top__DOT__dut__DOT__iram[__Vi0] = VL_RAND_RESET_I(8);
    }
    self->tb_top__DOT__dut__DOT__iram_q = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__ra = VL_RAND_RESET_I(7);
    self->tb_top__DOT__dut__DOT__iram_wa = VL_RAND_RESET_I(7);
    self->tb_top__DOT__dut__DOT__iram_wd = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__iram_we = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__por_a = VL_RAND_RESET_I(7);
    self->tb_top__DOT__dut__DOT__rd_addr = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__waddr = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__w_ind = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__sfr_q = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__rwm = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__rd_val = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__stk_val = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__pend5 = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__ints = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__hp = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__lp = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__req_prio = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__sel = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__sel_i = VL_RAND_RESET_I(3);
    self->tb_top__DOT__dut__DOT__take = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__cur_ln = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__ev_as = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__ev_cl = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__run0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__run1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_tl0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_th0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_tl1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_th1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_tf0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_tf1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_t1ovf = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__take0 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__take1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__d0 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__d1 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__s13_0 = VL_RAND_RESET_I(14);
    self->tb_top__DOT__dut__DOT__s13_1 = VL_RAND_RESET_I(14);
    self->tb_top__DOT__dut__DOT__s16_0 = VL_RAND_RESET_I(17);
    self->tb_top__DOT__dut__DOT__s16_1 = VL_RAND_RESET_I(17);
    self->tb_top__DOT__dut__DOT__s8_0 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__s8_1 = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__s8r_0 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__s8r_1 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__s8h = VL_RAND_RESET_I(9);
    self->tb_top__DOT__dut__DOT__ovf1 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__ser_src = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__s_mode = VL_RAND_RESET_I(2);
    self->tb_top__DOT__dut__DOT__n_dout = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_din = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_sbuf = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_p3 = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__p3_evv = VL_RAND_RESET_I(8);
    self->tb_top__DOT__dut__DOT__n_txbit = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__n_rxbit = VL_RAND_RESET_I(4);
    self->tb_top__DOT__dut__DOT__n_txd = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_rxb8 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_smod = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_ti = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_ri = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_rb8 = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__p3_ev = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__s_skip = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__s_data = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__tx_call = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__tx_val = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__n_txclk = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__n_rxclk = VL_RAND_RESET_I(5);
    self->tb_top__DOT__dut__DOT__tick_acc = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__wrap = VL_RAND_RESET_I(1);
    self->tb_top__DOT__dut__DOT__pend_inc = VL_RAND_RESET_I(1);
    self->__Vtableidx1 = 0;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[0] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[1] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[2] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[3] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[4] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[5] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[6] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[7] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[8] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[9] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[10] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[11] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[12] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[13] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[14] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[15] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[16] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[17] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[18] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[19] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[20] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[21] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[22] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[23] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[24] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[25] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[26] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[27] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[28] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[29] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[30] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[31] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[32] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[33] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[34] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[35] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[36] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[37] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[38] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[39] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[40] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[41] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[42] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[43] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[44] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[45] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[46] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[47] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[48] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[49] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[50] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[51] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[52] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[53] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[54] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[55] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[56] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[57] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[58] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[59] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[60] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[61] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[62] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[63] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[64] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[65] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[66] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[67] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[68] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[69] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[70] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[71] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[72] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[73] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[74] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[75] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[76] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[77] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[78] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[79] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[80] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[81] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[82] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[83] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[84] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[85] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[86] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[87] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[88] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[89] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[90] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[91] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[92] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[93] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[94] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[95] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[96] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[97] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[98] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[99] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[100] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[101] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[102] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[103] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[104] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[105] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[106] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[107] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[108] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[109] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[110] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[111] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[112] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[113] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[114] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[115] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[116] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[117] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[118] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[119] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[120] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[121] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[122] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[123] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[124] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[125] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[126] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[127] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[128] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[129] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[130] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[131] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[132] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[133] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[134] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[135] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[136] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[137] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[138] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[139] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[140] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[141] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[142] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[143] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[144] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[145] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[146] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[147] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[148] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[149] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[150] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[151] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[152] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[153] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[154] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[155] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[156] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[157] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[158] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[159] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[160] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[161] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[162] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[163] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[164] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[165] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[166] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[167] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[168] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[169] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[170] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[171] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[172] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[173] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[174] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[175] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[176] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[177] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[178] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[179] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[180] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[181] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[182] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[183] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[184] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[185] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[186] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[187] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[188] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[189] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[190] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[191] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[192] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[193] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[194] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[195] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[196] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[197] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[198] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[199] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[200] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[201] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[202] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[203] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[204] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[205] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[206] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[207] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[208] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[209] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[210] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[211] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[212] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[213] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[214] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[215] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[216] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[217] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[218] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[219] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[220] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[221] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[222] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[223] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[224] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[225] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[226] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[227] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[228] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[229] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[230] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[231] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[232] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[233] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[234] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[235] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[236] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[237] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[238] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[239] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[240] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[241] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[242] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[243] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[244] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[245] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[246] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[247] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[248] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[249] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[250] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[251] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[252] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[253] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[254] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_ri[255] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[0] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[1] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[2] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[3] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[4] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[5] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[6] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[7] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[8] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[9] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[10] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[11] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[12] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[13] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[14] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[15] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[16] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[17] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[18] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[19] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[20] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[21] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[22] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[23] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[24] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[25] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[26] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[27] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[28] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[29] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[30] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[31] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[32] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[33] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[34] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[35] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[36] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[37] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[38] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[39] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[40] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[41] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[42] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[43] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[44] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[45] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[46] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[47] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[48] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[49] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[50] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[51] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[52] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[53] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[54] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[55] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[56] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[57] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[58] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[59] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[60] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[61] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[62] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[63] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[64] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[65] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[66] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[67] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[68] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[69] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[70] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[71] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[72] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[73] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[74] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[75] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[76] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[77] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[78] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[79] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[80] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[81] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[82] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[83] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[84] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[85] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[86] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[87] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[88] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[89] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[90] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[91] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[92] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[93] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[94] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[95] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[96] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[97] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[98] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[99] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[100] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[101] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[102] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[103] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[104] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[105] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[106] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[107] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[108] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[109] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[110] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[111] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[112] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[113] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[114] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[115] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[116] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[117] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[118] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[119] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[120] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[121] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[122] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[123] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[124] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[125] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[126] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[127] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[128] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[129] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[130] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[131] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[132] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[133] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[134] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[135] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[136] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[137] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[138] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[139] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[140] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[141] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[142] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[143] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[144] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[145] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[146] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[147] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[148] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[149] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[150] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[151] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[152] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[153] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[154] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[155] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[156] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[157] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[158] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[159] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[160] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[161] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[162] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[163] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[164] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[165] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[166] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[167] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[168] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[169] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[170] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[171] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[172] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[173] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[174] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[175] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[176] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[177] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[178] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[179] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[180] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[181] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[182] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[183] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[184] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[185] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[186] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[187] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[188] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[189] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[190] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[191] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[192] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[193] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[194] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[195] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[196] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[197] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[198] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[199] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[200] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[201] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[202] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[203] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[204] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[205] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[206] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[207] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[208] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[209] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[210] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[211] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[212] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[213] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[214] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[215] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[216] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[217] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[218] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[219] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[220] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[221] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[222] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[223] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[224] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[225] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[226] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[227] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[228] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[229] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[230] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[231] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[232] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[233] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[234] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[235] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[236] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[237] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[238] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[239] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[240] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[241] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[242] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[243] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[244] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[245] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[246] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[247] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[248] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[249] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[250] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[251] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[252] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[253] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[254] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rd[255] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[0] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[1] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[2] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[3] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[4] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[5] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[6] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[7] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[8] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[9] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[10] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[11] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[12] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[13] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[14] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[15] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[16] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[17] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[18] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[19] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[20] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[21] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[22] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[23] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[24] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[25] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[26] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[27] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[28] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[29] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[30] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[31] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[32] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[33] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[34] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[35] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[36] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[37] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[38] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[39] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[40] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[41] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[42] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[43] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[44] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[45] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[46] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[47] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[48] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[49] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[50] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[51] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[52] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[53] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[54] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[55] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[56] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[57] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[58] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[59] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[60] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[61] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[62] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[63] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[64] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[65] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[66] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[67] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[68] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[69] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[70] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[71] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[72] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[73] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[74] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[75] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[76] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[77] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[78] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[79] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[80] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[81] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[82] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[83] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[84] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[85] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[86] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[87] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[88] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[89] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[90] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[91] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[92] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[93] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[94] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[95] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[96] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[97] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[98] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[99] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[100] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[101] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[102] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[103] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[104] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[105] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[106] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[107] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[108] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[109] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[110] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[111] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[112] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[113] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[114] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[115] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[116] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[117] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[118] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[119] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[120] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[121] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[122] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[123] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[124] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[125] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[126] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[127] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[128] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[129] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[130] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[131] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[132] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[133] = 3U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[134] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[135] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[136] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[137] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[138] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[139] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[140] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[141] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[142] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[143] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[144] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[145] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[146] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[147] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[148] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[149] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[150] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[151] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[152] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[153] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[154] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[155] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[156] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[157] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[158] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[159] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[160] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[161] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[162] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[163] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[164] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[165] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[166] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[167] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[168] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[169] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[170] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[171] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[172] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[173] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[174] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[175] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[176] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[177] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[178] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[179] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[180] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[181] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[182] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[183] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[184] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[185] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[186] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[187] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[188] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[189] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[190] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[191] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[192] = 6U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[193] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[194] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[195] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[196] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[197] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[198] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[199] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[200] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[201] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[202] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[203] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[204] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[205] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[206] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[207] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[208] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[209] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[210] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[211] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[212] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[213] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[214] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[215] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[216] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[217] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[218] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[219] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[220] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[221] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[222] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[223] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[224] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[225] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[226] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[227] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[228] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[229] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[230] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[231] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[232] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[233] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[234] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[235] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[236] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[237] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[238] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[239] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[240] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[241] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[242] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[243] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[244] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[245] = 2U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[246] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[247] = 4U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[248] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[249] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[250] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[251] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[252] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[253] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[254] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_wr[255] = 5U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[0] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[1] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[2] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[3] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[4] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[5] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[6] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[7] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[8] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[9] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[10] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[11] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[12] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[13] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[14] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[15] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[16] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[17] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[18] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[19] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[20] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[21] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[22] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[23] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[24] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[25] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[26] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[27] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[28] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[29] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[30] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[31] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[32] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[33] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[34] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[35] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[36] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[37] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[38] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[39] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[40] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[41] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[42] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[43] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[44] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[45] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[46] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[47] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[48] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[49] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[50] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[51] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[52] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[53] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[54] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[55] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[56] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[57] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[58] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[59] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[60] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[61] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[62] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[63] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[64] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[65] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[66] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[67] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[68] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[69] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[70] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[71] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[72] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[73] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[74] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[75] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[76] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[77] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[78] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[79] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[80] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[81] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[82] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[83] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[84] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[85] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[86] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[87] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[88] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[89] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[90] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[91] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[92] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[93] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[94] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[95] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[96] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[97] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[98] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[99] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[100] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[101] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[102] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[103] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[104] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[105] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[106] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[107] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[108] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[109] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[110] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[111] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[112] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[113] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[114] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[115] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[116] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[117] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[118] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[119] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[120] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[121] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[122] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[123] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[124] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[125] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[126] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[127] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[128] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[129] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[130] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[131] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[132] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[133] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[134] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[135] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[136] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[137] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[138] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[139] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[140] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[141] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[142] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[143] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[144] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[145] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[146] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[147] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[148] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[149] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[150] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[151] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[152] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[153] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[154] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[155] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[156] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[157] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[158] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[159] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[160] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[161] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[162] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[163] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[164] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[165] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[166] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[167] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[168] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[169] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[170] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[171] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[172] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[173] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[174] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[175] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[176] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[177] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[178] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[179] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[180] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[181] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[182] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[183] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[184] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[185] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[186] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[187] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[188] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[189] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[190] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[191] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[192] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[193] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[194] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[195] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[196] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[197] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[198] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[199] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[200] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[201] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[202] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[203] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[204] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[205] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[206] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[207] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[208] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[209] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[210] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[211] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[212] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[213] = 1U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[214] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[215] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[216] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[217] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[218] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[219] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[220] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[221] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[222] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[223] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[224] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[225] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[226] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[227] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[228] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[229] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[230] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[231] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[232] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[233] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[234] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[235] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[236] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[237] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[238] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[239] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[240] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[241] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[242] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[243] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[244] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[245] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[246] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[247] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[248] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[249] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[250] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[251] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[252] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[253] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[254] = 0U;
    self->__Vtable1_tb_top__DOT__dut__DOT__a_rwm[255] = 0U;
}
