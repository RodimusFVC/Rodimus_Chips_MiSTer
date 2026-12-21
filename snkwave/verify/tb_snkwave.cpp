// tb_snkwave.cpp - snkwave (RTL, Verilator) against MAME's snkwave_device (ref_snkwave.h).
// usage: Vsnkwave rand <steps> <seed>    per-clock lockstep vs cs0 (CLOCK_SHIFT 0): state + output every clock
//        Vsnkwave rand8 <samples> <seed> MAME's real samples (cs8, 256 clocks box-filtered) = sum of RTL clocks
//        Vsnkwave fff                    directed: freq 0xFFF holds the counter at 0xFFF and stops the step (A2003)
// exit 0 = no mismatch.
// Deliberate differences (README): freq 0xFFF (MAME freezes counter + position; the A2003 counter runs on to 0xFFF and
// holds: the reference counter is re-synced when freq leaves 0xFFF), MAME's zeroed backward half before the first W
// write (compared only once all four W registers are written).
#include "Vsnkwave.h"
#include "verilated.h"
#include "ref_snkwave.h"
#include <cstdio>
#include <cstdlib>
#include <random>

static Vsnkwave t;
#define R(x) (t.snkwave__DOT__##x)                // --public-flat-rw (Verilator 4.204)

static void edge(int ce, int wr = 0, int a = 0, int din = 0)
{
    t.ce = ce; t.wr = wr; t.a = a; t.din = din; t.eval();
    t.clk = 1; t.eval(); t.clk = 0; t.wr = 0; t.ce = 0; t.eval();
}

static void reset() { t.rst = 1; edge(0); t.rst = 0; t.eval(); }

static unsigned freq() { return (R(f1) << 6) | R(f2); }

// MAME's waveform value for the RTL's DAC code at a given CLOCK_SHIFT (forward s << k, backward ~(s << k))
static int16_t val(unsigned d, int shift)
{
    int k = 12 - shift;
    return d >= 8 ? (int16_t)((d - 8) << k) : (int16_t)~((7 - d) << k);
}

// the waveform MAME holds for the RTL's W registers (entry i, CLOCK_SHIFT 0)
static int16_t rtl_wave(int i)
{
    unsigned wv = R(wv);
    auto smp = [&](int n) { unsigned q = (wv >> (6 * (n >> 1))) & 0x3F; return (n & 1) ? (q & 7) : (q >> 3); };
    return i < 8 ? (int16_t)(smp(i) << 12) : (int16_t)~(smp(15 - i) << 12);
}

static int rand_mode(long steps, unsigned seed)
{
    std::mt19937 rng(seed);
    auto ref = new cs0::snkwave_device;
    reset();
    long bad = 0, nsteps = 0, wraps = 0, fff_eps = 0, writes[8] = {}, rsts = 0;
    auto wr = [&](int a, int d) {
        unsigned was = ref->m_frequency;
        edge(0, 1, a, d);
        writes[a]++;
        if (a >= 2) ref->snkwave_w(a - 2, d);
        if (was == 0xFFF && ref->m_frequency != 0xFFF) ref->m_counter = R(cnt);    // A2003 hold: re-sync
        if (was != 0xFFF && ref->m_frequency == 0xFFF) fff_eps++;
    };
    auto init = [&]() { for (int a = 2; a <= 7; a++) wr(a, rng() & 0xFF); };
    init();
    auto miss = [&](long n, const char *what, long r, long m) {
        if (bad < 10) printf("step %ld: %s rtl %lX ref %lX (freq %03X cnt %03X step %u)\n", n, what, r, m, freq(), R(cnt), R(step));
        bad++;
    };
    for (long n = 0; n < steps; n++) {
        if (rng() % 2000000 == 0) { reset(); delete ref; ref = new cs0::snkwave_device; init(); rsts++; }
        if (rng() % 64 == 0) {
            unsigned r = rng() % 16, a, d = rng() & 0xFF;
            if (r < 5)       { a = 2; if (rng() % 2) d = 0xFC | (d & 3); }      // F1, often the fast top range
            else if (r < 8)  { a = 3; if (rng() % 4 == 0) d |= 0x3F; }          // F2, sometimes 0x3F (0xFFF with F1 FC)
            else if (r < 15) a = 4 + rng() % 4;                                 // W3-W6
            else             a = rng() % 2;                                     // AY decode slots: ignored
            wr(a, d);
        }
        bool hold = ref->m_frequency == 0xFFF;
        if (freq() != ref->m_frequency) miss(n, "freq", freq(), ref->m_frequency);
        if (R(step) != (unsigned)ref->m_waveform_position) miss(n, "step/position", R(step), ref->m_waveform_position);
        if (!hold && R(cnt) != ref->m_counter) miss(n, "counter", R(cnt), ref->m_counter);
        for (int i = 0; i < 16; i++)
            if (rtl_wave(i) != ref->m_waveform[i]) { miss(n, "waveform entry", i, ref->m_waveform[i]); break; }
        unsigned d = t.dout;
        ref->st.put = false;
        ref->sound_stream_update(ref->st);
        if (hold) {
            if (ref->st.put) miss(n, "MAME wrote a sample at freq FFF", 0, 1);
        } else if (!ref->st.put || ref->st.v != val(d, 0)) miss(n, "output", val(d, 0), ref->st.v);
        unsigned s0 = R(step);
        edge(1);
        if (R(step) != s0) { nsteps++; wraps += R(step) == 0; }
        if (hold && R(step) != s0) miss(n, "RTL stepped at freq FFF", R(step), s0);
    }
    printf("snkwave lockstep (cs0): %ld clocks seed %u, %ld steps (%ld wraps), %ld freq-FFF episodes, %ld resets, "
           "writes F1 %ld F2 %ld W %ld ignored %ld, mismatches %ld\n", steps, seed, nsteps, wraps, fff_eps, rsts,
           writes[2], writes[3], writes[4] + writes[5] + writes[6] + writes[7], writes[0] + writes[1], bad);
    delete ref;
    return bad ? 1 : 0;
}

