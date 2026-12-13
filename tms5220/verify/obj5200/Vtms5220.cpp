// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtms5220.h for the primary calling header

#include "Vtms5220.h"
#include "Vtms5220__Syms.h"

//==========

VerilatedContext* Vtms5220::contextp() {
    return __VlSymsp->_vm_contextp__;
}

void Vtms5220::eval_step() {
    VL_DEBUG_IF(VL_DBG_MSGF("+++++TOP Evaluate Vtms5220::eval\n"); );
    Vtms5220__Syms* __restrict vlSymsp = this->__VlSymsp;  // Setup global symbol table
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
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
            VL_FATAL_MT("../rtl/../rtl/tms5220.sv", 13, "",
                "Verilated model didn't converge\n"
                "- See https://verilator.org/warn/DIDNOTCONVERGE");
        } else {
            __Vchange = _change_request(vlSymsp);
        }
    } while (VL_UNLIKELY(__Vchange));
}

void Vtms5220::_eval_initial_loop(Vtms5220__Syms* __restrict vlSymsp) {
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
            VL_FATAL_MT("../rtl/../rtl/tms5220.sv", 13, "",
                "Verilated model didn't DC converge\n"
                "- See https://verilator.org/warn/DIDNOTCONVERGE");
        } else {
            __Vchange = _change_request(vlSymsp);
        }
    } while (VL_UNLIKELY(__Vchange));
}

