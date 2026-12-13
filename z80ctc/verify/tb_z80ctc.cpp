// z80ctc bench. Modes:
//   ab      <clocks> <seed>  rtl/z80ctc.sv (iei 1) vs the 2026-10-31 version, no inta / reti: every output and every
//                            register must match every clock (the "new pins inactive = unchanged" proof)
//   aback   <clocks> <seed>  as ab, plus CPU-like inta / reti (informative: counts the clocks that differ)
//   mame    <clocks> <seed>  rtl/z80ctc.sv vs MAME's z80ctc_device in a one-device z80_daisy_chain_interface
//   mameold <clocks> <seed>  the 2026-10-31 version vs MAME (control: must FAIL)
// MAME order per clock: inta (daisy_get_irq_device()->z80daisy_irq_ack()) / reti (daisy_call_reti_device()), then
// the CTC clock (sched_tick(), when ce), then trigger levels (when trg_en), then the register write. The bench acts
// like a Z80: inta only while INT is low, reti / inta never in the same clock as a write.
// Pre-existing RTL-vs-MAME differences (the 2026-10-31 RTL, unchanged here), handled exactly, not by tolerance:
//   R1 timer read-back: on a clock where a running timer's prescaler is at 0, MAME's remaining-time formula reads
//      one more than the RTL's counter -> the bench expects MAME = RTL + 1 there (counted).
//   R2 a control word to a running timer: never on a clock that ends on a prescaler boundary, nor in the clock a
//      trigger starts the timer (R1 would be stored by MAME's reset-write);
//      without D1 (reset) it keeps D6 / D5 (MAME's timer keeps its old period / count, the RTL's counter follows
//      the new mode at once) (counted).
//   R3 counter -> timer with D2 (constant follows) and no D1 while the RTL's run flag is set (left by a counter-mode
//      constant): the RTL times the old count at once, MAME waits for the constant -> the bench sets D1 (counted).
#include "ref_z80ctc.h"
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

double sc_time_stamp() { return 0; }

struct cpu_dev : device_t, z80_daisy_chain_interface {
	explicit cpu_dev(machine_config &mc) : device_t(mc, Z80CTC, "cpu", nullptr, 0), z80_daisy_chain_interface(mc, *this) { }
};

struct Model {
	machine_config mc;
	z80ctc_device *c;
	cpu_dev *cpu;
	int line = 0, zc[4] = {0, 0, 0, 0};
	Model() {
		c = new z80ctc_device(mc, "z80ctc", nullptr, 1);
		c->device_add_mconfig(mc);
		c->m_intr_cb.f = [this](int s) { line = s; };
		for (int i = 0; i < 4; i++) c->m_zc_cb[i].f = [this, i](int s) { if (s) zc[i]++; };
		cpu = new cpu_dev(mc);
		static const z80_daisy_config chain[] = {{"z80ctc"}, {nullptr}};
		cpu->daisy_init(chain);
		c->start();
		c->reset();
	}
};

static long fails = 0, clk = 0;
static bool quiet = false;
#define CHK(name, ch, a, b) do { long a_ = (long)(a), b_ = (long)(b); if (a_ != b_) { \
	if (fails++ < 20 && !quiet) printf("clk %ld ch%d %s: rtl %lx ref %lx\n", clk, ch, name, a_, b_); } } while (0)

