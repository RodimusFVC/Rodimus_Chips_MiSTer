// ref_selftest.cpp -- self-test of m6809_ref.h (MAME's 6809 family compiled standalone) + the cycles CSV writer.
//   ref_selftest                run every device's tests, print PASS / FAIL counts, exit non-zero on any FAIL
//   ref_selftest --csv <dir>    write cycles_6809.csv and cycles_6309.csv into <dir>
// The expected values are hand-derived from the MC6809 / HD6309 programming model + datasheet cycle counts, NOT read
// back from the model.  Where MAME deliberately differs, the check says so (see README "MAME behaviours").
#include "m6809_ref.h"
#include <string>
#include <utility>
#include <algorithm>

static long g_pass = 0, g_fail = 0;
static std::string g_dev;

static void chk(bool ok, const std::string &what, long got, long exp)
{
	if (ok) { g_pass++; return; }
	g_fail++;
	if (g_fail <= 80) std::printf("FAIL [%s] %s: got %ld (0x%lx), expected %ld (0x%lx)\n", g_dev.c_str(), what.c_str(), got, (unsigned long)got, exp, (unsigned long)exp);
}
#define EQ(w, g, e) chk((long)(g) == (long)(e), (w), (long)(g), (long)(e))
#define OK(w, c) chk((c), (w), 0, 1)

static std::string hx(int v, int w = 2) { char b[16]; std::snprintf(b, sizeof b, "%0*X", w, v); return b; }

struct Rg { int a = -1, b = -1, d = -1, x = -1, y = -1, u = -1, s = -1, dp = -1, cc = -1, pc = -1; };
typedef std::vector<std::pair<u16, u8>> Mem;

template <class DEV>
struct Fx
{
	using R = m6809_ref<DEV>;
	R r;
	static constexpr bool is6309 = R::is6309, kon = R::isKonami;
	static constexpr u16 ORG = 0x0200;

	Fx() { r.power_up(); if constexpr (kon) r.set_encryption_boundary(0x4000); fresh(); }
	void vec(u16 a, u16 t) { r.poke(a, t >> 8); r.poke(a + 1, t & 0xff); }
	// clean memory, vectors, reset, default registers
	void fresh()
	{
		std::fill(r.mem.begin(), r.mem.end(), 0);
		vec(0xFFF0, 0x0A70); vec(0xFFF2, 0x0A30); vec(0xFFF4, 0x0A20); vec(0xFFF6, 0x0A10);
		vec(0xFFF8, 0x0A00); vec(0xFFFA, 0x0A50); vec(0xFFFC, 0x0A40); vec(0xFFFE, ORG);
		r.m_input_queue.clear(); r.m_suspend = 0;
		r.execute_set_input(0, CLEAR_LINE); r.execute_set_input(1, CLEAR_LINE); r.execute_set_input(INPUT_LINE_NMI, CLEAR_LINE);
		r.reset();
		r.set_a(0); r.set_b(0); r.set_x(0x1000); r.set_y(0x2000); r.set_u(0x3000); r.set_s(0x4000); r.set_dp(0); r.set_cc(0);
		if constexpr (is6309) { r.set_e(0); r.set_f(0); r.set_v(0xffff); r.set_md(0); }
		r.pin_log.clear(); r.bus_log.clear();
	}
	void prep(std::initializer_list<u8> code, u16 org = ORG) { r.load(org, code); r.set_pc(org); r.bus_log.clear(); r.pin_log.clear(); }
	void prep(const std::vector<u8> &code, u16 org = ORG) { r.load(org, code); r.set_pc(org); r.bus_log.clear(); r.pin_log.clear(); }
	int run(int n = 1) { int c = 0; for (int i = 0; i < n; i++) c += r.step(); return c; }
	void apply(const Rg &p)
	{
		if (p.a >= 0) r.set_a(p.a);
		if (p.b >= 0) r.set_b(p.b);
		if (p.d >= 0) r.set_d(p.d);
		if (p.x >= 0) r.set_x(p.x);
		if (p.y >= 0) r.set_y(p.y);
		if (p.u >= 0) r.set_u(p.u);
		if (p.s >= 0) r.set_s(p.s);
		if (p.dp >= 0) r.set_dp(p.dp);
		if (p.cc >= 0) r.set_cc(p.cc);
	}
	void verify(const std::string &n, const Rg &e)
	{
		if (e.a >= 0) EQ(n + " A", r.a(), e.a);
		if (e.b >= 0) EQ(n + " B", r.b(), e.b);
		if (e.d >= 0) EQ(n + " D", r.d(), e.d);
		if (e.x >= 0) EQ(n + " X", r.x(), e.x);
		if (e.y >= 0) EQ(n + " Y", r.y(), e.y);
		if (e.u >= 0) EQ(n + " U", r.u(), e.u);
		if (e.s >= 0) EQ(n + " S", r.s(), e.s);
		if (e.dp >= 0) EQ(n + " DP", r.dp(), e.dp);
		if (e.cc >= 0) EQ(n + " CC", r.cc(), e.cc);
		if (e.pc >= 0) EQ(n + " PC", r.pc(), e.pc);
	}
	// every cycle of MAME's 6809 has exactly one bus access (stamps 1..n in order): true for all the documented opcodes
	void contiguous(const std::string &n, int cyc)
	{
		if constexpr (is6309) {   // the HD6309 .lst has internal cycles with no bus access (eat()): stamps only increase, within 1..cyc
			bool ok = (int)r.bus_log.size() <= cyc;
			for (size_t i = 0; ok && i < r.bus_log.size(); i++) ok = r.bus_log[i].cyc <= cyc && (i == 0 || r.bus_log[i].cyc > r.bus_log[i - 1].cyc);
			OK(n + " stamps increasing within the step", ok);
			return;
		}
		bool ok = (int)r.bus_log.size() == cyc;
		for (size_t i = 0; ok && i < r.bus_log.size(); i++) ok = r.bus_log[i].cyc == (int)i + 1;
		OK(n + " one bus access per cycle", ok);
	}
};

// ------------------------------------------------------------------------------------------------------------------
// table-driven instruction tests
struct TC { const char *name; std::vector<u8> code; Rg pre, exp; int cyc; Mem mp, me; };

template <class F> void run_tc(F &f, const TC &t)
{
	f.fresh();
	f.prep(t.code);
	f.apply(t.pre);
	for (auto &m : t.mp) f.r.poke(m.first, m.second);
	int c = f.run();
	std::string n = t.name;
	EQ(n + " cycles", c, t.cyc);
	Rg e = t.exp;
	if (e.pc < 0) e.pc = F::ORG + (int)t.code.size();
	f.verify(n, e);
	for (auto &m : t.me) EQ(n + " mem[" + hx(m.first, 4) + "]", f.r.peek(m.first), m.second);
	if (!(F::is6309 && f.r.native())) f.contiguous(n, c);
}

