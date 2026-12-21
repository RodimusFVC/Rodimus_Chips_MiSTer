// snr_cem.cpp -- audio-path accuracy: fixed-point model vs the double-precision MAME transcription.
// usage: snr_cem <scenario: music|full|cal|mixed> <seeds> <seconds>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <random>
#include <string>
#include <array>
#include "cem_ref.h"
#include "cem_fix.h"

static double volt(int code) { return (double)code * (8.0 / 4096.0) - 4.0; }
static int cv2code(double cv) { int c = (int)lround((cv + 4.0) * 512.0); return c < 0 ? 0 : (c > 4095 ? 4095 : c); }

static void apply(cem_ref &r, int reg, int code) {
    double v = volt(code);
    switch (reg) {
    case 0: r.set_vco_freq_cv(v); break;
    case 1: r.set_final_gain_cv(v); break;
    case 2: r.set_filt_res_cv(v); break;
    case 3: r.set_filt_freq_cv(v); break;
    case 4: r.set_mixer_balance_cv(v); break;
    case 5: r.set_mod_amount_cv(v); break;
    case 6: r.set_pulse_width_cv(v); break;
    case 7: r.set_wave_select_cv(v); break;
    }
}

int main(int argc, char **argv) {
    std::string sc = argc > 1 ? argv[1] : "music";
    int seeds = argc > 2 ? atoi(argv[2]) : 3;
    double secs = argc > 3 ? atof(argv[3]) : 4.0;
    const int V = 6;
    double worst_all = 1e9, worst_seg = 1e9, worst_err = -999;
    for (int seed = 1; seed <= seeds; seed++) {
        std::mt19937 rng(seed * 7919 + (int)sc[0]);
        auto rnd = [&](double a, double b) { return a + (b - a) * (rng() / 4294967296.0); };
        cem_fix fx(V);
        std::vector<cem_ref> rf(V, cem_ref(false));
        long nframes = (long)(secs * 40000.0);
        std::vector<double> se(V, 0), sr(V, 0), segE(V, 0), segR(V, 0);
        std::vector<double> segworst(V, 1e9), errmax(V, -999.0);
        std::vector<int> codes(V * 8, 2048); std::vector<int> firstbad(V, -1);
        long seg = 20000;   // 0.5 s
        // initial controls (via the FIFO like the board)
        std::vector<std::array<int,3>> pend;
        auto rand_ctl = [&](int v, int reg, bool init) {
            int code;
            std::string s = sc == "mixed" ? (seed % 2 ? "music" : "full") : sc;
            if (s == "full") code = rng() & 0xFFF;
            else if (s == "wide" || s == "osc") {          // every register uniform over its datasheet range; wide: res < 3.5, osc: res > 3.7
                if (reg == 2) code = s == "wide" ? (int)(rng() % 3175) : 3000 + (int)(rng() % 1096);
                else if (reg == 3) code = 512 + (int)(rng() % 3584);
                else code = rng() & 0xFFF;
            }
            else if (s == "cal") {
                double cv;
                switch (reg) {
                case 0: cv = rnd(-3.0, 1.5); break;
                case 1: cv = rnd(1.0, 4.0); break;
                case 2: cv = rnd(1.9, 4.0); break;      // res > 3 : calibrating the filter
                case 3: cv = rnd(-2.0, 2.0); break;
                case 4: cv = rnd(-1.0, 1.0); break;
                case 5: cv = rnd(-0.5, 0.5); break;
                case 6: cv = rnd(0.2, 1.8); break;
                default: { static const double w[4] = {0.0, 1.2, 3.0, -0.4}; cv = w[rng() % 4]; }
                }
                code = cv2code(cv);
            } else {   // music
                double cv;
                switch (reg) {
                case 0: cv = rnd(-2.0, 1.5); break;
                case 1: cv = (rng() % 4 == 0) ? rnd(0, 1.5) : rnd(1.5, 4.0); break;
                case 2: cv = (rng() % 3 == 0) ? rnd(1.0, 2.2) : rnd(-0.5, 1.0); break;
                case 3: cv = rnd(-1.5, 2.5); break;
                case 4: cv = rnd(-1.0, 1.0); break;
                case 5: cv = (rng() % 2) ? rnd(-1, 0) : rnd(0, 3.8); break;
                case 6: cv = rnd(0.2, 1.8); break;
                default: { static const double w[5] = {-0.35, 1.2, 3.0, 0.0, 2.0}; cv = w[rng() % 5]; }
                }
                code = cv2code(cv);
            }
            if (getenv("NOMOD") && reg == 5) code = 1024;
            if (getenv("NORES") && reg == 2) code = 2048;
            if (getenv("NOPW") && reg == 6) code = 3072;
            fx.push(v, reg, code); pend.push_back({v, reg, code});
        };
        for (int v = 0; v < V; v++) for (int r = 0; r < 8; r++) rand_ctl(v, r, true);
        // reset state of both models = all CVs 0 (device_reset); the fix model initialises through its init jobs
        for (long f = 0; f < nframes; f++) {
            // random control events (about one every 2 ms over the whole chip)
            if (rng() % 80 == 0) rand_ctl(rng() % V, rng() % 8, false);
            int ext = getenv("NOEXT") ? 0 : (int)((rng() & 0x3FFF)) - 0x2000;           // +-0.25
            // fix-model frame (cycle-free path: emulate the frame start at its own pace)
            // run clocks until the frame has been processed: use clk() with a frame's worth of clocks
            for (int c = 0; c < cemgen::FS_DIV; c++) fx.clk(false, 0, 0, 0, ext, false, false);
            // the ref sees the same frame: sample, then apply the job popped by this frame
            for (int v = 0; v < V; v++) {
                if (f < 1024 / cemgen::FS_DIV + 1) {}
                double noise = (double)fx.R[v][cemgen::R_NSE] / (double)(1 << 30);
                double o = rf[v].sample(ext / 32768.0, noise);
                double fxo = (double)fx.R[v][cemgen::R_OUT] / (double)(1 << 30);
                if (getenv("BADLOG") && firstbad[v] < 0 && f > 100 && fabs(fxo - o) > 0.05) { firstbad[v] = f; printf("seed %d v%d first |err|>0.05 at frame %d: ref % .4f fix % .4f ; codes:", seed, v, (int)f, o, fxo); for (int r = 0; r < 8; r++) printf(" %d", codes[v * 8 + r]); printf("\n"); }
                if (f > 1024 / cemgen::FS_DIV + 8 * V + 64) {
                    double e = fxo - o;
                    se[v] += e * e; sr[v] += o * o; segE[v] += e * e; segR[v] += o * o;
                }
            }
            if (fx.job_valid) { apply(rf[fx.job_v], fx.job_r, fx.job_code); codes[fx.job_v * 8 + fx.job_r] = fx.job_code; }
            if ((f + 1) % seg == 0) {
                for (int v = 0; v < V; v++) {
                    double rms = sqrt(segR[v] / seg), erms = sqrt(segE[v] / seg);
                    if (getenv("SEGLOG") && atoi(getenv("SEGLOG")) == v) { printf("  seg %ld rms %.4g err %.4g snr %.1f codes:", f / seg, rms, erms, 10 * log10(segR[v] / (segE[v] + 1e-30))); for (int r = 0; r < 8; r++) printf(" %d", codes[v * 8 + r]); printf("\n"); }
                    if (20 * log10(erms + 1e-30) > errmax[v]) errmax[v] = 20 * log10(erms + 1e-30);
                    if (rms >= 0.003) { double snr = 10 * log10(segR[v] / (segE[v] + 1e-30)); if (snr < segworst[v]) segworst[v] = snr; }
                    segE[v] = segR[v] = 0;
                }
            }
        }
        printf("seed %d:", seed);
        for (int v = 0; v < V; v++) {
            double snr = sr[v] > 1e-9 ? 10 * log10(sr[v] / (se[v] + 1e-30)) : 999.0;
            printf("  v%d %6.1f/%6.1f/%6.1f", v, snr, segworst[v] > 1e8 ? 999.0 : segworst[v], errmax[v]); if (errmax[v] > worst_err) worst_err = errmax[v];
            if (snr < worst_all) worst_all = snr;
            if (segworst[v] < worst_seg) worst_seg = segworst[v];
        }
        printf("\n");
        fflush(stdout);
    }
    printf("scenario %s: worst whole-run SNR %.1f dB | worst 0.5 s segment SNR (segments >= -50 dBFS rms) %.1f dB | worst 0.5 s error level %.1f dBFS\n", sc.c_str(), worst_all, worst_seg, worst_err);
    return 0;
}
