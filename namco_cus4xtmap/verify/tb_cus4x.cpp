// tb_cus4x.cpp -- namco_cus4xtmap RTL against a reference of the CUS42 + CUS43 draw (scroll offsets, flip), per pixel.
//
//   Vtb_top frames <n> <seed> [lat_min lat_max [rom reads in flight, default 16]]
//
// Reference = the draw as the device and the tilemap engine define it (namco_cus4xtmap.cpp get_tile_info / init_scroll /
// set_offset -> scrolldx / scrolldy, tilemap.cpp effective_rowscroll / colscroll), with the raw MAME set_offset numbers
// of three boards: namcos86 tilegen 0 (47, 422, -9, 9) and tilegen 1 (46, 422, -9, 9), screen x 67-354; baraduke
// (-26, -227, -9, 9), screen x 0-287. The RTL gets sx_n / sx_f / sy_n / sy_f computed from those numbers, so a wrong
// derivation shows as mismatches. Each layer's pixel {pen, colour, priority} is compared on its own (the board does
// transparency and layer order). The chip renders lines ahead of the beam, the reference draws whole frames, so registers
// / VRAM change only between "every line rendered" and the end of the visible area. ROM answers: random latency, in
// order, up to 16 in flight, random grant delay. crt_flip toggles at random between frames: the RTL pixel at (x, y) is
// then compared with the reference at (287 - x, 223 - y). Half way: reset and the next board configuration. Exit 0 +
// "PASS" only with 0 mismatches, 0 late lines and no coverage holes.
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <random>

static Vtb_top *t;
static std::mt19937_64 rng;
static unsigned rnd(unsigned n) { return n ? (unsigned)(rng() % n) : 0; }
static uint64_t clks = 0;

static const int W = 288, H = 224;
struct Cfg { const char *name; int XO, YO, xoffs, fxoffs, yoffs, fyoffs; };
static const Cfg cfgs[3] = {
	{ "namcos86 tilegen 0", 67, 16, 47, 422, -9, 9 },
	{ "namcos86 tilegen 1", 67, 16, 46, 422, -9, 9 },
	{ "baraduke",            0, 16, -26, -227, -9, 9 },
};
static Cfg cf;

static uint8_t vram[8192];
static uint8_t tiles[2][1024][8][8];           // pens per (layer, code, row, pixel): the board's ROM after its decode
static uint8_t xh[2], xl[2], yr[2];

// ---------------- reference ----------------
struct Px { int pen, col, pri; };
static Px ref[2][H][W];
static bool flip = false;
static bool crt = false, crt_frame = false;

// tilemap.cpp effective_rowscroll / colscroll (scroll negated when flipped, as init_scroll does): the map coordinate
// shown at screen position pos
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
	static const int adj[2] = { 0, 2 };
	const int xext = cf.XO + (cf.XO + W - 1) + 1, yext = cf.YO + (cf.YO + H - 1) + 1;
	for (int n = 0; n < 2; n++) {
		int dx = cf.xoffs + adj[n];
		long sx = (xh[n] << 8) | xl[n], sy = yr[n];
		for (int y = 0; y < H; y++)
			for (int x = 0; x < W; x++) {
				unsigned tx = map_coord(cf.XO + x, dx, cf.fxoffs - dx, sx, 512, xext, flip);
				unsigned ty = map_coord(cf.YO + y, cf.yoffs, cf.fyoffs, sy, 256, yext, flip);
				unsigned a = n * 0x1000 + ((ty >> 3) * 64 + (tx >> 3)) * 2;
				unsigned attr = vram[a + 1], code = vram[a] | ((attr & 3) << 8);
				ref[n][y][x] = { tiles[n][code][ty & 7][tx & 7], (int)attr, (xh[n] >> 1) & 7 };
			}
	}
}

// ---------------- bench models ----------------
static unsigned hc = 0, vc = 0, div8 = 0;
static unsigned vram_a_prev = 0;
struct Req { unsigned layer, code, row; };
static std::deque<Req> waiting;                 // requested, not yet granted
static int gnt_wait = 0;
struct Ans { uint64_t due; uint32_t q; };
static std::deque<Ans> flight;
static unsigned lat_min = 6, lat_max = 60, infl = 16;
static uint64_t last_due = 0;
static std::deque<std::pair<uint64_t, std::pair<int, int>>> expect_q;   // (due clock, (x, y))
static uint64_t mism = 0, cmps = 0, late = 0, frames_cmp = 0;
static uint64_t n_req = 0, n_lowlat = 0, n_hilat = 0, n_flip = 0, n_crt = 0, n_reload = 0, n_pen7 = 0, n_pri[8], n_cfg[3];
static bool compare_on = false;
static int cfg_i = 0;

