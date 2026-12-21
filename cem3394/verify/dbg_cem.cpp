#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "cem_ref.h"
#include "cem_fix.h"
static double volt(int code) { return (double)code * (8.0 / 4096.0) - 4.0; }
static int cv2code(double cv) { return (int)lround((cv + 4.0) * 512.0); }
static void apply(cem_ref &r, int reg, int code) {
    double v = volt(code);
    switch (reg) { case 0: r.set_vco_freq_cv(v); break; case 1: r.set_final_gain_cv(v); break; case 2: r.set_filt_res_cv(v); break;
    case 3: r.set_filt_freq_cv(v); break; case 4: r.set_mixer_balance_cv(v); break; case 5: r.set_mod_amount_cv(v); break;
    case 6: r.set_pulse_width_cv(v); break; case 7: r.set_wave_select_cv(v); break; }
}
int main(int argc, char **argv) {
    double cv[8] = {0.5, 3.5, 0.0, 2.0, 0.0, 0.0, 1.0, -3.0};   // vco, gain, res, ffreq, mixbal, mod, pw, wave
    for (int i = 0; i < 8 && i + 1 < argc; i++) cv[i] = atof(argv[i + 1]);
    cem_fix fx(1); cem_ref rf(false);
    for (int r = 0; r < 8; r++) fx.push(0, r, cv2code(cv[r]));
    int N = getenv("NF") ? atoi(getenv("NF")) : 3000; double we = 0, wr = 0; double se = 0, sr = 0, mf = 0, mr = 0;
    for (int f = 0; f < N; f++) {
        if (getenv("CHG") && f > 100 && f % atoi(getenv("CHG")) == 0) { int rg = atoi(getenv("CHGREG") ? getenv("CHGREG") : "3"); double a = atof(getenv("CHGA")), b = atof(getenv("CHGB")); fx.push(0, rg, cv2code(((f / atoi(getenv("CHG"))) & 1) ? a : b)); }
        int ext = getenv("EXT") ? (int)((rand() & 0x3FFF)) - 0x2000 : 0;
        for (int c = 0; c < cemgen::FS_DIV; c++) fx.clk(false, 0, 0, 0, ext, false, false);
        double noise = (double)fx.R[0][cemgen::R_NSE] / (double)(1 << 30);
        double o = rf.sample(ext / 32768.0, noise);
        double fo = (double)fx.R[0][cemgen::R_OUT] / (double)(1 << 30);
        if (getenv("DBGHM") && f % 300 == 0) printf("  f%d HM fix %.6g ref %.6g S3 %.3g %.3g\n", f, fx.R[0][cemgen::R_HM] / 1073741824.0, rf.rc_mem, fx.R[0][cemgen::R_S3] / 1073741824.0, rf.stages[3].state);
        if (getenv("WIN")) { we += (fo-o)*(fo-o); wr += o*o; if (f % 250 == 249) { printf("win %d: SNR %.1f rms %.4g\n", f, 10*log10(wr/(we+1e-30)), sqrt(wr/250)); we = wr = 0; } }
        if (f > 40) { mf += fo; mr += o; se += (fo - o) * (fo - o); sr += o * o; }
        if (f >= 0 && f < 30) printf("f%4d ref % .6f fix % .6f | P fix %.5f ref %.5f | PC %.5f/%.5f RC %.5f/%.5f TC %.5f/%.5f\n", f, o, fo,
            fx.R[0][cemgen::R_P] / 4294967296.0, rf.v_phase, fx.R[0][cemgen::R_PC] / 1073741824.0, rf.pulse_corr, fx.R[0][cemgen::R_RC] / 1073741824.0, rf.ramp_corr, fx.R[0][cemgen::R_TC] / 1073741824.0, rf.tri_corr);
        if (fx.job_valid) apply(rf, fx.job_r, fx.job_code);
    }
    {
        const double S = 1 << 30; auto &R = fx.R[0];
        printf("step fix %.8g ref %.8g | pw fix %.6f ref %.6f\n", R[cemgen::R_STEP] / 4294967296.0, rf.v_step, R[cemgen::R_PW] / 4294967296.0, rf.v_pw);
        printf("PG fix %.6f ref %.6f TG %.6f/%.6f SG %.6f/%.6f EG %.6f/%.6f\n", R[cemgen::R_PG] / S, rf.g_pulse, R[cemgen::R_TG] / S, rf.g_tri, R[cemgen::R_SG] / S, rf.g_ramp, R[cemgen::R_EG] / S, rf.g_ext);
        printf("VOL %.6f/%.6f RES %.4f/%.4f GCS %.4f/%.4f FFQ %.6f/%.6f MODG %.4f/%.4f\n", R[cemgen::R_VOL] / S, rf.vca_gain, R[cemgen::R_RES] / S, rf.f_res, R[cemgen::R_GCS] / S, rf.gain_comp_scale, R[cemgen::R_FFQ] / 1073741824.0, rf.filt_freq_value / rf.Fs, R[cemgen::R_MODG] / S, rf.g_filtfm);
        printf("alpha(G) ref %.6f alpha0 %.6f ; S0..3 fix %.5f %.5f %.5f %.5f ref %.5f %.5f %.5f %.5f\n", rf.stages[0].alpha, rf.alpha0, R[cemgen::R_S0] / S, R[cemgen::R_S1] / S, R[cemgen::R_S2] / S, R[cemgen::R_S3] / S, rf.stages[0].state, rf.stages[1].state, rf.stages[2].state, rf.stages[3].state);
    }
    printf("mean out fix %.6g ref %.6g\n", mf / (N - 41), mr / (N - 41));
    printf("HM fix %.6g ref %.6g\n", fx.R[0][cemgen::R_HM] / 1073741824.0, rf.rc_mem);
    printf("SNR %.1f dB (rms ref %.4g)\n", 10 * log10(sr / (se + 1e-30)), sqrt(sr / N));
}
