// tb_c123.cpp -- namco_c123 RTL against a reference of the C123 draw (layer order, scroll offsets, mask rule), per pixel.
//
//   Vtb_top frames <n> <seed> [lat_min lat_max [rom reads in flight, default 16]]
//
// Reference = the draw as the C123 device and the tilemap engine define it for this case (namco_c123tmap.cpp draw /
// init_scroll / scrolldx, tilemap.cpp effective_rowscroll / colscroll and tile_apply_bitmask, namcos1 TilemapCB):
// for each visible pixel, layers in priority order 0-7 (index order within a priority), the last opaque one wins.
// The chip renders lines ahead of the beam, the reference draws whole frames, so registers / VRAM change only between
// "every line rendered" and the end of the visible area (the reference for the next frame is drawn just after it). ROM answers: random latency, in order, up to 16 in flight, random
// grant delay. Every visible pixel of every frame after the first is compared; a line not rendered by the time it is
// shown counts as late. crt_flip (CRT Flip) toggles at random between frames: the RTL pixel at (x, y) is then compared
// with the reference at (287 - x, 223 - y). Exit 0 + "PASS" only with 0 mismatches, 0 late lines and no coverage holes.
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>
#include <vector>

static Vtb_top *t;
static std::mt19937_64 rng;
static unsigned rnd(unsigned n) { return n ? (unsigned)(rng() % n) : 0; }
static uint64_t clks = 0;

static const int XO = 73, YO = 16, W = 288, H = 224;
static uint8_t vram[65536], chr[1 << 20], msk[1 << 17];
static uint8_t ctrl[32];
static bool half3 = true;

// ---------------- reference ----------------
struct Px { bool opq; int pri, pen, layer; };
static Px ref[H][W];

static uint16_t vword(unsigned w) { return (vram[(w * 2) & 0xFFFF] << 8) | vram[(w * 2 + 1) & 0xFFFF]; }

static bool flip = false;
static bool crt = false, crt_frame = false;   // CRT Flip: set between frames / latched by the chip at the frame start

// the tilemap engine's scroll for one axis (tilemap.cpp effective_rowscroll / colscroll with the C123's init_scroll,
// which negates the scroll when flipped): the map coordinate shown at raster position pos
static unsigned map_coord(int pos, int dx, int dxf, long scroll, int size, int extent, bool fl)
{
	long rs = fl ? -scroll : scroll;
	long value = !fl ? dx - rs : extent - size - (dxf - rs);
	if (value < 0) value = size - (-value) % size; else value %= size;
	long pix = ((pos - value) % size + size) % size;          // pixmap coordinate
	return (unsigned)(fl ? size - 1 - pix : pix);              // flipped pixmap = mirrored map
}

static void render_ref()
{
	static const int adj[4] = { 4, 2, 1, 0 };
	const int xext = XO + (XO + W - 1) + 1, yext = YO + (YO + H - 1) + 1;   // visible area x0 + x1 + 1, y0 + y1 + 1
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++) ref[y][x] = { false, 0, 0, -1 };
	for (int pri = 0; pri < 8; pri++)
		for (int n = 0; n < 6; n++) {
			if ((ctrl[0x10 + n] & 7) != pri || (ctrl[0x10 + n] & 8)) continue;
			int bank = ctrl[0x18 + n] & 7;
			for (int y = 0; y < H; y++)
				for (int x = 0; x < W; x++) {
					unsigned tx, ty, word;
					if (n < 4) {
						long sx = (ctrl[n * 4] << 8) | ctrl[n * 4 + 1], sy = (ctrl[n * 4 + 2] << 8) | ctrl[n * 4 + 3];
						int d = 44 + adj[n];
						unsigned hgt = (half3 && n == 3) ? 256 : 512;
						tx = map_coord(XO + x, XO - d, XO + W + d, sx, 512, xext, flip);
						ty = map_coord(YO + y, YO - 24, YO + H + 24, sy, hgt, yext, flip);
						word = n * 0x1000 + (ty >> 3) * 64 + (tx >> 3);
					} else {
						tx = map_coord(XO + x, XO, XO, 0, 288, xext, flip);
						ty = map_coord(YO + y, YO, YO, 0, 224, yext, flip);
						unsigned base = n == 4 ? (half3 ? 0x3808 : 0x4008) : (half3 ? 0x3C08 : 0x4408);
						word = base + (ty >> 3) * 36 + (tx >> 3);
					}
					unsigned code = vword(word) & 0x3FFF;                 // namcos1 TilemapCB: tile = mask = code & 0x3fff
					unsigned mrow = msk[code * 8 + (ty & 7)];
					if (!(mrow & (0x80 >> (tx & 7)))) continue;
					ref[y][x] = { true, pri, bank * 256 + chr[code * 64 + (ty & 7) * 8 + (tx & 7)], n };
				}
		}
}

