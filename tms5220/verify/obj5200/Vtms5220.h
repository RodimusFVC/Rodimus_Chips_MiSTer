// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Primary design header
//
// This header should be included by all source files instantiating the design.
// The class here is then constructed to instantiate the design.
// See the Verilator manual for examples.

#ifndef VERILATED_VTMS5220_H_
#define VERILATED_VTMS5220_H_  // guard

#include "verilated_heavy.h"

//==========

class Vtms5220__Syms;

//----------

VL_MODULE(Vtms5220) {
  public:

    // PORTS
    // The application code writes and reads these signals to
    // propagate new values into/out from the Verilated model.
    VL_IN8(clk,0,0);
    VL_IN8(reset,0,0);
    VL_IN8(ce_sample,0,0);
    VL_IN8(wr,0,0);
    VL_IN8(din,7,0);
    VL_IN8(rd,0,0);
    VL_OUT8(dout,7,0);
    VL_OUT8(int_n,0,0);
    VL_OUT8(ready_n,0,0);
    VL_OUT8(audio_valid,0,0);
    VL_OUT16(audio,15,0);

    // LOCAL SIGNALS
    // Internals; generally not touched by application code
    CData/*3:0*/ tms5220__DOT__fifo_head;
    CData/*3:0*/ tms5220__DOT__fifo_tail;
    CData/*7:0*/ tms5220__DOT__fifo_count;
    CData/*2:0*/ tms5220__DOT__fifo_bits_taken;
    CData/*0:0*/ tms5220__DOT__SPEN;
    CData/*0:0*/ tms5220__DOT__DDIS;
    CData/*0:0*/ tms5220__DOT__TALK;
    CData/*0:0*/ tms5220__DOT__TALKD;
    CData/*0:0*/ tms5220__DOT__prev_talk;
    CData/*0:0*/ tms5220__DOT__buffer_low;
    CData/*0:0*/ tms5220__DOT__buffer_empty;
    CData/*0:0*/ tms5220__DOT__irq_pin;
    CData/*0:0*/ tms5220__DOT__RDB_flag;
    CData/*7:0*/ tms5220__DOT__read_byte_register;
    CData/*0:0*/ tms5220__DOT__OLDE;
    CData/*0:0*/ tms5220__DOT__OLDP;
    CData/*3:0*/ tms5220__DOT__new_e_idx;
    CData/*5:0*/ tms5220__DOT__new_p_idx;
    CData/*1:0*/ tms5220__DOT__subcycle;
    CData/*3:0*/ tms5220__DOT__PC;
    CData/*2:0*/ tms5220__DOT__IP;
    CData/*0:0*/ tms5220__DOT__inhibit;
    CData/*0:0*/ tms5220__DOT__uv_zpar;
    CData/*0:0*/ tms5220__DOT__zpar;
    CData/*0:0*/ tms5220__DOT__pitch_zero;
    CData/*0:0*/ tms5220__DOT__io_ready;
    CData/*0:0*/ tms5220__DOT__data_latched;
    CData/*0:0*/ tms5220__DOT__rb_bit;
    CData/*3:0*/ tms5220__DOT__state;
    CData/*3:0*/ tms5220__DOT__pf;
    CData/*2:0*/ tms5220__DOT__pbit;
    CData/*5:0*/ tms5220__DOT__pval;
    CData/*0:0*/ tms5220__DOT__rep_flag;
    CData/*4:0*/ tms5220__DOT__mstep;
    CData/*0:0*/ tms5220__DOT__wr_pend;
    CData/*0:0*/ tms5220__DOT__rd_pend;
    CData/*0:0*/ tms5220__DOT__smp_pend;
    CData/*7:0*/ tms5220__DOT__wr_data;
    CData/*7:0*/ tms5220__DOT__chv;
    CData/*5:0*/ tms5220__DOT__pstep__DOT__v;
    SData/*15:0*/ tms5220__DOT__cur_e;
    SData/*15:0*/ tms5220__DOT__cur_p;
    SData/*15:0*/ tms5220__DOT__prev_e;
    SData/*8:0*/ tms5220__DOT__pitch_count;
    SData/*15:0*/ tms5220__DOT__RNG;
    SData/*15:0*/ tms5220__DOT__exc;
    SData/*9:0*/ tms5220__DOT__mm_a;
    SData/*14:0*/ tms5220__DOT__mm_b;
    SData/*9:0*/ tms5220__DOT__ktgt;
    SData/*15:0*/ tms5220__DOT__ktgt16;
    SData/*15:0*/ tms5220__DOT__wrapped;
    SData/*15:0*/ tms5220__DOT__clipped;
    IData/*24:0*/ tms5220__DOT__mm_p;
    IData/*23:0*/ tms5220__DOT__mm_r;
    VlUnpacked<CData/*7:0*/, 16> tms5220__DOT__fifo;
    VlUnpacked<CData/*4:0*/, 10> tms5220__DOT__new_k_idx;
    VlUnpacked<SData/*15:0*/, 10> tms5220__DOT__cur_k;
    VlUnpacked<IData/*23:0*/, 11> tms5220__DOT__u;
    VlUnpacked<IData/*23:0*/, 10> tms5220__DOT__x;

    // LOCAL VARIABLES
    // Internals; generally not touched by application code
    CData/*4:0*/ tms5220__DOT____Vlvbound9;
    CData/*0:0*/ __Vclklast__TOP__clk;
    SData/*15:0*/ tms5220__DOT____Vlvbound8;
    IData/*23:0*/ tms5220__DOT____Vlvbound10;
    IData/*23:0*/ tms5220__DOT____Vlvbound11;

    // INTERNAL VARIABLES
    // Internals; generally not touched by application code
    Vtms5220__Syms* __VlSymsp;  // Symbol table

    // CONSTRUCTORS
  private:
    VL_UNCOPYABLE(Vtms5220);  ///< Copying not allowed
  public:
    /// Construct the model; called by application code
    /// If contextp is null, then the model will use the default global context
    /// If name is "", then makes a wrapper with a
    /// single model invisible with respect to DPI scope names.
    Vtms5220(VerilatedContext* contextp, const char* name = "TOP");
    Vtms5220(const char* name = "TOP")
      : Vtms5220(nullptr, name) {}
    /// Destroy the model; called (often implicitly) by application code
    ~Vtms5220();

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
    static void _eval_initial_loop(Vtms5220__Syms* __restrict vlSymsp);
    void __Vconfigure(Vtms5220__Syms* symsp, bool first);
  private:
    static QData _change_request(Vtms5220__Syms* __restrict vlSymsp);
    static QData _change_request_1(Vtms5220__Syms* __restrict vlSymsp);
    static void _ctor_var_reset(Vtms5220* self) VL_ATTR_COLD;
  public:
    static void _eval(Vtms5220__Syms* __restrict vlSymsp);
  private:
#ifdef VL_DEBUG
    void _eval_debug_assertions();
#endif  // VL_DEBUG
  public:
    static void _eval_initial(Vtms5220__Syms* __restrict vlSymsp) VL_ATTR_COLD;
    static void _eval_settle(Vtms5220__Syms* __restrict vlSymsp) VL_ATTR_COLD;
    static void _sequent__TOP__1(Vtms5220__Syms* __restrict vlSymsp);
    static void _settle__TOP__2(Vtms5220__Syms* __restrict vlSymsp) VL_ATTR_COLD;
} VL_ATTR_ALIGNED(VL_CACHE_LINE_BYTES);

//----------


#endif  // guard