int main(int argc, char **argv)
{
	if (argc < 4) { printf("usage: %s ab|aback|mame|mameold <clocks> <seed>\n", argv[0]); return 2; }
	const char *mode = argv[1];
	bool ab = !strcmp(mode, "ab"), aback = !strcmp(mode, "aback"), mame = !strcmp(mode, "mame"), mold = !strcmp(mode, "mameold");
	if (!(ab || aback || mame || mold)) { printf("bad mode %s\n", mode); return 2; }
	bool ref = mame || mold;
	quiet = aback;
	long n = atol(argv[2]);
	std::mt19937_64 rng(atol(argv[3]));
	auto R = [&](int m) { return int(rng() % m); };

	Vtb_top *t = new Vtb_top;
	auto *r = t;
	Model *M = ref ? new Model : nullptr;

#define SN(f) r->tb_top__DOT__u_new__DOT__##f
#define SO(f) r->tb_top__DOT__u_old__DOT__##f
#define SD(f) (mold ? SO(f) : SN(f))
	t->clk = 0; t->reset_n = 0; t->ce = 0; t->wr_stb = 0; t->wsel = 0; t->wdata = 0; t->rsel = 0; t->trg = 0;
	t->trg_en = 1; t->inta = 0; t->reti = 0; t->iei = 1;
	t->eval(); t->clk = 1; t->eval(); t->clk = 0; t->eval(); t->reset_n = 1;
	u8 trg = 0; int trg_en = 1;
	long n_wr = 0, n_ia = 0, n_ack = 0, n_reti = 0, n_int = 0, n_zc = 0, n_r1 = 0, n_r2d = 0, n_r2k = 0, n_rst = 0;
	long n_nest = 0, n_diff = 0, n_r3 = 0, n_nested = 0;

	for (clk = 1; clk <= n; clk++) {
		int rst = 0, ce = R(3) == 0, wr = 0, ia = 0, rt = 0, wsel = 0; u8 wd = 0;
		if (R(100) < 10) trg ^= u8(1 << R(4));
		if (R(2000) == 0) trg_en ^= 1;
		bool dut_int = !(mold ? t->int_n_o : t->int_n_n);
		int any_svc = 0;
		for (int i = 0; i < 4; i++) any_svc |= SD(isvc)[i];
		if ((ab) && R(200000) == 0) rst = 1;
		else if ((ref || aback) && dut_int && R(100) < 30) { ia = 1; n_nested += any_svc; }
		else if ((ref || aback) && any_svc && R(100) < 5) rt = 1;
		else if (R(100) < 4) {
			wr = 1; wsel = R(4);
			u8 md = SD(mode)[wsel];
			if (md & 0x04) wd = R(5) == 0 ? u8(rng()) : u8(1 + R(8));                // time constant
			else if (R(10) < 2) wd = u8(rng() & 0xFE);                                // vector
			else {
				wd = u8(rng() | 1);
				wd = u8((wd & ~0x04) | (R(3) ? 0x04 : 0));
				wd = u8((wd & ~0x02) | (R(4) == 0 ? 0x02 : 0));
				wd = u8((wd & ~0x80) | (R(3) ? 0x80 : 0));
				wd = u8((wd & ~0x20) | (R(5) == 0 ? 0x20 : 0));
				wd = u8((wd & ~0x40) | (R(3) == 0 ? 0x40 : 0));
				bool running = !(md & 0x40) && SD(run)[wsel] && !SD(waitt)[wsel];
				int nb = BIT(trg, wsel);
				bool starting = trg_en && !(md & 0x40) && SD(waitt)[wsel] && nb != SD(extclk)[wsel] &&
				                ((md & 0x10) ? nb : !nb);                                // a trigger starts the timer now
				if (ref && starting) { wr = 0; n_r2d++; }                                // R2 (k = 0)
				else if (ref && running) {
					int top = (md & 0x20) ? 255 : 15;                                // R2: the clock must not end on a
					if (ce ? SD(presc)[wsel] == top : SD(presc)[wsel] == 0) { wr = 0; n_r2d++; }   // prescaler boundary
					else if (!(wd & 0x02) && ((wd ^ md) & 0x60)) { wd = u8((wd & ~0x60) | (md & 0x60)); n_r2k++; }
				}
				if (ref && (md & 0x40) && !(wd & 0x40) && (wd & 0x04) && !(wd & 0x02) && SD(run)[wsel]) {
					wd |= 0x02; n_r3++;                                                // R3
				}
			}
		}
		t->reset_n = !rst; t->ce = ce; t->wr_stb = wr; t->wsel = wsel; t->wdata = wd; t->rsel = R(4); t->trg = trg;
		t->trg_en = trg_en; t->inta = ia; t->reti = rt;
		t->eval();
		CHK("dout = down[rsel]", t->rsel, mold ? t->dout_o : t->dout_n, SD(down)[t->rsel]);

		long expv = -2;
		if (ref) {
			for (int i = 0; i < 4; i++) M->zc[i] = 0;
			if (ia) {
				device_z80daisy_interface *d = M->cpu->daisy_get_irq_device();
				expv = d ? d->z80daisy_irq_ack() : -1;
			}
			if (rt) M->cpu->daisy_call_reti_device();
			if (ce) sched_tick();
			if (trg_en) {
				M->c->trg0(BIT(trg, 0)); M->c->trg1(BIT(trg, 1)); M->c->trg2(BIT(trg, 2)); M->c->trg3(BIT(trg, 3));
			}
			if (wr) M->c->write(wsel, wd);
		}
		t->clk = 1; t->eval(); t->clk = 0; t->eval();
		n_wr += wr; n_ia += ia; n_reti += rt; n_rst += rst;

		if (ab || aback) {
			long before = fails;
			CHK("int_n", -1, t->int_n_n, t->int_n_o);
			CHK("ack_vector", -1, t->ackv_n, t->ackv_o);
			CHK("zc_to", -1, t->zc_n, t->zc_o);
			CHK("dout", -1, t->dout_n, t->dout_o);
			CHK("vector", -1, SN(vector), SO(vector));
			for (int i = 0; i < 4; i++) {
				CHK("mode", i, SN(mode)[i], SO(mode)[i]);   CHK("waitt", i, SN(waitt)[i], SO(waitt)[i]);
				CHK("run", i, SN(run)[i], SO(run)[i]);      CHK("tconst", i, SN(tconst)[i], SO(tconst)[i]);
				CHK("down", i, SN(down)[i], SO(down)[i]);   CHK("presc", i, SN(presc)[i], SO(presc)[i]);
				CHK("extclk", i, SN(extclk)[i], SO(extclk)[i]);
				CHK("ipend", i, SN(ipend)[i], SO(ipend)[i]); CHK("isvc", i, SN(isvc)[i], SO(isvc)[i]);
			}
			if (aback && fails != before) { n_diff++; fails = 0; }
			n_zc += __builtin_popcount(t->zc_n);
			n_int += !t->int_n_n;
			if (ia && !t->int_n_n) n_nest++;
		} else {
			z80ctc_device &c = *M->c;
			for (int i = 0; i < 4; i++) {
				z80ctc_channel_device &ch = *c.m_channel[i];
				CHK("mode", i, SD(mode)[i], ch.m_mode & 0xFF);
				CHK("waiting for trigger", i, SD(waitt)[i], BIT(ch.m_mode, 8));
				CHK("time constant", i, SD(tconst)[i], ch.m_tconst & 0xFF);
				CHK("INT pending", i, SD(ipend)[i], BIT(ch.m_int_state, 0));
				CHK("in service", i, SD(isvc)[i], BIT(ch.m_int_state, 1));
				int rv = SD(down)[i];
				bool bound = !(SD(mode)[i] & 0x40) && SD(run)[i] && !SD(waitt)[i] && SD(presc)[i] == 0;
				if (bound) { rv = (rv + 1) & 0xFF; n_r1++; }                           // R1
				CHK("read", i, rv, ch.read());
				CHK("ZC/TO", i, BIT(mold ? t->zc_o : t->zc_n, i), M->zc[i]);
				n_zc += M->zc[i];
			}
			CHK("vector", -1, SD(vector), c.m_vector >> 3);
			if (getenv("TRACE") && clk >= atol(getenv("TRACE")) - 60 && clk <= atol(getenv("TRACE"))) {
				int i = atoi(getenv("TCH"));
				z80ctc_channel_device &ch = *c.m_channel[i];
				printf("clk %ld ce%d wr%d %d:%02x trg%x | rtl mode %02x run%d wt%d presc %d down %d | mame mode %03x tc %d down %d "
				       "en%d rem %lld read %d now %lld\n", clk, ce, wr, wsel, wd, trg, SD(mode)[i], SD(run)[i], SD(waitt)[i],
				       SD(presc)[i], SD(down)[i], ch.m_mode, ch.m_tconst, ch.m_down, ch.m_timer->enabled(),
				       (long long)ch.m_timer->remaining().t, ch.read(), (long long)g_sched.now);
			}
			int dint = !(mold ? t->int_n_o : t->int_n_n);
			CHK("INT (chain)", -1, dint, M->cpu->daisy_update_irq_state() == ASSERT_LINE);
			CHK("INT (line)", -1, dint, M->line);
			if (ia) {
				if (!mold) CHK("ack_oe", -1, t->ack_oe_n, expv >= 0);
				if (expv >= 0) { CHK("ack vector", -1, mold ? t->ackv_o : t->ackv_n, expv); n_ack++; }
			}
			if (!mold && !ia) CHK("ieo", -1, t->ieo_n, !(M->c->z80daisy_irq_state() & Z80_DAISY_IEO));
			n_int += dint;
			if (ia && dint) n_nest++;
		}
		if (fails > 20) break;
	}
	if (aback)
		printf("z80ctc aback (old vs new under acknowledge, informative): %ld clocks, %ld writes, %ld inta, %ld reti: "
		       "%ld clocks differ\n", clk - 1, n_wr, n_ia, n_reti, n_diff);
	else
		printf("z80ctc %s: %ld clocks, %ld writes, %ld resets, %ld inta (%ld acks, %ld nested, %ld with INT still low after), "
		       "%ld reti, ZC/TO %ld, INT-low clocks %ld, R1 %ld, R2 deferred %ld / kept %ld, R3 %ld: %s (%ld mismatches)\n",
		       mode, clk - 1, n_wr, n_rst, n_ia, n_ack, n_nested, n_nest, n_reti, n_zc, n_int, n_r1, n_r2d, n_r2k, n_r3,
		       fails ? "FAIL" : "PASS", fails);
	delete t;
	return aback ? 0 : (fails ? 1 : 0);
}