// ---------------- bench models ----------------
static unsigned hc = 0, vc = 0, div8 = 0;
static unsigned vram_a_prev = 0;
struct Req { bool mask; unsigned code, row; };
static std::deque<Req> waiting;                 // requested, not yet granted
static int gnt_wait = 0;
struct Ans { uint64_t due; uint64_t q; };
static std::deque<Ans> flight;
static unsigned lat_min = 6, lat_max = 60, infl = 16;
static uint64_t last_due = 0;
static std::deque<std::pair<uint64_t, std::pair<int, int>>> expect_q;   // (due clock, (x, y))
static uint64_t mism = 0, cmps = 0, late = 0, frames_cmp = 0;
static uint64_t n_mreq = 0, n_creq = 0, n_opq = 0, n_half = 0, n_full = 0, n_lowlat = 0, n_hilat = 0;
static bool compare_on = false;
static uint64_t n_reload = 0, hits_now = 0, n_layer[6], n_flip = 0, n_crt = 0;

static uint64_t rom_row(const Req &r)
{
	uint64_t q = 0;
	unsigned code = r.code & 0x3FFF;
	for (int b = 0; b < 8; b++)
		q |= (uint64_t)(r.mask ? msk[code * 8 + b] : chr[code * 64 + r.row * 8 + b]) << (8 * b);
	return q;
}

static std::deque<std::pair<unsigned, unsigned>> bus;    // pending register writes

static void tick()
{
	// inputs for this cycle
	t->ce_pix = div8 == 7;
	t->hc = hc; t->vc = vc;
	t->vram_q = vram[vram_a_prev & 0xFFFF];
	if (!bus.empty()) { t->cs = 1; t->rnw = 0; t->addr = bus.front().first; t->din = bus.front().second; bus.pop_front(); }
	else { t->cs = 0; t->rnw = 1; }
	t->rom_gnt = 0;
	if (!waiting.empty() && flight.size() < infl) {
		if (gnt_wait > 0) gnt_wait--;
		else {
			t->rom_gnt = 1;
			unsigned lat = lat_min + rnd(lat_max - lat_min + 1);
			uint64_t due = clks + lat;
			if (due <= last_due) due = last_due + 1;
			last_due = due;
			flight.push_back({ due, rom_row(waiting.front()) });
			waiting.pop_front();
			gnt_wait = rnd(3);
			(lat < 20 ? n_lowlat : n_hilat)++;
		}
	}
	t->rom_rdy = 0;
	if (!flight.empty() && flight.front().due <= clks) { t->rom_rdy = 1; t->rom_q = flight.front().q; flight.pop_front(); }

	unsigned a_now = t->vram_a;
	t->clk = 0; t->eval();
	t->clk = 1; t->eval();
	clks++;
	vram_a_prev = a_now;                         // registered RAM: q next cycle = mem[address of this cycle]

	if (t->rom_req) {
		static bool prev_mask = false;
		if (getenv("C123HIT") && !t->rom_mask && !prev_mask) hits_now++;
		prev_mask = t->rom_mask;
		waiting.push_back({ (bool)t->rom_mask, t->rom_code, t->rom_row });
		(t->rom_mask ? n_mreq : n_creq)++;
	}

	// pixel compare (output two clocks after the visible ce_pix)
	while (!expect_q.empty() && expect_q.front().first == clks) {
		int x = expect_q.front().second.first, y = expect_q.front().second.second;
		expect_q.pop_front();
		if (!compare_on) continue;
		const Px &r = crt_frame ? ref[H - 1 - y][W - 1 - x] : ref[y][x];
		bool ok = t->pix_opq == r.opq && (!r.opq || (t->pix_pri == (unsigned)r.pri && t->pix_pen == (unsigned)r.pen));
		cmps++;
		if (r.opq) { n_opq++; n_layer[r.layer]++; }
		if (!ok) {
			if (mism < 20) printf("MISMATCH frame %llu x %d y %d: rtl %d/%u/%03X ref %d/%d/%03X\n", (unsigned long long)frames_cmp,
			                      x, y, t->pix_opq, t->pix_pri, t->pix_pen, r.opq, r.pri, r.pen);
			mism++;
		}
	}

	if (div8 == 7) {
		bool vis = hc >= XO && hc < XO + W && vc >= YO && vc < YO + H;
		if (vis) {
			expect_q.push_back({ clks + 1, { (int)hc - XO, (int)vc - YO } });
			if (hc == XO && compare_on && t->tb_top__DOT__dut__DOT__rline <= vc - YO) late++;
		}
		if (++hc == 384) { hc = 0; if (++vc == 264) vc = 0; }
	}
	div8 = (div8 + 1) & 7;
}