template <class F> void test_basic(F &f)
{
	const int N = 0x08, Z = 0x04, V = 0x02, C = 0x01, H = 0x20;
	std::vector<TC> T = {
		{"LDA #80", {0x86, 0x80}, {}, {.a = 0x80, .cc = N}, 2},
		{"LDB #0", {0xC6, 0x00}, {.cc = 0}, {.b = 0, .cc = Z}, 2},
		{"ADDA #7F", {0x8B, 0x7F}, {.a = 0x01}, {.a = 0x80, .cc = H | N | V}, 2},
		{"ADDA #FF", {0x8B, 0xFF}, {.a = 0x01}, {.a = 0x00, .cc = H | Z | C}, 2},
		{"SUBA #01", {0x80, 0x01}, {.a = 0x00}, {.a = 0xFF, .cc = N | C}, 2},
		{"CMPA #80", {0x81, 0x80}, {.a = 0x7F}, {.a = 0x7F, .cc = N | V | C}, 2},
		{"ADCA #0 c", {0x89, 0x00}, {.a = 0xFF, .cc = C}, {.a = 0x00, .cc = H | Z | C}, 2},
		{"SBCA #0 c", {0x82, 0x00}, {.a = 0x00, .cc = C}, {.a = 0xFF, .cc = N | C}, 2},
		{"ANDA #0F", {0x84, 0x0F}, {.a = 0xF5}, {.a = 0x05, .cc = 0}, 2},
		{"EORA #FF", {0x88, 0xFF}, {.a = 0x0F}, {.a = 0xF0, .cc = N}, 2},
		{"ORA #80", {0x8A, 0x80}, {.a = 0x01}, {.a = 0x81, .cc = N}, 2},
		{"BITA #01", {0x85, 0x01}, {.a = 0x02}, {.a = 0x02, .cc = Z}, 2},
		{"NEGA 80", {0x40}, {.a = 0x80}, {.a = 0x80, .cc = N | V | C}, 2},
		{"NEGA 00", {0x40}, {.a = 0x00}, {.a = 0x00, .cc = Z}, 2},
		{"COMA 55", {0x43}, {.a = 0x55}, {.a = 0xAA, .cc = N | C}, 2},
		{"LSRA 01", {0x44}, {.a = 0x01}, {.a = 0x00, .cc = Z | C}, 2},
		{"ASRA 81", {0x47}, {.a = 0x81}, {.a = 0xC0, .cc = N | C}, 2},
		{"ASLA 40", {0x48}, {.a = 0x40}, {.a = 0x80, .cc = N | V}, 2},
		{"ROLA 80", {0x49}, {.a = 0x80}, {.a = 0x00, .cc = Z | V | C}, 2},
		{"RORA 01 c", {0x46}, {.a = 0x01, .cc = C}, {.a = 0x80, .cc = N | C}, 2},
		{"INCA 7F", {0x4C}, {.a = 0x7F}, {.a = 0x80, .cc = N | V}, 2},
		{"DECA 80", {0x4A}, {.a = 0x80}, {.a = 0x7F, .cc = V}, 2},
		{"TSTA 80", {0x4D}, {.a = 0x80, .cc = C}, {.a = 0x80, .cc = N | C}, 2},
		{"CLRA", {0x4F}, {.a = 0x55, .cc = 0x0F}, {.a = 0x00, .cc = Z}, 2},
		{"NEGB 01", {0x50}, {.b = 0x01}, {.b = 0xFF, .cc = N | C}, 2},
		{"MUL 10*08", {0x3D}, {.a = 0x10, .b = 0x08}, {.a = 0x00, .b = 0x80, .cc = C}, 11},
		{"MUL 00", {0x3D}, {.a = 0x00, .b = 0x08}, {.d = 0, .cc = Z}, 11},
		{"SEX 80", {0x1D}, {.b = 0x80}, {.a = 0xFF, .b = 0x80, .cc = N}, 2},
		{"SEX 00", {0x1D}, {.b = 0x00, .cc = N}, {.a = 0x00, .cc = Z}, 2},
		{"ABX", {0x3A}, {.b = 0xFF, .x = 0x0001, .cc = C}, {.x = 0x0100, .cc = C}, 3},
		{"DAA 9A", {0x19}, {.a = 0x9A}, {.a = 0x00, .cc = Z | C}, 2},
		{"DAA 1A", {0x19}, {.a = 0x1A}, {.a = 0x20, .cc = 0}, 2},
		{"NOP", {0x12}, {.cc = 0x55}, {.cc = 0x55}, 2},
		{"ORCC #50", {0x1A, 0x50}, {.cc = 0}, {.cc = 0x50}, 3},
		{"ANDCC #AF", {0x1C, 0xAF}, {.cc = 0xFF}, {.cc = 0xAF}, 3},
		{"ADDD #0001", {0xC3, 0x00, 0x01}, {.d = 0xFFFF}, {.d = 0, .cc = Z | C}, 4},
		{"SUBD #0001", {0x83, 0x00, 0x01}, {.d = 0}, {.d = 0xFFFF, .cc = N | C}, 4},
		{"LDD #1234", {0xCC, 0x12, 0x34}, {}, {.a = 0x12, .b = 0x34, .cc = 0}, 3},
		{"CMPX #1000", {0x8C, 0x10, 0x00}, {}, {.x = 0x1000, .cc = Z}, 4},
		{"LDX #8000", {0x8E, 0x80, 0x00}, {}, {.x = 0x8000, .cc = N}, 3},
		{"LDU #0000", {0xCE, 0x00, 0x00}, {}, {.u = 0, .cc = Z}, 3},
		{"LDS #1234", {0x10, 0xCE, 0x12, 0x34}, {}, {.s = 0x1234, .cc = 0}, 4},
		{"LDY #0000", {0x10, 0x8E, 0x00, 0x00}, {}, {.y = 0, .cc = Z}, 4},
		{"CMPD #FFFF", {0x10, 0x83, 0xFF, 0xFF}, {.d = 0xFFFF}, {.d = 0xFFFF, .cc = Z}, 5},
		{"CMPY #2000", {0x10, 0x8C, 0x20, 0x00}, {}, {.cc = Z}, 5},
		{"CMPU #3000", {0x11, 0x83, 0x30, 0x00}, {}, {.cc = Z}, 5},
		{"CMPS #4000", {0x11, 0x8C, 0x40, 0x00}, {}, {.cc = Z}, 5},
		{"LDA dir", {0x96, 0x20}, {.dp = 1}, {.a = 0x80, .cc = N}, 4, {{0x0120, 0x80}}},
		{"LDA ext", {0xB6, 0x05, 0x00}, {}, {.a = 0x80, .cc = N}, 5, {{0x0500, 0x80}}},
		{"LDA ,X", {0xA6, 0x84}, {}, {.a = 0x80, .cc = N}, 4, {{0x1000, 0x80}}},
		{"LDB dir", {0xD6, 0x20}, {}, {.b = 0x00, .cc = Z}, 4},
		{"LDD dir", {0xDC, 0x20}, {}, {.d = 0x8001, .cc = N}, 5, {{0x0020, 0x80}, {0x0021, 0x01}}},
		{"LDD ext", {0xFC, 0x05, 0x00}, {}, {.d = 0x0102, .cc = 0}, 6, {{0x0500, 0x01}, {0x0501, 0x02}}},
		{"LDX dir", {0x9E, 0x20}, {}, {.x = 0x1234}, 5, {{0x0020, 0x12}, {0x0021, 0x34}}},
		{"LDY dir", {0x10, 0x9E, 0x20}, {}, {.y = 0x1234}, 6, {{0x0020, 0x12}, {0x0021, 0x34}}},
		{"LDS dir", {0x10, 0xDE, 0x20}, {}, {.s = 0x1234}, 6, {{0x0020, 0x12}, {0x0021, 0x34}}},
		{"LDU dir", {0xDE, 0x20}, {}, {.u = 0x1234}, 5, {{0x0020, 0x12}, {0x0021, 0x34}}},
		{"STA dir", {0x97, 0x20}, {.a = 0x5A, .dp = 1, .cc = C}, {.cc = C}, 4, {}, {{0x0120, 0x5A}}},
		{"STA ext", {0xB7, 0x05, 0x00}, {.a = 0x80, .cc = 0}, {.cc = N}, 5, {}, {{0x0500, 0x80}}},
		{"STB dir", {0xD7, 0x20}, {.b = 0x11}, {}, 4, {}, {{0x0020, 0x11}}},
		{"STD dir", {0xDD, 0x20}, {.a = 0x12, .b = 0x34}, {}, 5, {}, {{0x0020, 0x12}, {0x0021, 0x34}}},
		{"STX ext", {0xBF, 0x06, 0x00}, {}, {}, 6, {}, {{0x0600, 0x10}, {0x0601, 0x00}}},
		{"STY ext", {0x10, 0xBF, 0x06, 0x00}, {}, {}, 7, {}, {{0x0600, 0x20}, {0x0601, 0x00}}},
		{"STS dir", {0x10, 0xDF, 0x20}, {}, {}, 6, {}, {{0x0020, 0x40}, {0x0021, 0x00}}},
		{"STU dir", {0xDF, 0x20}, {}, {}, 5, {}, {{0x0020, 0x30}, {0x0021, 0x00}}},
		{"STA ,X", {0xA7, 0x84}, {.a = 0x77}, {}, 4, {}, {{0x1000, 0x77}}},
		{"STD ,X", {0xED, 0x84}, {.a = 0x12, .b = 0x34}, {}, 5, {}, {{0x1000, 0x12}, {0x1001, 0x34}}},
		{"INC dir", {0x0C, 0x20}, {}, {.cc = N | V}, 6, {{0x0020, 0x7F}}, {{0x0020, 0x80}}},
		{"INC ext", {0x7C, 0x05, 0x00}, {}, {.cc = Z}, 7, {{0x0500, 0xFF}}, {{0x0500, 0x00}}},
		{"INC ,X", {0x6C, 0x84}, {}, {}, 6, {{0x1000, 0x01}}, {{0x1000, 0x02}}},
		{"CLR dir", {0x0F, 0x20}, {.cc = 0x0F}, {.cc = Z}, 6, {{0x0020, 0x55}}, {{0x0020, 0x00}}},
		{"TST dir", {0x0D, 0x20}, {}, {.cc = N}, 6, {{0x0020, 0x80}}},
		{"NEG dir", {0x00, 0x20}, {}, {.cc = N | C}, 6, {{0x0020, 0x01}}, {{0x0020, 0xFF}}},
		{"JMP dir", {0x0E, 0x20}, {.dp = 1}, {.pc = 0x0120}, 3},
		{"JMP ext", {0x7E, 0x06, 0x00}, {}, {.pc = 0x0600}, 4},
		{"JMP ,X", {0x6E, 0x84}, {}, {.pc = 0x1000}, 3},
		{"LEAX 4,X", {0x30, 0x04}, {}, {.x = 0x1004, .cc = 0}, 5},
		{"LEAX ,X z", {0x30, 0x84}, {.x = 0}, {.x = 0, .cc = Z}, 4},
		{"LEAY ,Y", {0x31, 0xA4}, {}, {.y = 0x2000}, 4},
		{"LEAS 2,S", {0x32, 0x62}, {.cc = 0}, {.s = 0x4002, .cc = 0}, 5},
		{"LEAU -1,U", {0x33, 0x5F}, {}, {.u = 0x2FFF}, 5},
		{"BRA +10", {0x20, 0x10}, {}, {.pc = 0x0212}, 3},
		{"BRN", {0x21, 0x10}, {}, {.pc = 0x0202}, 3},
		{"BRA back", {0x20, 0xFE}, {}, {.pc = 0x0200}, 3},
		{"LBRA", {0x16, 0x01, 0x00}, {}, {.pc = 0x0303}, 5},
		{"LBSR", {0x17, 0x01, 0x00}, {}, {.s = 0x3FFE, .pc = 0x0303}, 9, {}, {{0x3FFE, 0x02}, {0x3FFF, 0x03}}},
		{"BSR", {0x8D, 0x10}, {}, {.s = 0x3FFE, .pc = 0x0212}, 7, {}, {{0x3FFE, 0x02}, {0x3FFF, 0x02}}},
		{"JSR dir", {0x9D, 0x20}, {.dp = 1}, {.s = 0x3FFE, .pc = 0x0120}, 7, {}, {{0x3FFE, 0x02}, {0x3FFF, 0x02}}},
		{"JSR ext", {0xBD, 0x06, 0x00}, {}, {.s = 0x3FFE, .pc = 0x0600}, 8, {}, {{0x3FFE, 0x02}, {0x3FFF, 0x03}}},
		{"JSR ,X", {0xAD, 0x84}, {}, {.s = 0x3FFE, .pc = 0x1000}, 7, {}, {{0x3FFE, 0x02}, {0x3FFF, 0x02}}},
		{"RTS", {0x39}, {.s = 0x0300}, {.s = 0x0302, .pc = 0x1234}, 5, {{0x0300, 0x12}, {0x0301, 0x34}}},
		{"PSHS A,B", {0x34, 0x06}, {.a = 0x11, .b = 0x22, .s = 0x0400}, {.s = 0x03FE}, 7, {}, {{0x03FF, 0x22}, {0x03FE, 0x11}}},
		{"PULS A,B", {0x35, 0x06}, {.s = 0x03FE}, {.a = 0x11, .b = 0x22, .s = 0x0400}, 7, {{0x03FE, 0x11}, {0x03FF, 0x22}}},
		{"PSHS all", {0x34, 0xFF}, {.s = 0x0400}, {.s = 0x0400 - 12}, 17},
		{"PULS all", {0x35, 0xFF}, {.s = 0x0400}, {.s = 0x0400 + 12, .pc = 0x0000}, 17},
		{"PSHU X,Y", {0x36, 0x30}, {.u = 0x0400}, {.u = 0x03FC}, 9, {}, {{0x03FF, 0x00}, {0x03FE, 0x20}, {0x03FD, 0x00}, {0x03FC, 0x10}}},
		{"PULU X", {0x37, 0x10}, {.u = 0x0400}, {.x = 0xBEEF, .u = 0x0402}, 7, {{0x0400, 0xBE}, {0x0401, 0xEF}}},
		{"PSHS U (S pushes U)", {0x34, 0x40}, {.u = 0xABCD, .s = 0x0400}, {.s = 0x03FE}, 7, {}, {{0x03FF, 0xCD}, {0x03FE, 0xAB}}},
		{"PSHU S (U pushes S)", {0x36, 0x40}, {.u = 0x0400, .s = 0x1234}, {.u = 0x03FE}, 7, {}, {{0x03FF, 0x34}, {0x03FE, 0x12}}},
		{"TFR A,B", {0x1F, 0x89}, {.a = 0x5A}, {.b = 0x5A}, 6},
		{"EXG A,B", {0x1E, 0x89}, {.a = 0x11, .b = 0x22}, {.a = 0x22, .b = 0x11}, 8},
		{"TFR X,Y", {0x1F, 0x12}, {}, {.y = 0x1000}, 6},
		{"EXG X,Y", {0x1E, 0x12}, {}, {.x = 0x2000, .y = 0x1000}, 8},
		{"TFR D,X", {0x1F, 0x01}, {.d = 0xABCD}, {.x = 0xABCD}, 6},
		{"TFR A,DP", {0x1F, 0x8B}, {.a = 0x42}, {.dp = 0x42}, 6},
		{"TFR S,U", {0x1F, 0x43}, {}, {.u = 0x4000}, 6},
		{"TFR CC,A", {0x1F, 0xA8}, {.cc = 0x2D}, {.a = 0x2D}, 6},
	};
	for (auto &t : T) run_tc(f, t);
	// mixed 8 / 16-bit TFR: 6809 = $FF:A (MAME), 6309 = A:A
	run_tc(f, {"TFR A,X mixed", {0x1F, 0x81}, {.a = 0x5A}, {.x = F::is6309 ? 0x5A5A : 0xFF5A}, 6});
}