static uint32_t rom_row(const Req &r)
{
	uint32_t q = 0;
	for (int p = 0; p < 8; p++) q |= (uint32_t)tiles[r.layer][r.code][r.row][p] << (3 * p);
	return q;
}

static std::deque<std::pair<unsigned, unsigned>> bus;    // pending register writes

static void set_cfg(int k)
{
	cfg_i = k; cf = cfgs[k];
	t->xoffs = cf.XO; t->yoffs = cf.YO;
	// map X / Y shown at visible pixel 0 / line 0 before the scroll (layer 0), from the set_offset numbers
	t->sx_n = (unsigned)(cf.XO - cf.xoffs) & 511;
	t->sx_f = (unsigned)(cf.fxoffs - cf.xoffs - cf.XO - W) & 511;
	t->sy_n = (unsigned)(cf.YO - cf.yoffs) & 255;
	t->sy_f = (unsigned)(cf.fyoffs - cf.YO - H) & 255;
}

static void check(int n, int x, int y)
{
	const Px &r = crt_frame ? ref[n][H - 1 - y][W - 1 - x] : ref[n][y][x];
	unsigned v = n ? t->pix1_v : t->pix0_v, pen = n ? t->pix1_pen : t->pix0_pen;
	unsigned col = n ? t->pix1_col : t->pix0_col, pri = n ? t->pix1_pri : t->pix0_pri;
	bool ok = v && pen == (unsigned)r.pen && col == (unsigned)r.col && pri == (unsigned)r.pri;
	cmps++;
	if (r.pen == 7) n_pen7++;
	n_pri[r.pri]++;
	if (!ok) {
		if (mism < 20) printf("MISMATCH %s frame %llu layer %d x %d y %d: rtl v%u %u/%02X/%u ref %d/%02X/%d\n", cf.name,
		                      (unsigned long long)frames_cmp, n, x, y, v, pen, col, pri, r.pen, r.col, r.pri);
		mism++;
	}
}

static void tick()
{
	t->ce_pix = div8 == 7;
	t->hc = hc; t->vc = vc;
	t->vram_q = vram[vram_a_prev & 0x1FFF];
	if (!bus.empty()) { t->cs = 1; t->addr = bus.front().first; t->din = bus.front().second; bus.pop_front(); }
	else { t->cs = rnd(50) == 0; t->addr = 3 | (rnd(2) << 2); t->din = rnd(256); }   // registers 3 / 7 do not exist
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

	if (t->rom_req) { waiting.push_back({ (unsigned)t->rom_layer, (unsigned)t->rom_code, (unsigned)t->rom_row }); n_req++; }

	while (!expect_q.empty() && expect_q.front().first == clks) {
		int x = expect_q.front().second.first, y = expect_q.front().second.second;
		expect_q.pop_front();
		if (!compare_on) continue;
		check(0, x, y);
		check(1, x, y);
	}

	if (div8 == 7) {
		bool vis = (int)hc >= cf.XO && (int)hc < cf.XO + W && (int)vc >= cf.YO && (int)vc < cf.YO + H;
		if (vis) {
			expect_q.push_back({ clks + 1, { (int)hc - cf.XO, (int)vc - cf.YO } });
			if ((int)hc == cf.XO && compare_on && t->tb_top__DOT__dut__DOT__rline <= vc - cf.YO) late++;
		}
		if (++hc == 384) { hc = 0; if (++vc == 264) vc = 0; }
	}
	div8 = (div8 + 1) & 7;
}

static void wr(unsigned a, unsigned v)
{
	unsigned n = a >> 2, r = a & 3;
	if (r == 0) xh[n] = v; else if (r == 1) xl[n] = v; else if (r == 2) yr[n] = v;
	bus.push_back({ a, v });
}

