// tb_oki.cpp — lockstep bench: rtl/okim6295.sv (N instances in tb_top.sv) vs oki_ref.h (MAME transcription).
//
// Every clock, each instance gets its own pins (reset, cen, pin7, vrst, wr / din) and its own ROM answer: the address it
// presents is answered rom_ok after a random 0..L clocks (L per phase), with garbage on rom_data (and rom_ok noise
// while rom_rd is low) otherwise. The reference gets the same pins through clock(). Compared:
//   - every sample_ce: the chip's sample against the reference's sample for that tick, in tick order;
//   - every clock the chip is idle: status, pending command (+ number), and for every voice: playing, and if playing
//     base / index / count / signal / step / volume; and no reference sample still owed.
// Sanity: the event queue never fills (a full queue drops events) and the chip never owes more than 8 samples.
// The driver throttles writes while the queue holds 3 or more events; with cen every clock (a sim speed-up: on a board
// a sample period is thousands of fabric clocks) the ROM latency is kept <= 20.
//
// usage: Vtb_top [all|directed|random] [--seed S] [--seeds K] [--cycles N]
#include "Vtb_top.h"
#include "verilated.h"
#include "oki_ref.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <random>

static const int N = 2;
static std::mt19937_64 rng(1);
static inline uint64_t R() { return rng(); }
static inline bool P(double p) { return (R() % 1000000) < (uint64_t)(p * 1000000); }

static std::vector<u8> rom(0x40000);

struct Pins { bool reset = false, cen = false, pin7 = true, vrst = false, wr = false; u8 din = 0; };

struct Cov {
	uint64_t vol[16] = {}, invalid = 0, busy_start = 0, multi = 0, stop_play = 0, same_clk_wr_tick = 0,
	         reset_busy = 0, pin7_flip = 0, lat0 = 0, latmax = 0, four = 0, wr_busy = 0,
	         vrst_play = 0, vrst_pend = 0, vrst_wr_tick = 0;
	int max_qn = 0, max_owed = 0;
};

struct Inst {
	okim6295_ref *ref;
	Pins p;
	Cov c;
	// ROM responder
	int lmax = 0;
	uint32_t ra = 0xffffffffu;
	int lwait = 0;
	bool ok = false; u8 data = 0;
	// driver
	int mode = 0;                                    // 0 game-like, 1 busy, 2 chaos
	int cen_mode = 0, cen_k = 1, cen_c = 0;          // 0 every clock, 1 every k-th, 2 random half
	double p_reset = 0, p_pin7 = 0, p_vrst = 0;
	long since_wr = 0, gap = 0;
	std::deque<u8> pend_wr;                          // bytes of the command being written
	std::deque<Pins> script;                         // directed: pins per clock (wr / din / reset / pin7; cen too)
	bool scripted = false;
	// history for divergence dumps
	struct H { uint64_t cyc; Pins p; u8 st; int owed; };
	H hist[16]; unsigned hn = 0;
};

static Inst I[N];
static Vtb_top *top;
static uint64_t cyc = 0;

// ---------------------------------------------------------------- packed-output helpers
template <class W> static uint64_t wbits(const W &w, int words, int lo, int n)
{
	int wi = lo / 32, sh = lo % 32;
	uint64_t v = uint64_t(w[wi]);
	if (wi + 1 < words) v |= uint64_t(w[wi + 1]) << 32;
	v >>= sh;
	if (sh + n > 64 && wi + 2 < words) v |= uint64_t(w[wi + 2]) << (64 - sh);
	return v & ((n == 64) ? ~0ull : ((1ull << n) - 1));
}
static inline uint64_t qbits(uint64_t q, int lo, int n) { return (q >> lo) & ((1ull << n) - 1); }
static inline int sext(uint64_t v, int n) { return int(int64_t(v << (64 - n)) >> (64 - n)); }

