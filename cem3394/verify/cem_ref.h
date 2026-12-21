// cem_ref.h -- double-precision, line-for-line transcription of MAME's CEM3394 voice.
//
// Sources (MAME src/devices/sound): cem3394.cpp (Aaron Giles, m1macrophage), va_vco.cpp, va_vcf.cpp, va_vca.cpp
// (m1macrophage, Olivier Galibert), flt_rc.cpp (Derrick Renaud, Couriersud). All BSD-3-Clause.
// This is the TRUTH the fixed-point model is measured against. float -> double throughout, except where MAME's
// own result is a float that is then used as a gain (compute_db_volume returns sound_stream::sample_t == float).
//
// Differences from the MAME graph (all listed in REPORT.md):
//   * MAME's stream graph runs the VCO at the machine rate and the VCF at max(96 kHz, machine rate), with stream
//     resampling in between. Here every stage runs at one rate Fs (default clk/1000 = 40 kHz).
//   * va_lpf4's input noise (machine().rand()) is an argument, so a run is reproducible and the fixed-point model
//     can be given the identical sequence.
//   * Oscillator sync (va_vco SYNC_TYPE_*) is not used by cem3394 and is not transcribed.
//   * The sound_stream plumbing (stream_alloc, route gains) is flattened into direct sums; route gains are the
//     values cem3394.cpp programs with set_route_gain().
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <limits>

struct cem_ref {
    // ---- external components (sente6vb.cpp) ----
    double Fs = 40000.0;
    double r_vco = 301e3, c_vco = 2e-9, c_vcf = 33e-9, c_ac = 10e-6;
    static constexpr double R_AC = 11e3;

    static constexpr double PULSE_VOLUME = 0.25;
    double SAWTOOTH_VOLUME, TRIANGLE_VOLUME, EXTERNAL_VOLUME;

    // ---- cem3394_device state ----
    double vco_zero_freq, filter_zero_freq;
    double vco_freq_cv, mod_amount_cv, wave_select_cv, pulse_width_cv, mixer_balance_cv, filt_res_cv, filt_freq_cv, final_gain_cv;
    bool tri = false, saw = false;
    double vco_frequency = 500.0, pulse_width = 0, volume = 0, mixer_internal = 0, mixer_external = 0;
    double filter_frequency = 1300, filter_modulation = 0, filter_resonance = 0;
    // route gains (set_route_gain calls in cem3394.cpp)
    double g_tri = 0, g_ramp = 0, g_pulse = 0, g_ext = 0, g_filtfm = 0;
    double filt_freq_value = 1300;     // va_const m_filt_freq
    double vca_gain = 1.0;             // va_vca m_fixed_gain

    // ---- va_vco ----
    double v_freq_ctrl, v_freq = 10.0, v_pw_ctrl, v_pw = 0.5, v_step = 0, v_phase = 0;
    double ramp_corr = 0, pulse_corr = 0, tri_corr = 0;

    // ---- va_lpf4 ----
    double f_fc = 0, f_res = 0;
    struct stage_t { double alpha = 1, beta = 0, state = 0; } stages[4];
    double alpha0 = 1, G4 = 1, gain_comp_scale = 1;
    double input_gain = 1, gain_comp = 0.2, drive = 1.0;

    // ---- flt_rc (AC highpass) ----
    double rc_k = 0, rc_mem = 0;

    static double nanv() { return std::numeric_limits<double>::quiet_NaN(); }
    static double fpmod1(double x) { if (x < 0.0 || x >= 1.0) x -= std::floor(x); return x; }

    explicit cem_ref(bool do_reset = true) { init(do_reset); }