// all Bcc / LBcc against all 16 values of N Z V C
template <class F> void test_branches(F &f)
{
	for (int idx = 0; idx < 16; idx++)
		for (int cc = 0; cc < 16; cc++) {
			bool n = cc & 8, z = cc & 4, v = cc & 2, c = cc & 1, t = false;
			switch (idx) {
			case 0: t = true; break; case 1: t = false; break; case 2: t = !(c || z); break; case 3: t = c || z; break;
			case 4: t = !c; break; case 5: t = c; break; case 6: t = !z; break; case 7: t = z; break;
			case 8: t = !v; break; case 9: t = v; break; case 10: t = !n; break; case 11: t = n; break;
			case 12: t = (n == v); break; case 13: t = (n != v); break; case 14: t = !z && (n == v); break; case 15: t = z || (n != v); break;
			}
			std::string nm = "B" + hx(idx) + " cc=" + hx(cc);
			f.fresh(); f.prep({(u8)(0x20 + idx), 0x10}); f.r.set_cc(cc);
			int cy = f.run();
			EQ(nm + " cycles", cy, 3); EQ(nm + " pc", f.r.pc(), t ? 0x212 : 0x202);
			if (idx == 0 && F::is6309) continue;           // $10 $20 is not an HD6309 opcode
			nm = "LB" + hx(idx) + " cc=" + hx(cc);
			f.fresh(); f.prep({0x10, (u8)(0x20 + idx), 0x00, 0x20}); f.r.set_cc(cc);
			cy = f.run();
			EQ(nm + " cycles", cy, t ? 6 : 5); EQ(nm + " pc", f.r.pc(), t ? 0x224 : 0x204);
			if (idx == 0 && !F::is6309) EQ(nm + " (LBRA via $10 $20) cycles", cy, 6);
		}
}