// ---------------------------------------------------------------- ROM images
static void phrase(int n, uint32_t start, uint32_t stop)
{
	uint32_t b = n * 8;
	rom[b + 0] = start >> 16; rom[b + 1] = start >> 8; rom[b + 2] = start;
	rom[b + 3] = stop >> 16;  rom[b + 4] = stop >> 8;  rom[b + 5] = stop;
	rom[b + 6] = R(); rom[b + 7] = R();
}

// nibble stream that decodes every (step, nibble) table entry at least once, from step 0
static std::vector<u8> sweep_nibbles()
{
	bool hit[49][16] = {};
	int left = 49 * 16, s = 0;
	std::vector<u8> out;
	while (left) {
		int pick = -1;
		for (int n = 0; n < 16 && pick < 0; n++) if (!hit[s][n]) pick = n;
		if (pick < 0) {                                 // move toward the nearest step with a hole
			int best = -1;
			for (int d = 1; d < 49 && best < 0; d++) {
				if (s + d <= 48) for (int n = 0; n < 16; n++) if (!hit[s + d][n]) { best = s + d; break; }
				if (best < 0 && s - d >= 0) for (int n = 0; n < 16; n++) if (!hit[s - d][n]) { best = s - d; break; }
			}
			pick = best > s ? 4 : 0;                        // +2 / -1 (both already hit here)
		}
		if (!hit[s][pick]) { hit[s][pick] = true; left--; }
		out.push_back(u8(pick));
		s += oki_adpcm_state::s_index_shift[pick & 7];
		if (s > 48) s = 48; else if (s < 0) s = 0;
	}
	return out;
}

static void build_rom(bool directed)
{
	for (auto &b : rom) b = R();
	// sample data regions with different nibble mixes (clamp runs, small steps, random)
	auto fill = [](uint32_t a, uint32_t len, int kind) {
		for (uint32_t i = 0; i < len && a + i < 0x40000; i++) {
			u8 b;
			switch (kind) {
				case 0: b = 0x77; break;                                        // rising, step to 48
				case 1: b = 0xff; break;                                        // falling
				case 2: b = u8(((R() & 3) | ((R() & 1) << 3)) * 17 & 0xff); b = u8((R() & 0x33) | (R() & 0x88)); break;
				case 3: b = u8((R() & 0x0f) << 4 | (R() & 0x03)); break;
				default: b = R(); break;
			}
			rom[a + i] = b;
		}
	};
	if (directed) {
		phrase(5, 0x100, 0x101); rom[0x100] = 0x7f; rom[0x101] = 0x08;
		phrase(6, 0x200, 0x200);                                            // invalid
		phrase(7, 0x3c0300, 0xc0310);                                       // masked
		phrase(8, 0x1000, 0x10ff); fill(0x1000, 0x100, 0);
		phrase(9, 0x1100, 0x11ff); fill(0x1100, 0x100, 1);
		phrase(10, 0x1200, 0x15ff); fill(0x1200, 0x400, 2);
		phrase(11, 0x3ff00, 0x3ffff);                                       // ends at the top of the ROM
		std::vector<u8> sw = sweep_nibbles();                               // table sweep: phrase 12
		uint32_t a = 0x2000;
		for (size_t i = 0; i < sw.size(); i += 2) rom[a + i / 2] = u8(sw[i] << 4 | (i + 1 < sw.size() ? sw[i + 1] : 0));
		phrase(12, a, a + uint32_t((sw.size() + 1) / 2) - 1);
		for (int n = 13; n < 128; n++) phrase(n, 0x4000 + n * 0x10, 0x4000 + n * 0x10 + 0x0f);
		return;
	}
	for (int n = 0; n < 128; n++) {
		int k = R() % 100;
		uint32_t len = (k < 50) ? 1 + R() % 300 : (k < 70) ? 1 + R() % 8 : 1 + R() % 3000;
		uint32_t start = 0x400 + R() % (0x3ffff - 0x400 - len);
		uint32_t stop = start + len - 1 + 1;                                 // stop > start
		if (k >= 90 && k < 95) stop = start - (R() % 2);                     // invalid: start >= stop
		if (k >= 95 && k < 98) { start = 0x3ffff - len; stop = 0x3ffff; }
		phrase(n, start, stop);
		if (k >= 98) { rom[n * 8] |= u8(R() & 0xfc); rom[n * 8 + 3] |= u8(R() & 0xfc); }   // bits above 17
		fill(start, stop - start + 1, R() % 6);
	}
}