    void init(bool do_reset) {
        SAWTOOTH_VOLUME = PULSE_VOLUME * (double)1.27f;
        TRIANGLE_VOLUME = SAWTOOTH_VOLUME * (double)1.27f;
        EXTERNAL_VOLUME = PULSE_VOLUME;
        vco_zero_freq = 1.3 / (5.0 * r_vco * c_vco);
        filter_zero_freq = 4.3E-5 / c_vcf;
        vco_freq_cv = mod_amount_cv = wave_select_cv = pulse_width_cv = mixer_balance_cv = filt_res_cv = filt_freq_cv = final_gain_cv = nanv();
        v_freq_ctrl = nanv(); v_pw_ctrl = nanv();
        rc_k = 1.0 - std::exp(-1 / (R_AC * c_ac) / Fs);                 // flt_rc recalc(), HIGHPASS
        recalc_filter();                                                 // va_lpf4 device_start()
        if (!do_reset) { vca_gain = 0; v_pw = 0; return; }   // harness: the fixed model applies the reset values through its init jobs
        // device_reset()
        set_vco_freq_cv(0.0); set_mod_amount_cv(0.0); set_wave_select_cv(0.0); set_pulse_width_cv(0.0);
        set_mixer_balance_cv(0.0); set_filt_res_cv(0.0); set_filt_freq_cv(0.0); set_final_gain_cv(0.0);
    }

    // ================= cem3394.cpp control voltage setters =================
    static double compute_db(double voltage) {
        if (voltage >= 4.0) return 0.0;
        else if (voltage <= 0.0) return 90.0;
        else if (voltage >= 2.5) return (4.0 - voltage) * (1.0 / 1.5) * 20.0;
        else {
            double temp = 20.0 * std::pow(2.0, 2.5 - voltage);
            if (temp > 90.0) return 90.0; else return temp;
        }
    }
    static double compute_db_volume(double voltage) { return (double)powf(0.891251f, (float)compute_db(voltage)); }

    void set_vco_freq_cv(double cv) {
        if (cv == vco_freq_cv) return;
        vco_freq_cv = cv;
        vco_frequency = vco_zero_freq * std::pow(2.0, -cv * (1.0 / 0.75));
        set_freq_ctrl(vco_frequency);
    }
    void set_mod_amount_cv(double cv) {
        if (cv == mod_amount_cv) return;
        mod_amount_cv = cv;
        if (cv < 0.01) filter_modulation = 0;
        else if (cv > 3.5) filter_modulation = 1.98;
        else filter_modulation = 1.98 * (cv - 0.01) / (3.5 - 0.01);
        g_filtfm = 0.5 * filter_modulation;
    }
    void set_wave_select_cv(double cv) {
        if (cv == wave_select_cv) return;
        wave_select_cv = cv;
        tri = (cv >= -0.5 && cv < 1.9);
        saw = (cv >= 0.35);
        update_osc_mix();
    }
    void set_pulse_width_cv(double cv) {
        if (cv == pulse_width_cv) return;
        pulse_width_cv = cv;
        pulse_width = std::clamp(0.5 * cv, 0.0, 1.0);
        set_pw_ctrl(pulse_width);
    }
    void set_mixer_balance_cv(double cv) {
        if (cv == mixer_balance_cv) return;
        mixer_balance_cv = cv;
        if (cv >= 0.0) {
            mixer_internal = compute_db_volume(3.55 - cv);
            mixer_external = compute_db_volume(3.55 + 0.45 * (cv * 0.25));
        } else {
            mixer_internal = compute_db_volume(3.55 - 0.45 * (cv * 0.25));
            mixer_external = compute_db_volume(3.55 + cv);
        }
        g_pulse = PULSE_VOLUME * mixer_internal;
        update_osc_mix();
        g_ext = EXTERNAL_VOLUME * mixer_external;
    }
    void set_filt_res_cv(double cv) {
        if (cv == filt_res_cv) return;
        filt_res_cv = cv;
        if (cv < 0.0) filter_resonance = 0.0; else filter_resonance = 4.0 * cv / 2.5;
        set_fixed_res_cv(filter_resonance);
    }
    void set_filt_freq_cv(double cv) {
        if (cv == filt_freq_cv) return;
        filt_freq_cv = cv;
        filter_frequency = filter_zero_freq * std::pow(2.0, -cv * (1.0 / 0.375));
        filt_freq_value = filter_frequency;
    }
    void set_final_gain_cv(double cv) {
        if (cv == final_gain_cv) return;
        final_gain_cv = cv;
        volume = compute_db_volume(cv);
        vca_gain = volume;
    }
    void update_osc_mix() {
        g_tri = tri ? (TRIANGLE_VOLUME * mixer_internal) : 0;
        g_ramp = saw ? (SAWTOOTH_VOLUME * mixer_internal) : 0;
    }
    double vco_freq() const { return vco_frequency; }
    double filt_res() const { return filter_resonance; }
    double filt_freq() const { return filter_frequency; }
    double final_gain() const { return volume; }

