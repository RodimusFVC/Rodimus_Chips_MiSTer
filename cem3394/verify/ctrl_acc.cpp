// ctrl_acc.cpp -- control path accuracy: every dac code x every register, fixed-point derived parameters vs the
// double-precision formulas of cem3394.cpp. Prints the maximum error per parameter.
#include <cstdio>
#include <cmath>
#include <cstring>
#include "cem_ref.h"
#include "cem_fix.h"
static double volt(int code) { return (double)code * (8.0 / 4096.0) - 4.0; }
struct Err { const char *n; double maxabs = 0, maxrel = 0; int at = -1; };
static void upd(Err &e, double got, double want, int code) {
    double a = fabs(got - want), r = a / (fabs(want) > 1e-300 ? fabs(want) : 1e-300);
    if (a > e.maxabs) { e.maxabs = a; e.at = code; }
    if (fabs(want) > 1e-12 && r > e.maxrel) e.maxrel = r;
}
int main() {
    using namespace cemgen;
    const double S = (double)(1 << 30);
    Err step{"STEP (abs: LSB of Q0.32 phase, rel)"}, invs{"INVS (rel)"}, s15{"S15"}, calv{"CALV vs f*2^39/clk"}, vol{"VOL (final gain)"},
        res{"RES"}, gcs{"GCS"}, ffq{"FFQ (fc/Fs Q5.30, clamp 14.5)"}, calf{"CALF"}, modg{"MODG"}, pw{"PW (Q0.32)"}, phi{"PHI"}, mixi{"MIXI"},
        mixe{"MIXE"}, tg{"TG"}, sg{"SG"}, pg{"PG"}, eg{"EG"};
    int bad_tri = 0, bad_saw = 0, bad_qf = 0, bad_r3 = 0;
    for (int code = 0; code < 4096; code++) {
        double v = volt(code);
        cem_ref r;
        // each register in isolation on a zeroed register file, like the init jobs do for code 2048
        for (int reg = 0; reg < 8; reg++) {
            int64_t R[128]; memset(R, 0, sizeof R);
            // preload what dependent jobs read
            R[R_MIXI] = 0; R[R_FFQ] = 0;
            R[R_CODE] = code;
            run_ctrl(reg, R);
            cem_ref q; 
            switch (reg) {
            case 0: q.set_vco_freq_cv(v);
                upd(step, (double)R[R_STEP] / 4294967296.0 * q.Fs, q.vco_frequency, code);   // Hz
                upd(invs, (double)R[R_INVS] / (double)(1 << 22), 1.0 / (q.vco_frequency / q.Fs), code);
                upd(s15, (double)R[R_S15] / S, q.v_step / 15.0, code);
                upd(calv, (double)R[R_CALV], q.vco_frequency * 549755813888.0 / (double)CLK_HZ, code);
                break;
            case 1: q.set_final_gain_cv(v); upd(vol, (double)R[R_VOL] / S, q.volume, code);
                if (((R[R_QF] != 0) != (q.volume > 0.1))) bad_qf++;
                break;
            case 2: q.set_filt_res_cv(v); upd(res, (double)R[R_RES] / S, q.filter_resonance, code);
                upd(gcs, (double)R[R_GCS] / S, 1.0 + 0.2 * q.filter_resonance, code);
                if (((R[R_R3] != 0) != (q.filter_resonance > 3))) bad_r3++;
                break;
            case 3: q.set_filt_freq_cv(v); upd(ffq, (double)R[R_FFQ] / (double)(1 << 30), q.filter_frequency / q.Fs, code);
                upd(calf, (double)R[R_CALF], q.filter_frequency * 549755813888.0 / (double)CLK_HZ, code);
                break;
            case 5: q.set_mod_amount_cv(v); upd(modg, (double)R[R_MODG] / S, 0.5 * q.filter_modulation, code); break;
            case 6: q.set_pulse_width_cv(v); upd(pw, (double)R[R_PW] / 4294967296.0, q.pulse_width, code);
                upd(phi, (double)R[R_PHI] / S, 2.0 - 2.0 * q.pulse_width, code); break;
            case 4: q.set_mixer_balance_cv(v);
                upd(mixi, (double)R[R_MIXI] / S, q.mixer_internal, code); upd(mixe, (double)R[R_MIXE] / S, q.mixer_external, code);
                break;
            case 7: q.set_wave_select_cv(v);
                if ((R[R_TRIEN] != 0) != q.tri) bad_tri++;
                if ((R[R_SAWEN] != 0) != q.saw) bad_saw++;
                break;
            }
        }
    }
    Err *all[] = {&step, &invs, &s15, &calv, &vol, &res, &gcs, &ffq, &calf, &modg, &pw, &phi, &mixi, &mixe};
    printf("%-38s %12s %12s %8s\n", "parameter", "max abs err", "max rel err", "at code");
    for (Err *e : all) printf("%-38s %12.3g %12.3g %8d\n", e->n, e->maxabs, e->maxrel, e->at);
    printf("flag mismatches over 4096 codes: tri %d saw %d final_gain>0.1 %d res>3 %d\n", bad_tri, bad_saw, bad_qf, bad_r3);
    return 0;
}
