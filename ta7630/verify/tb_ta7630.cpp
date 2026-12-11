// tb_ta7630.cpp -- lockstep bench: ta7630 (Verilator, -GCH / -GW, same values as -DCH / -DW here) against MAME's own
// ta7630_device (ref_ta7630.h). The bench drives MAME's calls exactly as the drivers do (set_channel_volume(dev, c, v)
// when channel c's volume changes, set_device_volume(dev, v) when all of them change together); the gain MAME stores
// on the stream output (a float) times the input sample, rounded half up, is the expected output. The product of a
// <= 19-bit integer and a float (24-bit mantissa) is exact in double, so the expected value is exact.
// The round robin is modelled independently: after a reset clock, the k-th clock edge samples channel (k-1) mod CH
// and its result lands in snd_out three edges later. Every clock the whole output vector and the round-robin counter
// are compared with the model. Exit 1 on the first mismatch.
//   exh <seed>            every (volume, input) pair: 16 x 2^W, one new pair sampled every clock (rotating channels)
//   rand <clocks> <seed>  random input / volume changes (single channel, all channels, set_device_volume), resets
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_ta7630.h"

#ifndef CH
#define CH 4
#endif
#ifndef W
#define W 18
#endif

#define U(n) (top->tb_top__DOT__dut__DOT__##n)

static Vtb_top *top;
static machine_config mc;
static ta7630_device *ref;
static device_sound_interface *snd;
static unsigned long long n_clk = 0, n_cmp = 0, n_rst = 0, n_samp = 0, n_vchg = 0;

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

// generic bit access on Verilator ports (CData / SData / IData / QData / WData[N] in Verilator 4.204)
template <typename T> static void setbits(T &p, int lsb, int n, unsigned long long v) {
	for (int i = 0; i < n; i++) { const unsigned long long b = 1ull << (lsb + i);
		if ((v >> i) & 1) p = (T)(p | (T)b); else p = (T)(p & (T)~b); }
}
template <typename T> static unsigned long long getbits(const T &p, int lsb, int n) {
	unsigned long long r = 0; for (int i = 0; i < n; i++) r |= (unsigned long long)((p >> (lsb + i)) & 1) << i; return r;
}
template <std::size_t N> static void setbits(WData (&p)[N], int lsb, int n, unsigned long long v) {
	for (int i = 0; i < n; i++) { const int b = lsb + i; if ((v >> i) & 1) p[b / 32] |= 1u << (b % 32); else p[b / 32] &= ~(1u << (b % 32)); }
}
template <std::size_t N> static unsigned long long getbits(const WData (&p)[N], int lsb, int n) {
	unsigned long long r = 0; for (int i = 0; i < n; i++) { const int b = lsb + i; r |= (unsigned long long)((p[b / 32] >> (b % 32)) & 1) << i; } return r;
}

static int in_x[CH], in_v[CH];          // current inputs
static long long out_m[CH];             // model of snd_out
static unsigned cnt_m;                  // model of the round-robin counter
struct pend { int ch; long long val; int age; };
static std::deque<pend> pq;

static long long sext(unsigned long long v) { return (long long)(v << (64 - W)) >> (64 - W); }

static long long expect(int c)
{
	const double p = (double)in_x[c] * (double)snd->gain[c];
	return (long long)std::floor(p + 0.5);
}

static void apply_inputs()
{
	for (int c = 0; c < CH; c++) {
		setbits(top->vol, 4 * c, 4, in_v[c]);
		setbits(top->snd_in, W * c, W, (unsigned long long)in_x[c] & ((1ull << W) - 1));
	}
}

static void set_vol(int c, int v)       // board writes channel c's volume: MAME's set_channel_volume
{
	if (in_v[c] != v) n_vchg++;
	in_v[c] = v;
	ref->set_channel_volume(snd, c, v);
}
static void set_all_vol(int v)          // MAME's set_device_volume (ALL_OUTPUTS)
{
	for (int c = 0; c < CH; c++) in_v[c] = v;
	ref->set_device_volume(snd, v);
	n_vchg++;
}