// every legal indexed postbyte, LDA (A6): EA, register update, data read address, cycles
template <class F> void test_indexed(F &f)
{
	int count = 0;
	for (int post = 0; post < 256; post++) {
		int low = post & 0x0f; bool five = !(post & 0x80), ind = !five && (post & 0x10);
		if (!five) {
			bool legal = low == 1 || low == 3 || (low >= 4 && low <= 6) || low == 8 || low == 9 || low == 0xB || low == 0xC || low == 0xD;
			if (!ind && (low == 0 || low == 2)) legal = true;
			if (post == 0x9F) legal = true;
			if (!legal) continue;
		}
		int reg = (post >> 5) & 3;
		std::vector<int> offs = {0};
		if (!five && (low == 8 || low == 0xC)) offs = {0x40, 0xC0};
		if (!five && (low == 9 || low == 0xD)) offs = {0x0123, 0xFEDD};
		if (post == 0x9F) offs = {0x0600};
		for (int off : offs) {
			f.fresh();
			u16 regs[4] = {0x1000, 0x2000, 0x3000, 0x4000};     // X Y U S
			f.r.set_a(0xF0); f.r.set_b(0x05);
			std::vector<u8> code = {0xA6, (u8)post};
			int len = 2;
			if (!five && (low == 8 || low == 0xC)) { code.push_back(off); len = 3; }
			if (!five && (low == 9 || low == 0xD || post == 0x9F)) { code.push_back(off >> 8); code.push_back(off & 0xff); len = 4; }
			u16 next = F::ORG + len, ea = 0, nreg = regs[reg];
			int extra = 0;
			if (five) { int o = post & 0x1f; if (o & 0x10) o -= 32; ea = regs[reg] + o; extra = 1; }
			else switch (low) {
				case 0: ea = regs[reg]; nreg = regs[reg] + 1; extra = 2; break;
				case 1: ea = regs[reg]; nreg = regs[reg] + 2; extra = 3; break;
				case 2: nreg = regs[reg] - 1; ea = nreg; extra = 2; break;
				case 3: nreg = regs[reg] - 2; ea = nreg; extra = 3; break;
				case 4: ea = regs[reg]; extra = 0; break;
				case 5: ea = regs[reg] + (s8)0x05; extra = 1; break;
				case 6: ea = regs[reg] + (s8)0xF0; extra = 1; break;
				case 8: ea = regs[reg] + (s8)off; extra = 1; break;
				case 9: ea = regs[reg] + (u16)off; extra = 4; break;
				case 0xB: ea = regs[reg] + 0xF005; extra = 4; break;
				case 0xC: ea = next + (s8)off; extra = 1; break;
				case 0xD: ea = next + (u16)off; extra = 5; break;
				case 0xF: ea = off; extra = 5; break;
			}
			int cyc = 4 + extra + ((ind && post != 0x9F) ? 3 : 0);
			u16 final_addr = ea; u8 val = 0x77;
			if (ind) {
				if (ea >= F::ORG - 1 && ea < F::ORG + 6) continue;
				f.r.poke(ea, 0x07); f.r.poke(ea + 1, 0x00); final_addr = 0x0700; val = 0x99;
			}
			f.r.poke(final_addr, val);
			f.prep(code);
			int c = f.run();
			std::string nm = "LDA idx post=" + hx(post) + " off=" + hx(off & 0xffff, 4);
			EQ(nm + " A", f.r.a(), val);
			EQ(nm + " cycles", c, cyc);
			EQ(nm + " pc", f.r.pc(), F::ORG + len);
			u16 got = reg == 0 ? f.r.x() : reg == 1 ? f.r.y() : reg == 2 ? f.r.u() : f.r.s();
			EQ(nm + " R", got, nreg);
			// the last bus access is the data read at the effective address
			bool ok = !f.r.bus_log.empty() && f.r.bus_log.back().addr == final_addr && f.r.bus_log.back().kind == BK_DATA && !f.r.bus_log.back().write;
			OK(nm + " data read at EA", ok);
			count++;
		}
	}
	EQ("indexed forms tested", count > 200, 1);
}

// shape of the bus log: kinds, dummy flags, LIC, cycle stamps
template <class F> void test_bus_shape(F &f)
{
	auto ev = [&](size_t i) -> const bus_ev & { return f.r.bus_log[i]; };
	f.fresh(); f.prep({0x96, 0x20}, 0x0200); f.r.set_dp(0x01); f.r.poke(0x0120, 0x42);   // LDA direct
	int c = f.run();
	EQ("LDA dir log size", f.r.bus_log.size(), c);
	if (f.r.bus_log.size() == 4) {
		OK("op fetch", ev(0).addr == 0x200 && ev(0).kind == BK_OPCODE && !ev(0).write && !ev(0).dummy && ev(0).cyc == 1);
		OK("arg", ev(1).addr == 0x201 && ev(1).kind == BK_ARG && !ev(1).dummy && ev(1).data == 0x20 && ev(1).cyc == 2);
		OK("dummy VMA @FFFF", ev(2).addr == 0xFFFF && ev(2).kind == BK_ARG && ev(2).dummy && ev(2).cyc == 3);
		OK("data read", ev(3).addr == 0x120 && ev(3).kind == BK_DATA && ev(3).data == 0x42 && ev(3).cyc == 4);
	}
	// LIC: MAME raises it around the (unprefixed) opcode fetch
	if (!F::is6309) {
		OK("LIC pulse around opcode fetch", f.r.pin_log.size() == 2 && f.r.pin_log[0].pin == PIN_LIC && f.r.pin_log[0].state == 1 && f.r.pin_log[0].cyc == 0 &&
		   f.r.pin_log[1].pin == PIN_LIC && f.r.pin_log[1].state == 0 && f.r.pin_log[1].cyc == 1);
		OK("opcode fetch has lic=1, arg lic=0", f.r.bus_log[0].lic && !f.r.bus_log[1].lic);
	} else
		OK("HD6309 .lst has no LIC call", f.r.pin_log.empty());
	// write: STA ext
	f.fresh(); f.prep({0xB7, 0x05, 0x00}); f.r.set_a(0x9C); f.run();
	OK("STA ext write log", f.r.bus_log.size() == 5 && f.r.bus_log[4].write && f.r.bus_log[4].addr == 0x500 && f.r.bus_log[4].data == 0x9C && f.r.bus_log[4].cyc == 5);
	// prefixed opcode: both prefix and opcode are BK_OPCODE reads
	f.fresh(); f.prep({0x10, 0x8E, 0x12, 0x34}); f.run();
	OK("prefix + opcode kinds", f.r.bus_log.size() == 4 && f.r.bus_log[0].kind == BK_OPCODE && f.r.bus_log[1].kind == BK_OPCODE && f.r.bus_log[2].kind == BK_ARG);
	// reset vector fetch: dummy FFFF, FFFE, FFFF, dummy FFFF
	f.fresh(); f.r.bus_log.clear();
	int rc = f.r.reset_fetch();
	EQ("reset fetch cycles", rc, 4);
	OK("reset vector accesses", f.r.bus_log.size() == 4 && f.r.bus_log[0].addr == 0xFFFF && f.r.bus_log[0].dummy && f.r.bus_log[1].addr == 0xFFFE &&
	   !f.r.bus_log[1].dummy && f.r.bus_log[2].addr == 0xFFFF && !f.r.bus_log[2].dummy && f.r.bus_log[3].addr == 0xFFFF && f.r.bus_log[3].dummy);
	EQ("reset PC", f.r.pc(), F::ORG);
	EQ("reset CC has I and F", f.r.cc() & 0x50, 0x50);
	EQ("reset DP", f.r.dp(), 0);
}