static void random_state(bool all)
{
	for (int k = 0; k < 32; k++) {
		if (!all && rnd(4)) continue;
		unsigned v;
		if (k >= 0x10 && k <= 0x15) v = rnd(8) | (rnd(5) == 0 ? 8 : 0) | (rnd(16) << 4);
		else if (k >= 0x18 && k <= 0x1D) v = rnd(256);
		else v = rnd(256);
		ctrl[k] = v;
		bus.push_back({ (unsigned)k, v });
	}
	if (rnd(3) == 0) { flip = !flip; t->flip = flip; }
	if (rnd(3) == 0) { crt = !crt; t->crt_flip = crt; }
	// one layer goes on top, enabled, rotating through all six, so every layer is regularly the visible one
	{
		static unsigned rot = 0;
		unsigned n = rot++ % 6, v = 7 | (rnd(16) << 4);
		ctrl[0x10 + n] = v;
		bus.push_back({ 0x10 + n, v });
	}
	// VRAM: a small tile set half the time (mask cache hits), random codes otherwise
	unsigned set[16];
	for (auto &c : set) c = rnd(0x4000);
	int nw = all ? 32768 : (int)rnd(2000);
	bool small = rnd(2);
	for (int k = 0; k < nw; k++) {
		unsigned w = all ? (unsigned)k : rnd(32768);
		unsigned code = small ? set[rnd(16)] : rnd(0x10000);
		vram[w * 2] = code >> 8; vram[w * 2 + 1] = code & 0xFF;
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { fprintf(stderr, "usage: Vtb_top frames <n> <seed> [lat_min lat_max]\n"); return 2; }
	unsigned nframes = strtoul(argv[2], nullptr, 0);
	rng.seed(strtoull(argv[3], nullptr, 0));
	if (argc >= 6) { lat_min = strtoul(argv[4], nullptr, 0); lat_max = strtoul(argv[5], nullptr, 0); }
	if (argc >= 7) infl = strtoul(argv[6], nullptr, 0);
	t = new Vtb_top;
	t->xoffs = XO; t->yoffs = YO; t->flip = 0; t->crt_flip = 0;
	auto new_roms = []() {
		for (auto &b : chr) b = rnd(256);
		for (unsigned tl = 0; tl < 0x4000; tl++) {
			int kind = rnd(4);
			for (int r = 0; r < 8; r++) msk[tl * 8 + r] = kind == 0 ? 0 : kind == 1 ? 0xFF : rnd(256);
		}
	};
	new_roms();
	half3 = true; t->half3 = 1;
	t->rst = 1; tick(); tick(); t->rst = 0;
	memset(ctrl, 0, sizeof(ctrl));
	random_state(true);

	render_ref();                                // the first frame starts before the first end-of-frame redraw
	unsigned frame = 0;
	bool reloaded = false;
	bool applied = true;                         // state for the coming frame is in place
	while (frame < nframes) {
		tick();
		// the chip's frame start: the ce_pix at hc == XO, 4 (NL) lines before the first visible line
		if (vc == YO - 4 && hc == XO + 1 && div8 == 0) {
			if (getenv("C123HIT")) { printf("frame %u hits %llu\n", frame, (unsigned long long)hits_now); hits_now = 0; }
			if (compare_on) frames_cmp++;
			compare_on = true;
			frame++;
			applied = false;
			(half3 ? n_half : n_full)++;
			if (flip) n_flip++;
			crt_frame = crt;
			if (crt) n_crt++;
		}
		// half way: another game (new ROM contents) and a reset, as an MRA reload; the mask cache must not survive it
		if (frame == nframes / 2 && !reloaded && vc == YO + H - 1 && hc == 0 && div8 == 0) {
			reloaded = true;
			new_roms();
			waiting.clear(); flight.clear(); bus.clear(); expect_q.clear();
			t->rst = 1; tick(); tick(); t->rst = 0;
			for (int k = 0; k < 32; k++) bus.push_back({ (unsigned)k, ctrl[k] });   // same registers and VRAM:
			                                                                         // stale cache tags would match
			compare_on = false;
			applied = true;
			n_reload++;
		}
		// between "all lines rendered" and the end of the visible area: change state for the next frame
		if (!applied && t->tb_top__DOT__dut__DOT__rline == H && vc >= YO + 40 && vc < YO + H - 1) {
			if (frame + 1 == nframes / 2) {
				// the frame before the reload: one code per tilemap column, so the first row after the reload finds the
				// tags the last row left in the mask cache
				for (unsigned w = 0; w < 0x4000; w++) { unsigned c = 0x100 + (w & 63); vram[w * 2] = c >> 8; vram[w * 2 + 1] = c & 0xFF; }
			} else if (frame != nframes / 2) random_state(rnd(16) == 0);
			applied = true;
		}
		if (!applied && vc == YO + H - 1) applied = true;   // no window this frame (renderer late): keep the state
		// after the visible area, before the frame start: the reference for the next frame
		if (vc == YO + H && hc == 10 && div8 == 0) render_ref();
	}

	if (getenv("C123DBG")) { for (int k = 0; k < 32; k++) printf("ctrl %02X bench %02X rtl %02X\n", k, ctrl[k], t->tb_top__DOT__dut__DOT__ctrl[k]); }
	int holes = 0;
	const char *names[] = { "frames compared", "pixels compared", "opaque pixels", "mask requests", "char requests",
	                        "low-latency answers", "high-latency answers", "half3 frames", "reloads", "flipped frames", "CRT-flipped frames" };
	uint64_t vals[] = { frames_cmp, cmps, n_opq, n_mreq, n_creq, n_lowlat, n_hilat, n_half, n_reload, n_flip, n_crt };
	for (int k = 0; k < 11; k++) if (!vals[k] && !(k == 5 && lat_min >= 20)) holes++;   // low latency only reachable below 20
	for (int n = 0; n < 6; n++) { printf("  layer %d on top         %llu\n", n, (unsigned long long)n_layer[n]); if (!n_layer[n]) holes++; }
	printf("frames: %llu clocks, %llu compares, %llu mismatches, %llu late lines, %d coverage holes\n",
	       (unsigned long long)clks, (unsigned long long)cmps, (unsigned long long)mism, (unsigned long long)late, holes);
	for (int k = 0; k < 11; k++) printf("  %-22s %llu\n", names[k], (unsigned long long)vals[k]);
	if (mism || late || holes) { printf("FAIL\n"); return 1; }
	printf("PASS\n");
	return 0;
}