static void random_state(bool all)
{
	for (unsigned a : { 0u, 1u, 2u, 4u, 5u, 6u }) if (all || rnd(3) == 0) wr(a, rnd(256));
	// both layers' priorities step through 0-7 every frame (layer 1 four ahead), so every value is shown within 8 frames
	{
		static unsigned rot = 0;
		for (unsigned n = 0; n < 2; n++) wr(n << 2, (xh[n] & 0xF1) | (((rot + 4 * n) & 7) << 1));
		rot++;
	}
	if (rnd(3) == 0) { flip = !flip; t->flip = flip; }
	if (rnd(3) == 0) { crt = !crt; t->crt_flip = crt; }
	int nw = all ? 8192 : (int)rnd(1500);
	for (int k = 0; k < nw; k++) { unsigned a = all ? (unsigned)k : rnd(8192); vram[a] = rnd(256); }
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { fprintf(stderr, "usage: Vtb_top frames <n> <seed> [lat_min lat_max [infl]]\n"); return 2; }
	unsigned nframes = strtoul(argv[2], nullptr, 0);
	unsigned seed = strtoul(argv[3], nullptr, 0);
	rng.seed(seed);
	if (argc >= 6) { lat_min = strtoul(argv[4], nullptr, 0); lat_max = strtoul(argv[5], nullptr, 0); }
	if (argc >= 7) infl = strtoul(argv[6], nullptr, 0);
	t = new Vtb_top;
	t->flip = 0; t->crt_flip = 0;
	auto new_roms = []() {
		for (int n = 0; n < 2; n++)
			for (int c = 0; c < 1024; c++) {
				int kind = rnd(5);                   // some all-transparent and all-opaque tiles
				for (int r = 0; r < 8; r++)
					for (int p = 0; p < 8; p++) tiles[n][c][r][p] = kind == 0 ? 7 : kind == 1 ? rnd(7) : rnd(8);
			}
	};
	new_roms();
	set_cfg(seed % 3);
	t->rst = 1; tick(); tick(); t->rst = 0;
	memset(xh, 0, 2); memset(xl, 0, 2); memset(yr, 0, 2);
	random_state(true);

	render_ref();
	unsigned frame = 0;
	bool reloaded = false, applied = true;
	while (frame < nframes) {
		tick();
		// the chip's frame start: the ce_pix at hc == XO, 4 (NL) lines before the first visible line
		if ((int)vc == cf.YO - 4 && (int)hc == cf.XO + 1 && div8 == 0) {
			if (compare_on) frames_cmp++;
			compare_on = true;
			frame++;
			applied = false;
			n_cfg[cfg_i]++;
			if (flip) n_flip++;
			crt_frame = crt;
			if (crt) n_crt++;
		}
		// half way: another board configuration (and new ROMs) after a reset, as an MRA reload
		if (frame == nframes / 2 && !reloaded && (int)vc == cf.YO + H - 1 && hc == 0 && div8 == 0) {
			reloaded = true;
			new_roms();
			waiting.clear(); flight.clear(); bus.clear(); expect_q.clear();
			t->rst = 1; tick(); tick(); t->rst = 0;
			set_cfg((cfg_i + 1) % 3);
			for (unsigned a : { 0u, 1u, 2u, 4u, 5u, 6u }) bus.push_back({ a, a == 0 || a == 4 ? xh[a >> 2] : a == 1 || a == 5 ? xl[a >> 2] : yr[a >> 2] });
			compare_on = false;
			applied = true;
			n_reload++;
		}
		// between "all lines rendered" and the end of the visible area: change state for the next frame
		if (!applied && t->tb_top__DOT__dut__DOT__rline == H && (int)vc >= cf.YO + 40 && (int)vc < cf.YO + H - 1) {
			if (frame != nframes / 2) random_state(rnd(16) == 0);
			applied = true;
		}
		if (!applied && (int)vc == cf.YO + H - 1) applied = true;
		if ((int)vc == cf.YO + H && hc == 10 && div8 == 0) render_ref();
	}

	int holes = 0;
	const char *names[] = { "frames compared", "pixels compared", "tile requests", "low-latency answers", "high-latency answers",
	                        "flipped frames", "CRT-flipped frames", "reloads", "pen 7 pixels" };
	uint64_t vals[] = { frames_cmp, cmps, n_req, n_lowlat, n_hilat, n_flip, n_crt, n_reload, n_pen7 };
	for (int k = 0; k < 9; k++) if (!vals[k] && !(k == 3 && lat_min >= 20)) holes++;
	for (int p = 0; p < 8; p++) { printf("  priority %d pixels      %llu\n", p, (unsigned long long)n_pri[p]); if (!n_pri[p]) holes++; }
	int cfg_seen = 0;
	for (int k = 0; k < 3; k++) { printf("  %-22s %llu frames\n", cfgs[k].name, (unsigned long long)n_cfg[k]); if (n_cfg[k]) cfg_seen++; }
	if (cfg_seen < 2) holes++;                   // each run covers two configurations (seeds cover all three)
	printf("frames: %llu clocks, %llu compares, %llu mismatches, %llu late lines, %d coverage holes\n",
	       (unsigned long long)clks, (unsigned long long)cmps, (unsigned long long)mism, (unsigned long long)late, holes);
	for (int k = 0; k < 9; k++) printf("  %-22s %llu\n", names[k], (unsigned long long)vals[k]);
	if (mism || late || holes) { printf("FAIL\n"); return 1; }
	printf("PASS\n");
	return 0;
}