template <class F> void test_interrupts(F &f)
{
	const int E = 0x80, Fm = 0x40, I = 0x10;
	// IRQ taken
	f.fresh(); f.prep({0x12}); f.r.set_cc(0); f.r.set_s(0x0400); f.r.set_a(0xA1); f.r.set_b(0xB2); f.r.set_x(0x1234); f.r.set_dp(0x56);
	f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	int c = f.run();
	EQ("IRQ cycles", c, 19); EQ("IRQ pc", f.r.pc(), 0x0A00); EQ("IRQ cc", f.r.cc(), E | I); EQ("IRQ S", f.r.s(), 0x0400 - 12);
	OK("IRQ last_irq_entry", f.r.last_irq_entry && f.r.last_irq_line == M6809_IRQ_LINE);
	u16 sp = f.r.s();
	EQ("IRQ stacked CC (E set)", f.r.peek(sp), E); EQ("IRQ stacked A", f.r.peek(sp + 1), 0xA1); EQ("IRQ stacked B", f.r.peek(sp + 2), 0xB2);
	EQ("IRQ stacked DP", f.r.peek(sp + 3), 0x56); EQ("IRQ stacked X", f.r.peek(sp + 4) << 8 | f.r.peek(sp + 5), 0x1234);
	EQ("IRQ stacked PC", f.r.peek(sp + 10) << 8 | f.r.peek(sp + 11), 0x0200);
	// level: still asserted and I now set -> not re-entered, the handler's first instruction runs
	f.r.load(0x0A00, {0x12}); c = f.run(); EQ("IRQ masked after entry: NOP runs", c, 2); EQ("pc", f.r.pc(), 0x0A01);
	// RTI (E set) returns to 0200 restoring the registers
	f.r.load(0x0A01, {0x3B}); c = f.run();
	EQ("RTI E=1 cycles", c, 15); EQ("RTI E=1 pc", f.r.pc(), 0x0200); EQ("RTI A", f.r.a(), 0xA1); EQ("RTI X", f.r.x(), 0x1234); EQ("RTI S", f.r.s(), 0x0400);
	EQ("RTI CC restored (E set, I clear)", f.r.cc(), E);
	// IRQ masked from the start: the NOP runs
	f.fresh(); f.prep({0x12}); f.r.set_cc(I); f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	c = f.run(); EQ("IRQ masked: NOP cycles", c, 2); OK("IRQ masked: not an entry", !f.r.last_irq_entry);
	// FIRQ: partial frame
	f.fresh(); f.prep({0x12}); f.r.set_cc(0); f.r.set_s(0x0400); f.r.set_input_line(M6809_FIRQ_LINE, ASSERT_LINE);
	c = f.run();
	EQ("FIRQ cycles", c, 10); EQ("FIRQ pc", f.r.pc(), 0x0A10); EQ("FIRQ cc", f.r.cc(), Fm | I); EQ("FIRQ S", f.r.s(), 0x0400 - 3);
	EQ("FIRQ stacked CC (E clear)", f.r.peek(0x0400 - 3), 0x00); EQ("FIRQ stacked PC", f.r.peek(0x0400 - 2) << 8 | f.r.peek(0x0400 - 1), 0x0200);
	f.r.load(0x0A10, {0x3B}); c = f.run();
	EQ("RTI E=0 cycles", c, 6); EQ("RTI E=0 pc", f.r.pc(), 0x0200); EQ("RTI E=0 S", f.r.s(), 0x0400); EQ("RTI E=0 CC", f.r.cc(), 0);
	// FIRQ masked by F, IRQ pending but I clear and F set -> IRQ wins when FIRQ masked
	f.fresh(); f.prep({0x12}); f.r.set_cc(Fm); f.r.set_s(0x0400);
	f.r.set_input_line(M6809_FIRQ_LINE, ASSERT_LINE); f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	c = f.run(); EQ("F set, I clear: IRQ taken", f.r.pc(), 0x0A00);
	// priority: FIRQ before IRQ
	f.fresh(); f.prep({0x12}); f.r.set_cc(0); f.r.set_s(0x0400);
	f.r.set_input_line(M6809_FIRQ_LINE, ASSERT_LINE); f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	c = f.run(); EQ("FIRQ beats IRQ", f.r.pc(), 0x0A10);
	// NMI: ignored until S has been loaded (MAME: m_lds_encountered), then edge triggered, not maskable
	f.fresh(); f.prep({0x12, 0x12}); f.r.set_cc(I | Fm); f.r.set_s(0x0400);
	f.r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE); c = f.run();
	EQ("NMI before LDS ignored (MAME): NOP runs", c, 2); OK("not an entry", !f.r.last_irq_entry);
	f.fresh(); f.prep({0x10, 0xCE, 0x04, 0x00, 0x12}); f.r.set_cc(I | Fm);          // LDS #$0400
	f.run(); f.r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE); c = f.run();
	EQ("NMI cycles", c, 19); EQ("NMI pc", f.r.pc(), 0x0A40); EQ("NMI cc", f.r.cc(), E | Fm | I); EQ("NMI S", f.r.s(), 0x0400 - 12);
	OK("NMI line", f.r.last_irq_entry && f.r.last_irq_line == INPUT_LINE_NMI);
	f.r.load(0x0A40, {0x3B}); c = f.run(); EQ("RTI after NMI pc", f.r.pc(), 0x0204);
	c = f.run(); EQ("NMI edge: not re-entered while held", c, 2);
	f.r.set_input_line(INPUT_LINE_NMI, CLEAR_LINE); f.r.set_input_line(INPUT_LINE_NMI, ASSERT_LINE); f.r.load(0x0205, {0x12});
	c = f.run(); EQ("NMI second edge taken", f.r.pc(), 0x0A40);
	// SWI / SWI2 / SWI3
	struct { const char *n; std::vector<u8> code; u16 vec; int cyc; int ccExp; } sw[] = {
		{"SWI", {0x3F}, 0x0A50, 19, E | Fm | I}, {"SWI2", {0x10, 0x3F}, 0x0A20, 20, E}, {"SWI3", {0x11, 0x3F}, 0x0A30, 20, E}};
	for (auto &s : sw) {
		f.fresh(); f.prep(s.code); f.r.set_cc(0); f.r.set_s(0x0400);
		c = f.run();
		EQ(std::string(s.n) + " cycles", c, s.cyc); EQ(std::string(s.n) + " pc", f.r.pc(), s.vec); EQ(std::string(s.n) + " cc", f.r.cc(), s.ccExp);
		EQ(std::string(s.n) + " S", f.r.s(), 0x0400 - 12);
		EQ(std::string(s.n) + " stacked PC", f.r.peek(0x0400 - 2) << 8 | f.r.peek(0x0400 - 1), 0x0200 + (int)s.code.size());
		OK(std::string(s.n) + " last_exception set", f.r.last_exception != 0);
	}
	// CWAI: pushes everything, waits, vectors on the interrupt
	f.fresh(); f.prep({0x3C, 0xAF, 0x12}); f.r.set_cc(0x50); f.r.set_s(0x0400); f.r.set_a(0x5A);
	c = f.run();
	EQ("CWAI first step (MAME: up to the wait; datasheet 20 = this 16 + 1 wait + 3 vector)", c, 16); OK("CWAI waits", f.r.last_wait); EQ("CWAI pc", f.r.pc(), 0x0202); EQ("CWAI S", f.r.s(), 0x0400 - 12);
	EQ("CWAI stacked CC (E set, mask applied)", f.r.peek(0x0400 - 12), E | (0x50 & 0xAF));
	c = f.run(2); EQ("CWAI idle: 1 cycle per step", c, 2); OK("still waiting", f.r.last_wait);
	f.r.set_input_line(M6809_FIRQ_LINE, ASSERT_LINE);
	c = f.run();
	OK("CWAI wake = FIRQ entry", f.r.last_irq_entry && f.r.last_irq_line == M6809_FIRQ_LINE); EQ("CWAI wake pc", f.r.pc(), 0x0A10);
	EQ("CWAI wake S (no second push)", f.r.s(), 0x0400 - 12); EQ("CWAI wake cc", f.r.cc() & (Fm | I), Fm | I);
	OK("CWAI wake cycles small", c >= 3 && c <= 6);
	// SYNC: waits for any line, even a masked one, then continues
	f.fresh(); f.prep({0x13, 0x12, 0x12}); f.r.set_cc(I | Fm);
	c = f.run(); OK("SYNC enters wait", f.r.last_wait); EQ("SYNC first step cycles (MAME: opcode + 1)", c, 2); EQ("SYNC pc", f.r.pc(), 0x0201);
	c = f.run(2); EQ("SYNC idle", c, 2);
	OK("SYNC ack pin raised", !f.r.pin_log.empty() && f.r.pin_log.back().pin == PIN_SYNCACK && f.r.pin_log.back().state == 1);
	f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	c = f.run(); OK("SYNC wake (masked IRQ)", !f.r.last_wait && !f.r.last_irq_entry); EQ("SYNC wake cycles", c, 1);
	OK("SYNC ack pin dropped", f.r.pin_log.back().pin == PIN_SYNCACK && f.r.pin_log.back().state == 0);
	c = f.run(); EQ("next instruction runs", f.r.pc(), 0x0202);
	// SYNC with the interrupt unmasked: entry follows
	f.fresh(); f.prep({0x13, 0x12}); f.r.set_cc(0); f.r.set_s(0x0400); f.run(); f.r.set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
	f.run(); f.run(); EQ("SYNC then IRQ entry", f.r.pc(), 0x0A00); OK("entry flagged", f.r.last_irq_entry);
	// HALT / RESET lines
	f.fresh(); f.prep({0x12, 0x12}); f.r.set_input_line(INPUT_LINE_HALT, ASSERT_LINE);
	f.r.bus_log.clear(); c = f.run();
	OK("HALT: no execution, 1 idle cycle", f.r.last_halted && c == 1 && f.r.pc() == 0x0200 && f.r.bus_log.empty());
	f.r.set_input_line(INPUT_LINE_HALT, CLEAR_LINE); c = f.run(); EQ("HALT released: runs", f.r.pc(), 0x0201);
	f.r.set_x(0x9999); f.r.set_input_line(INPUT_LINE_RESET, ASSERT_LINE); f.run(); OK("RESET asserted: halted", f.r.last_halted);
	f.r.bus_log.clear(); f.r.set_input_line(INPUT_LINE_RESET, CLEAR_LINE); c = f.run();
	OK("RESET released: vector fetched, state reset", f.r.pc() == 0x0200 && (f.r.cc() & 0x50) == 0x50 && f.r.bus_log.size() == 4 && !f.r.last_halted);
}