VL_INLINE_OPT void Vtms5220::_sequent__TOP__1(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_sequent__TOP__1\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Variables
    CData/*7:0*/ __Vfunc_tms5220__DOT__t5220_chirp__3__Vfuncout;
    CData/*5:0*/ __Vfunc_tms5220__DOT__t5220_chirp__3__i;
    CData/*2:0*/ __Vfunc_tms5220__DOT__field_bits__10__Vfuncout;
    CData/*3:0*/ __Vfunc_tms5220__DOT__field_bits__10__f;
    CData/*7:0*/ __Vtask_tms5220__DOT__data_write__11__d;
    CData/*0:0*/ __Vtask_tms5220__DOT__data_write__11__old_bl;
    CData/*3:0*/ __Vfunc_tms5220__DOT__t5200_k__19__k;
    CData/*4:0*/ __Vfunc_tms5220__DOT__t5200_k__19__i;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__20__inh;
    CData/*2:0*/ __Vfunc_tms5220__DOT__interp__20__sh;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__20__zero;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__21__Vfuncout;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__21__ip;
    CData/*3:0*/ __Vfunc_tms5220__DOT__t5200_k__22__k;
    CData/*4:0*/ __Vfunc_tms5220__DOT__t5200_k__22__i;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__23__inh;
    CData/*2:0*/ __Vfunc_tms5220__DOT__interp__23__sh;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__23__zero;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__24__Vfuncout;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__24__ip;
    CData/*3:0*/ __Vfunc_tms5220__DOT__t5200_k__25__k;
    CData/*4:0*/ __Vfunc_tms5220__DOT__t5200_k__25__i;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__26__inh;
    CData/*2:0*/ __Vfunc_tms5220__DOT__interp__26__sh;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__26__zero;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__27__Vfuncout;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__27__ip;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__28__inh;
    CData/*2:0*/ __Vfunc_tms5220__DOT__interp__28__sh;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__28__zero;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__29__Vfuncout;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__29__ip;
    CData/*5:0*/ __Vfunc_tms5220__DOT__t5200_pitch__30__i;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__31__inh;
    CData/*2:0*/ __Vfunc_tms5220__DOT__interp__31__sh;
    CData/*0:0*/ __Vfunc_tms5220__DOT__interp__31__zero;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__32__Vfuncout;
    CData/*2:0*/ __Vfunc_tms5220__DOT__t5220_interp__32__ip;
    CData/*3:0*/ __Vfunc_tms5220__DOT__t5220_energy__33__i;
    CData/*3:0*/ __Vdly__tms5220__DOT__state;
    CData/*0:0*/ __Vdly__tms5220__DOT__wr_pend;
    CData/*0:0*/ __Vdly__tms5220__DOT__rd_pend;
    CData/*0:0*/ __Vdly__tms5220__DOT__smp_pend;
    CData/*3:0*/ __Vdly__tms5220__DOT__pf;
    CData/*0:0*/ __Vdly__tms5220__DOT__rep_flag;
    SData/*15:0*/ __Vfunc_tms5220__DOT__rng_step20__4__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__rng_step20__4__r;
    SData/*15:0*/ __Vfunc_tms5220__DOT__rng_step20__4__t;
    SData/*9:0*/ __Vfunc_tms5220__DOT__t5200_k__19__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__20__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__20__cur;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__20__tgt;
    SData/*9:0*/ __Vfunc_tms5220__DOT__t5200_k__22__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__23__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__23__cur;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__23__tgt;
    SData/*9:0*/ __Vfunc_tms5220__DOT__t5200_k__25__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__26__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__26__cur;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__26__tgt;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__28__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__28__cur;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__28__tgt;
    SData/*9:0*/ __Vfunc_tms5220__DOT__t5200_pitch__30__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__31__Vfuncout;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__31__cur;
    SData/*15:0*/ __Vfunc_tms5220__DOT__interp__31__tgt;
    SData/*9:0*/ __Vfunc_tms5220__DOT__t5220_energy__33__Vfuncout;
    IData/*16:0*/ __Vfunc_tms5220__DOT__interp__20__d;
    IData/*16:0*/ __Vfunc_tms5220__DOT__interp__23__d;
    IData/*16:0*/ __Vfunc_tms5220__DOT__interp__26__d;
    IData/*16:0*/ __Vfunc_tms5220__DOT__interp__28__d;
    IData/*16:0*/ __Vfunc_tms5220__DOT__interp__31__d;
    // Body
    __Vdly__tms5220__DOT__rep_flag = vlTOPp->tms5220__DOT__rep_flag;
    __Vdly__tms5220__DOT__pf = vlTOPp->tms5220__DOT__pf;
    __Vdly__tms5220__DOT__smp_pend = vlTOPp->tms5220__DOT__smp_pend;
    __Vdly__tms5220__DOT__rd_pend = vlTOPp->tms5220__DOT__rd_pend;
    __Vdly__tms5220__DOT__wr_pend = vlTOPp->tms5220__DOT__wr_pend;
    __Vdly__tms5220__DOT__state = vlTOPp->tms5220__DOT__state;
    vlTOPp->audio_valid = 0U;
    if (vlTOPp->reset) {
        vlTOPp->tms5220__DOT__fifo[0U] = 0U;
        vlTOPp->tms5220__DOT__fifo_head = 0U;
        vlTOPp->tms5220__DOT__fifo_tail = 0U;
        vlTOPp->tms5220__DOT__fifo_count = 0U;
        vlTOPp->tms5220__DOT__fifo_bits_taken = 0U;
        vlTOPp->tms5220__DOT__SPEN = 0U;
        vlTOPp->tms5220__DOT__DDIS = 0U;
        vlTOPp->tms5220__DOT__TALK = 0U;
        vlTOPp->tms5220__DOT__TALKD = 0U;
        vlTOPp->tms5220__DOT__prev_talk = 0U;
        vlTOPp->tms5220__DOT__irq_pin = 0U;
        vlTOPp->tms5220__DOT__buffer_empty = 1U;
        vlTOPp->tms5220__DOT__buffer_low = 1U;
        vlTOPp->tms5220__DOT__data_latched = 0U;
        vlTOPp->tms5220__DOT__RDB_flag = 0U;
        vlTOPp->tms5220__DOT__new_e_idx = 0U;
        vlTOPp->tms5220__DOT__cur_e = 0U;
        vlTOPp->tms5220__DOT__prev_e = 0U;
        vlTOPp->tms5220__DOT__new_p_idx = 0U;
        vlTOPp->tms5220__DOT__cur_p = 0U;
        vlTOPp->tms5220__DOT__zpar = 0U;
        vlTOPp->tms5220__DOT__uv_zpar = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[0U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[0U] = 0U;
        vlTOPp->tms5220__DOT__inhibit = 1U;
        vlTOPp->tms5220__DOT__subcycle = 0U;
        vlTOPp->tms5220__DOT__pitch_count = 0U;
        vlTOPp->tms5220__DOT__PC = 0U;
        vlTOPp->tms5220__DOT__OLDE = 1U;
        vlTOPp->tms5220__DOT__OLDP = 1U;
        vlTOPp->tms5220__DOT__IP = 0U;
        vlTOPp->tms5220__DOT__RNG = 0x1fffU;
        vlTOPp->tms5220__DOT__u[0U] = 0U;
        vlTOPp->tms5220__DOT__x[0U] = 0U;
        vlTOPp->tms5220__DOT__io_ready = 1U;
        vlTOPp->tms5220__DOT__read_byte_register = 0U;
        vlTOPp->tms5220__DOT__fifo[1U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[1U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[1U] = 0U;
        vlTOPp->tms5220__DOT__u[1U] = 0U;
        vlTOPp->tms5220__DOT__x[1U] = 0U;
        __Vdly__tms5220__DOT__state = 0U;
        __Vdly__tms5220__DOT__wr_pend = 0U;
        __Vdly__tms5220__DOT__rd_pend = 0U;
        __Vdly__tms5220__DOT__smp_pend = 0U;
        vlTOPp->audio = 0xffffU;
        vlTOPp->dout = 0x60U;
        vlTOPp->tms5220__DOT__fifo[2U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[2U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[2U] = 0U;
        vlTOPp->tms5220__DOT__u[2U] = 0U;
        vlTOPp->tms5220__DOT__x[2U] = 0U;
        vlTOPp->tms5220__DOT__fifo[3U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[3U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[3U] = 0U;
        vlTOPp->tms5220__DOT__u[3U] = 0U;
        vlTOPp->tms5220__DOT__x[3U] = 0U;
        vlTOPp->tms5220__DOT__fifo[4U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[4U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[4U] = 0U;
        vlTOPp->tms5220__DOT__u[4U] = 0U;
        vlTOPp->tms5220__DOT__x[4U] = 0U;
        vlTOPp->tms5220__DOT__fifo[5U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[5U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[5U] = 0U;
        vlTOPp->tms5220__DOT__u[5U] = 0U;
        vlTOPp->tms5220__DOT__x[5U] = 0U;
        vlTOPp->tms5220__DOT__fifo[6U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[6U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[6U] = 0U;
        vlTOPp->tms5220__DOT__u[6U] = 0U;
        vlTOPp->tms5220__DOT__x[6U] = 0U;
        vlTOPp->tms5220__DOT__fifo[7U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[7U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[7U] = 0U;
        vlTOPp->tms5220__DOT__u[7U] = 0U;
        vlTOPp->tms5220__DOT__x[7U] = 0U;
        vlTOPp->tms5220__DOT__fifo[8U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[8U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[8U] = 0U;
        vlTOPp->tms5220__DOT__u[8U] = 0U;
        vlTOPp->tms5220__DOT__x[8U] = 0U;
        vlTOPp->tms5220__DOT__fifo[9U] = 0U;
        vlTOPp->tms5220__DOT__new_k_idx[9U] = 0U;
        vlTOPp->tms5220__DOT__cur_k[9U] = 0U;
        vlTOPp->tms5220__DOT__u[9U] = 0U;
        vlTOPp->tms5220__DOT__x[9U] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xaU] = 0U;
        vlTOPp->tms5220__DOT__u[0xaU] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xbU] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xcU] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xdU] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xeU] = 0U;
        vlTOPp->tms5220__DOT__fifo[0xfU] = 0U;
    } else {
        if (vlTOPp->wr) {
            __Vdly__tms5220__DOT__wr_pend = 1U;
        }
        if (vlTOPp->rd) {
            __Vdly__tms5220__DOT__rd_pend = 1U;
        }
        if (vlTOPp->ce_sample) {
            __Vdly__tms5220__DOT__smp_pend = 1U;
        }
        if ((8U & (IData)(vlTOPp->tms5220__DOT__state))) {
            if ((4U & (IData)(vlTOPp->tms5220__DOT__state))) {
                __Vdly__tms5220__DOT__state = 0U;
            } else if ((2U & (IData)(vlTOPp->tms5220__DOT__state))) {
                if ((1U & (IData)(vlTOPp->tms5220__DOT__state))) {
                    __Vdly__tms5220__DOT__state = 0U;
                } else {
                    if ((0xfU == (IData)(vlTOPp->tms5220__DOT__new_e_idx))) {
                        vlTOPp->tms5220__DOT__TALK = 0U;
                        vlTOPp->tms5220__DOT__SPEN = 0U;
                        if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                                vlTOPp->tms5220__DOT__buffer_low = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_low = 0U;
                        }
                        if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                                vlTOPp->tms5220__DOT__buffer_empty = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                            if (vlTOPp->tms5220__DOT__DDIS) {
                                vlTOPp->tms5220__DOT__TALK = 0U;
                                vlTOPp->tms5220__DOT__SPEN = 0U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_empty = 0U;
                        }
                        if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                             & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                   | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                            vlTOPp->tms5220__DOT__DDIS = 0U;
                            vlTOPp->tms5220__DOT__prev_talk = 0U;
                        }
                        vlTOPp->tms5220__DOT__prev_talk 
                            = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD));
                    }
                    vlTOPp->tms5220__DOT__inhibit = 
                        (((((~ (IData)(vlTOPp->tms5220__DOT__OLDP)) 
                            & (0U == (IData)(vlTOPp->tms5220__DOT__new_p_idx))) 
                           | ((IData)(vlTOPp->tms5220__DOT__OLDP) 
                              & (0U != (IData)(vlTOPp->tms5220__DOT__new_p_idx)))) 
                          | ((IData)(vlTOPp->tms5220__DOT__OLDE) 
                             & (0U != (IData)(vlTOPp->tms5220__DOT__new_e_idx)))) 
                         | ((IData)(vlTOPp->tms5220__DOT__OLDP) 
                            & (0U == (IData)(vlTOPp->tms5220__DOT__new_e_idx))));
                    __Vdly__tms5220__DOT__state = 2U;
                }
            } else {
                __Vdly__tms5220__DOT__state = 0U;
            }
        } else if ((4U & (IData)(vlTOPp->tms5220__DOT__state))) {
            if ((2U & (IData)(vlTOPp->tms5220__DOT__state))) {
                __Vdly__tms5220__DOT__state = 0U;
            } else if ((1U & (IData)(vlTOPp->tms5220__DOT__state))) {
                __Vdly__tms5220__DOT__state = 0U;
            } else {
                vlTOPp->tms5220__DOT__wrapped = ((0xc000U 
                                                  & ((- (IData)(
                                                                (1U 
                                                                 & (vlTOPp->tms5220__DOT__u
                                                                    [0U] 
                                                                    >> 0xdU)))) 
                                                     << 0xeU)) 
                                                 | (0x3fffU 
                                                    & vlTOPp->tms5220__DOT__u
                                                    [0U]));
                vlTOPp->tms5220__DOT__clipped = (VL_LTS_III(1,16,16, 0x7ffU, (IData)(vlTOPp->tms5220__DOT__wrapped))
                                                  ? 0x7ffU
                                                  : 
                                                 (VL_GTS_III(1,16,16, 0xf800U, (IData)(vlTOPp->tms5220__DOT__wrapped))
                                                   ? 0xf800U
                                                   : (IData)(vlTOPp->tms5220__DOT__wrapped)));
                vlTOPp->tms5220__DOT__subcycle = (3U 
                                                  & ((IData)(1U) 
                                                     + (IData)(vlTOPp->tms5220__DOT__subcycle)));
                vlTOPp->tms5220__DOT__clipped = (0xfff0U 
                                                 & (IData)(vlTOPp->tms5220__DOT__clipped));
                vlTOPp->audio_valid = 1U;
                if (((2U == (IData)(vlTOPp->tms5220__DOT__subcycle)) 
                     & (0xcU == (IData)(vlTOPp->tms5220__DOT__PC)))) {
                    if (((7U == (IData)(vlTOPp->tms5220__DOT__IP)) 
                         & (IData)(vlTOPp->tms5220__DOT__inhibit))) {
                        vlTOPp->tms5220__DOT__pitch_zero = 1U;
                    }
                    vlTOPp->tms5220__DOT__subcycle = 1U;
                    vlTOPp->tms5220__DOT__PC = 0U;
                    if ((7U == (IData)(vlTOPp->tms5220__DOT__IP))) {
                        vlTOPp->tms5220__DOT__OLDE 
                            = (0U == (IData)(vlTOPp->tms5220__DOT__new_e_idx));
                        vlTOPp->tms5220__DOT__OLDP 
                            = (0U == (IData)(vlTOPp->tms5220__DOT__new_p_idx));
                        vlTOPp->tms5220__DOT__TALKD 
                            = vlTOPp->tms5220__DOT__TALK;
                        if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                                vlTOPp->tms5220__DOT__buffer_low = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_low = 0U;
                        }
                        if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                                vlTOPp->tms5220__DOT__buffer_empty = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                            if (vlTOPp->tms5220__DOT__DDIS) {
                                vlTOPp->tms5220__DOT__TALK = 0U;
                                vlTOPp->tms5220__DOT__SPEN = 0U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_empty = 0U;
                        }
                        if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                             & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                   | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                            vlTOPp->tms5220__DOT__DDIS = 0U;
                            vlTOPp->tms5220__DOT__prev_talk = 0U;
                        }
                        vlTOPp->tms5220__DOT__prev_talk 
                            = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD));
                        if (((~ (IData)(vlTOPp->tms5220__DOT__TALK)) 
                             & (IData)(vlTOPp->tms5220__DOT__SPEN))) {
                            vlTOPp->tms5220__DOT__TALK = 1U;
                        }
                    }
                    vlTOPp->tms5220__DOT__IP = (7U 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tms5220__DOT__IP)));
                } else if ((3U == (IData)(vlTOPp->tms5220__DOT__subcycle))) {
                    vlTOPp->tms5220__DOT__PC = (0xfU 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tms5220__DOT__PC)));
                    vlTOPp->tms5220__DOT__subcycle = 1U;
                }
                __Vdly__tms5220__DOT__state = 0U;
                vlTOPp->audio = (0xffffU & ((((IData)(vlTOPp->tms5220__DOT__clipped) 
                                              << 4U) 
                                             | VL_SHIFTRS_III(16,16,32, 
                                                              (0x7f0U 
                                                               & (IData)(vlTOPp->tms5220__DOT__clipped)), 3U)) 
                                            | VL_SHIFTRS_III(16,16,32, 
                                                             (0x400U 
                                                              & (IData)(vlTOPp->tms5220__DOT__clipped)), 0xaU)));
                vlTOPp->tms5220__DOT__pitch_count = 
                    (0x1ffU & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__pitch_count)));
                if ((VL_GTES_III(1,16,16, (IData)(vlTOPp->tms5220__DOT__pitch_count), (IData)(vlTOPp->tms5220__DOT__cur_p)) 
                     | (IData)(vlTOPp->tms5220__DOT__pitch_zero))) {
                    vlTOPp->tms5220__DOT__pitch_count = 0U;
                }
            }
        } else if ((2U & (IData)(vlTOPp->tms5220__DOT__state))) {
            if ((1U & (IData)(vlTOPp->tms5220__DOT__state))) {
                if ((0U == (IData)(vlTOPp->tms5220__DOT__mstep))) {
                    vlTOPp->tms5220__DOT__u[0xaU] = vlTOPp->tms5220__DOT__mm_r;
                } else if ((0xaU >= (IData)(vlTOPp->tms5220__DOT__mstep))) {
                    vlTOPp->tms5220__DOT____Vlvbound10 
                        = (0xffffffU & (((0xaU >= (0xfU 
                                                   & ((IData)(0xbU) 
                                                      - (IData)(vlTOPp->tms5220__DOT__mstep))))
                                          ? vlTOPp->tms5220__DOT__u
                                         [(0xfU & ((IData)(0xbU) 
                                                   - (IData)(vlTOPp->tms5220__DOT__mstep)))]
                                          : 0U) - vlTOPp->tms5220__DOT__mm_r));
                    if ((0xaU >= (0xfU & ((IData)(0xaU) 
                                          - (IData)(vlTOPp->tms5220__DOT__mstep))))) {
                        vlTOPp->tms5220__DOT__u[(0xfU 
                                                 & ((IData)(0xaU) 
                                                    - (IData)(vlTOPp->tms5220__DOT__mstep)))] 
                            = vlTOPp->tms5220__DOT____Vlvbound10;
                    }
                } else {
                    vlTOPp->tms5220__DOT____Vlvbound11 
                        = (0xffffffU & (((9U >= (0xfU 
                                                 & ((IData)(3U) 
                                                    - (IData)(vlTOPp->tms5220__DOT__mstep))))
                                          ? vlTOPp->tms5220__DOT__x
                                         [(0xfU & ((IData)(3U) 
                                                   - (IData)(vlTOPp->tms5220__DOT__mstep)))]
                                          : 0U) + vlTOPp->tms5220__DOT__mm_r));
                    if ((9U >= (0xfU & ((IData)(4U) 
                                        - (IData)(vlTOPp->tms5220__DOT__mstep))))) {
                        vlTOPp->tms5220__DOT__x[(0xfU 
                                                 & ((IData)(4U) 
                                                    - (IData)(vlTOPp->tms5220__DOT__mstep)))] 
                            = vlTOPp->tms5220__DOT____Vlvbound11;
                    }
                }
                if ((0xaU > (IData)(vlTOPp->tms5220__DOT__mstep))) {
                    if ((9U >= (0xfU & ((IData)(9U) 
                                        - (IData)(vlTOPp->tms5220__DOT__mstep))))) {
                        vlTOPp->tms5220__DOT__mm_a 
                            = (0x3ffU & vlTOPp->tms5220__DOT__cur_k
                               [(0xfU & ((IData)(9U) 
                                         - (IData)(vlTOPp->tms5220__DOT__mstep)))]);
                        vlTOPp->tms5220__DOT__mm_b 
                            = (0x7fffU & vlTOPp->tms5220__DOT__x
                               [(0xfU & ((IData)(9U) 
                                         - (IData)(vlTOPp->tms5220__DOT__mstep)))]);
                    } else {
                        vlTOPp->tms5220__DOT__mm_a = 0U;
                        vlTOPp->tms5220__DOT__mm_b = 0U;
                    }
                } else if ((0x13U > (IData)(vlTOPp->tms5220__DOT__mstep))) {
                    vlTOPp->tms5220__DOT__mm_a = ((9U 
                                                   >= 
                                                   (0xfU 
                                                    & ((IData)(2U) 
                                                       - (IData)(vlTOPp->tms5220__DOT__mstep))))
                                                   ? 
                                                  (0x3ffU 
                                                   & vlTOPp->tms5220__DOT__cur_k
                                                   [
                                                   (0xfU 
                                                    & ((IData)(2U) 
                                                       - (IData)(vlTOPp->tms5220__DOT__mstep)))])
                                                   : 0U);
                    vlTOPp->tms5220__DOT__mm_b = ((0xaU 
                                                   >= 
                                                   (0xfU 
                                                    & ((IData)(2U) 
                                                       - (IData)(vlTOPp->tms5220__DOT__mstep))))
                                                   ? 
                                                  (0x7fffU 
                                                   & vlTOPp->tms5220__DOT__u
                                                   [
                                                   (0xfU 
                                                    & ((IData)(2U) 
                                                       - (IData)(vlTOPp->tms5220__DOT__mstep)))])
                                                   : 0U);
                }
                if ((0x13U == (IData)(vlTOPp->tms5220__DOT__mstep))) {
                    vlTOPp->tms5220__DOT__x[0U] = vlTOPp->tms5220__DOT__u
                        [0U];
                    vlTOPp->tms5220__DOT__prev_e = vlTOPp->tms5220__DOT__cur_e;
                    __Vdly__tms5220__DOT__state = 4U;
                }
                vlTOPp->tms5220__DOT__mstep = (0x1fU 
                                               & ((IData)(1U) 
                                                  + (IData)(vlTOPp->tms5220__DOT__mstep)));
            } else {
                if (vlTOPp->tms5220__DOT__OLDP) {
                    vlTOPp->tms5220__DOT__exc = ((1U 
                                                  & (IData)(vlTOPp->tms5220__DOT__RNG))
                                                  ? 0xffc0U
                                                  : 0x40U);
                } else {
                    __Vfunc_tms5220__DOT__t5220_chirp__3__i 
                        = ((0x33U <= (IData)(vlTOPp->tms5220__DOT__pitch_count))
                            ? 0x33U : (0x3fU & (IData)(vlTOPp->tms5220__DOT__pitch_count)));
                    __Vfunc_tms5220__DOT__t5220_chirp__3__Vfuncout 
                        = ((0x20U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                            ? 0U : ((0x10U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                     ? ((8U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                         ? 0U : ((4U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 
                                                 ((2U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                   ? 0U
                                                   : 
                                                  ((1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                    ? 0U
                                                    : 0x1dU))
                                                  : 
                                                 ((2U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                   ? 
                                                  ((1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                    ? 0x1fU
                                                    : 0x25U)
                                                   : 
                                                  ((1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                    ? 0x1aU
                                                    : 0x37U))))
                                     : ((8U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                         ? ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                             ? ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                 ? 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x13U
                                                  : 0x3bU)
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x32U
                                                  : 0x1aU))
                                             : ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                 ? 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x44U
                                                  : 0x4cU)
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x26U
                                                  : 0x25U)))
                                         : ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                             ? ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                 ? 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x50U
                                                  : 0x71U)
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x6cU
                                                  : 0x4cU))
                                             : ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                 ? 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 0x28U
                                                  : 0xfU)
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5220_chirp__3__i))
                                                  ? 3U
                                                  : 0U))))));
                    vlTOPp->tms5220__DOT__chv = __Vfunc_tms5220__DOT__t5220_chirp__3__Vfuncout;
                    vlTOPp->tms5220__DOT__exc = (0xffffU 
                                                 & VL_EXTENDS_II(16,8, (IData)(vlTOPp->tms5220__DOT__chv)));
                }
                __Vfunc_tms5220__DOT__rng_step20__4__r 
                    = vlTOPp->tms5220__DOT__RNG;
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = __Vfunc_tms5220__DOT__rng_step20__4__r;
                vlTOPp->tms5220__DOT__mm_a = (0x3ffU 
                                              & (IData)(vlTOPp->tms5220__DOT__prev_e));
                vlTOPp->tms5220__DOT__mstep = 0U;
                __Vdly__tms5220__DOT__state = 3U;
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__t 
                    = ((0xfffeU & ((IData)(__Vfunc_tms5220__DOT__rng_step20__4__t) 
                                   << 1U)) | (1U & 
                                              VL_REDXOR_32(
                                                           (0x100dU 
                                                            & (IData)(__Vfunc_tms5220__DOT__rng_step20__4__t)))));
                __Vfunc_tms5220__DOT__rng_step20__4__Vfuncout 
                    = __Vfunc_tms5220__DOT__rng_step20__4__t;
                vlTOPp->tms5220__DOT__RNG = __Vfunc_tms5220__DOT__rng_step20__4__Vfuncout;
                vlTOPp->tms5220__DOT__mm_b = (0x7fc0U 
                                              & ((IData)(vlTOPp->tms5220__DOT__exc) 
                                                 << 6U));
            }
        } else if ((1U & (IData)(vlTOPp->tms5220__DOT__state))) {
            if (vlTOPp->tms5220__DOT__DDIS) {
                vlTOPp->tms5220__DOT__rb_bit = (1U 
                                                & (vlTOPp->tms5220__DOT__fifo
                                                   [vlTOPp->tms5220__DOT__fifo_head] 
                                                   >> (IData)(vlTOPp->tms5220__DOT__fifo_bits_taken)));
                if ((7U == (IData)(vlTOPp->tms5220__DOT__fifo_bits_taken))) {
                    vlTOPp->tms5220__DOT__fifo_count 
                        = (0xffU & ((IData)(vlTOPp->tms5220__DOT__fifo_count) 
                                    - (IData)(1U)));
                    vlTOPp->tms5220__DOT__fifo[vlTOPp->tms5220__DOT__fifo_head] = 0U;
                    vlTOPp->tms5220__DOT__fifo_bits_taken = 0U;
                    vlTOPp->tms5220__DOT__fifo_head 
                        = (0xfU & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__fifo_head)));
                    if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                            vlTOPp->tms5220__DOT__buffer_low = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_low = 0U;
                    }
                    if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                            vlTOPp->tms5220__DOT__buffer_empty = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                        if (vlTOPp->tms5220__DOT__DDIS) {
                            vlTOPp->tms5220__DOT__TALK = 0U;
                            vlTOPp->tms5220__DOT__SPEN = 0U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_empty = 0U;
                    }
                    if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                         & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                        vlTOPp->tms5220__DOT__DDIS = 0U;
                        vlTOPp->tms5220__DOT__prev_talk = 0U;
                    }
                    vlTOPp->tms5220__DOT__prev_talk 
                        = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD));
                } else {
                    vlTOPp->tms5220__DOT__fifo_bits_taken 
                        = (7U & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__fifo_bits_taken)));
                }
            } else {
                vlTOPp->tms5220__DOT__rb_bit = 1U;
            }
            vlTOPp->tms5220__DOT__pstep__DOT__v = (
                                                   (0x3eU 
                                                    & ((IData)(vlTOPp->tms5220__DOT__pval) 
                                                       << 1U)) 
                                                   | (IData)(vlTOPp->tms5220__DOT__rb_bit));
            if ((1U != (IData)(vlTOPp->tms5220__DOT__pbit))) {
                vlTOPp->tms5220__DOT__pbit = (7U & 
                                              ((IData)(vlTOPp->tms5220__DOT__pbit) 
                                               - (IData)(1U)));
                vlTOPp->tms5220__DOT__pval = vlTOPp->tms5220__DOT__pstep__DOT__v;
            } else if ((0U == (IData)(vlTOPp->tms5220__DOT__pf))) {
                vlTOPp->tms5220__DOT__new_e_idx = (0xfU 
                                                   & (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v));
                if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                        vlTOPp->tms5220__DOT__buffer_low = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_low = 0U;
                }
                if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                        vlTOPp->tms5220__DOT__buffer_empty = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                    if (vlTOPp->tms5220__DOT__DDIS) {
                        vlTOPp->tms5220__DOT__TALK = 0U;
                        vlTOPp->tms5220__DOT__SPEN = 0U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_empty = 0U;
                }
                if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                     & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                    vlTOPp->tms5220__DOT__irq_pin = 1U;
                    vlTOPp->tms5220__DOT__DDIS = 0U;
                    vlTOPp->tms5220__DOT__prev_talk = 0U;
                }
                vlTOPp->tms5220__DOT__prev_talk = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                                   | (IData)(vlTOPp->tms5220__DOT__TALKD));
                if (((IData)(vlTOPp->tms5220__DOT__DDIS) 
                     & (IData)(vlTOPp->tms5220__DOT__buffer_empty))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else if (((0U == (0xfU & (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v))) 
                            | (0xfU == (0xfU & (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v))))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else {
                    vlTOPp->tms5220__DOT__pbit = 1U;
                    __Vdly__tms5220__DOT__pf = 1U;
                    vlTOPp->tms5220__DOT__pval = 0U;
                }
            } else if ((1U == (IData)(vlTOPp->tms5220__DOT__pf))) {
                vlTOPp->tms5220__DOT__pbit = 6U;
                __Vdly__tms5220__DOT__rep_flag = (1U 
                                                  & (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v));
                __Vdly__tms5220__DOT__pf = 2U;
                vlTOPp->tms5220__DOT__pval = 0U;
            } else if ((2U == (IData)(vlTOPp->tms5220__DOT__pf))) {
                vlTOPp->tms5220__DOT__new_p_idx = vlTOPp->tms5220__DOT__pstep__DOT__v;
                if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                        vlTOPp->tms5220__DOT__buffer_low = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_low = 0U;
                }
                vlTOPp->tms5220__DOT__uv_zpar = (0U 
                                                 == (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v));
                if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                        vlTOPp->tms5220__DOT__buffer_empty = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                    if (vlTOPp->tms5220__DOT__DDIS) {
                        vlTOPp->tms5220__DOT__TALK = 0U;
                        vlTOPp->tms5220__DOT__SPEN = 0U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_empty = 0U;
                }
                if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                     & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                    vlTOPp->tms5220__DOT__irq_pin = 1U;
                    vlTOPp->tms5220__DOT__DDIS = 0U;
                    vlTOPp->tms5220__DOT__prev_talk = 0U;
                }
                vlTOPp->tms5220__DOT__prev_talk = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                                   | (IData)(vlTOPp->tms5220__DOT__TALKD));
                if (((IData)(vlTOPp->tms5220__DOT__DDIS) 
                     & (IData)(vlTOPp->tms5220__DOT__buffer_empty))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else if (vlTOPp->tms5220__DOT__rep_flag) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else {
                    vlTOPp->tms5220__DOT__pbit = 5U;
                    __Vdly__tms5220__DOT__pf = 3U;
                    vlTOPp->tms5220__DOT__pval = 0U;
                }
            } else {
                vlTOPp->tms5220__DOT____Vlvbound9 = 
                    (0x1fU & (IData)(vlTOPp->tms5220__DOT__pstep__DOT__v));
                if ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__pf) 
                                    - (IData)(3U))))) {
                    vlTOPp->tms5220__DOT__new_k_idx[(0xfU 
                                                     & ((IData)(vlTOPp->tms5220__DOT__pf) 
                                                        - (IData)(3U)))] 
                        = vlTOPp->tms5220__DOT____Vlvbound9;
                }
                if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                        vlTOPp->tms5220__DOT__buffer_low = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_low = 0U;
                }
                if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                        vlTOPp->tms5220__DOT__buffer_empty = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                    if (vlTOPp->tms5220__DOT__DDIS) {
                        vlTOPp->tms5220__DOT__TALK = 0U;
                        vlTOPp->tms5220__DOT__SPEN = 0U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_empty = 0U;
                }
                if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                     & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                    vlTOPp->tms5220__DOT__irq_pin = 1U;
                    vlTOPp->tms5220__DOT__DDIS = 0U;
                    vlTOPp->tms5220__DOT__prev_talk = 0U;
                }
                vlTOPp->tms5220__DOT__prev_talk = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                                   | (IData)(vlTOPp->tms5220__DOT__TALKD));
                if (((IData)(vlTOPp->tms5220__DOT__DDIS) 
                     & (IData)(vlTOPp->tms5220__DOT__buffer_empty))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else if (((6U == (IData)(vlTOPp->tms5220__DOT__pf)) 
                            & (0U == (IData)(vlTOPp->tms5220__DOT__new_p_idx)))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else if ((0xcU == (IData)(vlTOPp->tms5220__DOT__pf))) {
                    __Vdly__tms5220__DOT__state = 0xaU;
                } else {
                    __Vdly__tms5220__DOT__pf = (0xfU 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tms5220__DOT__pf)));
                    __Vfunc_tms5220__DOT__field_bits__10__f 
                        = (0xfU & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__pf)));
                    __Vfunc_tms5220__DOT__field_bits__10__Vfuncout 
                        = ((8U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                            ? ((4U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                ? 3U : ((2U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                         ? 3U : 4U))
                            : ((4U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                ? ((2U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                    ? 4U : ((1U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                             ? 4U : 5U))
                                : ((2U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                    ? ((1U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                        ? 5U : 6U) : 
                                   ((1U & (IData)(__Vfunc_tms5220__DOT__field_bits__10__f))
                                     ? 1U : 4U))));
                    vlTOPp->tms5220__DOT__pval = 0U;
                    vlTOPp->tms5220__DOT__pbit = __Vfunc_tms5220__DOT__field_bits__10__Vfuncout;
                }
            }
        } else if (((IData)(vlTOPp->tms5220__DOT__rd_pend) 
                    & (~ (IData)(vlTOPp->rd)))) {
            if (vlTOPp->tms5220__DOT__RDB_flag) {
                vlTOPp->tms5220__DOT__RDB_flag = 0U;
            } else {
                vlTOPp->tms5220__DOT__irq_pin = 0U;
            }
            __Vdly__tms5220__DOT__rd_pend = 0U;
        } else if (((IData)(vlTOPp->tms5220__DOT__wr_pend) 
                    & (~ (IData)(vlTOPp->wr)))) {
            __Vtask_tms5220__DOT__data_write__11__d 
                = vlTOPp->tms5220__DOT__wr_data;
            __Vtask_tms5220__DOT__data_write__11__old_bl 
                = vlTOPp->tms5220__DOT__buffer_low;
            __Vdly__tms5220__DOT__wr_pend = 0U;
            if (vlTOPp->tms5220__DOT__DDIS) {
                if ((0x10U > (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    vlTOPp->tms5220__DOT__fifo[vlTOPp->tms5220__DOT__fifo_tail] 
                        = __Vtask_tms5220__DOT__data_write__11__d;
                    vlTOPp->tms5220__DOT__fifo_count 
                        = (0xffU & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__fifo_count)));
                    vlTOPp->tms5220__DOT__fifo_tail 
                        = (0xfU & ((IData)(1U) + (IData)(vlTOPp->tms5220__DOT__fifo_tail)));
                    if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                            vlTOPp->tms5220__DOT__buffer_low = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_low = 0U;
                    }
                    if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                            vlTOPp->tms5220__DOT__buffer_empty = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                        if (vlTOPp->tms5220__DOT__DDIS) {
                            vlTOPp->tms5220__DOT__TALK = 0U;
                            vlTOPp->tms5220__DOT__SPEN = 0U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_empty = 0U;
                    }
                    if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                         & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                        vlTOPp->tms5220__DOT__DDIS = 0U;
                        vlTOPp->tms5220__DOT__prev_talk = 0U;
                    }
                    vlTOPp->tms5220__DOT__prev_talk 
                        = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD));
                    if ((((~ (IData)(vlTOPp->tms5220__DOT__SPEN)) 
                          & (IData)(__Vtask_tms5220__DOT__data_write__11__old_bl)) 
                         & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                        vlTOPp->tms5220__DOT__zpar = 1U;
                        vlTOPp->tms5220__DOT__uv_zpar = 1U;
                        vlTOPp->tms5220__DOT__OLDE = 1U;
                        vlTOPp->tms5220__DOT__OLDP = 1U;
                        vlTOPp->tms5220__DOT__SPEN = 1U;
                        vlTOPp->tms5220__DOT__TALK = 1U;
                        vlTOPp->tms5220__DOT__new_e_idx = 0U;
                        vlTOPp->tms5220__DOT__new_p_idx = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[0U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[1U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[2U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[3U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[4U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[5U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[6U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[7U] = 7U;
                        vlTOPp->tms5220__DOT__new_k_idx[8U] = 7U;
                        vlTOPp->tms5220__DOT__new_k_idx[9U] = 7U;
                    }
                }
                vlTOPp->tms5220__DOT__data_latched = 0U;
            } else {
                if ((0x40U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                    if ((0x20U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                        if ((0x10U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                            vlTOPp->tms5220__DOT__fifo[0U] = 0U;
                            vlTOPp->tms5220__DOT__fifo_head = 0U;
                            vlTOPp->tms5220__DOT__fifo_tail = 0U;
                            vlTOPp->tms5220__DOT__fifo_count = 0U;
                            vlTOPp->tms5220__DOT__fifo_bits_taken = 0U;
                            vlTOPp->tms5220__DOT__SPEN = 0U;
                            vlTOPp->tms5220__DOT__DDIS = 0U;
                            vlTOPp->tms5220__DOT__TALK = 0U;
                            vlTOPp->tms5220__DOT__TALKD = 0U;
                            vlTOPp->tms5220__DOT__prev_talk = 0U;
                            vlTOPp->tms5220__DOT__irq_pin = 0U;
                            vlTOPp->tms5220__DOT__buffer_empty = 1U;
                            vlTOPp->tms5220__DOT__buffer_low = 1U;
                            vlTOPp->tms5220__DOT__data_latched = 0U;
                            vlTOPp->tms5220__DOT__RDB_flag = 0U;
                            vlTOPp->tms5220__DOT__new_e_idx = 0U;
                            vlTOPp->tms5220__DOT__cur_e = 0U;
                            vlTOPp->tms5220__DOT__prev_e = 0U;
                            vlTOPp->tms5220__DOT__new_p_idx = 0U;
                            vlTOPp->tms5220__DOT__cur_p = 0U;
                            vlTOPp->tms5220__DOT__zpar = 0U;
                            vlTOPp->tms5220__DOT__uv_zpar = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[0U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[0U] = 0U;
                            vlTOPp->tms5220__DOT__inhibit = 1U;
                            vlTOPp->tms5220__DOT__subcycle = 0U;
                            vlTOPp->tms5220__DOT__pitch_count = 0U;
                            vlTOPp->tms5220__DOT__PC = 0U;
                            vlTOPp->tms5220__DOT__OLDE = 1U;
                            vlTOPp->tms5220__DOT__OLDP = 1U;
                            vlTOPp->tms5220__DOT__IP = 0U;
                            vlTOPp->tms5220__DOT__RNG = 0x1fffU;
                            vlTOPp->tms5220__DOT__u[0U] = 0U;
                            vlTOPp->tms5220__DOT__x[0U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[1U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[1U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[1U] = 0U;
                            vlTOPp->tms5220__DOT__u[1U] = 0U;
                            vlTOPp->tms5220__DOT__x[1U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[2U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[2U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[2U] = 0U;
                            vlTOPp->tms5220__DOT__u[2U] = 0U;
                            vlTOPp->tms5220__DOT__x[2U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[3U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[3U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[3U] = 0U;
                            vlTOPp->tms5220__DOT__u[3U] = 0U;
                            vlTOPp->tms5220__DOT__x[3U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[4U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[4U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[4U] = 0U;
                            vlTOPp->tms5220__DOT__u[4U] = 0U;
                            vlTOPp->tms5220__DOT__x[4U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[5U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[5U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[5U] = 0U;
                            vlTOPp->tms5220__DOT__u[5U] = 0U;
                            vlTOPp->tms5220__DOT__x[5U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[6U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[6U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[6U] = 0U;
                            vlTOPp->tms5220__DOT__u[6U] = 0U;
                            vlTOPp->tms5220__DOT__x[6U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[7U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[7U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[7U] = 0U;
                            vlTOPp->tms5220__DOT__u[7U] = 0U;
                            vlTOPp->tms5220__DOT__x[7U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[8U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[8U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[8U] = 0U;
                            vlTOPp->tms5220__DOT__u[8U] = 0U;
                            vlTOPp->tms5220__DOT__x[8U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[9U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[9U] = 0U;
                            vlTOPp->tms5220__DOT__cur_k[9U] = 0U;
                            vlTOPp->tms5220__DOT__u[9U] = 0U;
                            vlTOPp->tms5220__DOT__x[9U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xaU] = 0U;
                            vlTOPp->tms5220__DOT__u[0xaU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xbU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xcU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xdU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xeU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xfU] = 0U;
                        } else {
                            vlTOPp->tms5220__DOT__fifo[0U] = 0U;
                            vlTOPp->tms5220__DOT__fifo_head = 0U;
                            vlTOPp->tms5220__DOT__fifo_tail = 0U;
                            vlTOPp->tms5220__DOT__fifo_count = 0U;
                            vlTOPp->tms5220__DOT__fifo_bits_taken = 0U;
                            vlTOPp->tms5220__DOT__DDIS = 1U;
                            vlTOPp->tms5220__DOT__zpar = 1U;
                            vlTOPp->tms5220__DOT__uv_zpar = 1U;
                            vlTOPp->tms5220__DOT__OLDE = 1U;
                            vlTOPp->tms5220__DOT__OLDP = 1U;
                            vlTOPp->tms5220__DOT__new_e_idx = 0U;
                            vlTOPp->tms5220__DOT__new_p_idx = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[0U] = 0U;
                            vlTOPp->tms5220__DOT__RDB_flag = 0U;
                            vlTOPp->tms5220__DOT__fifo[1U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[1U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[2U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[2U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[3U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[3U] = 0U;
                            vlTOPp->tms5220__DOT__fifo[4U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[4U] = 0xfU;
                            vlTOPp->tms5220__DOT__fifo[5U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[5U] = 0xfU;
                            vlTOPp->tms5220__DOT__fifo[6U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[6U] = 0xfU;
                            vlTOPp->tms5220__DOT__fifo[7U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[7U] = 7U;
                            vlTOPp->tms5220__DOT__fifo[8U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[8U] = 7U;
                            vlTOPp->tms5220__DOT__fifo[9U] = 0U;
                            vlTOPp->tms5220__DOT__new_k_idx[9U] = 7U;
                            vlTOPp->tms5220__DOT__fifo[0xaU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xbU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xcU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xdU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xeU] = 0U;
                            vlTOPp->tms5220__DOT__fifo[0xfU] = 0U;
                        }
                    } else if ((0x10U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                        vlTOPp->tms5220__DOT__SPEN = 1U;
                        vlTOPp->tms5220__DOT__TALK = 1U;
                        vlTOPp->tms5220__DOT__DDIS = 0U;
                        vlTOPp->tms5220__DOT__zpar = 1U;
                        vlTOPp->tms5220__DOT__uv_zpar = 1U;
                        vlTOPp->tms5220__DOT__OLDE = 1U;
                        vlTOPp->tms5220__DOT__OLDP = 1U;
                        vlTOPp->tms5220__DOT__new_e_idx = 0U;
                        vlTOPp->tms5220__DOT__new_p_idx = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[0U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[1U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[2U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[3U] = 0U;
                        vlTOPp->tms5220__DOT__new_k_idx[4U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[5U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[6U] = 0xfU;
                        vlTOPp->tms5220__DOT__new_k_idx[7U] = 7U;
                        vlTOPp->tms5220__DOT__new_k_idx[8U] = 7U;
                        vlTOPp->tms5220__DOT__new_k_idx[9U] = 7U;
                    }
                } else if ((0x20U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                    if ((0x10U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                        if ((1U & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                      | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                            vlTOPp->tms5220__DOT__RDB_flag = 0U;
                        }
                    }
                } else if ((0x10U & (IData)(__Vtask_tms5220__DOT__data_write__11__d))) {
                    if ((1U & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                  | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                        vlTOPp->tms5220__DOT__read_byte_register = 0xffU;
                        vlTOPp->tms5220__DOT__RDB_flag = 1U;
                    }
                }
                if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                        vlTOPp->tms5220__DOT__buffer_low = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_low = 0U;
                }
                if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                    if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                        vlTOPp->tms5220__DOT__buffer_empty = 1U;
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                    }
                    if (vlTOPp->tms5220__DOT__DDIS) {
                        vlTOPp->tms5220__DOT__TALK = 0U;
                        vlTOPp->tms5220__DOT__SPEN = 0U;
                    }
                } else {
                    vlTOPp->tms5220__DOT__buffer_empty = 0U;
                }
                if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                     & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                    vlTOPp->tms5220__DOT__irq_pin = 1U;
                    vlTOPp->tms5220__DOT__DDIS = 0U;
                    vlTOPp->tms5220__DOT__prev_talk = 0U;
                }
                vlTOPp->tms5220__DOT__prev_talk = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                                   | (IData)(vlTOPp->tms5220__DOT__TALKD));
            }
            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__data_latched)))) {
                vlTOPp->tms5220__DOT__io_ready = 1U;
            }
        } else if (((IData)(vlTOPp->tms5220__DOT__smp_pend) 
                    & (~ (IData)(vlTOPp->ce_sample)))) {
            __Vdly__tms5220__DOT__smp_pend = 0U;
            if (vlTOPp->tms5220__DOT__TALKD) {
                if ((((0U == (IData)(vlTOPp->tms5220__DOT__IP)) 
                      & (0xcU == (IData)(vlTOPp->tms5220__DOT__PC))) 
                     & (1U == (IData)(vlTOPp->tms5220__DOT__subcycle)))) {
                    vlTOPp->tms5220__DOT__IP = 0U;
                    vlTOPp->tms5220__DOT__uv_zpar = 0U;
                    vlTOPp->tms5220__DOT__zpar = 0U;
                    if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                            vlTOPp->tms5220__DOT__buffer_low = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_low = 0U;
                    }
                    if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                        if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                            vlTOPp->tms5220__DOT__buffer_empty = 1U;
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                        }
                        if (vlTOPp->tms5220__DOT__DDIS) {
                            vlTOPp->tms5220__DOT__TALK = 0U;
                            vlTOPp->tms5220__DOT__SPEN = 0U;
                        }
                    } else {
                        vlTOPp->tms5220__DOT__buffer_empty = 0U;
                    }
                    if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                         & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                        vlTOPp->tms5220__DOT__irq_pin = 1U;
                        vlTOPp->tms5220__DOT__DDIS = 0U;
                        vlTOPp->tms5220__DOT__prev_talk = 0U;
                    }
                    vlTOPp->tms5220__DOT__prev_talk 
                        = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                           | (IData)(vlTOPp->tms5220__DOT__TALKD));
                    if (((IData)(vlTOPp->tms5220__DOT__DDIS) 
                         & (IData)(vlTOPp->tms5220__DOT__buffer_empty))) {
                        __Vdly__tms5220__DOT__state = 0xaU;
                    } else {
                        vlTOPp->tms5220__DOT__pbit = 4U;
                        __Vdly__tms5220__DOT__pf = 0U;
                        vlTOPp->tms5220__DOT__pval = 0U;
                        __Vdly__tms5220__DOT__state = 1U;
                    }
                } else {
                    if ((2U == (IData)(vlTOPp->tms5220__DOT__subcycle))) {
                        if ((8U & (IData)(vlTOPp->tms5220__DOT__PC))) {
                            if ((1U & (~ ((IData)(vlTOPp->tms5220__DOT__PC) 
                                          >> 2U)))) {
                                __Vfunc_tms5220__DOT__t5200_k__19__i 
                                    = ((9U >= (0xfU 
                                               & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                  - (IData)(2U))))
                                        ? vlTOPp->tms5220__DOT__new_k_idx
                                       [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                 - (IData)(2U)))]
                                        : 0U);
                                __Vfunc_tms5220__DOT__t5200_k__19__k 
                                    = (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                               - (IData)(2U)));
                                __Vfunc_tms5220__DOT__t5200_k__19__Vfuncout 
                                    = ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                        ? ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                            ? 0U : 
                                           ((2U & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                             ? 0U : 
                                            ((1U & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                              ? ((0x10U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                  ? 0U
                                                  : 
                                                 ((8U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                   ? 0U
                                                   : 
                                                  ((4U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                    ? 
                                                   ((2U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0xe3U
                                                      : 0xadU)
                                                     : 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x73U
                                                      : 0x35U))
                                                    : 
                                                   ((2U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x3f6U
                                                      : 0x3b7U)
                                                     : 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x37bU
                                                      : 0x342U)))))
                                              : ((0x10U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                  ? 0U
                                                  : 
                                                 ((8U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                   ? 0U
                                                   : 
                                                  ((4U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                    ? 
                                                   ((2U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x105U
                                                      : 0xc6U)
                                                     : 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x7eU
                                                      : 0x30U))
                                                    : 
                                                   ((2U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x3e0U
                                                      : 0x392U)
                                                     : 
                                                    ((1U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0x349U
                                                      : 0x307U))))))))
                                        : ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                            ? ((2U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                ? (
                                                   (1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                    ? 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 0U
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x183U
                                                         : 0x150U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x10dU
                                                         : 0xbbU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x5cU
                                                         : 0x3f6U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x390U
                                                         : 0x333U)))))
                                                    : 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x14cU
                                                         : 0x130U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x112U
                                                         : 0xf0U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xccU
                                                         : 0xa5U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x7cU
                                                         : 0x51U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x24U
                                                         : 0x3f8U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3cbU
                                                         : 0x39fU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x374U
                                                         : 0x34cU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x326U
                                                         : 0x302U))))))
                                                : (
                                                   (1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                    ? 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x179U
                                                         : 0x163U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x14aU
                                                         : 0x12dU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x10eU
                                                         : 0xebU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xc6U
                                                         : 0x9eU)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x73U
                                                         : 0x47U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x1aU
                                                         : 0x3ecU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3bfU
                                                         : 0x393U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x368U
                                                         : 0x33fU)))))
                                                    : 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x158U
                                                         : 0x139U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x116U
                                                         : 0xefU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xc4U
                                                         : 0x96U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x65U
                                                         : 0x31U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3fdU
                                                         : 0x3c8U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x395U
                                                         : 0x364U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x336U
                                                         : 0x30bU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2e5U
                                                         : 0x2c2U)))))))
                                            : ((2U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                ? (
                                                   (1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                    ? 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x173U
                                                         : 0x158U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x139U
                                                         : 0x116U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xeeU
                                                         : 0xc2U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x93U
                                                         : 0x61U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2cU
                                                         : 0x3f7U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3c2U
                                                         : 0x38eU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x35dU
                                                         : 0x32fU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x304U
                                                         : 0x2deU)))))
                                                    : 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 0U
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x155U
                                                         : 0x12eU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x101U
                                                         : 0xceU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x95U
                                                         : 0x59U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x19U
                                                         : 0x3d9U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x39aU
                                                         : 0x35eU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x326U
                                                         : 0x2f4U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2c9U
                                                         : 0x2a3U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x283U
                                                         : 0x269U))))))
                                                : (
                                                   (1U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__k))
                                                    ? 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x1faU
                                                         : 0x1c0U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x1b6U
                                                         : 0x1abU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x19eU
                                                         : 0x190U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x180U
                                                         : 0x16eU)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x15aU
                                                         : 0x144U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x12bU
                                                         : 0x110U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xf3U
                                                         : 0xd4U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xb2U
                                                         : 0x8fU))))
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x6aU
                                                         : 0x44U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x1dU
                                                         : 0x3f6U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3cfU
                                                         : 0x3a9U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x384U
                                                         : 0x35fU)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x33dU
                                                         : 0x31dU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2feU
                                                         : 0x2e2U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2c8U
                                                         : 0x2b1U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x29bU
                                                         : 0x288U)))))
                                                    : 
                                                   ((0x10U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                     ? 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x1b5U
                                                         : 0x1a4U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x18fU
                                                         : 0x176U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x159U
                                                         : 0x137U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x110U
                                                         : 0xe4U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0xb3U
                                                         : 0x7eU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x46U
                                                         : 0xdU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x3d3U
                                                         : 0x39aU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x364U
                                                         : 0x331U))))
                                                     : 
                                                    ((8U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                      ? 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x303U
                                                         : 0x2d9U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x2b5U
                                                         : 0x296U))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x27bU
                                                         : 0x264U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x251U
                                                         : 0x242U)))
                                                      : 
                                                     ((4U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                       ? 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x235U
                                                         : 0x22bU)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x222U
                                                         : 0x21bU))
                                                       : 
                                                      ((2U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                        ? 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x216U
                                                         : 0x211U)
                                                        : 
                                                       ((1U 
                                                         & (IData)(__Vfunc_tms5220__DOT__t5200_k__19__i))
                                                         ? 0x20eU
                                                         : 0x20bU)))))))));
                                vlTOPp->tms5220__DOT__ktgt 
                                    = __Vfunc_tms5220__DOT__t5200_k__19__Vfuncout;
                                vlTOPp->tms5220__DOT__ktgt16 
                                    = (0xffffU & VL_EXTENDS_II(16,10, (IData)(vlTOPp->tms5220__DOT__ktgt)));
                                __Vfunc_tms5220__DOT__interp__20__zero 
                                    = ((6U > (IData)(vlTOPp->tms5220__DOT__PC))
                                        ? (IData)(vlTOPp->tms5220__DOT__zpar)
                                        : (IData)(vlTOPp->tms5220__DOT__uv_zpar));
                                __Vfunc_tms5220__DOT__t5220_interp__21__ip 
                                    = vlTOPp->tms5220__DOT__IP;
                                __Vfunc_tms5220__DOT__t5220_interp__21__Vfuncout 
                                    = ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__21__ip))
                                        ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__21__ip))
                                            ? 1U : 2U)
                                        : ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__21__ip))
                                            ? 3U : 
                                           ((1U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__21__ip))
                                             ? 3U : 0U)));
                                __Vfunc_tms5220__DOT__interp__20__sh 
                                    = __Vfunc_tms5220__DOT__t5220_interp__21__Vfuncout;
                                __Vfunc_tms5220__DOT__interp__20__inh 
                                    = ((IData)(vlTOPp->tms5220__DOT__inhibit) 
                                       & (0U != (IData)(vlTOPp->tms5220__DOT__IP)));
                                __Vfunc_tms5220__DOT__interp__20__tgt 
                                    = vlTOPp->tms5220__DOT__ktgt16;
                                __Vfunc_tms5220__DOT__interp__20__cur 
                                    = ((9U >= (0xfU 
                                               & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                  - (IData)(2U))))
                                        ? vlTOPp->tms5220__DOT__cur_k
                                       [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                 - (IData)(2U)))]
                                        : 0U);
                                __Vfunc_tms5220__DOT__interp__20__d 
                                    = ((IData)(__Vfunc_tms5220__DOT__interp__20__inh)
                                        ? 0U : (0x1ffffU 
                                                & (((0x10000U 
                                                     & ((IData)(__Vfunc_tms5220__DOT__interp__20__tgt) 
                                                        << 1U)) 
                                                    | (IData)(__Vfunc_tms5220__DOT__interp__20__tgt)) 
                                                   - 
                                                   ((0x10000U 
                                                     & ((IData)(__Vfunc_tms5220__DOT__interp__20__cur) 
                                                        << 1U)) 
                                                    | (IData)(__Vfunc_tms5220__DOT__interp__20__cur)))));
                                __Vfunc_tms5220__DOT__interp__20__Vfuncout 
                                    = ((IData)(__Vfunc_tms5220__DOT__interp__20__zero)
                                        ? 0U : (0xffffU 
                                                & (VL_EXTENDS_II(17,16, (IData)(__Vfunc_tms5220__DOT__interp__20__cur)) 
                                                   + 
                                                   VL_SHIFTRS_III(17,17,3, __Vfunc_tms5220__DOT__interp__20__d, (IData)(__Vfunc_tms5220__DOT__interp__20__sh)))));
                                vlTOPp->tms5220__DOT____Vlvbound8 
                                    = __Vfunc_tms5220__DOT__interp__20__Vfuncout;
                                if ((9U >= (0xfU & 
                                            ((IData)(vlTOPp->tms5220__DOT__PC) 
                                             - (IData)(2U))))) {
                                    vlTOPp->tms5220__DOT__cur_k[(0xfU 
                                                                 & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                                    - (IData)(2U)))] 
                                        = vlTOPp->tms5220__DOT____Vlvbound8;
                                }
                            }
                        } else if ((4U & (IData)(vlTOPp->tms5220__DOT__PC))) {
                            __Vfunc_tms5220__DOT__t5200_k__22__i 
                                = ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                   - (IData)(2U))))
                                    ? vlTOPp->tms5220__DOT__new_k_idx
                                   [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                             - (IData)(2U)))]
                                    : 0U);
                            __Vfunc_tms5220__DOT__t5200_k__22__k 
                                = (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                           - (IData)(2U)));
                            __Vfunc_tms5220__DOT__t5200_k__22__Vfuncout 
                                = ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                    ? ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                        ? 0U : ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                 ? 0U
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                  ? 
                                                 ((0x10U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                   ? 0U
                                                   : 
                                                  ((8U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0xe3U
                                                       : 0xadU)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x73U
                                                       : 0x35U))
                                                     : 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x3f6U
                                                       : 0x3b7U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x37bU
                                                       : 0x342U)))))
                                                  : 
                                                 ((0x10U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                   ? 0U
                                                   : 
                                                  ((8U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x105U
                                                       : 0xc6U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x7eU
                                                       : 0x30U))
                                                     : 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x3e0U
                                                       : 0x392U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 0x349U
                                                       : 0x307U))))))))
                                    : ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                        ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 0U
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x183U
                                                        : 0x150U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x10dU
                                                        : 0xbbU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x5cU
                                                        : 0x3f6U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x390U
                                                        : 0x333U)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x14cU
                                                        : 0x130U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x112U
                                                        : 0xf0U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xccU
                                                        : 0xa5U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x7cU
                                                        : 0x51U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x24U
                                                        : 0x3f8U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3cbU
                                                        : 0x39fU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x374U
                                                        : 0x34cU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x326U
                                                        : 0x302U))))))
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x179U
                                                        : 0x163U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x14aU
                                                        : 0x12dU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x10eU
                                                        : 0xebU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xc6U
                                                        : 0x9eU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x73U
                                                        : 0x47U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x1aU
                                                        : 0x3ecU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3bfU
                                                        : 0x393U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x368U
                                                        : 0x33fU)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x158U
                                                        : 0x139U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x116U
                                                        : 0xefU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xc4U
                                                        : 0x96U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x65U
                                                        : 0x31U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3fdU
                                                        : 0x3c8U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x395U
                                                        : 0x364U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x336U
                                                        : 0x30bU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2e5U
                                                        : 0x2c2U)))))))
                                        : ((2U & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x173U
                                                        : 0x158U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x139U
                                                        : 0x116U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xeeU
                                                        : 0xc2U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x93U
                                                        : 0x61U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2cU
                                                        : 0x3f7U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3c2U
                                                        : 0x38eU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x35dU
                                                        : 0x32fU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x304U
                                                        : 0x2deU)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x155U
                                                        : 0x12eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x101U
                                                        : 0xceU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x95U
                                                        : 0x59U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x19U
                                                        : 0x3d9U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x39aU
                                                        : 0x35eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x326U
                                                        : 0x2f4U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2c9U
                                                        : 0x2a3U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x283U
                                                        : 0x269U))))))
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x1faU
                                                        : 0x1c0U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x1b6U
                                                        : 0x1abU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x19eU
                                                        : 0x190U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x180U
                                                        : 0x16eU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x15aU
                                                        : 0x144U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x12bU
                                                        : 0x110U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xf3U
                                                        : 0xd4U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xb2U
                                                        : 0x8fU))))
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x6aU
                                                        : 0x44U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x1dU
                                                        : 0x3f6U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3cfU
                                                        : 0x3a9U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x384U
                                                        : 0x35fU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x33dU
                                                        : 0x31dU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2feU
                                                        : 0x2e2U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2c8U
                                                        : 0x2b1U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x29bU
                                                        : 0x288U)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                    ? 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x1b5U
                                                        : 0x1a4U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x18fU
                                                        : 0x176U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x159U
                                                        : 0x137U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x110U
                                                        : 0xe4U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0xb3U
                                                        : 0x7eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x46U
                                                        : 0xdU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x3d3U
                                                        : 0x39aU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x364U
                                                        : 0x331U))))
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x303U
                                                        : 0x2d9U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x2b5U
                                                        : 0x296U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x27bU
                                                        : 0x264U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x251U
                                                        : 0x242U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x235U
                                                        : 0x22bU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x222U
                                                        : 0x21bU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x216U
                                                        : 0x211U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__22__i))
                                                        ? 0x20eU
                                                        : 0x20bU)))))))));
                            vlTOPp->tms5220__DOT__ktgt 
                                = __Vfunc_tms5220__DOT__t5200_k__22__Vfuncout;
                            vlTOPp->tms5220__DOT__ktgt16 
                                = (0xffffU & VL_EXTENDS_II(16,10, (IData)(vlTOPp->tms5220__DOT__ktgt)));
                            __Vfunc_tms5220__DOT__interp__23__zero 
                                = ((6U > (IData)(vlTOPp->tms5220__DOT__PC))
                                    ? (IData)(vlTOPp->tms5220__DOT__zpar)
                                    : (IData)(vlTOPp->tms5220__DOT__uv_zpar));
                            __Vfunc_tms5220__DOT__t5220_interp__24__ip 
                                = vlTOPp->tms5220__DOT__IP;
                            __Vfunc_tms5220__DOT__t5220_interp__24__Vfuncout 
                                = ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__24__ip))
                                    ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__24__ip))
                                        ? 1U : 2U) : 
                                   ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__24__ip))
                                     ? 3U : ((1U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__24__ip))
                                              ? 3U : 0U)));
                            __Vfunc_tms5220__DOT__interp__23__sh 
                                = __Vfunc_tms5220__DOT__t5220_interp__24__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__23__inh 
                                = ((IData)(vlTOPp->tms5220__DOT__inhibit) 
                                   & (0U != (IData)(vlTOPp->tms5220__DOT__IP)));
                            __Vfunc_tms5220__DOT__interp__23__tgt 
                                = vlTOPp->tms5220__DOT__ktgt16;
                            __Vfunc_tms5220__DOT__interp__23__cur 
                                = ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                   - (IData)(2U))))
                                    ? vlTOPp->tms5220__DOT__cur_k
                                   [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                             - (IData)(2U)))]
                                    : 0U);
                            __Vfunc_tms5220__DOT__interp__23__d 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__23__inh)
                                    ? 0U : (0x1ffffU 
                                            & (((0x10000U 
                                                 & ((IData)(__Vfunc_tms5220__DOT__interp__23__tgt) 
                                                    << 1U)) 
                                                | (IData)(__Vfunc_tms5220__DOT__interp__23__tgt)) 
                                               - ((0x10000U 
                                                   & ((IData)(__Vfunc_tms5220__DOT__interp__23__cur) 
                                                      << 1U)) 
                                                  | (IData)(__Vfunc_tms5220__DOT__interp__23__cur)))));
                            __Vfunc_tms5220__DOT__interp__23__Vfuncout 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__23__zero)
                                    ? 0U : (0xffffU 
                                            & (VL_EXTENDS_II(17,16, (IData)(__Vfunc_tms5220__DOT__interp__23__cur)) 
                                               + VL_SHIFTRS_III(17,17,3, __Vfunc_tms5220__DOT__interp__23__d, (IData)(__Vfunc_tms5220__DOT__interp__23__sh)))));
                            vlTOPp->tms5220__DOT____Vlvbound8 
                                = __Vfunc_tms5220__DOT__interp__23__Vfuncout;
                            if ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                - (IData)(2U))))) {
                                vlTOPp->tms5220__DOT__cur_k[(0xfU 
                                                             & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                                - (IData)(2U)))] 
                                    = vlTOPp->tms5220__DOT____Vlvbound8;
                            }
                        } else if ((2U & (IData)(vlTOPp->tms5220__DOT__PC))) {
                            __Vfunc_tms5220__DOT__t5200_k__25__i 
                                = ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                   - (IData)(2U))))
                                    ? vlTOPp->tms5220__DOT__new_k_idx
                                   [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                             - (IData)(2U)))]
                                    : 0U);
                            __Vfunc_tms5220__DOT__t5200_k__25__k 
                                = (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                           - (IData)(2U)));
                            __Vfunc_tms5220__DOT__t5200_k__25__Vfuncout 
                                = ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                    ? ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                        ? 0U : ((2U 
                                                 & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                 ? 0U
                                                 : 
                                                ((1U 
                                                  & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                  ? 
                                                 ((0x10U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                   ? 0U
                                                   : 
                                                  ((8U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0xe3U
                                                       : 0xadU)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x73U
                                                       : 0x35U))
                                                     : 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x3f6U
                                                       : 0x3b7U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x37bU
                                                       : 0x342U)))))
                                                  : 
                                                 ((0x10U 
                                                   & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                   ? 0U
                                                   : 
                                                  ((8U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((4U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x105U
                                                       : 0xc6U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x7eU
                                                       : 0x30U))
                                                     : 
                                                    ((2U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x3e0U
                                                       : 0x392U)
                                                      : 
                                                     ((1U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 0x349U
                                                       : 0x307U))))))))
                                    : ((4U & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                        ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 0U
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x183U
                                                        : 0x150U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x10dU
                                                        : 0xbbU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x5cU
                                                        : 0x3f6U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x390U
                                                        : 0x333U)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x14cU
                                                        : 0x130U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x112U
                                                        : 0xf0U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xccU
                                                        : 0xa5U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x7cU
                                                        : 0x51U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x24U
                                                        : 0x3f8U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3cbU
                                                        : 0x39fU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x374U
                                                        : 0x34cU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x326U
                                                        : 0x302U))))))
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x179U
                                                        : 0x163U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x14aU
                                                        : 0x12dU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x10eU
                                                        : 0xebU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xc6U
                                                        : 0x9eU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x73U
                                                        : 0x47U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x1aU
                                                        : 0x3ecU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3bfU
                                                        : 0x393U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x368U
                                                        : 0x33fU)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x158U
                                                        : 0x139U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x116U
                                                        : 0xefU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xc4U
                                                        : 0x96U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x65U
                                                        : 0x31U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3fdU
                                                        : 0x3c8U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x395U
                                                        : 0x364U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x336U
                                                        : 0x30bU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2e5U
                                                        : 0x2c2U)))))))
                                        : ((2U & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x173U
                                                        : 0x158U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x139U
                                                        : 0x116U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xeeU
                                                        : 0xc2U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x93U
                                                        : 0x61U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2cU
                                                        : 0x3f7U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3c2U
                                                        : 0x38eU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x35dU
                                                        : 0x32fU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x304U
                                                        : 0x2deU)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 0U
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x155U
                                                        : 0x12eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x101U
                                                        : 0xceU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x95U
                                                        : 0x59U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x19U
                                                        : 0x3d9U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x39aU
                                                        : 0x35eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x326U
                                                        : 0x2f4U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2c9U
                                                        : 0x2a3U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x283U
                                                        : 0x269U))))))
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__k))
                                                ? (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x1faU
                                                        : 0x1c0U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x1b6U
                                                        : 0x1abU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x19eU
                                                        : 0x190U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x180U
                                                        : 0x16eU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x15aU
                                                        : 0x144U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x12bU
                                                        : 0x110U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xf3U
                                                        : 0xd4U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xb2U
                                                        : 0x8fU))))
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x6aU
                                                        : 0x44U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x1dU
                                                        : 0x3f6U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3cfU
                                                        : 0x3a9U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x384U
                                                        : 0x35fU)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x33dU
                                                        : 0x31dU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2feU
                                                        : 0x2e2U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2c8U
                                                        : 0x2b1U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x29bU
                                                        : 0x288U)))))
                                                : (
                                                   (0x10U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                    ? 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x1b5U
                                                        : 0x1a4U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x18fU
                                                        : 0x176U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x159U
                                                        : 0x137U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x110U
                                                        : 0xe4U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0xb3U
                                                        : 0x7eU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x46U
                                                        : 0xdU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x3d3U
                                                        : 0x39aU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x364U
                                                        : 0x331U))))
                                                    : 
                                                   ((8U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                     ? 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x303U
                                                        : 0x2d9U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x2b5U
                                                        : 0x296U))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x27bU
                                                        : 0x264U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x251U
                                                        : 0x242U)))
                                                     : 
                                                    ((4U 
                                                      & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                      ? 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x235U
                                                        : 0x22bU)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x222U
                                                        : 0x21bU))
                                                      : 
                                                     ((2U 
                                                       & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                       ? 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x216U
                                                        : 0x211U)
                                                       : 
                                                      ((1U 
                                                        & (IData)(__Vfunc_tms5220__DOT__t5200_k__25__i))
                                                        ? 0x20eU
                                                        : 0x20bU)))))))));
                            vlTOPp->tms5220__DOT__ktgt 
                                = __Vfunc_tms5220__DOT__t5200_k__25__Vfuncout;
                            vlTOPp->tms5220__DOT__ktgt16 
                                = (0xffffU & VL_EXTENDS_II(16,10, (IData)(vlTOPp->tms5220__DOT__ktgt)));
                            __Vfunc_tms5220__DOT__interp__26__zero 
                                = ((6U > (IData)(vlTOPp->tms5220__DOT__PC))
                                    ? (IData)(vlTOPp->tms5220__DOT__zpar)
                                    : (IData)(vlTOPp->tms5220__DOT__uv_zpar));
                            __Vfunc_tms5220__DOT__t5220_interp__27__ip 
                                = vlTOPp->tms5220__DOT__IP;
                            __Vfunc_tms5220__DOT__t5220_interp__27__Vfuncout 
                                = ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__27__ip))
                                    ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__27__ip))
                                        ? 1U : 2U) : 
                                   ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__27__ip))
                                     ? 3U : ((1U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__27__ip))
                                              ? 3U : 0U)));
                            __Vfunc_tms5220__DOT__interp__26__sh 
                                = __Vfunc_tms5220__DOT__t5220_interp__27__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__26__inh 
                                = ((IData)(vlTOPp->tms5220__DOT__inhibit) 
                                   & (0U != (IData)(vlTOPp->tms5220__DOT__IP)));
                            __Vfunc_tms5220__DOT__interp__26__tgt 
                                = vlTOPp->tms5220__DOT__ktgt16;
                            __Vfunc_tms5220__DOT__interp__26__cur 
                                = ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                   - (IData)(2U))))
                                    ? vlTOPp->tms5220__DOT__cur_k
                                   [(0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                             - (IData)(2U)))]
                                    : 0U);
                            __Vfunc_tms5220__DOT__interp__26__d 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__26__inh)
                                    ? 0U : (0x1ffffU 
                                            & (((0x10000U 
                                                 & ((IData)(__Vfunc_tms5220__DOT__interp__26__tgt) 
                                                    << 1U)) 
                                                | (IData)(__Vfunc_tms5220__DOT__interp__26__tgt)) 
                                               - ((0x10000U 
                                                   & ((IData)(__Vfunc_tms5220__DOT__interp__26__cur) 
                                                      << 1U)) 
                                                  | (IData)(__Vfunc_tms5220__DOT__interp__26__cur)))));
                            __Vfunc_tms5220__DOT__interp__26__Vfuncout 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__26__zero)
                                    ? 0U : (0xffffU 
                                            & (VL_EXTENDS_II(17,16, (IData)(__Vfunc_tms5220__DOT__interp__26__cur)) 
                                               + VL_SHIFTRS_III(17,17,3, __Vfunc_tms5220__DOT__interp__26__d, (IData)(__Vfunc_tms5220__DOT__interp__26__sh)))));
                            vlTOPp->tms5220__DOT____Vlvbound8 
                                = __Vfunc_tms5220__DOT__interp__26__Vfuncout;
                            if ((9U >= (0xfU & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                - (IData)(2U))))) {
                                vlTOPp->tms5220__DOT__cur_k[(0xfU 
                                                             & ((IData)(vlTOPp->tms5220__DOT__PC) 
                                                                - (IData)(2U)))] 
                                    = vlTOPp->tms5220__DOT____Vlvbound8;
                            }
                        } else if ((1U & (IData)(vlTOPp->tms5220__DOT__PC))) {
                            __Vfunc_tms5220__DOT__interp__28__zero 
                                = vlTOPp->tms5220__DOT__zpar;
                            __Vfunc_tms5220__DOT__t5220_interp__29__ip 
                                = vlTOPp->tms5220__DOT__IP;
                            __Vfunc_tms5220__DOT__t5220_interp__29__Vfuncout 
                                = ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__29__ip))
                                    ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__29__ip))
                                        ? 1U : 2U) : 
                                   ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__29__ip))
                                     ? 3U : ((1U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__29__ip))
                                              ? 3U : 0U)));
                            __Vfunc_tms5220__DOT__interp__28__sh 
                                = __Vfunc_tms5220__DOT__t5220_interp__29__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__28__inh 
                                = ((IData)(vlTOPp->tms5220__DOT__inhibit) 
                                   & (0U != (IData)(vlTOPp->tms5220__DOT__IP)));
                            __Vfunc_tms5220__DOT__t5200_pitch__30__i 
                                = vlTOPp->tms5220__DOT__new_p_idx;
                            __Vfunc_tms5220__DOT__t5200_pitch__30__Vfuncout 
                                = ((0x20U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                    ? ((0x10U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                        ? ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                            ? ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0xd3U
                                                     : 0xcaU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0xc2U
                                                     : 0xbaU))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0xb2U
                                                     : 0xabU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0xa4U
                                                     : 0x9dU)))
                                            : ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x97U
                                                     : 0x91U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x8bU
                                                     : 0x85U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x7fU
                                                     : 0x7aU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x75U
                                                     : 0x70U))))
                                        : ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                            ? ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x6bU
                                                     : 0x67U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x63U
                                                     : 0x60U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x5aU
                                                     : 0x57U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x55U
                                                     : 0x51U)))
                                            : ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x4cU
                                                     : 0x4aU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x48U
                                                     : 0x44U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x40U
                                                     : 0x3eU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x3cU
                                                     : 0x39U)))))
                                    : ((0x10U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                        ? ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                            ? ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x37U
                                                     : 0x36U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x33U
                                                     : 0x31U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x30U
                                                     : 0x2dU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x2bU
                                                     : 0x29U)))
                                            : ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x28U
                                                     : 0x26U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x24U
                                                     : 0x22U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x20U
                                                     : 0x1fU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x1eU
                                                     : 0x1dU))))
                                        : ((8U & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                            ? ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x1cU
                                                     : 0x1bU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x1aU
                                                     : 0x19U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x18U
                                                     : 0x17U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x16U
                                                     : 0x15U)))
                                            : ((4U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                ? (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x14U
                                                     : 0x13U)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x12U
                                                     : 0x11U))
                                                : (
                                                   (2U 
                                                    & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                    ? 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0x10U
                                                     : 0xfU)
                                                    : 
                                                   ((1U 
                                                     & (IData)(__Vfunc_tms5220__DOT__t5200_pitch__30__i))
                                                     ? 0xeU
                                                     : 0U))))));
                            __Vfunc_tms5220__DOT__interp__28__tgt 
                                = __Vfunc_tms5220__DOT__t5200_pitch__30__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__28__cur 
                                = vlTOPp->tms5220__DOT__cur_p;
                            __Vfunc_tms5220__DOT__interp__28__d 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__28__inh)
                                    ? 0U : (0x1ffffU 
                                            & (((0x10000U 
                                                 & ((IData)(__Vfunc_tms5220__DOT__interp__28__tgt) 
                                                    << 1U)) 
                                                | (IData)(__Vfunc_tms5220__DOT__interp__28__tgt)) 
                                               - ((0x10000U 
                                                   & ((IData)(__Vfunc_tms5220__DOT__interp__28__cur) 
                                                      << 1U)) 
                                                  | (IData)(__Vfunc_tms5220__DOT__interp__28__cur)))));
                            __Vfunc_tms5220__DOT__interp__28__Vfuncout 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__28__zero)
                                    ? 0U : (0xffffU 
                                            & (VL_EXTENDS_II(17,16, (IData)(__Vfunc_tms5220__DOT__interp__28__cur)) 
                                               + VL_SHIFTRS_III(17,17,3, __Vfunc_tms5220__DOT__interp__28__d, (IData)(__Vfunc_tms5220__DOT__interp__28__sh)))));
                            vlTOPp->tms5220__DOT__cur_p 
                                = __Vfunc_tms5220__DOT__interp__28__Vfuncout;
                        } else {
                            if ((0U == (IData)(vlTOPp->tms5220__DOT__IP))) {
                                vlTOPp->tms5220__DOT__pitch_zero = 0U;
                            }
                            __Vfunc_tms5220__DOT__interp__31__zero 
                                = vlTOPp->tms5220__DOT__zpar;
                            __Vfunc_tms5220__DOT__t5220_interp__32__ip 
                                = vlTOPp->tms5220__DOT__IP;
                            __Vfunc_tms5220__DOT__t5220_interp__32__Vfuncout 
                                = ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__32__ip))
                                    ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__32__ip))
                                        ? 1U : 2U) : 
                                   ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__32__ip))
                                     ? 3U : ((1U & (IData)(__Vfunc_tms5220__DOT__t5220_interp__32__ip))
                                              ? 3U : 0U)));
                            __Vfunc_tms5220__DOT__interp__31__sh 
                                = __Vfunc_tms5220__DOT__t5220_interp__32__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__31__inh 
                                = ((IData)(vlTOPp->tms5220__DOT__inhibit) 
                                   & (0U != (IData)(vlTOPp->tms5220__DOT__IP)));
                            __Vfunc_tms5220__DOT__t5220_energy__33__i 
                                = vlTOPp->tms5220__DOT__new_e_idx;
                            __Vfunc_tms5220__DOT__t5220_energy__33__Vfuncout 
                                = ((8U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                    ? ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                        ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 0U
                                                : 0x72U)
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 0x55U
                                                : 0x3fU))
                                        : ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 0x2fU
                                                : 0x21U)
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 0x17U
                                                : 0x10U)))
                                    : ((4U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                        ? ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 0xbU
                                                : 8U)
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 6U
                                                : 4U))
                                        : ((2U & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                            ? ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 3U
                                                : 2U)
                                            : ((1U 
                                                & (IData)(__Vfunc_tms5220__DOT__t5220_energy__33__i))
                                                ? 1U
                                                : 0U))));
                            __Vfunc_tms5220__DOT__interp__31__tgt 
                                = __Vfunc_tms5220__DOT__t5220_energy__33__Vfuncout;
                            __Vfunc_tms5220__DOT__interp__31__cur 
                                = vlTOPp->tms5220__DOT__cur_e;
                            __Vfunc_tms5220__DOT__interp__31__d 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__31__inh)
                                    ? 0U : (0x1ffffU 
                                            & (((0x10000U 
                                                 & ((IData)(__Vfunc_tms5220__DOT__interp__31__tgt) 
                                                    << 1U)) 
                                                | (IData)(__Vfunc_tms5220__DOT__interp__31__tgt)) 
                                               - ((0x10000U 
                                                   & ((IData)(__Vfunc_tms5220__DOT__interp__31__cur) 
                                                      << 1U)) 
                                                  | (IData)(__Vfunc_tms5220__DOT__interp__31__cur)))));
                            __Vfunc_tms5220__DOT__interp__31__Vfuncout 
                                = ((IData)(__Vfunc_tms5220__DOT__interp__31__zero)
                                    ? 0U : (0xffffU 
                                            & (VL_EXTENDS_II(17,16, (IData)(__Vfunc_tms5220__DOT__interp__31__cur)) 
                                               + VL_SHIFTRS_III(17,17,3, __Vfunc_tms5220__DOT__interp__31__d, (IData)(__Vfunc_tms5220__DOT__interp__31__sh)))));
                            vlTOPp->tms5220__DOT__cur_e 
                                = __Vfunc_tms5220__DOT__interp__31__Vfuncout;
                        }
                    }
                    __Vdly__tms5220__DOT__state = 2U;
                }
            } else {
                vlTOPp->tms5220__DOT__subcycle = (3U 
                                                  & ((IData)(1U) 
                                                     + (IData)(vlTOPp->tms5220__DOT__subcycle)));
                if (((2U == (IData)(vlTOPp->tms5220__DOT__subcycle)) 
                     & (0xcU == (IData)(vlTOPp->tms5220__DOT__PC)))) {
                    if ((7U == (IData)(vlTOPp->tms5220__DOT__IP))) {
                        vlTOPp->tms5220__DOT__TALKD 
                            = vlTOPp->tms5220__DOT__TALK;
                        if ((8U >= (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_low)))) {
                                vlTOPp->tms5220__DOT__buffer_low = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_low = 0U;
                        }
                        if ((0U == (IData)(vlTOPp->tms5220__DOT__fifo_count))) {
                            if ((1U & (~ (IData)(vlTOPp->tms5220__DOT__buffer_empty)))) {
                                vlTOPp->tms5220__DOT__buffer_empty = 1U;
                                vlTOPp->tms5220__DOT__irq_pin = 1U;
                            }
                            if (vlTOPp->tms5220__DOT__DDIS) {
                                vlTOPp->tms5220__DOT__TALK = 0U;
                                vlTOPp->tms5220__DOT__SPEN = 0U;
                            }
                        } else {
                            vlTOPp->tms5220__DOT__buffer_empty = 0U;
                        }
                        if (((IData)(vlTOPp->tms5220__DOT__prev_talk) 
                             & (~ ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                                   | (IData)(vlTOPp->tms5220__DOT__TALKD))))) {
                            vlTOPp->tms5220__DOT__irq_pin = 1U;
                            vlTOPp->tms5220__DOT__DDIS = 0U;
                            vlTOPp->tms5220__DOT__prev_talk = 0U;
                        }
                        vlTOPp->tms5220__DOT__prev_talk 
                            = ((IData)(vlTOPp->tms5220__DOT__SPEN) 
                               | (IData)(vlTOPp->tms5220__DOT__TALKD));
                        if (((~ (IData)(vlTOPp->tms5220__DOT__TALK)) 
                             & (IData)(vlTOPp->tms5220__DOT__SPEN))) {
                            vlTOPp->tms5220__DOT__TALK = 1U;
                        }
                    }
                    vlTOPp->tms5220__DOT__subcycle = 1U;
                    vlTOPp->tms5220__DOT__PC = 0U;
                    vlTOPp->tms5220__DOT__IP = (7U 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tms5220__DOT__IP)));
                } else if ((3U == (IData)(vlTOPp->tms5220__DOT__subcycle))) {
                    vlTOPp->tms5220__DOT__PC = (0xfU 
                                                & ((IData)(1U) 
                                                   + (IData)(vlTOPp->tms5220__DOT__PC)));
                    vlTOPp->tms5220__DOT__subcycle = 1U;
                }
                vlTOPp->audio = 0xffffU;
                vlTOPp->audio_valid = 1U;
            }
        }
        vlTOPp->dout = ((IData)(vlTOPp->tms5220__DOT__RDB_flag)
                         ? (IData)(vlTOPp->tms5220__DOT__read_byte_register)
                         : ((((IData)(vlTOPp->tms5220__DOT__SPEN) 
                              | (IData)(vlTOPp->tms5220__DOT__TALKD)) 
                             << 7U) | (((IData)(vlTOPp->tms5220__DOT__buffer_low) 
                                        << 6U) | ((IData)(vlTOPp->tms5220__DOT__buffer_empty) 
                                                  << 5U))));
    }
    vlTOPp->tms5220__DOT__state = __Vdly__tms5220__DOT__state;
    vlTOPp->tms5220__DOT__wr_pend = __Vdly__tms5220__DOT__wr_pend;
    vlTOPp->tms5220__DOT__rd_pend = __Vdly__tms5220__DOT__rd_pend;
    vlTOPp->tms5220__DOT__smp_pend = __Vdly__tms5220__DOT__smp_pend;
    vlTOPp->tms5220__DOT__pf = __Vdly__tms5220__DOT__pf;
    vlTOPp->tms5220__DOT__rep_flag = __Vdly__tms5220__DOT__rep_flag;
    vlTOPp->int_n = (1U & (~ (IData)(vlTOPp->tms5220__DOT__irq_pin)));
    vlTOPp->ready_n = (1U & (~ (((0x10U > (IData)(vlTOPp->tms5220__DOT__fifo_count)) 
                                 | (~ (IData)(vlTOPp->tms5220__DOT__DDIS))) 
                                & (IData)(vlTOPp->tms5220__DOT__io_ready))));
    if ((1U & (~ (IData)(vlTOPp->reset)))) {
        if (vlTOPp->wr) {
            vlTOPp->tms5220__DOT__wr_data = vlTOPp->din;
        }
    }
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

