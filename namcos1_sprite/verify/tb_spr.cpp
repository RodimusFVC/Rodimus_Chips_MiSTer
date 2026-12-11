// tb_spr.cpp -- namcos1_sprite RTL against a reference of the System 1 sprite draw, per pixel, plus the VBLANK copy.
//
//   Vtb_top frames <n> <seed> [lat_min lat_max [rom reads in flight, default 16]]
//
// Reference = namcos1_sprite.cpp draw_sprites / copy_sprites with the namcos1 callbacks (namcos1_v.cpp: priority
// (attr2 & 0xe0) >> 5 -> mask (0xff << (p + 1)) & 0xff, bank (code & 0xff) + (bank << 8), colour 0x7f = shadow with
// pens 0-14 DRAWMODE_SHADOW, shadow table 0x800-0xfff -> +0x800) and the drawgfx.cpp priority pixel ops (prio_transpen /
// prio_transtable: mask | 1 << 31, priority 31 after a drawn pixel, shadow sets bit 7), drawn over a random tile picture
// (per pixel: opaque, priority 0-7, pen; priority map = tile priority, 0 where none) inside the visible area, as
// screen_update does. Result codes: sprite pen 0-0x7FF, tile 0x800 + pen, shadowed tile 0x1000 + pen, black 0x2000.
// The chip's pix_sel / pix_pen + the same tile pixel map to the same codes. Sprite RAM is the bench's: CPU writes
// (snooped by the chip), the chip's port B (list reads, copy). Bytes 10-15 / offsets / flip change only between the copy
// and the first line drawn; bytes 4-9 and 0x7F2 any time; the copy is checked byte for byte after every VBLANK.
// ROM rows: random latency, in order, up to 16 in flight, random grant delay. A line not drawn by the time it is shown
// counts as late. crt_flip (CRT Flip) toggles at random in VBLANK: raster (x, y) then shows picture point (287 - x,
// 223 - y), so the bench feeds that point's tile pixel and compares with that point's reference. Exit 0 + "PASS" only with 0 mismatches, 0 copy errors, 0 late lines and no coverage holes.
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
static const int BLACK = 0x2000;
static uint8_t ram[2048], spr[1 << 20];
static bool mflip = false, mcopy = false, shadow_en = true;
static bool crt = false, crt_frame = false;    // CRT Flip: set in VBLANK / latched by the chip at line 0

// ---------------- tile picture + reference ----------------
static bool topq[H][W];
static int tpri[H][W], tpen[H][W];
static int ref[H][W];
static uint64_t n_blocked = 0, n_closed = 0, n_shadowed = 0, n_shadow_blocked = 0, n_wide = 0, n_tiny = 0, n_shadow_2nd = 0;
static unsigned shade_rate = 8;
static int pile = 0;                            // SPRPILE=1: every list is 127 32 x 32 sprites on the same 32 lines (worst case)
static uint8_t pile_y = 0x80;                // one sprite in shade_rate is a shadow (colour 0x7F)

static int elem_pixel(unsigned code, int x, int y)
{
	uint8_t b = spr[code * 512 + (y >> 4) * 256 + (x >> 4) * 128 + (y & 15) * 8 + ((x & 15) >> 1)];
	return (x & 1) ? (b & 15) : (b >> 4);
}

static void new_tiles()
{
	int mode = rnd(4);                            // 0: no tiles, 1: all opaque, else random
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++) {
			topq[y][x] = mode == 0 ? false : mode == 1 ? true : rnd(4) != 0;
			tpri[y][x] = rnd(8);
			tpen[y][x] = rnd(0x800);
		}
}