// KONAMI-1: opcode fetches XOR'd by address, operands not
template <class F> void test_konami()
{
	F f;
	auto key = [](u16 a) -> u8 { switch (a & 0xa) { default: case 0: return 0x22; case 2: return 0x82; case 8: return 0x28; case 0xa: return 0x88; } };
	// program at $4000 (>= boundary): LDA #$12 ; LDB #$34 ; NOP ; ABX ; LDY #$5678 (prefix + opcode both encrypted)
	struct { u16 at; u8 plain; } ops[] = {{0x4000, 0x86}, {0x4002, 0xC6}, {0x4004, 0x12}, {0x4005, 0x3A}, {0x4006, 0x10}, {0x4007, 0x8E}};
	f.fresh();
	f.r.poke(0x4001, 0x12); f.r.poke(0x4003, 0x34); f.r.poke(0x4008, 0x56); f.r.poke(0x4009, 0x78);
	for (auto &o : ops) f.r.poke(o.at, o.plain ^ key(o.at));
	f.r.set_pc(0x4000); f.r.set_x(0x0100); f.r.bus_log.clear();
	f.run(); EQ("KONAMI1 LDA # decrypted", f.r.a(), 0x12);
	OK("KONAMI1 bus shows raw (encrypted) opcode byte, plain operand", f.r.bus_log[0].data == (0x86 ^ 0x22) && f.r.bus_log[1].data == 0x12);
	f.run(); EQ("KONAMI1 LDB # decrypted (key $82)", f.r.b(), 0x34);
	f.run(); EQ("KONAMI1 NOP pc", f.r.pc(), 0x4005);
	f.run(); EQ("KONAMI1 ABX X += B", f.r.x(), 0x0134);
	f.run(); EQ("KONAMI1 prefix + opcode decrypted: LDY #", f.r.y(), 0x5678); EQ("pc", f.r.pc(), 0x400A);
	// keys of all four classes
	for (u16 a : {0x4100, 0x4102, 0x4108, 0x410A}) {
		f.fresh(); f.r.poke(a, 0x4F ^ key(a)); f.r.set_pc(a); f.r.set_a(0x55); f.run();        // CLRA
		EQ("KONAMI1 CLRA at " + hx(a, 4), f.r.a(), 0);
	}
	// below the boundary: plain
	f.fresh(); f.prep({0x86, 0x21}); f.run(); EQ("KONAMI1 below boundary plain", f.r.a(), 0x21);
	// boundary $0000 = everything decrypted
	F g; g.fresh(); g.r.set_encryption_boundary(0x0000);
	g.r.poke(0x0200, 0x86 ^ key(0x0200)); g.r.poke(0x0201, 0x77); g.r.set_pc(0x0200); g.run(); EQ("KONAMI1 boundary 0", g.r.a(), 0x77);
	// the data path is not decrypted
	f.fresh(); f.prep({0xB6, 0x05, 0x00}); f.r.poke(0x0500, 0x99); f.run(); EQ("KONAMI1 data read plain", f.r.a(), 0x99);
}