// ---------------------------------------------------------------- drivers
static void reroll(Inst &x)
{
	x.mode = R() % 3;
	int L[] = {0, 0, 1, 2, 5, 12, 30};
	x.lmax = L[R() % 7];
	x.cen_mode = R() % 3;
	if (x.cen_mode == 0 && x.lmax > 20) x.lmax = 20;
	x.cen_k = 1 + R() % 48;
	x.p_reset = P(0.3) ? 0.00001 : 0;
	x.p_pin7 = (x.mode == 2 && P(0.5)) ? 0.0002 : 0;
	x.p_vrst = P(0.4) ? 0.0001 : 0;
	if (P(0.5)) x.p.pin7 = R() & 1;
}

static u8 random_command(Inst &x)
{
	int k = R() % 100;
	if (k < 55) {                                                   // start: phrase, then voices + volume
		int mask = P(0.8) ? (1 << (R() % 4)) : int(R() % 16);
		x.pend_wr.push_back(u8((R() % 16) | (mask << 4)));
		return u8(0x80 | (R() % 128));
	}
	if (k < 85) return u8(((R() % 16) << 3) | (R() & 7));             // stop voices (bits 6-3)
	return u8(R());                                                 // anything
}

static void drive_random(Inst &x)
{
	Pins &p = x.p;
	p.reset = P(x.p_reset);
	switch (x.cen_mode) {
		case 0: p.cen = true; break;
		case 1: p.cen = (++x.cen_c >= x.cen_k); if (p.cen) x.cen_c = 0; break;
		default: p.cen = R() & 1; break;
	}
	if (P(x.p_pin7)) { p.pin7 = !p.pin7; x.c.pin7_flip++; }
	p.vrst = P(x.p_vrst);
	p.wr = false;
	x.since_wr++;
	int qn = int((top->qn >> ((&x - I) * 4)) & 15);
	if (x.since_wr >= x.gap && qn <= 2) {
		bool go = !x.pend_wr.empty() || (x.mode == 0 ? P(0.02) : x.mode == 1 ? P(0.2) : P(0.3));
		if (go) {
			p.wr = true;
			if (!x.pend_wr.empty()) { p.din = x.pend_wr.front(); x.pend_wr.pop_front(); }
			else p.din = random_command(x);
			x.since_wr = 0;
			x.gap = x.mode == 0 ? 40 + R() % 400 : x.mode == 1 ? 8 + R() % 60 : 2 + R() % 20;
		}
	}
}

// ---------------------------------------------------------------- compare
static int owed(Inst &x) { return int(x.ref->out.size()); }

static void dump_and_die(Inst &x, int i, const char *what, long a = 0, long b = 0)
{
	fprintf(stderr, "DIVERGENCE cyc %llu inst %d: %s (rtl %ld ref %ld)\n", (unsigned long long)cyc, i, what, a, b);
	okim6295_ref &r = *x.ref;
	fprintf(stderr, "  ref: status %02x command %d div %d owed %d\n", r.read(), r.m_command, r.div, owed(x));
	for (int v = 0; v < 4; v++)
		fprintf(stderr, "    voice %d: play %d base %05x idx %u cnt %u sig %d stp %d vol %d\n", v, r.m_voice[v].m_playing,
		        r.m_voice[v].m_base_offset, r.m_voice[v].m_sample, r.m_voice[v].m_count, r.m_voice[v].m_adpcm.m_signal,
		        r.m_voice[v].m_adpcm.m_step, r.m_voice[v].m_volume);
	fprintf(stderr, "  last clocks (pins in):\n");
	for (unsigned k = 0; k < 16; k++) {
		const Inst::H &h = x.hist[(x.hn + k) & 15];
		fprintf(stderr, "   %8llu rst %d cen %d pin7 %d vrst %d wr %d din %02x | status %02x owed %d\n", (unsigned long long)h.cyc,
		        h.p.reset, h.p.cen, h.p.pin7, h.p.vrst, h.p.wr, h.p.din, h.st, h.owed);
	}
	exit(1);
}