void Vtms5220::_eval(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_eval\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    if (((IData)(vlTOPp->clk) & (~ (IData)(vlTOPp->__Vclklast__TOP__clk)))) {
        vlTOPp->_sequent__TOP__1(vlSymsp);
    }
    // Final
    vlTOPp->__Vclklast__TOP__clk = vlTOPp->clk;
}

VL_INLINE_OPT QData Vtms5220::_change_request(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_change_request\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    return (vlTOPp->_change_request_1(vlSymsp));
}

VL_INLINE_OPT QData Vtms5220::_change_request_1(Vtms5220__Syms* __restrict vlSymsp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_change_request_1\n"); );
    Vtms5220* const __restrict vlTOPp VL_ATTR_UNUSED = vlSymsp->TOPp;
    // Body
    // Change detection
    QData __req = false;  // Logically a bool
    return __req;
}

#ifdef VL_DEBUG
void Vtms5220::_eval_debug_assertions() {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtms5220::_eval_debug_assertions\n"); );
    // Body
    if (VL_UNLIKELY((clk & 0xfeU))) {
        Verilated::overWidthError("clk");}
    if (VL_UNLIKELY((reset & 0xfeU))) {
        Verilated::overWidthError("reset");}
    if (VL_UNLIKELY((ce_sample & 0xfeU))) {
        Verilated::overWidthError("ce_sample");}
    if (VL_UNLIKELY((wr & 0xfeU))) {
        Verilated::overWidthError("wr");}
    if (VL_UNLIKELY((rd & 0xfeU))) {
        Verilated::overWidthError("rd");}
}
#endif  // VL_DEBUG