    // ================= va_vco =================
    void set_freq_ctrl(double f) {
        if (f == v_freq_ctrl) return;
        v_freq_ctrl = f; v_freq = f; v_step = v_freq / Fs;
    }
    void set_pw_ctrl(double p) {
        if (p == v_pw_ctrl) return;
        v_pw_ctrl = p; v_pw = p;
    }
    double poly_blep(double phase) const {
        double val = 0;
        if (phase < v_step) { double t = phase / v_step; val = t - 0.5 * t * t - 0.5; }
        else if (phase > 1.0 - v_step) { double t = (phase - 1.0) / v_step; val = t + 0.5 * t * t + 0.5; }
        return val;
    }
    double poly_blamp(double phase) const {
        double y = 0.0;
        if (0.0 <= phase && phase < 2.0 * v_step) {
            const double x = phase / v_step;
            const double u = 2.0 - x;
            const double u2 = u * u;
            y -= u * u2 * u2;
            if (phase < v_step) {
                const double v = 1.0 - x;
                const double v2 = v * v;
                y += 4.0 * v * v2 * v2;
            }
        }
        return y * v_step / 15.0;
    }
    static double ramp_wave(double phase) { return 2.0 * phase - 1.0; }
    static double tri_wave(double phase) { return 1.0 - 2.0 * std::fabs(ramp_wave(phase)); }
    double pulse_wave(double phase) const {                 // m_pulse_dc_comp = true
        double wave = (phase < v_pw) ? 1.0 : -1.0;
        wave -= v_pw + v_pw - 1.0;
        return wave;
    }
    double tripulse_reset_phase(double osc) const { return fpmod1(osc + 0.5 * v_pw); }
    double tripulse_flip_phase(double osc) const { return fpmod1(osc + 1.0 - 0.5 * v_pw); }
    double tripulse_wave(double phase) const { return pulse_wave(tripulse_reset_phase(phase)); }
    bool will_wrap(double phase) const { return phase > 1.0 - v_step; }
    double tritop_phase(double osc) const { return fpmod1(osc + 0.5); }

