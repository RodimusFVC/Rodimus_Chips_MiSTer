// tb_mc8123.cpp -- lockstep of rtl/mc8123.sv against MAME's code (mc8123_ref.h).
//   usage: Vtb_top <job> [args] [--first]        (--first: exit at the first mismatch; default counts them all)
// jobs:
//   decode                 every key byte x every byte x opcode / data, key_d driven directly (131,072 vectors)
//   keyaddr                every address x opcode / data: key_a == the index MAME's decrypt() reads
//   sweep K [STEP]         key K of the key list: every address (every STEP-th, default 1) x every byte x opcode / data,
//                          key_d = key[key_a] through the chip's own key_a, dout == MAME decrypt(addr, byte, opcode)
//   passthru N SEED        en = 0, random everything: dout == din
//   hold N SEED            vin random strobes, garbage between them: vout = vin delayed, dout changes only after vin
//   bus BOARD PORT K N SEED  Z80-like bus traffic: BOARD 0 = System 16B sound (0000-7FFF encrypted, 8000-DFFF raw bank),
//                          1 = System 1 Block Gal (0000-7FFF encrypted, 8000-BFFF raw), 2 = System 2 (0000-BFFF encrypted,
//                          4 banks at 8000); PORT 0 = block RAM ROM / key ports (1 clock, vin tied 1), 1 = slow ports
//                          (ROM 1-12 clocks, key 1-15 clocks, independent; vin strobe); expected = MAME decode() output
//   keys                   print the key list
//   quick                  decode + keyaddr + passthru + hold + sweep (1 key, every 7th address) + bus (3 boards x 2 ports)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <vector>
#include "Vtb_top.h"
#include "verilated.h"
#include "mc8123_ref.h"

#ifndef LAT
#define LAT 1
#endif

static Vtb_top *dut;
static uint64_t rs = 0x243f6a8885a308d3ull;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

enum { C_DECODE, C_KEYADDR, C_SWEEP, C_PASS, C_HOLD, C_BUS, NC };
static const char *cname[NC] = { "decode", "keyaddr", "sweep", "passthru", "hold", "bus" };
static bool first_only = false;
static uint64_t mism[NC], nvec[NC];

