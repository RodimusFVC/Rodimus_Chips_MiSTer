// Prove the oracle before trusting the suite (z8002_testsuite/README.md rule).
#include "oracle.h"
#include <cstdio>

static hmcs40_oracle *O;
static int fails = 0, tests = 0;

static u8 rev4(u8 v) { return u8(((v&1)<<3)|((v&2)<<1)|((v&4)>>1)|((v&8)>>3)); }

static void chk(const char *what, long got, long want)
{
	tests++;
	if (got != want) { fails++; printf("  FAIL %-22s got %ld want %ld\n", what, got, want); }
}

// run one opcode from a clean state, return resulting state
static hmcs40_state run1(u16 op, const hmcs40_state &in)
{
	hmcs40_state s = in;
	s.pc = 0;
	O->set_state(s);
	O->memory().wprog[0] = op;
	O->step();
	hmcs40_state out; O->get_state(out);
	return out;
}

int main()
{
	static hmcs40_oracle oracle;
	O = &oracle;
	O->begin();

	if (!O->state_ok()) { printf("ORACLE STATE MAP INCOMPLETE: missing %s\n", O->missing()); return 1; }
	printf("oracle state map: OK (all members resolved)\n");

	// reset state, per MAME device_reset()
	hmcs40_state r; O->get_state(r);
	printf("reset: pc=$%03X d=$%04X r0=$%X ie=%d\n", r.pc, r.d, r.r[0], r.ie);
	chk("reset pc",  r.pc, 0x7ff);      // m_pc = m_pcmask (11-bit)
	chk("reset d",   r.d,  0xffff);     // m_d = m_polarity = IS_CMOS = ~0
	chk("reset r0",  r.r[0], 0xf);      // write_r(i, m_polarity) & 0xf
	chk("reset ie",  r.ie, 0);

	hmcs40_state z = r;
	z.a=0; z.b=0; z.x=0; z.y=0; z.spx=0; z.spy=0; z.s=1; z.c=0; z.d=0xffff;
	for (int i=0;i<8;i++) z.r[i]=0xf;

	chk("LAI 5 -> a",  run1(0x070|rev4(5), z).a, 5);
	chk("LBI 3 -> b",  run1(0x160|rev4(3), z).b, 3);
	chk("LXI 2 -> x",  run1(0x140|rev4(2), z).x, 2);
	chk("LYI 7 -> y",  run1(0x150|rev4(7), z).y, 7);
	chk("SEC -> c",    run1(0x04f, z).c, 1);
	chk("REC -> c",    run1(0x04c, z).c, 0);
	chk("LAB -> a",    ({ hmcs40_state t=z; t.b=9; run1(0x260,t).a; }), 9);
	chk("NEGA 3 -> a", ({ hmcs40_state t=z; t.a=3; run1(0x244,t).a; }), 13);
	chk("COMB -> b",   ({ hmcs40_state t=z; t.b=0xA; run1(0x320,t).b; }), 5);

	// AI 3 on a=5 -> a=8, no carry into s
	{ hmcs40_state t=z; t.a=5; hmcs40_state o=run1(0x080|rev4(3),t);
	  chk("AI 3 -> a", o.a, 8); chk("AI 3 -> s", o.s, 0); }
	// AI 8 on a=9 -> 17 -> a=1, s=1
	{ hmcs40_state t=z; t.a=9; hmcs40_state o=run1(0x080|rev4(8),t);
	  chk("AI 8 wrap a", o.a, 1); chk("AI 8 wrap s", o.s, 1); }

	// D-port ops: the bits that matter for ALPHA-8201 (D0/D1 bank, D2 /RD, D3 WR)
	{ hmcs40_state t=z; t.d=0xffff; chk("REDD 3 -> d", run1(0x2d0|3,t).d, 0xfff7); }
	{ hmcs40_state t=z; t.d=0x0000; chk("SEDD 3 -> d", run1(0x0d0|3,t).d, 0x0008); }
	{ hmcs40_state t=z; t.d=0x0000; t.y=5; chk("SED y=5 -> d", run1(0x090,t).d, 0x0020); }
	{ hmcs40_state t=z; t.d=0xffff; t.y=5; chk("RED y=5 -> d", run1(0x290,t).d, 0xffdf); }

	// port write log reaches the shim
	{ hmcs40_state t=z; t.d=0; O->ports().clear_writes(); run1(0x0d0|1,t);
	  chk("SEDD logs a D write", O->ports().n_writes, 1); }

	// RAM: LMIIY writes ram[x:y] and increments Y
	{ hmcs40_state t=z; t.x=1; t.y=2; O->memory().data[0x12]=0;
	  hmcs40_state o=run1(0x010|rev4(0xB),t);
	  chk("LMIIY ram", O->memory().data[0x12], 0xB);
	  chk("LMIIY y++", o.y, 3); }

	// LRA/LRB to every port: the suite flagged 6 and 7
	for (int prt = 0; prt < 8; prt++) {
		hmcs40_state t=z; t.a=0xE; for (int i=0;i<8;i++) t.r[i]=1;
		hmcs40_state o=run1(0x2c0|prt,t);
		printf("  LRA %d -> r%d=%X (want E)%s\n", prt, prt, o.r[prt], o.r[prt]==0xE?"":"   <-- MAME does NOT write");
	}
	printf("\ndisasm $000 (LAI 5): %s\n", O->disasm(0).c_str());
	printf("\n%d/%d checks passed\n", tests-fails, tests);
	return fails ? 1 : 0;
}