static void render_ref()
{
	static const int sizes[4] = { 16, 8, 32, 4 };
	static uint8_t pri[H][W];
	static bool sfail[H][W];                     // a shadow pixel failed here (a later one may still pass)
	memset(sfail, 0, sizeof(sfail));
	for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++) {
			ref[y][x] = topq[y][x] ? 0x800 + tpen[y][x] : BLACK;
			pri[y][x] = topq[y][x] ? tpri[y][x] : 0;
		}
	const int sprite_xoffs = ram[0x7f5] + ((ram[0x7f4] & 1) << 8);
	const int sprite_yoffs = ram[0x7f7];
	for (int src = 0x800 - 0x20; src >= 0; src -= 0x10) {
		const uint8_t attr1 = ram[src + 10], attr2 = ram[src + 14];
		unsigned color = ram[src + 12];
		bool flipx = attr1 & 0x20, flipy = attr2 & 1;
		const int sizex = sizes[(attr1 & 0xc0) >> 6], sizey = sizes[(attr2 & 0x06) >> 1];
		const int tx = (attr1 & 0x18) & ~(sizex - 1), ty = (attr2 & 0x18) & ~(sizey - 1);
		int sx = ram[src + 13] + ((color & 1) << 8);
		int sy = -ram[src + 15] - sizey;
		unsigned sprite = (ram[src + 11] & 0xff) + ((attr1 & 7) << 8);
		const uint32_t pri_mask = (((0xffu << (((attr2 & 0xe0) >> 5) + 1)) & 0xff)) | (1u << 31);
		color >>= 1;
		sx += sprite_xoffs;
		sy -= sprite_yoffs;
		if (mflip) { sx = -sx - sizex; sy = -sy - sizey; flipx = !flipx; flipy = !flipy; }
		sy++;
		const bool shadow = shadow_en && color == 0x7f;
		const int dx0 = sx & 0x1ff, dy0 = ((sy + 16) & 0xff) - 16;
		bool drew = false;
		for (int dy = 0; dy < sizey; dy++)
			for (int dx = 0; dx < sizex; dx++) {
				int X = dx0 + dx, Y = dy0 + dy;
				if (X < XO || X > XO + W - 1 || Y < YO || Y > YO + H - 1) continue;
				int pen = elem_pixel(sprite, tx + (flipx ? sizex - 1 - dx : dx), ty + (flipy ? sizey - 1 - dy : dy));
				if (pen == 15) continue;
				uint8_t &p = pri[Y - YO][X - XO];
				int &d = ref[Y - YO][X - XO];
				drew = true;
				if (!shadow) {
					if (((1u << (p & 0x1f)) & pri_mask) == 0) d = color * 16 + pen;
					else if ((p & 0x1f) == 31) n_closed++; else n_blocked++;
					p = 31;
				} else {
					if ((p & 0x80) == 0 && ((1u << (p & 0x1f)) & pri_mask) == 0) {
						if (d >= 0x800 && d < 0x1000) d += 0x800;
						if (sfail[Y - YO][X - XO]) n_shadow_2nd++;
						p |= 0x80;
						n_shadowed++;
					} else { n_shadow_blocked++; if ((p & 0x80) == 0 && (p & 0x1f) != 31) sfail[Y - YO][X - XO] = true; }
				}
			}
		if (drew && sizex == 32) n_wide++;
		if (drew && (sizex == 4 || sizey == 4)) n_tiny++;
	}
}

static void copy_ref(uint8_t *m)
{
	for (int i = 0; i < 0x800; i += 16)
		for (int j = 10; j < 16; j++) m[i + j] = m[i + j - 6];
}

// ---------------- bench models ----------------
static unsigned hc = 0, vc = 0, div8 = 0;
static unsigned ram_a_prev = 0;
struct Req { unsigned code, row, half; };
static std::deque<Req> waiting;
static int gnt_wait = 0;
struct Ans { uint64_t due; uint64_t q; };
static std::deque<Ans> flight;
static unsigned lat_min = 6, lat_max = 60, infl = 16;
static uint64_t last_due = 0;
struct Exp { uint64_t due; int x, y; };
static std::deque<Exp> expect_q;
static uint64_t mism = 0, cmps = 0, late = 0, frames_cmp = 0, copy_err = 0, copies = 0;
static uint64_t n_spr = 0, n_shd = 0, n_reqs = 0, n_lowlat = 0, n_hilat = 0, n_flip = 0, n_noshadow = 0, n_reset = 0, n_crt = 0;
static bool compare_on = false;
struct Wr { unsigned a, d; };
static std::deque<Wr> cpuq;
static unsigned cpu_gap = 0;