static void compare(Inst &x, int i)
{
	okim6295_ref &r = *x.ref;
	if ((top->sample_ce >> i) & 1) {
		int s = sext(qbits(top->sample, i * 20, 20), 20);
		if (r.out.empty()) dump_and_die(x, i, "sample with no reference tick", s, 0);
		if (s != r.out.front()) dump_and_die(x, i, "sample", s, r.out.front());
		r.out.pop_front();
	}
	int qn = int((top->qn >> (i * 4)) & 15);
	if (qn > x.c.max_qn) x.c.max_qn = qn;
	if (owed(x) > x.c.max_owed) x.c.max_owed = owed(x);
	if (owed(x) > 8) dump_and_die(x, i, "chip fell behind (samples owed)", owed(x), 8);
	if (qn >= 8) dump_and_die(x, i, "event queue full", qn, 8);
	if (!((top->idle >> i) & 1)) return;
	// idle: the chip has applied every event so far
	if (!r.out.empty()) dump_and_die(x, i, "idle with a reference sample owed", 0, owed(x));
	unsigned st = unsigned((top->dout >> (i * 8)) & 0xff);
	if (st != r.read()) dump_and_die(x, i, "status", st, r.read());
	bool pend = (top->pend >> i) & 1;
	if (pend != (r.m_command != -1)) dump_and_die(x, i, "pending command", pend, r.m_command != -1);
	if (pend && int((top->cmd >> (i * 7)) & 0x7f) != r.m_command) dump_and_die(x, i, "command", (top->cmd >> (i * 7)) & 0x7f, r.m_command);
	for (int v = 0; v < 4; v++) {
		const auto &rv = r.m_voice[v];
		if (!rv.m_playing) continue;
		uint32_t base = uint32_t(wbits(top->base, 5, i * 72 + v * 18, 18));
		uint32_t idx  = uint32_t(wbits(top->idx, 5, i * 80 + v * 20, 20));
		uint32_t cnt  = uint32_t(wbits(top->cnt, 5, i * 80 + v * 20, 20));
		int sig = sext(wbits(top->sig, 3, i * 48 + v * 12, 12), 12);
		int stp = int(qbits(top->stp, i * 24 + v * 6, 6));
		int vol = int(qbits(top->vol, i * 24 + v * 6, 6));
		if (base != rv.m_base_offset) dump_and_die(x, i, "voice base", base, rv.m_base_offset);
		if (idx != rv.m_sample)       dump_and_die(x, i, "voice index", idx, rv.m_sample);
		if (cnt != rv.m_count)        dump_and_die(x, i, "voice count", cnt, rv.m_count);
		if (sig != rv.m_adpcm.m_signal) dump_and_die(x, i, "voice signal", sig, rv.m_adpcm.m_signal);
		if (stp != rv.m_adpcm.m_step)   dump_and_die(x, i, "voice step", stp, rv.m_adpcm.m_step);
		if (vol != rv.m_volume)       dump_and_die(x, i, "voice volume", vol, rv.m_volume);
	}
}

