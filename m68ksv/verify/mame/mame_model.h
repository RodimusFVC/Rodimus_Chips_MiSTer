// Copyright (C) 2026 Rodimus
// API of the standalone MAME m68000 / m68008 model (mame_model.cpp); harness only. Own code.
#pragma once
#include <cstdint>
#include <vector>

struct mame_access {
    int time = 0;              // CPU clocks from the start of step() to the start (S0) of this bus cycle
    int fc = 0;
    bool wr = false, iack = false;
    int size = 2;              // 1 byte, 2 word (68008: always 1)
    uint32_t addr = 0;         // byte address (odd for a low-byte access)
    uint16_t val = 0;
};
struct mame_state { uint32_t r[17]; uint16_t sr; uint32_t pc; uint16_t ir, irc; };   // r: D0-D7 A0-A6 USP SSP
// FD1094 events (2026-11-26): MAME's cmpild / rte callbacks, logged when hook_events() was called
struct mame_event {
    int kind = 0;              // 1 CMPI.L #imm,Dn (cmpild callback), 2 RTE (rte callback)
    int idx = 0;               // accesses in log before the callback (the bus position)
    int time = 0;              // CPU clocks from the start of step() / step1()
    int reg = 0;               // CMPI.L: register number
    uint32_t imm = 0;          // CMPI.L: (m_dt & ffff0000) | m_dbin
};

struct mame_model {
    uint8_t *mem = nullptr;    // memory image, indexed by (address & mem_mask)
    uint32_t mem_mask = 0xffffff;
    std::vector<mame_access> log;
    int berr_at = -1;          // index in log of an access to end with BERR (-1: none)
    int iack_vector = -1;      // IACK vector byte (-1: autovector)
    int reset_out = 0;
    bool halted = false;
    virtual void set_state(const mame_state &s) = 0;
    virtual void get_state(mame_state &s) = 0;
    virtual void reset() = 0;
    virtual void set_ipl(int level) = 0;
    virtual int step() = 0;    // one instruction (incl. the exception processing it raises); returns clocks
    virtual int state_id() = 0;
    // 2026-11-26 (FD1094 event test, tb/fdev.cpp): events, one handler at a time, aborted-handler test
    std::vector<mame_event> ev;
    virtual void hook_events() = 0;   // from now on the two callbacks append to ev (default: not hooked, as before)
    virtual int step1() = 0;          // exactly one handler (an instruction or one exception state); returns clocks
    virtual bool aborted() = 0;       // the state now due is a group-0 / privilege exception or the double fault: the
                                      // handler just run stopped early, before its end-of-instruction decision
    virtual void force_interrupt(int level) = 0;   // the state now due becomes interrupt processing at this level (tb/fdev.cpp:
                                      // MAME's end_interrupt_vector_lookup clears m_int_next_state, so a higher level already
                                      // pending is not taken at the end of interrupt processing, as the 68000 / fx68k do)
    virtual int int_level_due() = 0;  // the state due is interrupt processing: its level (m_next_state >> 24), else -1
    virtual ~mame_model() {}
};
mame_model *mame_model_new(int type);   // 68000, 68008 (FN: same core, the harness masks 22 address bits)