static uint64_t rom_row(const Req &r)
{
	uint64_t q = 0;
	unsigned base = r.code * 512 + (r.row >> 4) * 256 + r.half * 128 + (r.row & 15) * 8;
	for (int b = 0; b < 8; b++) q |= (uint64_t)spr[base + b] << (8 * b);
	return q;
}

static int code_of(int sel, int pen, int x, int y)
{
	if (sel == 1) return pen;
	if (!topq[y][x]) return BLACK;
	return (sel == 2 ? 0x1000 : 0x800) + tpen[y][x];
}

static void tick()
{
	t->ce_pix = div8 == 7;
	t->hc = hc; t->vc = vc;
	t->vblank = vc >= 240;
	uint8_t q_now = ram[ram_a_prev & 0x7FF];
	t->ram_q = q_now;
	t->cpu_we = 0;
	if (cpu_gap) cpu_gap--;
	else if (!cpuq.empty()) { t->cpu_we = 1; t->cpu_a = cpuq.front().a; t->cpu_d = cpuq.front().d; cpu_gap = 3; }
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
	// the tile pixel for the output compared after this clock
	if (!expect_q.empty() && expect_q.front().due == clks + 1) {
		int x = expect_q.front().x, y = expect_q.front().y;
		if (crt_frame) { x = W - 1 - x; y = H - 1 - y; }
		t->t_opq = topq[y][x]; t->t_pri = tpri[y][x];
	}

	unsigned a_now = t->ram_a;
	bool we_b = t->ram_we; unsigned d_b = t->ram_d;
	bool we_c = t->cpu_we; unsigned a_c = t->cpu_a, d_c = t->cpu_d;
	t->clk = 0; t->eval();
	t->clk = 1; t->eval();
	clks++;
	ram_a_prev = a_now;                          // registered read: next clock's q = this clock's address, old data
	if (we_b) ram[a_now & 0x7FF] = d_b;
	if (we_c) {
		ram[a_c] = d_c;
		cpuq.pop_front();
		if (a_c == 0x7F2) mcopy = true;
		if (a_c == 0x7F6) mflip = d_c & 1;
	}
	if (t->rom_req) { waiting.push_back({ t->rom_code, t->rom_row, t->rom_half }); n_reqs++; }

	while (!expect_q.empty() && expect_q.front().due == clks) {
		int x = expect_q.front().x, y = expect_q.front().y;
		expect_q.pop_front();
		if (!compare_on) continue;
		if (crt_frame) { x = W - 1 - x; y = H - 1 - y; }
		int got = code_of(t->pix_sel, t->pix_pen, x, y), want = ref[y][x];
		cmps++;
		if (want < 0x800) n_spr++;
		if (want >= 0x1000 && want < 0x1800) n_shd++;
		if (got != want) {
			if (mism < 20) printf("MISMATCH frame %llu x %d y %d: rtl sel %u pen %03X -> %04X, ref %04X (tile %d/%d/%03X)\n",
			                      (unsigned long long)frames_cmp, x, y, t->pix_sel, t->pix_pen, got, want,
			                      topq[y][x], tpri[y][x], tpen[y][x]);
			mism++;
		}
	}

	if (div8 == 7) {
		bool vis = hc >= XO && hc < XO + W && vc >= YO && vc < YO + H;
		if (vis) {
			expect_q.push_back({ clks + 1, (int)hc - XO, (int)vc - YO });
			if (hc == XO && compare_on && t->tb_top__DOT__dut__DOT__rline <= vc) late++;
		}
		if (++hc == 384) { hc = 0; if (++vc == 264) vc = 0; }
	}
	div8 = (div8 + 1) & 7;
}

