// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtms5220.h for the primary calling header

#include "Vtms5220.h"
#include "Vtms5220__Syms.h"

//==========

Vtms5220::Vtms5220(VerilatedContext* _vcontextp__, const char* _vcname__)
    : VerilatedModule{_vcname__}
 {
    Vtms5220__Syms* __restrict vlSymsp = __VlSymsp = new Vtms5220__Syms(_vcontextp__, this, name());
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Reset internal values

    // Reset structure values
    _ctor_var_reset(this);
}

void Vtms5220::__Vconfigure(Vtms5220__Syms* vlSymsp, bool first) {
    if (false && first) {}  // Prevent unused
    this->__VlSymsp = vlSymsp;
    if (false && this->__VlSymsp) {}  // Prevent unused
    vlSymsp->_vm_contextp__->timeunit(-12);
    vlSymsp->_vm_contextp__->timeprecision(-12);
}

Vtms5220::~Vtms5220() {
    VL_DO_CLEAR(delete __VlSymsp, __VlSymsp = nullptr);
}

void Vtms5220::_settle__TOP__2(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_settle__TOP__2\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->int_n = (1U & (~ (IData)(vlTOPp->tms5220__DOT__irq_pin)));
    vlTOPp->ready_n = (1U & (~ (((0x10U > (IData)(vlTOPp->tms5220__DOT__fifo_count)) 
                                 | (~ (IData)(vlTOPp->tms5220__DOT__DDIS))) 
                                & (IData)(vlTOPp->tms5220__DOT__io_ready))));
    vlTOPp->tms5220__DOT__mm_p = (0x1ffffffU & VL_MULS_III(25,25,25, 
                                                           (0x1ffffffU 
                                                            & VL_EXTENDS_II(25,10, (IData)(vlTOPp->tms5220__DOT__mm_a))), 
                                                           (0x1ffffffU 
                                                            & VL_EXTENDS_II(25,15, (IData)(vlTOPp->tms5220__DOT__mm_b)))));
    vlTOPp->tms5220__DOT__mm_r = ((0xff0000U & ((- (IData)(
                                                           (1U 
                                                            & (vlTOPp->tms5220__DOT__mm_p 
                                                               >> 0x18U)))) 
                                                << 0x10U)) 
                                  | (0xffffU & (vlTOPp->tms5220__DOT__mm_p 
                                                >> 9U)));
}

void Vtms5220::_eval_initial(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_eval_initial\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->__Vclklast__TOP__clk = vlTOPp->clk;
}

void Vtms5220::final() {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::final\n"); );
    // Variables
    Vtms5220__Syms* __restrict vlSymsp = this->__VlSymsp;
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
}

void Vtms5220::_eval_settle(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_eval_settle\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    vlTOPp->_settle__TOP__2(vlSymsp);
}

void Vtms5220::_ctor_var_reset(Vtms5220* self) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_ctor_var_reset\n"); );
    // Body
    if (false && self) {}  // Prevent unused
    self->clk = 0;
    self->reset = 0;
    self->ce_sample = 0;
    self->wr = 0;
    self->din = 0;
    self->rd = 0;
    self->dout = 0;
    self->int_n = 0;
    self->ready_n = 0;
    self->audio = 0;
    self->audio_valid = 0;
    for (int __Vi0=0; __Vi0<16; ++__Vi0) {
        self->tms5220__DOT__fifo[__Vi0] = 0;
    }
    self->tms5220__DOT__fifo_head = 0;
    self->tms5220__DOT__fifo_tail = 0;
    self->tms5220__DOT__fifo_count = 0;
    self->tms5220__DOT__fifo_bits_taken = 0;
    self->tms5220__DOT__SPEN = 0;
    self->tms5220__DOT__DDIS = 0;
    self->tms5220__DOT__TALK = 0;
    self->tms5220__DOT__TALKD = 0;
    self->tms5220__DOT__prev_talk = 0;
    self->tms5220__DOT__buffer_low = 0;
    self->tms5220__DOT__buffer_empty = 0;
    self->tms5220__DOT__irq_pin = 0;
    self->tms5220__DOT__RDB_flag = 0;
    self->tms5220__DOT__read_byte_register = 0;
    self->tms5220__DOT__OLDE = 0;
    self->tms5220__DOT__OLDP = 0;
    self->tms5220__DOT__new_e_idx = 0;
    self->tms5220__DOT__new_p_idx = 0;
    for (int __Vi0=0; __Vi0<10; ++__Vi0) {
        self->tms5220__DOT__new_k_idx[__Vi0] = 0;
    }
    self->tms5220__DOT__cur_e = 0;
    self->tms5220__DOT__cur_p = 0;
    for (int __Vi0=0; __Vi0<10; ++__Vi0) {
        self->tms5220__DOT__cur_k[__Vi0] = 0;
    }
    self->tms5220__DOT__prev_e = 0;
    self->tms5220__DOT__subcycle = 0;
    self->tms5220__DOT__PC = 0;
    self->tms5220__DOT__IP = 0;
    self->tms5220__DOT__inhibit = 0;
    self->tms5220__DOT__uv_zpar = 0;
    self->tms5220__DOT__zpar = 0;
    self->tms5220__DOT__pitch_zero = 0;
    self->tms5220__DOT__pitch_count = 0;
    self->tms5220__DOT__RNG = 0;
    self->tms5220__DOT__exc = 0;
    for (int __Vi0=0; __Vi0<11; ++__Vi0) {
        self->tms5220__DOT__u[__Vi0] = 0;
    }
    for (int __Vi0=0; __Vi0<10; ++__Vi0) {
        self->tms5220__DOT__x[__Vi0] = 0;
    }
    self->tms5220__DOT__io_ready = 0;
    self->tms5220__DOT__data_latched = 0;
    self->tms5220__DOT__rb_bit = 0;
    self->tms5220__DOT__state = 0;
    self->tms5220__DOT__pf = 0;
    self->tms5220__DOT__pbit = 0;
    self->tms5220__DOT__pval = 0;
    self->tms5220__DOT__rep_flag = 0;
    self->tms5220__DOT__mstep = 0;
    self->tms5220__DOT__wr_pend = 0;
    self->tms5220__DOT__rd_pend = 0;
    self->tms5220__DOT__smp_pend = 0;
    self->tms5220__DOT__wr_data = 0;
    self->tms5220__DOT__mm_a = 0;
    self->tms5220__DOT__mm_b = 0;
    self->tms5220__DOT__mm_p = 0;
    self->tms5220__DOT__mm_r = 0;
    self->tms5220__DOT__ktgt = 0;
    self->tms5220__DOT__ktgt16 = 0;
    self->tms5220__DOT__chv = 0;
    self->tms5220__DOT__wrapped = 0;
    self->tms5220__DOT__clipped = 0;
    self->tms5220__DOT__pstep__DOT__v = 0;
    self->tms5220__DOT____Vlvbound8 = 0;
    self->tms5220__DOT____Vlvbound9 = 0;
    self->tms5220__DOT____Vlvbound10 = 0;
    self->tms5220__DOT____Vlvbound11 = 0;
}