static void compare()
{
	n_cmp++;
	for (int c = 0; c < CH; c++) {
		const long long got = sext(getbits(top->snd_out, W * c, W));
		if (got != out_m[c]) {
			printf("MISMATCH channel %d (clock %llu): rtl %lld model %lld (vol %d gain %.9f in %d)\n", c, n_clk, got, out_m[c],
			       in_v[c], (double)snd->gain[c], in_x[c]);
			exit(1);
		}
	}
	if (CH > 1 && (unsigned)U(cnt) != cnt_m) { printf("MISMATCH counter (clock %llu): rtl %u model %u\n", n_clk, (unsigned)U(cnt), cnt_m); exit(1); }
}

static void clock(int rst)
{
	apply_inputs();
	top->rst = rst;
	top->clk = 0; top->eval();
	top->clk = 1; top->eval();
	n_clk++;
	if (rst) {
		n_rst++;
		pq.clear();
		for (int c = 0; c < CH; c++) out_m[c] = 0;
		cnt_m = 0;
	} else {
		for (auto &p : pq) p.age++;
		while (!pq.empty() && pq.front().age >= 3) { out_m[pq.front().ch] = pq.front().val; pq.pop_front(); }
		pq.push_back({ (int)cnt_m, expect(cnt_m), 0 });
		n_samp++;
		cnt_m = (cnt_m + 1) % CH;
	}
	top->rst = 0;
	top->clk = 0; top->eval();
	compare();
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	ref = new ta7630_device(mc, "ta7630", nullptr, 0);
	ref->device_start();
	snd = new device_sound_interface(CH);
	const std::string mode = argc > 1 ? argv[1] : "rand";
	for (int c = 0; c < CH; c++) { in_x[c] = 0; set_vol(c, 15); }
	clock(1);
	const long long lo = -(1ll << (W - 1)), hi = (1ll << (W - 1)) - 1;
	unsigned long long pairs = 0;

	if (mode == "exh") {
		rng r{ 0x9e3779b97f4a7c15ULL ^ (unsigned long long)atoi(argc > 2 ? argv[2] : "1") };
		for (int v = 0; v < 16; v++)
			for (long long x = lo; x <= hi; x++) {
				// the channel sampled at the next edge gets the new pair; the others get noise (their samples are checked too)
				for (int c = 0; c < CH; c++) if (c != (int)cnt_m) { in_x[c] = (int)(lo + (long long)(r.next() % (1u << W))); }
				in_x[cnt_m] = (int)x;
				set_vol(cnt_m, v);
				clock(0);
				pairs++;
			}
		for (int i = 0; i < 8; i++) clock(0);
	} else if (mode == "rand") {
		const unsigned long long n = strtoull(argv[2], nullptr, 0);
		rng r{ 0x2545F4914F6CDD1DULL * (unsigned long long)(atoi(argv[3]) + 1) };
		for (unsigned long long i = 0; i < n; i++) {
			const unsigned k = r.next() % 1000;
			if (k < 2) { clock(1); continue; }
			if (k < 300) {
				const int c = r.next() % CH;
				const unsigned e = r.next() % 8;
				in_x[c] = e == 0 ? (int)lo : e == 1 ? (int)hi : e == 2 ? 0 : e == 3 ? (int)(r.next() % 7) - 3 : (int)(lo + (long long)(r.next() % (1u << W)));
			}
			if (k >= 300 && k < 400) set_vol(r.next() % CH, r.next() & 15);
			if (k >= 400 && k < 410) set_all_vol(r.next() & 15);
			clock(0);
		}
		for (int i = 0; i < 8; i++) clock(0);
	} else {
		printf("unknown mode %s\n", mode.c_str());
		return 2;
	}
	printf("PASS %s CH %d W %d: clocks %llu, samples %llu, pairs %llu, volume changes %llu, resets %llu, compares %llu, mismatches 0\n",
	       mode.c_str(), CH, W, n_clk, n_samp, pairs, n_vchg, n_rst, n_cmp);
	delete top;
	return 0;
}