// one clock for every instance: ROM answers + pins in, both sides step, compare
static void step()
{
	CData rst = 0, cen = 0, p7 = 0, vr = 0, wr = 0, ok = 0;
	SData din = 0, rd = 0;
	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		// ROM: answer the address presented after the last edge
		bool rrd = (top->rom_rd >> i) & 1;
		uint32_t ra = uint32_t(qbits(top->rom_addr, i * 18, 18));
		if (!rrd) { x.ra = 0xffffffffu; x.ok = R() & 1; x.data = R(); }
		else {
			if (ra != x.ra) { x.ra = ra; x.lwait = x.lmax ? int(R() % (x.lmax + 1)) : 0; if (x.lwait == 0) x.c.lat0++; if (x.lmax && x.lwait == x.lmax) x.c.latmax++; }
			if (x.lwait == 0) { x.ok = true; x.data = rom[ra]; }
			else { x.ok = false; x.data = R(); x.lwait--; }
		}
		// coverage, from the pins of this clock and the reference before it steps
		okim6295_ref &r = *x.ref;
		bool tick_now = x.p.cen && !x.p.reset && r.div >= (x.p.pin7 ? 131 : 164);
		if (x.p.wr && tick_now) x.c.same_clk_wr_tick++;
		if (x.p.wr && !((top->idle >> i) & 1)) x.c.wr_busy++;
		if (x.p.reset && r.read() != 0xf0) x.c.reset_busy++;
		if (x.p.wr && !x.p.reset && r.m_command != -1) {
			int m = x.p.din >> 4;
			if (m & ~(m & -m)) x.c.multi++;
			for (int v = 0; v < 4; v++) if (((m >> v) & 1) && r.m_voice[v].m_playing) x.c.busy_start++;
		}
		if (x.p.wr && !x.p.reset && r.m_command == -1 && !(x.p.din & 0x80))
			for (int v = 0; v < 4; v++) if (((x.p.din >> (3 + v)) & 1) && r.m_voice[v].m_playing) x.c.stop_play++;
		if ((r.read() & 15) == 15) x.c.four++;
		if (x.p.vrst && !x.p.reset) {
			if (r.read() != 0xf0) x.c.vrst_play++;
			if (r.m_command != -1) x.c.vrst_pend++;
			if (x.p.wr && tick_now) x.c.vrst_wr_tick++;
		}
		rst |= CData(x.p.reset) << i; cen |= CData(x.p.cen) << i; p7 |= CData(x.p.pin7) << i; wr |= CData(x.p.wr) << i;
		vr |= CData(x.p.vrst) << i;
		din |= SData(x.p.din) << (i * 8); ok |= CData(x.ok) << i; rd |= SData(x.data) << (i * 8);
	}
	top->reset = rst; top->cen = cen; top->pin7 = p7; top->vrst = vr; top->wr = wr; top->din = din; top->rom_ok = ok; top->rom_data = rd;
	top->clk = 0;
	top->eval();
	top->clk = 1;
	top->eval();
	cyc++;
	for (int i = 0; i < N; i++) {
		Inst &x = I[i];
		okim6295_ref &r = *x.ref;
		int ls = -2;
		if (x.p.wr && r.m_command != -1) ls = -1;
		r.clock(x.p.reset, x.p.cen, x.p.pin7, x.p.vrst, x.p.wr, x.p.din);
		if (x.p.reset) r.out.clear();                                 // reset aborts a tick still in progress in the chip
		if (ls == -1 && !x.p.reset) {
			if (r.last_start == 0) x.c.invalid++;
			if (r.last_start == 1) x.c.vol[x.p.din & 15]++;
		}
		Inst::H &h = x.hist[x.hn++ & 15];
		h = {cyc, x.p, r.read(), owed(x)};
		compare(x, i);
	}
	top->clk = 0;
	top->eval();
}

static void reset_all()
{
	for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.reset = true; I[i].pend_wr.clear(); }
	step();
	for (int i = 0; i < N; i++) I[i].p.reset = false;
}

// ---------------------------------------------------------------- directed
// each instance runs the same script with its own ROM latency
static void d_write(std::deque<Pins> &s, u8 b, int gap = 60) { Pins p; p.cen = true; p.wr = true; p.din = b; s.push_back(p); for (int k = 0; k < gap; k++) { Pins q; q.cen = true; s.push_back(q); } }
static void d_run(std::deque<Pins> &s, int n, bool pin7 = true) { for (int k = 0; k < n; k++) { Pins q; q.cen = true; q.pin7 = pin7; s.push_back(q); } }