    // one VCO sample: returns ramp, pulse, triangle (all [-1,1]-scaled as configured: defaults)
    void vco_sample(double &ramp_o, double &pulse_o, double &tri_o) {
        const double RAMP_RESET_JUMP = -2.0, PULSE_RESET_JUMP = 2.0, PULSE_FLIP_JUMP = -2.0;
        const double old_phase = v_phase;
        // ramp
        {
            double current = 0, next = 0;
            if (will_wrap(old_phase)) {                    // reset: disc_phase = old_phase
                current += RAMP_RESET_JUMP * poly_blep(old_phase);
                next += RAMP_RESET_JUMP * poly_blep(fpmod1(old_phase + v_step));
            }
            ramp_o = ramp_wave(old_phase) + ramp_corr + current;
            ramp_corr = next;
        }
        // pulse, triangle derived (m_pulse_tri = true)
        {
            double current = 0, next = 0;
            const double rp = tripulse_reset_phase(old_phase), fp = tripulse_flip_phase(old_phase);
            if (will_wrap(rp)) {
                current += PULSE_RESET_JUMP * poly_blep(rp);
                next += PULSE_RESET_JUMP * poly_blep(fpmod1(rp + v_step));
            }
            if (will_wrap(fp)) {
                current += PULSE_FLIP_JUMP * poly_blep(fp);
                next += PULSE_FLIP_JUMP * poly_blep(fpmod1(fp + v_step));
            }
            double pulse = tripulse_wave(old_phase);
            pulse += pulse_corr + current;
            pulse_corr = next;
            pulse_o = pulse;
        }
        // triangle
        {
            const double TOP = 1.0, BOTTOM = -1.0;
            double current = 0, next = 0;
            if (will_wrap(old_phase)) {                    // reset (bottom corner)
                current += BOTTOM * poly_blamp(1.0 - old_phase);
                next += BOTTOM * poly_blamp(fpmod1(old_phase + v_step));
            }
            const double tp = tritop_phase(old_phase);
            if (will_wrap(tp)) {                           // flip (top corner)
                current += TOP * poly_blamp(1.0 - tp);
                next += TOP * poly_blamp(fpmod1(tp + v_step));
            }
            double triangle = tri_wave(old_phase) + tri_corr + current;
            tri_corr = next;
            tri_o = triangle;
        }
        v_phase = fpmod1(v_phase + v_step);
    }

    // ================= va_lpf4 =================
    void recalc_res() {
        alpha0 = 1.0 / (1.0 + f_res * G4);
        gain_comp_scale = 1.0 + gain_comp * f_res;
    }
    void set_fixed_res_cv(double r) {
        if (r == f_res) return;
        f_res = r; recalc_res();
    }
    void recalc_filter() {
        const double sample_rate = Fs;
        const double T = 1.0 / sample_rate;
        const double w = 2 * M_PI * f_fc;
        const double w_max = 2 * M_PI * std::min(0.75 * sample_rate / 2.0, 16000.0);
        double g = 0;
        if (w <= w_max) g = std::tan(w * T / 2);
        else g = std::tan(w_max * T / 2) / w_max * w;
        const double gp1 = 1 + g;
        const double G = g / gp1;
        const double G2 = G * G;
        G4 = G2 * G2;
        recalc_res();
        for (auto &st : stages) st.alpha = G;
        stages[0].beta = G2 * G / gp1;
        stages[1].beta = G2 / gp1;
        stages[2].beta = G / gp1;
        stages[3].beta = 1.0 / gp1;
    }
    double process_sample(double s, double noise) {
        double sigma = 0;
        for (auto &st : stages) sigma += st.beta * st.state;
        double x = s * input_gain;
        x += noise;                                          // 0.000001 * noise in MAME; caller scales
        x *= drive;
        x *= gain_comp_scale;
        double u = (x - f_res * sigma) * alpha0;
        u = std::tanh(u);
        for (auto &st : stages) {
            const double vn = (u - st.state) * st.alpha;
            u = vn + st.state;
            st.state = vn + u;
        }
        return u / drive;
    }

    // ================= one output sample =================
    // ext: external input stream sample (float, +-0.5 typical); noise: the va_lpf4 noise term (already x 1e-6)
    double sample(double ext, double noise) {
        double ramp, pulse, triw;
        vco_sample(ramp, pulse, triw);
        const double vcf_audio = triw * g_tri + ramp * g_ramp + pulse * g_pulse + ext * g_ext;
        // filt_fm VCA: gain = filt_freq, audio = triangle * mod_gain ; summed with filt_freq into the VCF freq input
        const double filt_fm = filt_freq_value * (triw * g_filtfm);
        const double fc = filt_freq_value + filt_fm;
        if (fc != f_fc) { f_fc = fc; recalc_filter(); }
        const double filtered = process_sample(vcf_audio, noise);
        // ac_couple HIGHPASS
        const double acout = filtered - rc_mem;
        rc_mem += (filtered - rc_mem) * rc_k;
        return vca_gain * acout;                              // va_vca: gain * (plus - 0)
    }
};