// one sprite entry's six bytes (attr1, code, color, x, attr2, y)
static void rand_entry(uint8_t *b, int density)
{
	b[0] = rnd(256);                                             // attr1: size / flip / offset / bank
	if (density == 2) b[0] = (b[0] & 0x3F) | 0x80;               // all 32 wide
	b[1] = rnd(256);
	b[2] = rnd(shade_rate) == 0 ? 0xFE | rnd(2) : rnd(256);      // colour 0x7F (shadow)
	b[3] = rnd(256);
	b[4] = rnd(256);
	if (density == 2) b[4] = (b[4] & 0xF9) | 0x04;               // 32 high
	b[5] = density == 0 && rnd(2) ? 0x10 + rnd(8) : rnd(256);    // light: half of them above the screen
	if (density == 3) { b[0] = (b[0] & 0x3F) | 0x80; b[4] = (b[4] & 0xF9) | 0x04; b[5] = pile_y; }   // all 32 x 32 on the same lines
}

static void cpu(unsigned a, unsigned d) { cpuq.push_back({ a & 0x7FF, d & 0xFF }); }

// VBLANK window (after the copy): the list itself, offsets, flip, the next list in 4-9, copy request
static void vblank_writes()
{
	int density = pile ? 3 : rnd(4) == 0 ? 2 : rnd(2);
	shade_rate = rnd(3) == 0 ? 2 : 8;             // some frames: half the sprites are shadows
	int n = pile || rnd(6) == 0 ? 127 : rnd(40);
	for (int k = 0; k < n; k++) {
		unsigned e = n == 127 ? k : rnd(127);
		uint8_t b[6];
		rand_entry(b, density);
		for (int j = 0; j < 6; j++) cpu(e * 16 + 10 + j, b[j]);
	}
	if (rnd(3) == 0) { cpu(0x7F4, rnd(256)); cpu(0x7F5, rnd(256)); cpu(0x7F7, rnd(256)); }
	if (rnd(3) == 0) cpu(0x7F6, mflip ? 0 : 1);                  // flip toggles one VBLANK in 3
	for (int k = 0; k < 20; k++) { unsigned e = rnd(127); uint8_t b[6]; rand_entry(b, density); for (int j = 0; j < 6; j++) cpu(e * 16 + 4 + j, b[j]); }
	if (rnd(2)) cpu(0x7F2, rnd(256));
}