static void run_script(const std::deque<Pins> &s, int lmax0, int lmax1)
{
	I[0].lmax = lmax0; I[1].lmax = lmax1;
	for (const Pins &p : s) { for (int i = 0; i < N; i++) I[i].p = p; step(); }
}

static void directed()
{
	build_rom(true);
	int lat[][2] = {{0, 1}, {3, 8}, {12, 20}};
	int sweep = int(sweep_nibbles().size());
	for (auto &L : lat) {
		reset_all();
		std::deque<Pins> s;
		// the hand-checked sequence of ref_selftest, then every volume, clamps, top-of-ROM, the table sweep
		d_write(s, 0x85); d_write(s, 0x21); d_run(s, 700);
		d_write(s, 0x86); d_write(s, 0x10); d_run(s, 200);
		d_write(s, 0x87); d_write(s, 0x59); d_write(s, 0x85); d_write(s, 0x10); d_run(s, 300);
		d_write(s, 0x20); d_write(s, 0x85); d_write(s, 0xa0); d_run(s, 1500);
		d_write(s, 0x78);                                                   // stop all
		for (int v = 0; v < 16; v++) { d_write(s, 0x85); d_write(s, u8(0x10 | v)); d_run(s, 600); }
		d_write(s, 0x88); d_write(s, 0x10); d_write(s, 0x89); d_write(s, 0x20);
		d_write(s, 0x8a); d_write(s, 0x40); d_write(s, 0x8b); d_write(s, 0x80); d_run(s, 132 * 520);
		d_write(s, 0x8c); d_write(s, 0x10); d_run(s, 132 * (sweep + 20), true);
		// pin7 low, then toggles mid-count
		d_write(s, 0x8a); d_write(s, 0x20); d_run(s, 165 * 40, false);
		for (int t = 0; t < 30; t++) d_run(s, 37 + t * 11, t & 1);
		// writes in the clock of a tick, and a reset while voices play
		run_script(s, L[0], L[1]);
		for (int t = 0; t < 200; t++) {
			// wait until instance 0's reference is one clock before a tick, then write in the tick clock
			int guard = 0;
			while (I[0].ref->div != 130 && guard++ < 400) { for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; } step(); }
			for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; } step();     // div 130 -> 131
			u8 b = (t % 3 == 0) ? u8(0x80 | (8 + t % 5)) : (t % 3 == 1) ? u8(0x10 << (t % 4) | (t % 9)) : u8((1 << (3 + t % 4)));
			for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; I[i].p.wr = true; I[i].p.din = b; } step();
		}
		// voice reset: while voices play, with a first byte pending, and in one clock with a write and a tick
		for (int t = 0; t < 40; t++) {
			std::deque<Pins> v;
			d_write(v, 0x88); d_write(v, u8(0x10 << (t % 4))); d_write(v, 0x8a); d_write(v, u8(0x10 << ((t + 1) % 4)));
			d_run(v, 132 * (3 + t % 5));
			if (t & 1) d_write(v, u8(0x80 | (8 + t % 4)));                   // leave a first byte pending
			{ Pins q; q.cen = true; q.vrst = true; v.push_back(q); }
			d_run(v, 300);
			run_script(v, L[0], L[1]);
			int guard = 0;
			while (I[0].ref->div != 130 && guard++ < 400) { for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; } step(); }
			for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; } step();
			for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; I[i].p.vrst = true; I[i].p.wr = true; I[i].p.din = u8(0x10 << (t % 4)); } step();
		}
		for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.cen = true; }
		for (int k = 0; k < 2000; k++) step();
		for (int i = 0; i < N; i++) { I[i].p = Pins(); I[i].p.reset = true; } step();
		for (int i = 0; i < N; i++) I[i].p.reset = false;
		for (int k = 0; k < 2000; k++) step();
	}
}

