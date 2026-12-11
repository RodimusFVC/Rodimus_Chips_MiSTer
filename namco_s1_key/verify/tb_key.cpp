// tb_key.cpp -- lockstep bench: namco_s1_key (Verilator) against MAME's own key handlers (ref_key.h), for every game's
// key configuration as MAME's own init_<game>() sets it up (key type from the handler it installs, id, type-3 ops).
// Accesses come CPU-like: one every 17-40 clocks (a 6809 bus cycle is 32 clocks at 49.152 MHz; the chip's division
// takes 16). Per access: a read's dout against the MAME handler's return value (which also applies MAME's read side
// effect); for the type-3 RNG op (MAME: machine().rand()) dout must equal the chip's own LFSR byte instead. After every
// clock: the 8 key bytes; type 2: the numerator high word; once the division is done: quotient / remainder (16 bits,
// what the reads can see). busy must be low at every read. Exit 1 on the first mismatch.
//   all <accesses per game> <seed>   every game config, then 64 synthetic type-3 configs (random overlapping op
//                                    numbers through MAME's own key_type_3_init), random traffic, occasional resets
//   game <name> <accesses> <seed>    one config
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "Vtb_top.h"
#include "verilated.h"
#include "ref_key.h"

static Vtb_top *top;
static namcos1_state *ref;
static int ktype;
static unsigned long long n_clk = 0, n_cmp = 0, n_acc = 0;

enum { C_T0, C_T1_RD_RES, C_T1_RD_ID, C_T1_DZ, C_T2_RD_RES, C_T2_RD_ID, C_T2_CHAIN, C_T2_DZ, C_T2_QOVF, C_T3_REG, C_T3_RNG,
       C_T3_SWAP, C_T3_BOT, C_T3_TOP, C_T3_NONE, C_RD_OTHER, C_RST, C_NCOV };
static const char *COVN[] = { "no-key access", "type1 result read", "type1 id read", "type1 divide by 0", "type2 result read",
	"type2 id read", "type2 chained 32-bit numerator", "type2 divide by 0", "type2 quotient > FFFF", "type3 reg op",
	"type3 rng op", "type3 swap4 op", "type3 bottom4 op", "type3 top4 op", "type3 unhandled op", "read other offset", "reset" };
static unsigned long long cov[C_NCOV];

struct rng { unsigned long long s; unsigned next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 11); } };

static void fail(const char *what, unsigned got, unsigned want)
{
	printf("MISMATCH %s: rtl %X mame %X (clock %llu, access %llu, type %d)\n", what, got, want, n_clk, n_acc, ktype);
	exit(1);
}
static void eq(const char *what, unsigned got, unsigned want) { n_cmp++; if (got != want) fail(what, got, want); }
static unsigned p4(int v) { return v < 0 ? 0xF : (unsigned)v; }

static void compare_state()
{
	char nm[16];
	for (int i = 0; i < 8; i++) { snprintf(nm, sizeof nm, "key[%d]", i); eq(nm, top->tb_top__DOT__dut__DOT__key[i], ref->m_key[i]); }
	if (ktype == 2) {
		eq("high", top->tb_top__DOT__dut__DOT__high, ref->m_key_numerator_high_word & 0xffff);
		if (!top->busy) {
			eq("quotient", top->tb_top__DOT__dut__DOT__quo, ref->m_key_quotient & 0xffff);
			eq("remainder", top->tb_top__DOT__dut__DOT__rem_q, ref->m_key_reminder & 0xffff);
		}
	}
}

static void tick(int rst, int rd, int wr, unsigned a, unsigned din)
{
	top->rst = rst; top->rd = rd; top->wr = wr; top->a = a; top->din = din;
	top->clk = 0; top->eval();
	if (rd) {
		eq("busy at read", top->busy, 0);
		const int op = (a & 0x70) >> 4;
		const bool is_rng = ktype == 3 && op != ref->m_key_reg && op == ref->m_key_rng;
		unsigned want = 0;
		if (ktype) want = (ref->*(ref->c117.s.key_r))(a);         // MAME read, side effect included
		if (is_rng) { eq("rng op routes the LFSR", top->dout, top->tb_top__DOT__dut__DOT__lfsr & 0xff); cov[C_T3_RNG]++; }
		else eq("dout", top->dout, want);
		if (ktype == 0) cov[C_T0]++;
		if (ktype == 1) cov[a < 3 ? C_T1_RD_RES : a == 3 ? C_T1_RD_ID : C_RD_OTHER]++;
		if (ktype == 1 && a < 3 && ref->m_key[0] == 0) cov[C_T1_DZ]++;
		if (ktype == 2) cov[a < 4 ? C_T2_RD_RES : a == 4 ? C_T2_RD_ID : C_RD_OTHER]++;
		if (ktype == 3 && !is_rng) {
			if (op == ref->m_key_reg) cov[C_T3_REG]++;
			else if (op == ref->m_key_swap4) cov[C_T3_SWAP]++;
			else if (op == ref->m_key_bottom4) cov[C_T3_BOT]++;
			else if (op == ref->m_key_top4) cov[C_T3_TOP]++;
			else cov[C_T3_NONE]++;
		}
	}
	if (rst) { ref->machine_reset(); cov[C_RST]++; }
	else if (wr && ktype) {
		if (ktype == 2 && a == 3) {
			if (ref->m_key_numerator_high_word) cov[C_T2_CHAIN]++;
			const u32 d = (ref->m_key[0] << 8) | ref->m_key[1];
			const u32 n = (ref->m_key_numerator_high_word << 16) | (ref->m_key[2] << 8) | din;
			if (!d) cov[C_T2_DZ]++; else if (n / d > 0xffff) cov[C_T2_QOVF]++;
		}
		(ref->*(ref->c117.s.key_w))(a, din);
	} else if (wr) cov[C_T0]++;
	top->clk = 1; top->eval();
	n_clk++;
	compare_state();
}