// HD6309 specifics
template <class F> void test_6309(F &f)
{
	auto ldmd = [&](int v) { f.prep({0x11, 0x3D, (u8)v}); f.run(); };
	f.fresh();
	EQ("6309 reset: MD = 0 (emulation)", f.r.md(), 0); OK("not native", !f.r.native()); EQ("6309 V init", f.r.v(), 0xFFFF);
	f.prep({0x12}); int c0 = f.run(); EQ("NOP emulation cycles", c0, 2);
	ldmd(1); EQ("LDMD sets MD", f.r.md(), 1); OK("native", f.r.native());
	f.prep({0x12}); c0 = f.run(); EQ("NOP native cycles", c0, 1);
	f.prep({0x4C}); f.r.set_a(0x7F); c0 = f.run(); EQ("INCA native cycles", c0, 1); EQ("INCA native A", f.r.a(), 0x80);
	f.prep({0x3D}); f.r.set_a(0x10); f.r.set_b(0x08); c0 = f.run(); EQ("MUL native cycles", c0, 10); EQ("MUL native D", f.r.d(), 0x0080);
	f.fresh(); f.prep({0x3D}); f.r.set_a(0x10); f.r.set_b(0x08); c0 = f.run(); EQ("MUL emulation cycles", c0, 11);
	// registers E F W Q
	f.fresh(); f.prep({0x11, 0x86, 0x5A}); f.run(); EQ("LDE #", f.r.e(), 0x5A);
	f.fresh(); f.prep({0x11, 0xC6, 0xA5}); f.run(); EQ("LDF #", f.r.f(), 0xA5);
	f.fresh(); f.prep({0x10, 0x86, 0x12, 0x34}); f.run(); EQ("LDW #", f.r.w(), 0x1234);
	f.fresh(); f.prep({0xCD, 0x11, 0x22, 0x33, 0x44}); f.run();
	EQ("LDQ # Q", f.r.q(), 0x11223344u); EQ("LDQ # A", f.r.a(), 0x11); EQ("LDQ # B", f.r.b(), 0x22); EQ("LDQ # E", f.r.e(), 0x33); EQ("LDQ # F", f.r.f(), 0x44);
	f.fresh(); f.prep({0x11, 0x4C}); f.r.set_e(0xFF); f.run(); EQ("INCE", f.r.e(), 0x00); EQ("INCE Z", f.r.cc() & 0x04, 0x04);
	f.fresh(); f.prep({0x10, 0x5F}); f.r.set_w(0x1234); f.run(); EQ("CLRW", f.r.w(), 0);
	f.fresh(); f.prep({0x11, 0x8B, 0x01}); f.r.set_e(0x7F); f.run(); EQ("ADDE #", f.r.e(), 0x80);
	f.fresh(); f.prep({0x14}); f.r.set_w(0x8000); f.run(); EQ("SEXW", f.r.d(), 0xFFFF);
	// register-register ops
	f.fresh(); f.prep({0x10, 0x30, 0x89}); f.r.set_a(0x12); f.r.set_b(0x34); f.run(); EQ("ADDR A,B", f.r.b(), 0x46);
	f.fresh(); f.prep({0x10, 0x32, 0x01}); f.r.set_d(0x0100); f.r.set_x(0x0300); f.run(); EQ("SUBR D,X", f.r.x(), 0x0200);
	f.fresh(); f.prep({0x10, 0x34, 0x01}); f.r.set_d(0x00FF); f.r.set_x(0x0F0F); f.run(); EQ("ANDR D,X", f.r.x(), 0x000F);
	f.fresh(); f.prep({0x10, 0x37, 0x89}); f.r.set_a(0x12); f.r.set_b(0x12); f.run(); EQ("CMPR A,B Z", f.r.cc() & 0x04, 0x04);
	f.fresh(); f.prep({0x1F, 0x67}); f.r.set_w(0xCAFE); f.run(); EQ("TFR W,V", f.r.v(), 0xCAFE);
	f.fresh(); f.prep({0x1F, 0x0E}); f.r.set_d(0x1234); f.run(); EQ("TFR D,E (8-bit dest: high byte)", f.r.e(), 0x12);
	// multiply / divide
	f.fresh(); f.prep({0x11, 0x8F, 0x00, 0x03}); f.r.set_d(0x0005); f.run(); EQ("MULD # Q", f.r.q(), 15u);
	f.fresh(); f.prep({0x11, 0x8D, 0x03}); f.r.set_d(0x000A); f.run(); EQ("DIVD quotient (B)", f.r.b(), 3); EQ("DIVD remainder (A)", f.r.a(), 1); EQ("DIVD cc", f.r.cc(), 0x01);
	f.fresh(); f.prep({0x11, 0x8E, 0x00, 0x03}); f.r.set_d(0); f.r.set_w(0x000A); f.run(); EQ("DIVQ # quotient (W)", f.r.w(), 3); EQ("DIVQ remainder (D)", f.r.d(), 1);
	// TFM
	f.fresh(); f.prep({0x11, 0x38, 0x12}); f.r.set_w(3); f.r.poke(0x1000, 0xAA); f.r.poke(0x1001, 0xBB); f.r.poke(0x1002, 0xCC);
	int c = f.run();
	EQ("TFM X+,Y+ cycles = 6 + 3n", c, 15); EQ("TFM X", f.r.x(), 0x1003); EQ("TFM Y", f.r.y(), 0x2003); EQ("TFM W", f.r.w(), 0);
	EQ("TFM copy", f.r.peek(0x2000) << 16 | f.r.peek(0x2001) << 8 | f.r.peek(0x2002), 0xAABBCC);
	// memory bit-immediate ops
	f.fresh(); f.prep({0x02, 0x0F, 0x20}); f.r.poke(0x20, 0xFF); EQ("AIM cycles", f.run(), 6); EQ("AIM", f.r.peek(0x20), 0x0F);
	f.fresh(); f.prep({0x01, 0xF0, 0x20}); f.r.poke(0x20, 0x0F); f.run(); EQ("OIM", f.r.peek(0x20), 0xFF);
	f.fresh(); f.prep({0x05, 0xFF, 0x20}); f.r.poke(0x20, 0xF0); f.run(); EQ("EIM", f.r.peek(0x20), 0x0F);
	f.fresh(); f.prep({0x0B, 0x01, 0x20}); f.r.poke(0x20, 0xF0); f.run(); EQ("TIM Z", f.r.cc() & 0x04, 0x04);
	f.fresh(); f.prep({0x11, 0x36, 0x59, 0x20}); f.r.poke(0x20, 0x08); f.run(); EQ("LDBT A,3,1", f.r.a(), 0x02);
	// BITMD / LDMD
	f.fresh(); f.prep({0x11, 0x3C, 0x80}); f.run(); EQ("BITMD Z (div0 flag clear)", f.r.cc() & 0x04, 0x04);
	// illegal opcode / divide by zero trap through $FFF0, MD flag bits
	int ill = -1; for (int i = 0; i < 256; i++) if (!*hd6309_mnemonic[0][i]) { ill = i; break; }
	OK("found an illegal opcode", ill >= 0);
	f.fresh(); f.prep({(u8)ill, 0, 0}); f.r.set_s(0x0400); f.r.set_cc(0); c = f.run();
	EQ("illegal opcode vectors via $FFF0", f.r.pc(), 0x0A70); EQ("illegal: MD bit 6", f.r.md() & 0x40, 0x40); EQ("illegal: S", f.r.s(), 0x0400 - 12); OK("illegal: E set", f.r.cc() & 0x80);
	f.fresh(); f.prep({0x11, 0x8D, 0x00}); f.r.set_s(0x0400); f.r.set_d(5); f.run();
	EQ("DIVD by 0 vectors via $FFF0", f.r.pc(), 0x0A70); EQ("DIVD by 0: MD bit 7", f.r.md() & 0x80, 0x80);
	// native mode: SWI pushes E,F too (14 bytes), RTI restores
	f.fresh(); ldmd(1); f.prep({0x3F}); f.r.set_s(0x0400); f.r.set_e(0x11); f.r.set_f(0x22); f.r.set_a(0x33); c = f.run();
	EQ("native SWI frame 14 bytes", f.r.s(), 0x0400 - 14); EQ("native SWI pc", f.r.pc(), 0x0A50);
	f.r.set_e(0); f.r.set_f(0); f.r.set_a(0); f.r.load(0x0A50, {0x3B}); f.run();
	EQ("native RTI restores E", f.r.e(), 0x11); EQ("native RTI restores F", f.r.f(), 0x22); EQ("native RTI restores A", f.r.a(), 0x33); EQ("native RTI S", f.r.s(), 0x0400);
	// FIRQ saves the entire state when MD bit 1 is set
	f.fresh(); f.prep({0x12}); f.r.set_md(0x02); f.r.set_cc(0); f.r.set_s(0x0400); f.r.set_input_line(M6809_FIRQ_LINE, ASSERT_LINE); f.run();
	EQ("MD.FIRQ: entire frame", f.r.s(), 0x0400 - 12); OK("MD.FIRQ: E set", f.r.cc() & 0x80);
}

// ------------------------------------------------------------------------------------------------------------------
// opcode sweep: every opcode of every page of the device's table, in its natural addressing mode
static bool control_flow(const std::string &m)
{
	static const char *c[] = {"JMP", "JSR", "BSR", "LBSR", "RTS", "RTI", "SWI", "SWI2", "SWI3", "CWAI", "SYNC", "XRES", "XSWI2", "XFIRQ", "ILLEGAL", "DIVD", "DIVQ"};   // DIVD / DIVQ: the sweep operand is 0 -> divide-by-zero trap
	for (auto *s : c) if (m == s) return true;
	return false;
}

