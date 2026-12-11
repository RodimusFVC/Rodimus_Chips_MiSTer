// tb_z80.cpp -- the fleet Z80 (t80sv) runs a program from an MC-8123-encrypted ROM through mc8123; its bus trace (every
// read value it took, every write, every I/O access, in order) must equal the trace of the same program run from the
// plain ROM.  The board is the System 16B sound map: 0000-7FFF ROM (encrypted, through the chip, en = !A15),
// F800-FFFF RAM, I/O ports answered by the bench.
//
//   1. plain run (no chip): the trace, plus which ROM addresses the CPU fetched with M1 and which it read as data
//      (an address read both ways stops the run: a real encrypted ROM cannot serve it)
//   2. encrypted ROM: every byte the CPU fetched with M1 encrypted with the opcode key half, every byte it read as data
//      with the data half (inverse of MAME's decrypt(), searched), unread bytes random
//   3. encrypted runs: block RAM ROM / key ports (vin tied 1, CPU clock enable free running) must give the identical
//      trace clock for clock; slow ports (ROM 1-12 clocks, key 1-15 clocks; CPU clock enable held until vout) must give
//      the identical trace as far as it gets.
//   usage: Vtb_z80 [CLOCKS] [KEY ...] [--div N]   default 3000000 clocks per run, keys 7 (Shinobi LCG) and 2 (random C),
//          CPU clock enable every N fabric clocks (default 6).
//   Three encrypted runs per key: block RAM ports with the address / M1 latched at the start of each read; slow ports
//   (latched); block RAM ports fed straight from the CPU's live address bus and M1_n (as the 16B sound board feeds rom0).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "Vtb_z80.h"
#include "verilated.h"
#include "mc8123_ref.h"
#include "keys.h"

#ifndef LAT
#define LAT 1
#endif

static Vtb_z80 *t;
static uint64_t rs = 0x6a09e667f3bcc909ull;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

struct Ev { char k; uint16_t a; uint8_t d; };
static inline bool same(const Ev &x, const Ev &y) { return x.k == y.k && x.a == y.a && x.d == y.d; }

static uint8_t plain[0x8000], enc[0x8000], cls[0x8000];
static uint8_t key[0x2000];
static int cen_div = 6;
static bool live_bus = false;       // the chip and the block RAMs see the CPU's live address and M1_n (block RAM mode)

