// ref_selftest: the generated MAME reference (ay8910_ref.h) against values worked out by hand from ay8910.cpp.
// Checks the reference itself (and the shim), before it is used as the lockstep oracle.
#include "ay_bench.h"

static int fails = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void wr(AyRef &a, int r, int v) { a.addr(r); a.data(v); }
static int rd(AyRef &a, int r) { a.addr(r); return a.read(); }
static void ticks(AyRef &a, int n) { for (int i = 0; i < n; i++) a.tick(); }

int main()
{
    CHECK(std::string(AY_REF_CPP_MD5) == "c0eaad9790dce46f7a755551c8ed99b7", "ay8910.cpp md5 %s", AY_REF_CPP_MD5);
    CHECK(std::string(AY_REF_H_MD5) == "f3ab89f27a16cef60f514a373fd1558a", "ay8910.h md5 %s", AY_REF_H_MD5);

    AyCfg c;
    AyRef a; a.start(c);
    ay8910_device &d = *a.R;

    // reset: chip not selected -> reads 0xFF, data writes ignored
    CHECK(a.read() == 0xff, "read after reset %02x", a.read());
    a.data(0x55);
    CHECK(d.m_regs[0] == 0, "data write while inactive must be ignored");
    // envelope after reset = set_shape(0): step 15, attack 0, hold 1, alternate 0, holding 0
    CHECK(d.m_envelope[0].step == 15 && d.m_envelope[0].attack == 0 && d.m_envelope[0].hold == 1 &&
          d.m_envelope[0].alternate == 0 && d.m_envelope[0].holding == 0 && d.m_envelope[0].volume == 15, "envelope reset state");
    CHECK(d.m_rng == 1, "rng reset 1");

    // AY-3-8910 read-back masks
    static const u8 mask[16] = { 0xff,0x0f,0xff,0x0f,0xff,0x0f,0x1f,0xff,0x1f,0x1f,0x1f,0xff,0xff,0x0f,0xff,0xff };
    for (int r = 0; r < 16; r++) { if (r == 7) continue; wr(a, r, 0xff); CHECK(rd(a, r) == mask[r], "8910 mask r%d %02x", r, rd(a, r)); }
    // upper nibble != 0: chip deselected, latch unchanged
    a.addr(0x23);
    CHECK(!d.m_active && d.m_register_latch == 15, "address 0x23 deselects, latch kept (%d)", d.m_register_latch);
    CHECK(a.read() == 0xff, "deselected read 0xFF");

    // AY-3-8912 / YM2149: no masks
    { AyCfg c2; c2.kind = K_AY8912; AyRef b; b.start(c2); wr(b, 1, 0xff); CHECK(rd(b, 1) == 0xff, "8912 unmasked"); wr(b, 13, 0xff); CHECK(rd(b, 13) == 0xff, "8912 r13 unmasked"); }
    { AyCfg c2; c2.kind = K_YM2149; AyRef b; b.start(c2); wr(b, 8, 0xff); CHECK(rd(b, 8) == 0xff, "ym unmasked"); }

    // tone period 0 acts as 1: output toggles every sample
    a.reset(); wr(a, 7, 0x3e); wr(a, 0, 0); wr(a, 1, 0);
    { int t = 0; for (int i = 0; i < 8; i++) { int o = d.m_tone[0].output; a.tick(); t += d.m_tone[0].output != o; } CHECK(t == 8, "period 0 toggles every sample (%d)", t); }
    wr(a, 0, 1);
    { int t = 0; for (int i = 0; i < 8; i++) { int o = d.m_tone[0].output; a.tick(); t += d.m_tone[0].output != o; } CHECK(t == 8, "period 1 toggles every sample (%d)", t); }
    // period 5: toggle every 5 samples, count runs 0..4
    a.reset(); wr(a, 0, 5);
    { int t = 0; for (int i = 0; i < 50; i++) { int o = d.m_tone[0].output; a.tick(); t += d.m_tone[0].output != o; } CHECK(t == 10, "period 5: 10 toggles in 50 (%d)", t); }
    // lowering the period below the count: count 100 -> period 3: (101 / 3) = 33 toggles (odd) -> output flips, count 2
    a.reset(); wr(a, 0, 200); ticks(a, 100);
    CHECK(d.m_tone[0].count == 100, "count 100 (%d)", d.m_tone[0].count);
    { int o = d.m_tone[0].output; int dc = d.m_tone[0].duty_cycle; wr(a, 0, 3); a.tick();
      CHECK(d.m_tone[0].count == 2 && d.m_tone[0].output == (o ^ 1) && d.m_tone[0].duty_cycle == ((dc - 33) & 31), "multi-subtract: count %d out %d", d.m_tone[0].count, d.m_tone[0].output); }
    // count 100 -> period 50: 101 / 50 = 2 toggles (even): output unchanged, count 1
    a.reset(); wr(a, 0, 200); ticks(a, 100);
    { int o = d.m_tone[0].output; wr(a, 0, 50); a.tick(); CHECK(d.m_tone[0].count == 1 && d.m_tone[0].output == o, "two subtractions: count %d", d.m_tone[0].count); }

    // noise: period 0 = 1: prescaler toggles every sample, LFSR shifts every 2nd; first shift 1 -> 0x10000
    a.reset(); wr(a, 6, 0);
    a.tick(); CHECK(d.m_prescale_noise == 1 && d.m_rng == 1, "noise tick 1");
    a.tick(); CHECK(d.m_prescale_noise == 0 && d.m_rng == 0x10000, "noise tick 2 rng %x", d.m_rng);
    a.reset(); wr(a, 6, 1); a.tick(); a.tick(); CHECK(d.m_rng == 0x10000, "noise period 1 same as 0");
    a.reset(); wr(a, 6, 3); ticks(a, 5); CHECK(d.m_rng == 1 && d.m_prescale_noise == 1, "period 3: no shift in 5");
    ticks(a, 1); CHECK(d.m_rng == 0x10000, "period 3: shift at 6");
    // noise period lowered below the count: one reset only
    a.reset(); wr(a, 6, 31); ticks(a, 20); CHECK(d.m_count_noise == 20, "noise count 20"); wr(a, 6, 4); a.tick(); CHECK(d.m_count_noise == 0 && d.m_prescale_noise == 1, "noise lowered");

    // envelope, AY: shape 0x0D (attack, hold), period 1 -> each step lasts 2 samples, volume 0..15 then 15 held
    a.reset(); wr(a, 11, 1); wr(a, 12, 0); wr(a, 13, 0x0d);
    CHECK(d.m_envelope[0].volume == 0, "attack starts at 0");
    { bool ok = true; for (int s = 0; s < 15; s++) { a.tick(); ok &= d.m_envelope[0].volume == (u32)s; a.tick(); ok &= d.m_envelope[0].volume == (u32)(s + 1); }
      CHECK(ok, "attack ramp, 2 samples per step"); }
    ticks(a, 2); CHECK(d.m_envelope[0].holding == 1 && d.m_envelope[0].volume == 15, "held at 15");
    ticks(a, 100); CHECK(d.m_envelope[0].volume == 15 && d.m_envelope[0].count == 0, "count frozen while holding");
    // period 0: a step every sample
    a.reset(); wr(a, 11, 0); wr(a, 13, 0x08);
    { bool ok = true; for (int s = 14; s >= 0; s--) { a.tick(); ok &= d.m_envelope[0].volume == (u32)s; } a.tick(); ok &= d.m_envelope[0].volume == 15;
      CHECK(ok, "period 0: one step per sample, shape 8 repeats"); }
    // shape 0x0A (\/\/): after 16 steps the direction flips
    a.reset(); wr(a, 11, 0); wr(a, 13, 0x0a); ticks(a, 15); CHECK(d.m_envelope[0].volume == 0, "0x0A down to 0");
    a.tick(); CHECK(d.m_envelope[0].volume == 0 && d.m_envelope[0].attack == 15, "0x0A turns (volume 0 again, attack set)");
    a.tick(); CHECK(d.m_envelope[0].volume == 1, "0x0A going up");
    // shape 0x0B (\```): down then held at 15
    a.reset(); wr(a, 11, 0); wr(a, 13, 0x0b); ticks(a, 16); CHECK(d.m_envelope[0].holding && d.m_envelope[0].volume == 15, "0x0B holds at 15");
    // shape 0..3 (\___): down then held at 0
    a.reset(); wr(a, 11, 0); wr(a, 13, 0x02); ticks(a, 16); CHECK(d.m_envelope[0].holding && d.m_envelope[0].volume == 0, "0x02 holds at 0");
    // shape write restarts the steps but not the count
    a.reset(); wr(a, 11, 10); wr(a, 13, 0x08); ticks(a, 7); CHECK(d.m_envelope[0].count == 7, "env count 7");
    wr(a, 13, 0x0c); CHECK(d.m_envelope[0].count == 7 && d.m_envelope[0].step == 15 && d.m_envelope[0].volume == 0, "shape write keeps count");
    ticks(a, 12); CHECK(d.m_envelope[0].step == 15, "no step before 20"); a.tick(); CHECK(d.m_envelope[0].step == 14, "step at count 20");
    // envelope period lowered below the count: one step, count restarts
    a.reset(); wr(a, 11, 100); wr(a, 13, 0x08); ticks(a, 50); wr(a, 11, 3); a.tick(); CHECK(d.m_envelope[0].count == 0 && d.m_envelope[0].step == 14, "env lowered");

    // YM2149: 32 steps, a step every period samples
    { AyCfg c2; c2.kind = K_YM2149; AyRef b; b.start(c2); ay8910_device &y = *b.R;
      wr(b, 11, 1); wr(b, 13, 0x0d); bool ok = true; for (int s = 1; s < 32; s++) { b.tick(); ok &= y.m_envelope[0].volume == (u32)s; }
      CHECK(ok, "ym 32-step ramp, one sample per step at period 1"); b.tick(); CHECK(y.m_envelope[0].holding && y.m_envelope[0].volume == 31, "ym holds at 31"); }

    // ports: direction change sends the register (output) or 0xFF (input); write while input is not sent
    { AyCfg c2; c2.pa_pins = true; AyRef b; b.start(c2); b.reset();
      CHECK(b.evR.size() == 2 && b.evR[0].port == 0 && b.evR[0].data == 0xff && b.evR[0].mask == 0 && b.evR[1].port == 1 && b.evR[1].data == 0xff, "reset sends 0xFF to both ports");
      b.evR.clear();
      wr(b, 14, 0x12); CHECK(b.evR.empty(), "write while input not sent");
      wr(b, 7, 0x40); CHECK(b.evR.size() == 1 && b.evR[0].port == 0 && b.evR[0].data == 0x12 && b.evR[0].mask == 0xff, "to output sends register");
      b.evR.clear(); wr(b, 14, 0x34); CHECK(b.evR.size() == 1 && b.evR[0].data == 0x34, "write while output sent");
      b.evR.clear(); wr(b, 7, 0x40); CHECK(b.evR.empty(), "same direction: nothing");
      // pins read-back: returns the pins and stores them in R14, also while output
      b.pins_a = 0xa5; CHECK(rd(b, 14) == 0xa5 && b.R->m_regs[14] == 0xa5, "pins read-back");
      b.evR.clear(); wr(b, 7, 0x00); CHECK(b.evR.size() == 1 && b.evR[0].data == 0xff && b.evR[0].mask == 0, "to input sends 0xFF");
      b.evR.clear(); wr(b, 7, 0x40); CHECK(b.evR.size() == 1 && b.evR[0].data == 0xa5, "back to output sends the read pins");
      // port B has no read callback here: latch read-back
      wr(b, 15, 0x66); b.pins_b = 0x99; CHECK(rd(b, 15) == 0x66, "latch read-back"); }
    // registers 14 / 15 survive reset
    a.reset(); wr(a, 14, 0x77); a.reset(); CHECK(d.m_regs[14] == 0x77, "r14 kept over reset");

    // output index: tone + noise disabled -> mixer output 1 -> fixed volume shows
    a.reset(); wr(a, 7, 0x3f); wr(a, 8, 0x0c); a.tick(); CHECK(a.idx[0] == 12 && a.env[0] == 0 && a.idx[1] == 0, "fixed volume index");
    wr(a, 8, 0x10); wr(a, 13, 0x0d); a.tick(); CHECK(a.env[0] == 1, "envelope flag");
    // legacy table, 1 kOhm: (temp - min) / (max - min) - 0.25) * 0.5 -> entry 0 = -0.125, entry 15 = 0.375
    CHECK(std::fabs(d.m_vol_table[0][0] + 0.125f) < 1e-6 && std::fabs(d.m_vol_table[0][15] - 0.375f) < 1e-6, "legacy table ends");
    CHECK(a.table_val(0, 11, 0) == 1698, "legacy entry 11 (python: 0.051826 x 32768 = 1698): %d", a.table_val(0, 11, 0));

    printf("ref_selftest: %d / %d checks pass\n", checks - fails, checks);
    return fails ? 1 : 0;
}