template <class F> void test_sweep(F &f, const char *const (*mn)[256], const char *const (*mo)[256])
{
	int tested = 0, bad_bus = 0;
	for (int page = 0; page < 3; page++)
		for (int op = 0; op < 256; op++) {
			std::string m = mn[page][op], mode = mo[page][op];
			if (m.empty()) continue;
			f.fresh();
			std::vector<u8> code;
			if (page == 1) code.push_back(0x10);
			if (page == 2) code.push_back(0x11);
			code.push_back(op);
			size_t base = code.size();
			if (mode == "idx") code.push_back(0x84);
			else if (mode == "dir") code.push_back(0x20);
			else if (mode == "ext") { code.push_back(0x06); code.push_back(0x00); }
			else if (mode == "imm+dir") { code.push_back(0x00); code.push_back(0x20); }
			else code.insert(code.end(), 6, 0x00);
			if (mode == "idx" || mode == "dir" || mode == "ext") code.insert(code.end(), 4, 0x00);
			f.prep(code);
			int c = f.run();
			std::string nm = "sweep p" + std::to_string(page) + " " + hx(op) + " " + m;
			OK(nm + " cycles >= 1", c >= 1);
			// undocumented store-immediate (XST*) writes into the instruction stream (PC advance != bytes fetched); X18 reads an
			// operand at PC without advancing: both are MAME quirks, see README
			if (m == "SYNC" || m == "CWAI" || m == "X18" || m.rfind("XST", 0) == 0 || control_flow(m)) { tested++; continue; }
			// PC advance = the bytes MAME fetched as opcode / operand (non-dummy), for every straight-line instruction
			int fetched = 0;
			for (auto &e : f.r.bus_log) if (!e.write && e.kind != BK_DATA && !e.dummy) fetched++;
			if (m != "X18") EQ(nm + " pc advance = bytes fetched", (u16)(f.r.pc() - F::ORG), fetched);
			// length of the natural form, independently from the mode column
			size_t len = base;
			std::string stem = m[0] == 'X' ? m.substr(1) : m;
			if (!F::is6309) {
				if (mode == "dir" || mode == "rel" || mode == "idx") len += 1;
				else if (mode == "ext" || mode == "lrel") len += 2;
				else if (mode == "imm") {
					char l = stem.back();
					bool w16 = (stem.rfind("LD", 0) == 0 || stem.rfind("CMP", 0) == 0 || stem.rfind("SUB", 0) == 0 || stem.rfind("ADD", 0) == 0 || stem.rfind("ST", 0) == 0) &&
					           (l == 'D' || l == 'X' || l == 'Y' || l == 'U' || l == 'S');
					len += w16 ? 2 : 1;
				} else if (stem == "TFR" || stem == "EXG" || stem == "PSHS" || stem == "PULS" || stem == "PSHU" || stem == "PULU") len += 1;
				if (m != "X18") EQ(nm + " length vs mode column", fetched, (int)len);
			}
			if (!F::is6309 && m != "XANDCC" && (int)f.r.bus_log.size() != c) bad_bus++;
			tested++;
		}
	EQ("sweep: opcodes run", tested > 220, 1);
	EQ("sweep: 6809 documented ops all have one bus access per cycle (bad = XANDCC only)", bad_bus, 0);
}

// ------------------------------------------------------------------------------------------------------------------
template <class DEV> void run_device(const char *name)
{
	constexpr bool is6309 = m6809_ref<DEV>::is6309, kon = m6809_ref<DEV>::isKonami;
	g_dev = name;
	long f0 = g_fail, p0 = g_pass;
	Fx<DEV> f;
	test_basic(f); test_branches(f); test_indexed(f); test_bus_shape(f); test_interrupts(f);
	if (is6309) { test_6309(f); test_sweep(f, hd6309_mnemonic, hd6309_mode); }
	else test_sweep(f, m6809_mnemonic, m6809_mode);
	if constexpr (kon) test_konami<Fx<DEV>>();
	std::printf("  %-10s %6ld PASS %4ld FAIL\n", name, g_pass - p0, g_fail - f0);
}

// ------------------------------------------------------------------------------------------------------------------
// cycles CSVs
template <class F> int measure(F &f, int page, int op, const std::string &m, const std::string &mode, int cc, bool native, bool &waited)
{
	f.fresh();
	std::vector<u8> code;
	if (page == 1) code.push_back(0x10);
	if (page == 2) code.push_back(0x11);
	code.push_back(op);
	if (mode == "idx") code.push_back(0x84);
	else if (mode == "dir") code.push_back(0x20);
	else if (mode == "ext") { code.push_back(0x06); code.push_back(0x00); }
	else if (mode == "imm+dir") { code.push_back(0x00); code.push_back(0x20); }
	else code.insert(code.end(), 6, 0x00);
	if (mode == "idx" || mode == "dir" || mode == "ext") code.insert(code.end(), 4, 0x00);
	if (F::is6309) f.r.set_md(native ? 1 : 0);
	f.prep(code); f.r.set_cc(cc);
	if (m == "TFM") f.r.set_w(0);
	int c = f.run();
	waited = f.r.last_wait;
	return c;
}

static const char *pagename(int p) { return p == 0 ? "0" : p == 1 ? "10" : "11"; }

static int write_csvs(const std::string &dir)
{
	{
		Fx<mc6809_device> f;
		FILE *o = std::fopen((dir + "/cycles_6809.csv").c_str(), "w");
		if (!o) { std::perror("cycles_6809.csv"); return 1; }
		std::fprintf(o, "page,opcode,mnemonic,mode,mame_cycles,mame_cycles_cc0F,note\n");
		for (int page = 0; page < 3; page++)
			for (int op = 0; op < 256; op++) {
				std::string m = m6809_mnemonic[page][op], mode = m6809_mode[page][op];
				if (page == 0 && (op == 0x10 || op == 0x11)) continue;     // page prefixes: no row of their own
				if (m.empty()) { if (page != 0) continue; m = "ILLEGAL"; mode = "inh"; }
				bool w1, w2; int c1 = measure(f, page, op, m, mode, 0x00, false, w1), c2 = measure(f, page, op, m, mode, 0x0F, false, w2);
				const char *note = w1 ? "first step only (then waits)" : (m[0] == 'X' ? "undocumented" : (m == "ILLEGAL" ? "MAME: logs only" : (m == "RTI" ? "stack frame all 0 -> E=0 (6 cycles); E=1 frame = 15" : "")));
				std::fprintf(o, "%s,%02X,%s,%s,%d,%d,%s\n", pagename(page), op, m.c_str(), mode.c_str(), c1, c2, note);
			}
		std::fclose(o);
	}
	{
		Fx<hd6309_device> f;
		FILE *o = std::fopen((dir + "/cycles_6309.csv").c_str(), "w");
		if (!o) { std::perror("cycles_6309.csv"); return 1; }
		std::fprintf(o, "page,opcode,mnemonic,mode,emu_cycles,emu_cycles_cc0F,native_cycles,native_cycles_cc0F,note\n");
		for (int page = 0; page < 3; page++)
			for (int op = 0; op < 256; op++) {
				std::string m = hd6309_mnemonic[page][op], mode = hd6309_mode[page][op];
				if (page == 0 && (op == 0x10 || op == 0x11)) continue;     // page prefixes: no row of their own
				bool ill = m.empty(); if (ill) { m = "ILLEGAL"; mode = "inh"; }
				bool w; int e1 = measure(f, page, op, m, mode, 0x00, false, w), e2 = measure(f, page, op, m, mode, 0x0F, false, w);
				bool wn; int n1 = measure(f, page, op, m, mode, 0x00, true, wn), n2 = measure(f, page, op, m, mode, 0x0F, true, wn);
				const char *note = w ? "first step only (then waits)" : (ill ? "illegal-instruction trap via $FFF0" : (m == "TFM" ? "W=0: no bytes moved (6 + 3 per byte)" : (m == "RTI" ? "stack frame all 0 -> E=0; E=1 frame adds 9" : "")));
				std::fprintf(o, "%s,%02X,%s,%s,%d,%d,%d,%d,%s\n", pagename(page), op, m.c_str(), mode.c_str(), e1, e2, n1, n2, note);
			}
		std::fclose(o);
	}
	std::printf("wrote %s/cycles_6809.csv and cycles_6309.csv\n", dir.c_str());
	return 0;
}

int main(int argc, char **argv)
{
	if (argc >= 3 && !std::strcmp(argv[1], "--csv")) return write_csvs(argv[2]);
	run_device<mc6809_device>("MC6809");
	run_device<mc6809e_device>("MC6809E");
	run_device<m6809_device>("M6809");
	run_device<hd6309_device>("HD6309");
	run_device<hd6309e_device>("HD6309E");
	run_device<konami1_device>("KONAMI1");
	std::printf("SELFTEST %s: %ld PASS, %ld FAIL\n", g_fail ? "FAIL" : "PASS", g_pass, g_fail);
	return g_fail ? 1 : 0;
}