static void fail(int cls, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void fail(int cls, const char *fmt, ...)
{
	if (mism[cls]++ < 5) {
		va_list ap; va_start(ap, fmt);
		fprintf(stderr, "MISMATCH %s: ", cname[cls]); vfprintf(stderr, fmt, ap); fprintf(stderr, "\n");
		va_end(ap);
	}
	if (first_only) { fprintf(stderr, "DIVERGENCE (first mismatch, job %s)\n", cname[cls]); exit(1); }
}

static uint64_t clocks = 0;
static inline void clock_once()
{
	dut->eval();                                    // inputs settle before the edge, as on a board
	dut->clk = 1; dut->eval();
	dut->clk = 0; dut->eval();
	clocks++;
}

#include "keys.h"

//----------------------------------------------------------------------------------------------------------------------
// pipelined compare: expected value checked LAT clocks after its vector was applied
//----------------------------------------------------------------------------------------------------------------------
struct Pend { uint8_t exp; uint32_t a; uint8_t v, k, op; };
static Pend pq[4]; static int np = 0;
static void pq_check(int cls)
{
	nvec[cls]++;
	if (dut->dout != pq[0].exp || !dut->vout)
		fail(cls, "a %04x op %d key %02x din %02x: rtl %02x (vout %d) ref %02x",
		     pq[0].a, pq[0].op, pq[0].k, pq[0].v, dut->dout, dut->vout, pq[0].exp);
	for (int i = 1; i < np; i++) pq[i - 1] = pq[i];
	np--;
}
static inline void pq_push(int cls, const Pend &p) { pq[np++] = p; if (np == LAT) pq_check(cls); }
static void pq_flush(int cls) { while (np > 0) { clock_once(); pq_check(cls); } }

//----------------------------------------------------------------------------------------------------------------------
// jobs
//----------------------------------------------------------------------------------------------------------------------
static void job_decode()
{
	for (int k = 0; k < 256; k++)
		for (int op = 0; op < 2; op++)
			for (int v = 0; v < 256; v++) {
				dut->en = 1; dut->vin = 1; dut->m1 = op; dut->key_d = k; dut->din = v; dut->a = (uint16_t)rnd();
				clock_once();
				pq_push(C_DECODE, Pend{ mc8123_device::decrypt_internal(v, k, op), dut->a, (uint8_t)v, (uint8_t)k, (uint8_t)op });
			}
	pq_flush(C_DECODE);
}

static void job_keyaddr()
{
	// probe arrays: byte i of K[j] is 00 (decrypts) when bit j of the index is set, FF (passes) otherwise;
	// byte 00 decrypts to DE (opcode) / FF (data) under key 00, so decrypt(addr, 00, op) != 00 reveals the bit
	static uint8_t K[13][0x2000];
	for (int j = 0; j < 12; j++) for (int i = 0; i < 0x2000; i++) K[j][i] = (((i & 0xfff) >> j) & 1) ? 0x00 : 0xff;
	for (int i = 0; i < 0x2000; i++) K[12][i] = (i >= 0x1000) ? 0x00 : 0xff;
	mc8123_device dev(K[0]);
	for (int op = 0; op < 2; op++)
		for (uint32_t a = 0; a < 0x10000; a++) {
			dut->a = a; dut->m1 = op;
			dut->eval();
			int idx = 0;
			for (int j = 0; j < 12; j++) { dev.set_key(K[j]); idx |= (dev.decrypt(a, 0x00, op) != 0x00) << j; }
			dev.set_key(K[12]);
			int hi = dev.decrypt(a, 0x00, op) != 0x00;
			if (hi == op) fail(C_KEYADDR, "probe sanity op %d hi %d a %04x", op, hi, a);
			int want = idx | (hi << 12);
			nvec[C_KEYADDR]++;
			if (dut->key_a != want) fail(C_KEYADDR, "op %d a %04x: rtl key_a %04x ref %04x", op, a, dut->key_a, want);
		}
}

static void job_sweep(int k, int step)
{
	static uint8_t key[0x2000];
	make_key(k, key);
	mc8123_device dev(key);
	for (int op = 1; op >= 0; op--)
		for (uint32_t a = 0; a < 0x10000; a += step) {
			dut->a = a; dut->m1 = op; dut->en = 1; dut->vin = 1;
			dut->eval();
			uint8_t kb = key[dut->key_a];                           // the key port, looked up through key_a
			for (int v = 0; v < 256; v++) {
				dut->din = v; dut->key_d = kb;
				clock_once();
				pq_push(C_SWEEP, Pend{ dev.decrypt(a, v, op), a, (uint8_t)v, kb, (uint8_t)op });
			}
		}
	pq_flush(C_SWEEP);
}

static void job_passthru(uint64_t n)
{
	for (uint64_t i = 0; i < n; i++) {
		uint64_t r = rnd();
		dut->en = 0; dut->vin = 1; dut->m1 = r & 1; dut->key_d = r >> 8; dut->din = r >> 16; dut->a = r >> 24;
		clock_once();
		pq_push(C_PASS, Pend{ (uint8_t)(r >> 16), (uint32_t)((r >> 24) & 0xffff), (uint8_t)(r >> 16), (uint8_t)(r >> 8), (uint8_t)(r & 1) });
	}
	pq_flush(C_PASS);
}

static void job_hold(uint64_t n)
{
	// history of what was presented in each clock; after the edge that ends clock t the chip shows vout = vin(t+1-LAT)
	// and dout = the expected value of the latest vin clock <= t+1-LAT
	const int H = 8;
	bool hv[H] = { false }; uint8_t he[H] = { 0 };
	bool have = false; uint8_t cur = 0;
	dut->vin = 0;
	for (int i = 0; i < 4; i++) clock_once();                   // drain anything earlier jobs left in the pipe
	have = false;
	for (uint64_t t = 0; t < n; t++) {
		uint64_t r = rnd();
		bool v = (r % 3) == 0;
		dut->vin = v; dut->en = (r >> 2) & 1; dut->m1 = (r >> 3) & 1; dut->din = r >> 8; dut->key_d = r >> 16;
		dut->a = r >> 24;
		uint8_t e = dut->en ? mc8123_device::decrypt_internal(dut->din, dut->key_d, dut->m1) : dut->din;
		hv[t % H] = v; he[t % H] = e;
		clock_once();
		if (t + 1 >= (uint64_t)LAT) {
			uint64_t s = t + 1 - LAT;
			if (hv[s % H]) { have = true; cur = he[s % H]; }
			nvec[C_HOLD]++;
			if (dut->vout != hv[s % H]) fail(C_HOLD, "clock %llu: vout %d want %d", (unsigned long long)t, dut->vout, hv[s % H]);
			if (have && dut->dout != cur) fail(C_HOLD, "clock %llu: dout %02x want %02x (held)", (unsigned long long)t, dut->dout, cur);
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Z80-like bus traffic
//----------------------------------------------------------------------------------------------------------------------
struct Bus {
	int board, port;
	uint8_t key[0x2000];
	std::vector<uint8_t> raw, ops, dat, bankraw;
	uint8_t ram[0x10000];
	int bank = 0;
	uint8_t last = 0; bool have = false;
	uint64_t n_op_enc = 0, n_dat_enc = 0, n_raw = 0, n_ram = 0, n_io = 0, n_ddcb4 = 0, n_bank = 0, n_wait = 0, n_held = 0;
};

enum { R_CHIP, R_RAM, R_IO };
struct Route { int r; bool en; uint8_t store, exp; };

static Route route(Bus &B, uint16_t a, bool m1)
{
	Route o{ R_IO, false, 0xff, 0xff };
	if (B.board == 0) {                                         // System 16B sound Z80
		if (a < 0x8000) { o = { R_CHIP, true, B.raw[a], m1 ? B.ops[a] : B.dat[a] }; }
		else if (a < 0xe000) { uint8_t b = B.bankraw[(B.bank * 0x4000 + (a - 0x8000)) % B.bankraw.size()]; o = { R_CHIP, false, b, b }; }
		else if (a >= 0xf800) o.r = R_RAM;
	} else if (B.board == 1) {                                  // System 1, Block Gal: decode(rom, ops, 0x8000)
		if (a < 0x8000) { o = { R_CHIP, true, B.raw[a], m1 ? B.ops[a] : B.dat[a] }; }
		else if (a < 0xc000) { o = { R_CHIP, false, B.raw[a], B.dat[a] }; }   // bank1 = region + 8000, not decoded
		else if (a < 0xe000) o.r = R_RAM;
	} else {                                                    // System 2: decode(rom, ops, region size), banks at 10000
		if (a < 0xc000) {
			uint32_t off = a < 0x8000 ? a : 0x10000 + B.bank * 0x4000 + (a & 0x3fff);
			o = { R_CHIP, true, B.raw[off], m1 ? B.ops[off] : B.dat[off] };
		} else if (a < 0xe000) o.r = R_RAM;
	}
	// the board's en (the README hookups) must equal "this read went through MAME's decode()"
	bool en_board = (B.board == 2) ? (a < 0xc000) : !(a & 0x8000);
	if (o.r == R_CHIP && en_board != o.en) { fprintf(stderr, "bench route bug\n"); exit(2); }
	return o;
}

static void bus_idle_clock(Bus &B)
{
	if (B.port == 0) { dut->vin = 1; dut->din = (uint8_t)rnd(); dut->key_d = (uint8_t)rnd(); clock_once(); return; }
	dut->vin = 0; dut->din = (uint8_t)rnd(); dut->key_d = (uint8_t)rnd();
	clock_once();
	nvec[C_BUS]++; B.n_held++;
	if (dut->vout || (B.have && dut->dout != B.last)) fail(C_BUS, "idle clock: vout %d dout %02x want held %02x", dut->vout, dut->dout, B.last);
}

static void bus_read(Bus &B, uint16_t a, bool m1)
{
	Route ro = route(B, a, m1);
	if (ro.r == R_RAM) {
		B.n_ram++;
		for (int i = 0; i < 2; i++) bus_idle_clock(B);           // read served by the board, chip not involved
		return;
	}
	if (ro.r == R_IO) { B.n_io++; for (int i = 0; i < 2; i++) bus_idle_clock(B); return; }
	if (ro.en) { if (m1) B.n_op_enc++; else B.n_dat_enc++; } else B.n_raw++;
	dut->a = a; dut->m1 = m1; dut->en = ro.en;
	if (B.port == 0) {
		// block RAM ports: address in clock 0, ROM byte and key byte in clock 1, vin tied 1
		dut->vin = 1;
		dut->eval();
		uint16_t ka = dut->key_a;
		clock_once();
		dut->din = ro.store; dut->key_d = B.key[ka];
		for (int s = 0; s < LAT; s++) clock_once();
		nvec[C_BUS]++;
		if (dut->dout != ro.exp || !dut->vout)
			fail(C_BUS, "bram board %d a %04x m1 %d en %d: rtl %02x ref %02x", B.board, a, m1, ro.en, dut->dout, ro.exp);
		int extra = rnd() % 6;                                   // the Z80 samples later; ports keep answering
		for (int i = 0; i < extra; i++) {
			clock_once(); nvec[C_BUS]++;
			if (dut->dout != ro.exp) fail(C_BUS, "bram board %d a %04x: dout moved while held", B.board, a);
		}
		B.last = ro.exp; B.have = true;
		return;
	}
	// slow ports: both reads issued in clock 0 (key address = key_a of clock 0), answers after independent latencies;
	// the caller presents both bytes with vin = 1 in the clock the later one is there, garbage otherwise
	dut->vin = 0;
	dut->eval();
	uint16_t ka = dut->key_a;
	int lr = 1 + rnd() % 12, lk = 1 + rnd() % 15, l = lr > lk ? lr : lk;
	for (int t = 1; t < l; t++) { B.n_wait++; bus_idle_clock(B); }
	dut->din = ro.store; dut->key_d = B.key[ka]; dut->vin = 1;
	clock_once();
	// only the vin clock counts: everything else may change now
	dut->vin = 0; dut->din = (uint8_t)rnd(); dut->key_d = (uint8_t)rnd();
	dut->m1 = rnd() & 1; dut->en = rnd() & 1; dut->a = (uint16_t)rnd();
	for (int s = 1; s < LAT; s++) clock_once();
	nvec[C_BUS]++;
	if (dut->dout != ro.exp || !dut->vout)
		fail(C_BUS, "slow board %d a %04x m1 %d en %d lr %d lk %d: rtl %02x (vout %d) ref %02x",
		     B.board, a, m1, ro.en, lr, lk, dut->dout, dut->vout, ro.exp);
	B.last = ro.exp; B.have = true;
	int extra = rnd() % 6;
	for (int i = 0; i < extra; i++) bus_idle_clock(B);
}

static void bus_write(Bus &B, uint16_t a)
{
	Route ro = route(B, a, false);
	if (ro.r == R_RAM) B.ram[a] = (uint8_t)rnd();
	for (int i = 0; i < 2; i++) bus_idle_clock(B);
}

static uint16_t jump_target(Bus &B)
{
	uint64_t r = rnd() % 100;
	if (r < 70) return rnd() & 0x7fff;                          // fixed encrypted ROM
	if (r < 92) return 0x8000 + rnd() % (B.board == 0 ? 0x6000 : 0x4000);   // banked / raw ROM window
	if (B.board == 0) return rnd() & 0x7fff;                    // 16B: MAME's opcode map has no RAM
	return 0xc000 + rnd() % 0x2000;                             // System 1 / 2: code in RAM (MAME: raw)
}

static void job_bus(int board, int port, int k, uint64_t n)
{
	static Bus B;
	B = Bus();
	B.board = board; B.port = port;
	make_key(k, B.key);
	size_t rsz = board == 0 ? 0x8000 : board == 1 ? 0x10000 : 0x20000;
	B.raw.resize(rsz); B.ops.assign(rsz, 0); B.dat.resize(rsz);
	for (auto &x : B.raw) x = (uint8_t)rnd();
	B.dat = B.raw;
	mc8123_device dev(B.key);
	unsigned dlen = board == 2 ? (unsigned)rsz : 0x8000;        // the drivers' decode() lengths
	dev.decode(B.dat.data(), B.ops.data(), dlen);
	for (size_t i = dlen; i < rsz; i++) B.ops[i] = B.raw[i];  // not decoded: MAME's opcode map reads the region
	if (board == 0) { B.bankraw.resize(0x20000); for (auto &x : B.bankraw) x = (uint8_t)rnd(); }
	for (auto &x : B.ram) x = (uint8_t)rnd();

	uint16_t pc = 0, sp = board == 0 ? 0xffff : 0xdfff;
	dut->vin = port == 0; dut->en = 0; dut->m1 = 0;
	for (int i = 0; i < 4; i++) clock_once();
	B.have = false;
	auto m1fetch = [&](void) {
		bus_read(B, pc, true); pc++;
		// refresh (T3-T4): refresh address on the bus, M1 inactive, no read
		dut->a = (uint16_t)rnd() & 0x7f; dut->m1 = 0; dut->en = 0;
		bus_idle_clock(B);
	};
	for (uint64_t i = 0; i < n; i++) {
		uint64_t r = rnd() % 100;
		if (r < 6) { pc = jump_target(B); continue; }
		if (r < 8 && board != 1) { B.bank = rnd() % (board == 0 ? 8 : 4); B.n_bank++; continue; }
		// one instruction
		uint64_t p = rnd() % 100;
		if (p < 70) m1fetch();                                  // plain opcode
		else if (p < 78) { m1fetch(); m1fetch(); }             // CB xx
		else if (p < 86) { m1fetch(); m1fetch(); }             // ED xx
		else if (p < 96) { m1fetch(); m1fetch(); bus_read(B, pc, false); pc++; }   // DD/FD xx d
		else { m1fetch(); m1fetch(); bus_read(B, pc, false); pc++; bus_read(B, pc, false); pc++; B.n_ddcb4++; }  // DD CB d op
		int nops = rnd() % 3;                                   // immediate / address operands: data reads at PC
		for (int j = 0; j < nops; j++) { bus_read(B, pc, false); pc++; }
		uint64_t d = rnd() % 100;
		if (d < 20) bus_read(B, (uint16_t)(rnd() & 0xbfff), false);          // table read from ROM
		else if (d < 30) bus_read(B, board == 0 ? 0xf800 + rnd() % 0x800 : 0xc000 + rnd() % 0x2000, false);
		else if (d < 40) bus_write(B, board == 0 ? 0xf800 + rnd() % 0x800 : 0xc000 + rnd() % 0x2000);
		else if (d < 46) { sp -= 2; bus_write(B, sp); bus_write(B, sp + 1); }
		else if (d < 52) { bus_read(B, sp, false); bus_read(B, sp + 1, false); sp += 2; }
	}
	char kn[160]; key_name(k, kn, sizeof kn);
	printf("  bus board %d port %s key %d (%s): opcode-enc %llu data-enc %llu raw %llu ram %llu io %llu ddcb4 %llu bank %llu waits %llu held-checks %llu\n",
	       board, port ? "slow" : "bram", k, kn, (unsigned long long)B.n_op_enc, (unsigned long long)B.n_dat_enc,
	       (unsigned long long)B.n_raw, (unsigned long long)B.n_ram, (unsigned long long)B.n_io, (unsigned long long)B.n_ddcb4,
	       (unsigned long long)B.n_bank, (unsigned long long)B.n_wait, (unsigned long long)B.n_held);
}

//----------------------------------------------------------------------------------------------------------------------
int main(int argc, char **argv)
{
	std::vector<const char *> a;
	for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--first")) first_only = true; else a.push_back(argv[i]); }
	if (a.empty()) { fprintf(stderr, "usage: Vtb_top <job> [args] [--first]\n"); return 2; }
	Verilated::commandArgs(argc, argv);
	dut = new Vtb_top;
	dut->clk = 0; dut->en = 0; dut->m1 = 0; dut->a = 0; dut->din = 0; dut->key_d = 0; dut->vin = 0;
	dut->eval();

	const char *job = a[0];
	auto arg = [&](size_t i, uint64_t d) { return i < a.size() ? strtoull(a[i], nullptr, 0) : d; };
	if (!strcmp(job, "keys")) {
		for (int k = 0; k < NKEYS; k++) { char kn[160]; key_name(k, kn, sizeof kn); printf("%2d %s\n", k, kn); }
		return 0;
	} else if (!strcmp(job, "decode")) job_decode();
	else if (!strcmp(job, "keyaddr")) job_keyaddr();
	else if (!strcmp(job, "sweep")) {
		int k = (int)arg(1, 0), step = (int)arg(2, 1);
		if (k < 0 || k >= NKEYS || step < 1) { fprintf(stderr, "bad key / step\n"); return 2; }
		char kn[160]; key_name(k, kn, sizeof kn);
		printf("  sweep key %d (%s), address step %d\n", k, kn, step);
		job_sweep(k, step);
	} else if (!strcmp(job, "passthru")) { rs ^= arg(2, 1) * 0x2545F4914F6CDD1Dull; job_passthru(arg(1, 1000000)); }
	else if (!strcmp(job, "hold")) { rs ^= arg(2, 1) * 0x2545F4914F6CDD1Dull; job_hold(arg(1, 1000000)); }
	else if (!strcmp(job, "bus")) {
		int board = (int)arg(1, 0), port = (int)arg(2, 0), k = (int)arg(3, 0);
		if (board < 0 || board > 2 || port < 0 || port > 1 || k < 0 || k >= NKEYS) { fprintf(stderr, "bad bus args\n"); return 2; }
		rs ^= arg(5, 1) * 0x2545F4914F6CDD1Dull;
		job_bus(board, port, k, arg(4, 1000000));
	} else if (!strcmp(job, "quick")) {
		job_decode(); job_keyaddr(); job_passthru(200000); job_hold(500000);
		job_sweep(NRAND + 0, 7);
		for (int b = 0; b < 3; b++) for (int p = 0; p < 2; p++) job_bus(b, p, (b == 0) ? NRAND + 1 : (b == 1) ? NRAND + 3 : NRAND + 5, 40000);
	} else { fprintf(stderr, "unknown job %s\n", job); return 2; }

	uint64_t tot = 0, bad = 0;
	printf("mc8123 lockstep, STAGES=%d (latency %d), job %s, %llu clocks\n", LAT, LAT, job, (unsigned long long)clocks);
	for (int c = 0; c < NC; c++) {
		if (!nvec[c] && !mism[c]) continue;
		printf("  %-9s %12llu compared  %llu mismatches\n", cname[c], (unsigned long long)nvec[c], (unsigned long long)mism[c]);
		tot += nvec[c]; bad += mism[c];
	}
	printf("RESULT job=%s stages=%d compared=%llu mismatches=%llu\n", job, LAT, (unsigned long long)tot, (unsigned long long)bad);
	delete dut;
	if (bad) { fprintf(stderr, "DIVERGENCE\n"); return 1; }
	return 0;
}
