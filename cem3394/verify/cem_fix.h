// cem_fix.h -- fixed-point model of the cem3394 chip: what the RTL must reproduce bit for bit.
// Frame / FIFO / calibration behaviour is modelled per clock (clk()); the arithmetic is the generated straight-line
// program (cem_prog.h) over the 36-bit micro-op semantics of cem_prims.h.
#pragma once
#include <cstdint>
#include <cstring>
#include <cassert>
#include "cem_prims.h"
#include "cem_prog.h"

struct cem_fix {
    static const int DEPTH = 32;
    int V, P;
    int64_t R[8][128];
    // control FIFO
    uint32_t fifo[DEPTH];
    int fcnt = 0, fhead = 0, ftail = 0;
    bool ovf = false;
    // sequencing
    long cyc = 0;
    int init_n = 0;
    uint64_t xs;
    int fc = 0;
    bool in_frame = false;
    int t_smp = 0;
    bool job_valid = false; int job_v = 0, job_r = 0, job_code = 0;      // job popped by the latest frame
    // pending frame results
    int16_t pv_out[8];
    int16_t pm_out = 0;
    int64_t pcal_max = 0;
    // outputs
    int16_t voice_out[8];
    int16_t mono_out = 0;
    bool smp = false;
    int64_t cal_max = 0;
    // calibration
    bool cal_pend = false, cal_active = false, cal_tick = false;
    uint64_t nco_acc = 0, nco_step = 0;
    // diagnostics
    long frames = 0;

    explicit cem_fix(int voices) : V(voices) { reset(); }

    void reset() {
        P = V > 6 ? V : 6;
        memset(R, 0, sizeof R);
        fcnt = fhead = ftail = 0; ovf = false;
        cyc = 0; init_n = 0; xs = 0x9E3779B97F4A7C15ULL; fc = 0; in_frame = false; t_smp = 0;
        memset(pv_out, 0, sizeof pv_out); pm_out = 0; pcal_max = 0;
        memset(voice_out, 0, sizeof voice_out); mono_out = 0; smp = false; cal_max = 0;
        cal_pend = cal_active = cal_tick = false; nco_acc = nco_step = 0; frames = 0;
    }

    static int sat16(int64_t v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int)v); }

    // one frame of audio + the popped control job; results are stored as pending (committed at t_smp)
    void run_frame(int ext, bool jv_valid, int jv, int jr, int code) {
        // xorshift64 advance
        xs ^= xs << 13; xs ^= xs >> 7; xs ^= xs << 17;
        for (int v = 0; v < V; v++) {
            int64_t *r = R[v];
            r[cemgen::R_EXT] = (int64_t)ext * 32768;
            int64_t n = (int64_t)((xs >> (8 * v)) & 0x7FF);
            if (n & 0x400) n -= 0x800;
            r[cemgen::R_NSE] = n;
            r[cemgen::R_CODE] = code;
            cemgen::prog_audio(r);
        }
        int nb = cemgen::AUDIO_LEN;
        if (jv_valid) {
            cemgen::run_ctrl(jr, R[jv]);
            nb += cemgen::CTRL_LEN[jr];
        }
        job_valid = jv_valid; job_v = jv; job_r = jr; job_code = code;
        t_smp = nb * P + 5 * V + 8;
        int64_t sum = 0, cm = 0;
        for (int v = 0; v < V; v++) {
            int64_t o = R[v][cemgen::R_OUT];
            pv_out[v] = (int16_t)sat16(o >> 15);
            sum += o;
            int64_t cw = R[v][cemgen::R_CALW];
            if (cw > cm) cm = cw;
        }
        pm_out = (int16_t)sat16(sum >> 16);
        pcal_max = cm;
        frames++;
    }

    // enqueue a control write (as the RTL does at the wr strobe)
    void push(int voice, int reg, int dac) {
        if (voice >= V) return;
        if (fcnt == DEPTH) { ovf = true; return; }
        fifo[ftail] = ((uint32_t)voice << 15) | ((uint32_t)reg << 12) | (uint32_t)(dac & 0xFFF);
        ftail = (ftail + 1) % DEPTH; fcnt++;
    }

    // one clock. Inputs as the pins; outputs are the register values after this clock edge.
    void clk(bool wr, int voice, int reg, int dac, int ext_in, bool cal_restart, bool cal_stop) {
        smp = false; cal_tick = false;
        bool push_now = wr;
        const long RCLR = 8 * 128;
        bool frame_start = false;
        bool do_load_nco = false;
        bool fifo_empty_pre = (fcnt == 0);
        if (cyc >= RCLR) {
            fc = (int)((cyc - RCLR) % cemgen::FS_DIV);
            frame_start = (fc == 0);
        }
        // frame start decision uses the FIFO as registered before this clock
        if (frame_start) {
            bool jv_valid = false; int jv = 0, jr = 0, code = 2048;
            bool init_active = init_n < 8 * V;
            if (init_active) {
                jv_valid = true; jv = init_n / 8; jr = init_n % 8; code = 2048; init_n++;
            } else if (fcnt > 0) {
                uint32_t w = fifo[fhead]; fhead = (fhead + 1) % DEPTH; fcnt--;
                jv_valid = true; jv = (w >> 15) & 7; jr = (w >> 12) & 7; code = w & 0xFFF;
            }
            do_load_nco = cal_pend && fifo_empty_pre && !init_active;
            run_frame(ext_in, jv_valid, jv, jr, code);
            in_frame = true;
        }
        // commit outputs at t_smp - 1 (visible t_smp)
        if (in_frame && fc == t_smp - 1) {
            for (int v = 0; v < V; v++) voice_out[v] = pv_out[v];
            mono_out = pm_out; cal_max = pcal_max; smp = true; in_frame = false;
        }
        // calibration NCO (registered tick)
        if (cal_active) {
            uint64_t s = nco_acc + nco_step;
            cal_tick = (s >> cemgen::NCO_BITS) & 1;
            nco_acc = s & ((1ULL << cemgen::NCO_BITS) - 1);
        }
        if (do_load_nco) {
            nco_step = (uint64_t)cal_max; nco_acc = 0; cal_active = cal_max != 0; cal_pend = false;
        }
        if (cal_stop) { cal_active = false; cal_pend = false; }
        else if (cal_restart) cal_pend = true;
        if (push_now) push(voice, reg, dac);
        cyc++;
    }
};