// ---------------------------------------------------------------- random
static void random_run(uint64_t seed, uint64_t cycles)
{
	rng.seed(seed);
	build_rom(false);
	reset_all();
	for (int i = 0; i < N; i++) reroll(I[i]);
	bool swap = false;
	for (uint64_t c = 0; c < cycles; c++) {
		for (int i = 0; i < N; i++) {
			if (R() % 60000 == 0) reroll(I[i]);
			drive_random(I[i]);
		}
		// a new ROM image now and then (as a bank switch would), only while every chip is idle: the reference reads the
		// ROM the instant an event lands, the chip a few clocks later, so a swap in between would race
		if (R() % 400000 == 0) swap = true;
		if (swap && (top->idle & ((1 << N) - 1)) == (1 << N) - 1) { build_rom(false); swap = false; }
		step();
	}
}

static void report()
{
	static const char *what[] = {"invalid phrase", "start on a playing voice", "multi-voice start", "stop of a playing voice",
	                             "write in a tick clock", "reset while playing", "pin7 flip", "ROM answer at once",
	                             "ROM answer at max latency", "4 voices playing", "write while busy", "voice reset while playing",
	                             "voice reset, command pending", "voice reset + write + tick"};
	int holes = 0;
	for (int i = 0; i < N; i++) {
		Cov &c = I[i].c;
		uint64_t v[] = {c.invalid, c.busy_start, c.multi, c.stop_play, c.same_clk_wr_tick, c.reset_busy, c.pin7_flip,
		                c.lat0, c.latmax, c.four, c.wr_busy, c.vrst_play, c.vrst_pend, c.vrst_wr_tick};
		printf("inst %d: samples %llu, max queue %d, max owed %d\n", i, (unsigned long long)I[i].ref->ticks, c.max_qn, c.max_owed);
		for (int k = 0; k < 14; k++) { printf("  %-26s %llu\n", what[k], (unsigned long long)v[k]); if (!v[k]) holes++; }
		for (int k = 0; k < 16; k++) if (!c.vol[k]) { printf("  HOLE volume index %d never started\n", k); holes++; }
		okim6295_ref &r = *I[i].ref;
		int dh = 0; for (int e = 0; e < 49 * 16; e++) dh += r.cov_diff[e] == 0;
		printf("  diff table entries never decoded: %d of 784; clamps sig hi %llu lo %llu, step hi %llu lo %llu; ends %llu\n",
		       dh, (unsigned long long)r.cov_sig_hi, (unsigned long long)r.cov_sig_lo, (unsigned long long)r.cov_stp_hi,
		       (unsigned long long)r.cov_stp_lo, (unsigned long long)r.cov_end);
		holes += dh + !r.cov_sig_hi + !r.cov_sig_lo + !r.cov_stp_hi + !r.cov_stp_lo + !r.cov_end;
	}
	printf("coverage holes: %d\n", holes);
	if (holes) exit(2);
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	std::string what = argc > 1 && argv[1][0] != '-' ? argv[1] : "all";
	uint64_t seed = 1, seeds = 8, cycles = 4000000;
	for (int a = 1; a < argc; a++) {
		if (!strcmp(argv[a], "--seed") && a + 1 < argc) { seed = strtoull(argv[++a], 0, 0); seeds = 1; }
		else if (!strcmp(argv[a], "--seeds") && a + 1 < argc) seeds = strtoull(argv[++a], 0, 0);
		else if (!strcmp(argv[a], "--cycles") && a + 1 < argc) cycles = strtoull(argv[++a], 0, 0);
	}
	top = new Vtb_top;
	for (int i = 0; i < N; i++) I[i].ref = new okim6295_ref(rom.data());
	top->clk = 0; top->eval();
	uint64_t d0 = cyc;
	if (what == "all" || what == "directed") { directed(); printf("directed: 0 divergences, %llu clocks x %d instances\n", (unsigned long long)(cyc - d0), N); }
	if (what == "all" || what == "random")
		for (uint64_t k = 0; k < seeds; k++) {
			uint64_t s = seed + k, c0 = cyc;
			random_run(s, cycles);
			printf("random seed %llu: 0 divergences, %llu clocks x %d instances\n", (unsigned long long)s, (unsigned long long)(cyc - c0), N);
		}
	report();
	delete top;
	return 0;
}