// visible area: next list (4-9), scratch (0-3), copy request
static void frame_writes()
{
	for (int k = 0; k < 30; k++) {
		unsigned e = rnd(127);
		uint8_t b[6];
		rand_entry(b, rnd(2));
		for (int j = 0; j < 6; j++) cpu(e * 16 + 4 + j, b[j]);
		cpu(e * 16 + rnd(4), rnd(256));
	}
	if (rnd(2)) cpu(0x7F2, rnd(256));
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	if (argc < 3) { fprintf(stderr, "usage: Vtb_top frames <n> <seed> [lat_min lat_max [infl]]\n"); return 2; }
	unsigned nframes = strtoul(argv[2], nullptr, 0);
	rng.seed(strtoull(argv[3], nullptr, 0));
	if (argc >= 6) { lat_min = strtoul(argv[4], nullptr, 0); lat_max = strtoul(argv[5], nullptr, 0); }
	if (argc >= 7) infl = strtoul(argv[6], nullptr, 0);
	t = new Vtb_top;
	t->xoffs = XO; t->yoffs = YO; t->shadow_en = 1; t->crt_flip = 0;
	pile = getenv("SPRPILE") != nullptr;
	for (unsigned e = 0; e < 2048; e++) {                        // elements: transparent / opaque / mixed
		int kind = rnd(4);
		for (int k = 0; k < 512; k++) {
			uint8_t v = rnd(256);
			if (kind == 0) v = 0xFF;
			else if (kind == 1) { if ((v >> 4) == 15) v &= 0x7F; if ((v & 15) == 15) v &= 0xF7; }
			else { if (rnd(3) == 0) v |= 0xF0; if (rnd(3) == 0) v |= 0x0F; }
			spr[e * 512 + k] = v;
		}
	}
	for (auto &b : ram) b = rnd(256);
	t->rst = 1; tick(); tick(); t->rst = 0;
	mflip = false; mcopy = false;
	vblank_writes();
	new_tiles();

	unsigned frame = 0;
	uint8_t expect_ram[2048];
	bool check_copy = false;
	while (frame < nframes) {
		tick();
		if (div8 != 0 || hc != 0) continue;
		if (vc == 240) {                                        // VBLANK: the copy (if requested) happens now
			memcpy(expect_ram, ram, sizeof(ram));
			if (mcopy) { copy_ref(expect_ram); copies++; }
			mcopy = false;
			check_copy = true;
			if (compare_on) frames_cmp++;
			frame++;
		}
		if (vc == 246 && check_copy) {
			check_copy = false;
			for (int k = 0; k < 2048; k++)
				if (ram[k] != expect_ram[k]) { if (copy_err < 10) printf("COPY %03X ram %02X expect %02X\n", k, ram[k], expect_ram[k]); copy_err++; }
			if (rnd(4) == 0) { shadow_en = !shadow_en; t->shadow_en = shadow_en; }
			if (rnd(3) == 0) { crt = !crt; t->crt_flip = crt; }
			vblank_writes();
			// once, half way: a reset (as an MRA reload); RAM keeps its contents
			if (frame == nframes / 2 && !n_reset) {
				waiting.clear(); flight.clear(); expect_q.clear(); cpuq.clear();
				t->rst = 1; tick(); tick(); t->rst = 0;
				mflip = false; mcopy = false;
				vblank_writes();
				n_reset++;
			}
		}
		if (vc == 10) {                                         // every write of the VBLANK window is in
			if (!cpuq.empty()) printf("bench: %zu writes still queued at line 10\n", cpuq.size());
			new_tiles();
			render_ref();
			compare_on = frame >= 2;
			if (mflip) n_flip++;
			if (!shadow_en) n_noshadow++;
			crt_frame = crt;
			if (crt && compare_on) n_crt++;
		}
		if (vc == 40) frame_writes();
	}

	int holes = 0;
	const char *names[] = { "frames compared", "pixels compared", "sprite pixels", "shadowed pixels", "ROM rows",
	                        "low-latency answers", "high-latency answers", "flipped frames", "no-shadow frames", "copies",
	                        "tile-blocked pixels", "closed (first wins)", "shadow blocked", "32-wide sprites",
	                        "4-pixel sprites", "resets", "shadow after a failed", "CRT-flipped frames" };
	uint64_t vals[] = { frames_cmp, cmps, n_spr, n_shd, n_reqs, n_lowlat, n_hilat, n_flip, n_noshadow, copies,
	                    n_blocked, n_closed, n_shadow_blocked, n_wide, n_tiny, n_reset, n_shadow_2nd, n_crt };
	const int NV = sizeof(vals) / sizeof(vals[0]);
	for (int k = 0; k < NV; k++) if (!vals[k] && !(k == 5 && lat_min >= 20)) holes++;
	printf("frames: %llu clocks, %llu compares, %llu mismatches, %llu copy errors, %llu late lines, %d coverage holes\n",
	       (unsigned long long)clks, (unsigned long long)cmps, (unsigned long long)mism, (unsigned long long)copy_err,
	       (unsigned long long)late, holes);
	for (int k = 0; k < NV; k++) printf("  %-22s %llu\n", names[k], (unsigned long long)vals[k]);
	if (mism || copy_err || late || holes) { printf("FAIL\n"); return 1; }
	printf("PASS\n");
	return 0;
}