static void run_game(int gi, unsigned long long accesses, rng &r)
{
	delete ref;
	ref = new namcos1_state;
	if (gi >= 0) (ref->*(KEY_INITS[gi].f))();
	else {
		// synthetic type-3 chip: MAME's own key_type_3_init with random (overlapping) op numbers, -1 = absent
		auto pr = [&r]() { return (r.next() % 4 == 0) ? -1 : (int)(r.next() % 8); };
		ref->key_type_3_init(r.next() & 0x1ff, pr(), pr(), r.next() % 8, pr(), pr(), pr());
	}
	const rd_fn kr = ref->c117.s.key_r;
	ktype = kr == &namcos1_state::key_type1_r ? 1 : kr == &namcos1_state::key_type2_r ? 2 : kr == &namcos1_state::key_type3_r ? 3 : 0;
	ref->machine_reset();
	top->cfg_type = ktype; top->cfg_id = ref->m_key_id & 0xff;
	top->cfg_reg = p4(ref->m_key_reg); top->cfg_rng = p4(ref->m_key_rng); top->cfg_swap4_arg = p4(ref->m_key_swap4_arg);
	top->cfg_swap4 = p4(ref->m_key_swap4); top->cfg_bottom4 = p4(ref->m_key_bottom4); top->cfg_top4 = p4(ref->m_key_top4);
	if (ktype != 3) { top->cfg_reg = top->cfg_rng = top->cfg_swap4_arg = top->cfg_swap4 = top->cfg_bottom4 = top->cfg_top4 = 0xF; }
	tick(1, 0, 0, 0, 0);
	for (unsigned long long i = 0; i < accesses; i++) {
		const unsigned gap = 17 + r.next() % 24;
		for (unsigned k = 0; k < gap; k++) tick(0, 0, 0, 0, 0);
		const int rst = (r.next() % 20000) == 0;
		unsigned a;
		const unsigned sel = r.next() % 16;
		if (ktype == 3) a = (sel < 12) ? ((r.next() & 7) << 4) | (r.next() & 0x0f) | ((r.next() % 8 == 0) ? (r.next() & 0x1f80) : 0) : r.next() & 0x1fff;
		else a = (sel < 13) ? (r.next() % 6) : r.next() & 0x1fff;
		unsigned din = r.next() & 0xff;
		if (ktype == 2 && r.next() % 4 == 0 && a < 2) din = r.next() % 3;     // small divisors: big quotients
		if (ktype == 1 && a == 0 && r.next() % 8 == 0) din = 0;
		const int rd = (r.next() % 2) == 0;
		n_acc++;
		tick(rst, rd, !rd, a, din);
	}
}

int main(int argc, char **argv)
{
	Verilated::commandArgs(argc, argv);
	top = new Vtb_top;
	const std::string mode = argc > 1 ? argv[1] : "all";
	const int ngames = sizeof(KEY_INITS) / sizeof(KEY_INITS[0]);
	if (mode == "all") {
		const unsigned long long n = strtoull(argv[2], nullptr, 0);
		rng r{ 0x9e3779b97f4a7c15ULL ^ ((unsigned long long)atoi(argv[3]) * 0x100000001b3ULL) };
		for (int i = 0; i < 8; i++) r.next();
		for (int g = 0; g < ngames; g++) run_game(g, n, r);
		for (int k = 0; k < 64; k++) run_game(-1, n / 8, r);     // synthetic type-3 configs (op priority, every ARG)
	} else if (mode == "game") {
		rng r{ 0x9e3779b97f4a7c15ULL ^ ((unsigned long long)atoi(argv[4]) * 0x100000001b3ULL) };
		int g = -1;
		for (int i = 0; i < ngames; i++) if (!strcmp(KEY_INITS[i].name, argv[2])) g = i;
		if (g < 0) { printf("no such init: %s\n", argv[2]); return 2; }
		run_game(g, strtoull(argv[3], nullptr, 0), r);
	} else { printf("usage: %s all <accesses> <seed> | game <name> <accesses> <seed>\n", argv[0]); return 2; }
	int holes = 0;
	for (int i = 0; i < C_NCOV; i++) if (!cov[i] && mode == "all") { printf("coverage hole: %s\n", COVN[i]); holes++; }
	printf("PASS %s: %llu clocks, %llu accesses, %llu compares, 0 mismatches, %d coverage holes\n", mode.c_str(), n_clk, n_acc, n_cmp, holes);
	delete top;
	return 0;
}
