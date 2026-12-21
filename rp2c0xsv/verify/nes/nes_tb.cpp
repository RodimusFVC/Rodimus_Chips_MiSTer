// nes_tb - test-ROM runner.  usage: nes_tb +rom=<path> [+frames=N] [+quiet] [+trace=N]
// Pass protocol: $6000 protocol (status at $6000, DE B0 61 at $6001-3, text at $6004) when present; otherwise the screen
// text (nametable tile numbers as ASCII) is dumped once it has been stable for 120 frames.
#include "Vnes_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
static Vnes_top* d;
static uint64_t ticks = 0;
static void step() { d->clk = 0; d->eval(); d->clk = 1; d->eval(); ticks++; }
static uint8_t W(int i) { return d->nes_top__DOT__wram[i]; }
static uint8_t C(int i) { return d->nes_top__DOT__ciram[i]; }
static bool has_sig() { return W(1) == 0xDE && W(2) == 0xB0 && W(3) == 0x61; }
static std::string wram_text() { std::string s; for (int i = 4; i < 8192 && W(i); i++) s += (char)W(i); return s; }
static std::string screen() {
    std::string s;
    for (int r = 0; r < 30; r++) {
        std::string l;
        for (int c = 0; c < 32; c++) { uint8_t t = C(r * 32 + c); l += (t >= 0x20 && t < 0x7F) ? (char)t : ' '; }
        while (!l.empty() && l.back() == ' ') l.pop_back();
        if (!l.empty()) s += l + "\n";
    }
    return s;
}
int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    int maxframes = 7200; bool quiet = false; long trace = 0;
    for (int i = 1; i < argc; i++) {
        if (!strncmp(argv[i], "+frames=", 8)) maxframes = atoi(argv[i] + 8);
        if (!strcmp(argv[i], "+quiet")) quiet = true;
        if (!strncmp(argv[i], "+trace=", 7)) trace = atol(argv[i] + 7);
    }
    d = new Vnes_top;
    d->rst = 1; d->por = 1; d->clk = 0; d->eval();
    for (int i = 0; i < 96; i++) step();
    if (d->o_unsupported) { printf("RESULT UNSUPPORTED (mapper not modelled or bad ROM)\n"); return 3; }
    d->rst = 0; d->por = 0;
    int frames = 0, resets = 0; bool pv = false;
    std::string last_screen; int stable = 0; int wait_reset = -1;
    int status = -1;
    long ce_count = 0;
    while (frames < maxframes) {
        step();
        if (trace && d->o_ce && ce_count < trace) { ce_count++; printf("ce %ld a=%04x rw=%d d=%02x sync=%d dot=%d line=%d\n", ce_count, d->o_a, d->o_rw, d->o_d, d->o_sync, d->o_dot, d->o_line); }
        bool v = d->o_vbl;
        if (v && !pv) {
            frames++;
            if (has_sig()) {
                int st = W(0);
                if (st == 0x81 && wait_reset < 0) wait_reset = 12;
                if (wait_reset > 0 && --wait_reset == 0) {
                    wait_reset = -1; resets++;
                    d->rst = 1; for (int i = 0; i < 96; i++) step(); d->rst = 0;
                    if (!quiet) printf("[reset button after %d frames]\n", frames);
                } else if (st < 0x80) { status = st; if (frames > 2) { int k = 0; (void)k; } break; }
            } else if (frames % 30 == 0) {
                std::string s = screen();
                if (s == last_screen && !s.empty()) { if (++stable >= 4) break; } else { stable = 0; last_screen = s; }
            }
        }
        pv = v;
    }
    printf("frames=%d ticks=%llu resets=%d\n", frames, (unsigned long long)ticks, resets);
    if (status >= 0) {
        printf("RESULT %s status=$%02X\n", status == 0 ? "PASS" : "FAIL", status);
        printf("---- text ($6004)\n%s\n", wram_text().c_str());
        return status != 0;
    }
    printf("RESULT %s\n", frames >= maxframes ? "TIMEOUT" : "SCREEN");
    if (has_sig()) printf("status=$%02X\n---- text ($6004)\n%s\n", W(0), wram_text().c_str());
    printf("---- screen (nametable 0)\n%s", screen().c_str());
    return frames >= maxframes ? 2 : 0;
}