static int rand8_mode(long samples, unsigned seed)
{
    std::mt19937 rng(seed);
    auto ref = new cs8::snkwave_device;
    reset();
    auto wr = [&](int a, int d) {
        if (a == 3 && R(f1) == 0x3F) d &= ~1;               // never 0xFFF here (MAME returns early: no sample)
        if (a == 2 && (d >> 2) == 0x3F && R(f2) == 0x3F) d &= ~4;
        edge(0, 1, a, d);
        ref->snkwave_w(a - 2, d);
    };
    for (int a = 2; a <= 7; a++) wr(a, rng() & 0xFF);
    long bad = 0, nonzero = 0;
    for (long n = 0; n < samples; n++) {
        if (rng() % 4 == 0) {
            int a = 2 + rng() % 6, d = rng() & 0xFF;
            if (a == 2 && rng() % 2) d = 0xF0 | (d & 0xF);
            wr(a, d);
        }
        if (R(cnt) != ref->m_counter || R(step) != (unsigned)ref->m_waveform_position || freq() != ref->m_frequency) {
            if (bad < 10) printf("sample %ld: state rtl cnt %03X step %u freq %03X ref %03X %d %03X\n", n, R(cnt), R(step),
                                 freq(), ref->m_counter, ref->m_waveform_position, ref->m_frequency);
            bad++;
        }
        int16_t sum = 0;
        for (int c = 0; c < (1 << cs8::snkwave_device::CLOCK_SHIFT); c++) { sum += val(t.dout, 8); edge(1); }
        ref->st.put = false;
        ref->sound_stream_update(ref->st);
        if (!ref->st.put || ref->st.v != sum) {
            if (bad < 10) printf("sample %ld: rtl sum %d ref %d\n", n, sum, ref->st.v);
            bad++;
        }
        nonzero += sum != 0;
    }
    printf("snkwave samples (cs8, CLOCK_SHIFT %u): %ld samples seed %u, %ld non-zero, mismatches %ld\n",
           cs8::snkwave_device::CLOCK_SHIFT, samples, seed, nonzero, bad);
    delete ref;
    return bad ? 1 : 0;
}

static int fff_mode()
{
    long bad = 0;
    auto chk = [&](const char *what, long got, long exp) {
        if (got != exp) { printf("fff: %s got %lX expected %lX\n", what, got, exp); bad++; }
    };
    reset();
    for (int a = 4; a <= 7; a++) edge(0, 1, a, 0x35 + a);
    edge(0, 1, 2, 0xF0 << 0);                                // F1 = 0x3C
    edge(0, 1, 3, 0x0F);                                     // freq = 0xF0F
    for (int i = 0; i < 1000; i++) edge(1);
    unsigned c0 = R(cnt);
    edge(0, 1, 2, 0xFC); edge(0, 1, 3, 0x3F);                // freq = 0xFFF mid-count
    chk("freq", freq(), 0xFFF);
    unsigned s0 = R(step), d0 = t.dout;
    long seen_fff = -1;
    for (int i = 0; i < 8192; i++) {
        edge(1);
        if (R(step) != s0) { chk("step frozen", R(step), s0); break; }
        if (t.dout != d0) { chk("dout constant", t.dout, d0); break; }
        if (seen_fff < 0 && R(cnt) == 0xFFF) seen_fff = i;
        if (seen_fff >= 0 && R(cnt) != 0xFFF) { chk("counter holds 0xFFF", R(cnt), 0xFFF); break; }
    }
    chk("counter reached 0xFFF after (0xFFF - c0) clocks", seen_fff, (long)(0xFFF - c0 - 1));
    edge(0, 1, 3, 0x00);                                     // freq = 0xFC0
    edge(1);
    chk("first clock after leaving 0xFFF: load", R(cnt), 0xFC0);
    chk("first clock after leaving 0xFFF: step", R(step), (s0 + 1) & 15);
    for (int i = 0; i < 0x40; i++) edge(1);
    chk("next step after 0x40 clocks", R(step), (s0 + 2) & 15);
    printf("snkwave fff (A2003 hold): counter from %03X reached 0xFFF after %ld clocks, step held at %u for 8192 clocks, "
           "resumed on leaving 0xFFF; mismatches %ld\n", c0, seen_fff, s0, bad);
    return bad ? 1 : 0;
}

int main(int argc, char **argv)
{
    std::string mode = argc > 1 ? argv[1] : "rand";
    long n = argc > 2 ? atol(argv[2]) : 1000000;
    unsigned seed = argc > 3 ? atoi(argv[3]) : 1;
    t.clk = 0; t.rst = 0; t.ce = 0; t.wr = 0; t.a = 0; t.din = 0; t.eval();
    if (mode == "rand")  return rand_mode(n, seed);
    if (mode == "rand8") return rand8_mode(n, seed);
    if (mode == "fff")   return fff_mode();
    printf("usage: Vsnkwave rand|rand8 <n> <seed> | fff\n");
    return 2;
}
