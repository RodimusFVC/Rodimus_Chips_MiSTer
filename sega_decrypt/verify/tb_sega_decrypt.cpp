// tb_sega_decrypt.cpp — exhaustive lockstep of rtl/sega_decrypt.sv against MAME's own decode() (sega_decrypt_ref.h).
// Copyright (C) 2026 Rodimus
//   usage: Vsega_decrypt [--chips LO-HI] [--ref-map RTL:REF,...] [--first]
//     --chips    chip ids to run (default 0-31: every listed chip, plus 0 = off and the unused ids = pass-through)
//     --ref-map  control: compare RTL chip RTL against MAME chip REF (a wrong table must mismatch)
//     --first    exit at the first mismatch (default: count them all)
// For every chip and every byte value v: MAME's decrypt() runs over a 32 KB region filled with v (so every address
// 0x0000-0x7FFF meets every byte), then the RTL is clocked through every 16-bit address x opcode / data with din = v.
// Expected: A15 = 0 -> MAME's opcodes[] (op = 1) / decrypted region (op = 0); A15 = 1 or chip 0 -> din unchanged.
// dout is checked one clock after its inputs (the module's contract); the inputs change every clock.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include "Vsega_decrypt.h"
#include "verilated.h"
#include "sega_decrypt_ref.h"

int main(int argc, char **argv)
{
	int lo = 0, hi = 31, refmap[32];
	bool first = false;
	for (int i = 0; i < 32; i++) refmap[i] = i;
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--chips") && i + 1 < argc) { sscanf(argv[++i], "%d-%d", &lo, &hi); }
		else if (!strcmp(argv[i], "--first")) first = true;
		else if (!strcmp(argv[i], "--ref-map") && i + 1 < argc) {
			for (char *t = strtok(argv[++i], ","); t; t = strtok(nullptr, ",")) {
				int r, m;
				if (sscanf(t, "%d:%d", &r, &m) == 2 && r >= 0 && r < 32) refmap[r] = m;
			}
		}
	}
	Verilated::commandArgs(argc, argv);
	Vsega_decrypt *dut = new Vsega_decrypt;
	static uint8_t rom[0x8000], opc[0x8000];
	uint64_t total_vec = 0, total_bad = 0;
	auto t0 = std::chrono::steady_clock::now();
	dut->clk = 0; dut->eval();
	for (int chip = lo; chip <= hi; chip++) {
		const int ref = refmap[chip];
		uint64_t nvec = 0, bad = 0;
		for (int v = 0; v < 256; v++) {
			memset(rom, v, sizeof rom);
			memset(opc, v, sizeof opc);
			if (ref >= 1 && ref <= REF_NCHIPS) ref_decrypt(ref, rom, opc);
			for (int op = 0; op < 2; op++) {
				for (int a = 0; a < 0x10000; a++) {
					dut->chip = chip; dut->op = op; dut->a = a; dut->din = v;
					dut->eval();                    // inputs settle while clk is low (setup), then the edge
					dut->clk = 1; dut->eval();
					const int want = (a & 0x8000) ? v : (op ? opc[a] : rom[a]);
					const int got = dut->dout;
					dut->clk = 0; dut->eval();
					nvec++;
					if (got != want) {
						if (bad++ < 5)
							fprintf(stderr, "MISMATCH chip %d (ref %d) %s a=%04X din=%02X want=%02X got=%02X\n",
							        chip, ref, op ? "op" : "data", a, v, want, got);
						if (first) { fprintf(stderr, "DIVERGENCE (first mismatch)\n"); return 1; }
					}
				}
			}
		}
		const char *nm = (ref >= 1 && ref <= REF_NCHIPS) ? ref_name[ref] : (ref == 0 ? "off" : "unused");
		printf("chip %2d  ref %2d %-9s  %10llu vectors  %llu mismatches\n", chip, ref, nm,
		       (unsigned long long)nvec, (unsigned long long)bad);
		total_vec += nvec; total_bad += bad;
	}
	double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	printf("TOTAL chips %d-%d: %llu vectors, %llu mismatches, %.1f s\n", lo, hi,
	       (unsigned long long)total_vec, (unsigned long long)total_bad, secs);
	dut->final();
	delete dut;
	return total_bad ? 1 : 0;
}
