// cem_prims.h -- micro-op semantics of the cem3394 datapath (36-bit words), used by the generated straight-line
// fixed-point programs (cem_prog.h). Written independently of the RTL; every op is defined on the exact integers.
#pragma once
#include <cstdint>

typedef int64_t w36;
typedef __int128 i128;

static inline w36 wrap36(i128 v) {
    int64_t x = (int64_t)(v & (((i128)1 << 36) - 1));
    if (x & (1LL << 35)) x -= (1LL << 36);
    return x;
}
static inline w36 op_mul(w36 a, w36 b, int sh) { return wrap36(((i128)a * (i128)b) >> sh); }
static inline w36 op_mac(w36 a, w36 b, w36 c, int sh, int bm) {
    if (bm) b = (w36)((uint64_t)b & ((1ULL << bm) - 1));
    return wrap36((((i128)a * (i128)b) >> sh) + (i128)c);
}
static inline w36 ashift(w36 a, int asel) { return asel == 1 ? (w36)((i128)a << 1) : asel == 2 ? (a >> 1) : a; }
static inline w36 op_add(w36 a, w36 b, int asel, int w32) {
    w36 r = wrap36((i128)ashift(a, asel) + (i128)b);
    return w32 ? (r & 0xFFFFFFFFLL) : r;
}
static inline w36 op_sub(w36 a, w36 b, int asel, int w32) {
    w36 r = wrap36((i128)ashift(a, asel) - (i128)b);
    return w32 ? (r & 0xFFFFFFFFLL) : r;
}
static inline w36 op_and(w36 a, w36 b) { return a & b; }
static inline w36 op_or(w36 a, w36 b) { return a | b; }
static inline w36 op_sel(w36 a, w36 b, w36 c) { return c < 0 ? a : b; }
static inline w36 op_clt(w36 a, w36 b) { return a < b ? -1 : 0; }
static inline w36 op_abs(w36 a) { return wrap36(a < 0 ? -(i128)a : (i128)a); }
static inline w36 op_min(w36 a, w36 b) { return a < b ? a : b; }
static inline w36 op_max(w36 a, w36 b) { return a > b ? a : b; }