//----------------------------------------------------------------------------------------------------------------------
// the program (hand-assembled Z80; only its bus trace matters)
//----------------------------------------------------------------------------------------------------------------------
struct Seg { uint16_t at; std::vector<uint8_t> b; };
static const Seg prog[] = {
	{ 0x0000, { 0xC3, 0x00, 0x02 } },                                   // JP 0200
	{ 0x0038, { 0xD3, 0x47, 0xC9 } },                                   // RST 38: OUT (47),A ; RET
	{ 0x0200, { 0x31, 0x00, 0x00,                                       // LD SP,0000
	            0xDD, 0x21, 0x00, 0xF8,                                 // LD IX,F800
	            0xFD, 0x21, 0x00, 0x40,                                 // LD IY,4000
	            0x21, 0x00, 0x40,                                       // LD HL,4000
	            0x11, 0x00, 0xF9,                                       // LD DE,F900
	            0x01, 0x40, 0x00,                                       // LD BC,0040
	            0xED, 0xB0,                                             // LDIR            (ROM table -> RAM: data reads)
	            0x06, 0x20,                                             // LD B,20
	            0xFD, 0x7E, 0x05,                                       // 0218: LD A,(IY+5)
	            0xDD, 0x77, 0x03,                                       // LD (IX+3),A
	            0xDD, 0xCB, 0x03, 0x46,                                 // BIT 0,(IX+3)    (DD CB d op: op is a data read)
	            0xFD, 0xCB, 0x07, 0x7E,                                 // BIT 7,(IY+7)
	            0xCB, 0x27,                                             // SLA A
	            0xED, 0x44,                                             // NEG
	            0x3A, 0x10, 0x40,                                       // LD A,(4010)
	            0x32, 0x10, 0xF8,                                       // LD (F810),A
	            0xCD, 0x80, 0x02,                                       // CALL 0280
	            0xD3, 0x40,                                             // OUT (40),A
	            0xFD, 0x23,                                             // INC IY
	            0x10, 0xDF,                                             // DJNZ 0218
	            0x21, 0x00, 0x50,                                       // LD HL,5000
	            0x01, 0x00, 0x01,                                       // LD BC,0100
	            0x3E, 0x77,                                             // LD A,77
	            0xED, 0xB1,                                             // CPIR            (ROM table: data reads)
	            0xF5, 0xE5, 0xC5, 0xC1, 0xE1, 0xF1,                     // PUSH AF/HL/BC, POP BC/HL/AF
	            0xD3, 0x41,                                             // OUT (41),A
	            0x7C, 0xD3, 0x42,                                       // LD A,H ; OUT (42),A
	            0x7D, 0xD3, 0x43,                                       // LD A,L ; OUT (43),A
	            0xDB, 0x44,                                             // IN A,(44)
	            0xD3, 0x45,                                             // OUT (45),A
	            0xFF,                                                   // RST 38
	            0xC3, 0x00, 0x03 } },                                   // JP 0300
	{ 0x0280, { 0x4F,                                                   // LD C,A
	            0x81,                                                   // ADD A,C
	            0xE6, 0x3F,                                             // AND 3F
	            0x5F,                                                   // LD E,A
	            0x16, 0x40,                                             // LD D,40
	            0x1A,                                                   // LD A,(DE)       (ROM table)
	            0xDD, 0x86, 0x03,                                       // ADD A,(IX+3)
	            0xC9 } },                                               // RET
	{ 0x0300, { 0x21, 0x20, 0xF8,                                       // LD HL,F820
	            0x06, 0x10,                                             // LD B,10
	            0xDD, 0xCB, 0x05, 0xC6,                                 // 0305: SET 0,(IX+5)
	            0xDD, 0xCB, 0x05, 0x8E,                                 // RES 1,(IX+5)
	            0xDD, 0x7E, 0x05,                                       // LD A,(IX+5)
	            0xED, 0x67,                                             // RRD
	            0x23,                                                   // INC HL
	            0xFD, 0x7E, 0x00,                                       // LD A,(IY+0)
	            0xFD, 0x23,                                             // INC IY
	            0xED, 0x4F,                                             // LD R,A
	            0xED, 0x5F,                                             // LD A,R
	            0xD3, 0x46,                                             // OUT (46),A
	            0x10, 0xE5,                                             // DJNZ 0305
	            0xC3, 0x00, 0x00 } },                                   // JP 0000
};

//----------------------------------------------------------------------------------------------------------------------
// one run: mode 0 = plain ROM, no chip; 1 = encrypted ROM, block RAM ports; 2 = encrypted ROM, slow ports
//----------------------------------------------------------------------------------------------------------------------
struct Stats { uint64_t m1 = 0, rd = 0, io = 0, wr = 0, stall = 0; };

static std::vector<Ev> run(int mode, uint64_t nclk, Stats &st)
{
	std::vector<Ev> tr;
	static uint8_t ram[0x10000];
	memset(ram, 0, sizeof ram);
	const uint8_t *rom = mode == 0 ? plain : enc;

	t->reset_n = 0; t->cen = 1; t->di = 0xff; t->en = 0; t->m1 = 0; t->ca = 0; t->key_d = 0; t->din = 0; t->vin = 0;
	for (int i = 0; i < 16; i++) { t->clk = 0; t->eval(); t->clk = 1; t->eval(); }
	t->clk = 0; t->eval();
	t->reset_n = 1;

	bool in_rd = false, rom_rt = false, rm1 = false, wr_prev = false, stall = false, presented = false;
	char rk = 'R';
	uint16_t ra = 0, ka = 0, bram_ka = 0, bram_ra = 0;
	uint8_t last_di = 0xff;
	int div = 0, wait = 0, lmax = 0;
	for (uint64_t c = 0; c < nclk; c++) {
		// bus state after the previous edge
		bool mrd = !t->mreq_n && !t->rd_n && t->rfsh_n;
		bool ird = !t->iorq_n && !t->rd_n && t->m1_n;
		bool mwr = !t->mreq_n && !t->wr_n;
		bool iwr = !t->iorq_n && !t->wr_n;
		if (in_rd && !mrd && !ird) {                            // read over: record what the CPU took
			tr.push_back(Ev{ rk, ra, last_di });
			in_rd = false; rom_rt = false;
		}
		if (mrd && !in_rd) {                                    // a memory read starts: latch address and M1
			in_rd = true; ra = t->a; rm1 = !t->m1_n; rk = rm1 ? 'M' : 'R';
			rom_rt = ra < 0x8000;
			if (rm1) st.m1++; else st.rd++;
			if (mode == 0 && rom_rt) cls[ra] |= rm1 ? 1 : 2;
			if (mode == 2 && rom_rt) { stall = true; presented = false; wait = 0;
			                           int lr = 1 + rnd() % 12, lk = 1 + rnd() % 15; lmax = lr > lk ? lr : lk; }
		}
		if (ird && !in_rd) { in_rd = true; ra = t->a & 0xff; rk = 'I'; st.io++; }
		if ((mwr || iwr) && !wr_prev) {
			tr.push_back(Ev{ mwr ? 'W' : 'O', (uint16_t)(mwr ? t->a : (t->a & 0xff)), t->dout });
			if (mwr && t->a >= 0xf800) ram[t->a] = t->dout;
			st.wr++;
		}
		wr_prev = mwr || iwr;

		// the chip: the latched read, en = !A15 (16B sound map)
		t->ca = ra; t->m1 = rm1; t->en = rom_rt;
		if (live_bus && mode == 1) { t->ca = t->a; t->m1 = !t->m1_n; t->en = !(t->a & 0x8000); }
		t->eval();                                              // key_a for this clock
		if (mode == 1) {
			t->vin = 1; t->key_d = key[bram_ka]; t->din = rom[bram_ra];    // block RAMs: last clock's addresses
		} else if (mode == 2) {
			if (stall && !presented) {
				if (wait == 0) ka = t->key_a;                   // both reads issued in the first clock
				if (wait == lmax) { t->vin = 1; t->key_d = key[ka]; t->din = rom[ra]; presented = true; }
				else { t->vin = 0; t->key_d = (uint8_t)rnd(); t->din = (uint8_t)rnd(); }
				wait++;
			} else { t->vin = 0; t->key_d = (uint8_t)rnd(); t->din = (uint8_t)rnd(); }
		}
		if (mode == 2 && stall && presented && t->vout) stall = false;   // dout valid (and held from now on)

		uint8_t di = 0xff;
		if (in_rd) {
			if (rk == 'I') di = 0xa5 ^ (uint8_t)ra;
			else if (rom_rt) di = mode == 0 ? rom[ra] : t->dec;
			else di = ram[ra];
		}
		t->di = di; last_di = di;
		if (stall) st.stall++;
		t->cen = !stall && (div % cen_div == 0);
		if (!stall) div++;

		t->eval();
		bram_ka = t->key_a; bram_ra = t->ca;                    // what the block RAMs register at this edge
		t->clk = 1; t->eval();
		t->clk = 0; t->eval();
	}
	return tr;
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	t = new Vtb_z80;
	uint64_t nclk = 3000000;
	std::vector<int> keys;
	int npos = 0;
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--div") && i + 1 < argc) { cen_div = atoi(argv[++i]); continue; }
		if (npos++ == 0) nclk = strtoull(argv[i], nullptr, 0); else keys.push_back(atoi(argv[i]));
	}
	if (cen_div < 1) cen_div = 1;
	if (keys.empty()) keys = { NRAND + 0, 2 };

	for (int i = 0; i < 0x8000; i++) plain[i] = (uint8_t)rnd();
	for (const Seg &s : prog) memcpy(plain + s.at, s.b.data(), s.b.size());
	memset(cls, 0, sizeof cls);

	Stats s0;
	std::vector<Ev> ref = run(0, nclk, s0);
	int nop = 0, ndat = 0, nboth = 0;
	for (int i = 0; i < 0x8000; i++) { nop += cls[i] == 1; ndat += cls[i] == 2; nboth += cls[i] == 3; }
	printf("plain run: %zu events (M1 %llu, data reads %llu, I/O reads %llu, writes %llu); ROM bytes fetched as opcode %d, read as data %d, both %d\n",
	       ref.size(), (unsigned long long)s0.m1, (unsigned long long)s0.rd, (unsigned long long)s0.io, (unsigned long long)s0.wr, nop, ndat, nboth);
	if (nboth) { fprintf(stderr, "program reads a ROM byte both ways\n"); return 2; }
	uint64_t outs = 0;
	for (const Ev &e : ref) outs += e.k == 'O';
	if (ref.size() < 100000 || outs < 1000) { fprintf(stderr, "plain run too short / no output\n"); return 2; }

	int bad = 0;
	for (int k : keys) {
		make_key(k, key);
		mc8123_device dev(key);
		for (int a = 0; a < 0x8000; a++) {
			if (!cls[a]) { enc[a] = (uint8_t)rnd(); continue; }
			bool op = cls[a] == 1;
			int found = -1;
			for (int e = 0; e < 256 && found < 0; e++) if (dev.decrypt(a, e, op) == plain[a]) found = e;
			if (found < 0) { fprintf(stderr, "no inverse at %04x\n", a); return 2; }
			enc[a] = (uint8_t)found;
		}
		int differ = 0;
		for (int a = 0; a < 0x8000; a++) differ += cls[a] && enc[a] != plain[a];
		char kn[160]; key_name(k, kn, sizeof kn);
		for (int rm = 1; rm <= 3; rm++) {
			int mode = rm == 3 ? 1 : rm;
			live_bus = rm == 3;
			Stats st;
			std::vector<Ev> tr = run(mode, nclk, st);
			size_t n = tr.size() < ref.size() ? tr.size() : ref.size();
			size_t first = n;
			for (size_t i = 0; i < n && first == n; i++) if (!same(tr[i], ref[i])) first = i;
			bool ok = first == n && (mode == 2 || tr.size() == ref.size()) && n > 50000;
			printf("key %d (%s), %s ports, STAGES=%d: %zu events compared (ROM bytes changed by the encryption: %d), %s%s\n",
			       k, kn, rm == 1 ? "block RAM (latched)" : rm == 2 ? "slow (latched)" : "block RAM (live bus)", LAT, n, differ,
			       ok ? "identical" : "DIFFERENT",
			       mode == 2 ? "" : (tr.size() == ref.size() ? "" : " (length differs)"));
			if (mode == 2) printf("    slow ports: %llu stall clocks\n", (unsigned long long)st.stall);
			if (first < n) printf("    first difference at event %zu: got %c %04x %02x, plain %c %04x %02x\n",
			                      first, tr[first].k, tr[first].a, tr[first].d, ref[first].k, ref[first].a, ref[first].d);
			bad += !ok;
		}
	}
	printf("RESULT job=z80 stages=%d cen_div=%d runs=%zu bad=%d\n", LAT, cen_div, keys.size() * 3, bad);
	delete t;
	return bad ? 1 : 0;
}
