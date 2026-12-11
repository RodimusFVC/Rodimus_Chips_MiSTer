// ref_selftest.cpp -- checks the generated reference (upd7759_ref.h = MAME's upd7759.cpp behind the shim) against values
// worked out by hand from the MAME source, so the bench is known to compare against MAME's behaviour and not against
// a shim artefact.  Every expected number below is derived in the comment next to it.
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "upd7759_ref.h"

static int fails = 0, checks = 0;
#define EXPECT(cond, ...) do { checks++; if (!(cond)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static std::vector<u8> rom(1 << 17);

// run until step index n (exclusive)
static void run_to(ref775x &r, u64 n) { while (r.n < n) r.step(); }

int main()
{
	// ---------------------------------------------------------------- ADPCM decoder (update_adpcm, tables)
	{
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		d->m_sample = 0; d->m_adpcm_state = 0;
		d->update_adpcm(7);  EXPECT(d->m_sample == 10 && d->m_adpcm_state == 3, "step[0][7] = +10, state +3: %d %d", d->m_sample, d->m_adpcm_state);
		d->update_adpcm(15); EXPECT(d->m_sample == -9 && d->m_adpcm_state == 6, "step[3][15] = -19, state +3: %d %d", d->m_sample, d->m_adpcm_state);
		d->update_adpcm(0);  EXPECT(d->m_sample == -9 && d->m_adpcm_state == 5, "step[6][0] = 0, state -1: %d %d", d->m_sample, d->m_adpcm_state);
		d->update_adpcm(8);  EXPECT(d->m_sample == -9 && d->m_adpcm_state == 4, "step[5][8] = 0, state -1: %d %d", d->m_sample, d->m_adpcm_state);
		d->m_adpcm_state = 0; d->update_adpcm(1);
		EXPECT(d->m_adpcm_state == 0, "state 0 - 1 clamps to 0: %d", d->m_adpcm_state);
		d->m_adpcm_state = 15; d->m_sample = 0; d->update_adpcm(7);
		EXPECT(d->m_sample == 214 && d->m_adpcm_state == 15, "step[15][7] = 214, state clamps at 15: %d %d", d->m_sample, d->m_adpcm_state);
		d->m_sample = 32700; d->update_adpcm(7);                     // 32700 + 214 = 32914 -> int16 wraps to -32622
		EXPECT(d->m_sample == -32622, "m_sample is int16 and wraps: %d", d->m_sample);
	}

	// ---------------------------------------------------------------- slave mode (uPD7759): the /MD-driven timer chain
	{
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		std::vector<u64> rise, fall;
		int last_pin = 0;
		auto watch = [&](u64 s) { if (r.drq_pin != last_pin) { (r.drq_pin ? rise : fall).push_back(s); last_pin = r.drq_pin; } };
		r.md(0);                                   // before step 0: START, timer due now
		EXPECT(d->m_state == 2 && d->m_mode == 0, "md falling while idle: STATE_START, MODE_SLAVE");
		EXPECT(r.busy() == 0, "busy_r() = 0 right after /MD falls");
		EXPECT(r.timer_steps() == 1, "zero-delay timer fires in the next step: %lld", (long long)r.timer_steps());
		r.step();                                  // step 0: START -> FIRST_REQ, 70 clocks
		EXPECT(d->m_state == 3 && d->m_clocks_left == 70 && d->m_req_sample == 0x10, "START: FIRST_REQ, clocks 70, req 0x10 in slave mode");
		for (u64 s = 1; s < 300; s++) {
			if (s == 100) r.port(0xff);            // the byte for LAST_SAMPLE (latched at step 114)
			r.step(); watch(s);
		}
		// FIRST_REQ fires at 0 + 70 = 70 (DRQ up), DROP_DRQ at 70 + 21 = 91 (DRQ down), LAST_SAMPLE at 91 + (44-21) = 114
		// (DRQ up, latches 0xff), DROP_DRQ 135, DUMMY1 at 135 + (28-21) = 142 (up), DROP 163, ADDR_MSB at 163 + (32-21) = 174
		EXPECT(rise.size() >= 3 && rise[0] == 70 && rise[1] == 114 && rise[2] == 142, "DRQ rises at 70 / 114 / 142: %llu %llu %llu",
		       (unsigned long long)(rise.size() > 0 ? rise[0] : 0), (unsigned long long)(rise.size() > 1 ? rise[1] : 0), (unsigned long long)(rise.size() > 2 ? rise[2] : 0));
		EXPECT(fall.size() >= 2 && fall[0] == 91 && fall[1] == 135, "DRQ falls 21 clocks later: 91 / 135");
		EXPECT(d->m_last_sample == 0xff, "LAST_SAMPLE latched the data port");
		EXPECT(rise.size() >= 4 && rise[3] == 174, "ADDR_MSB at 174");
	}
	{   // req (0x10) > last sample: the chip goes idle after LAST_SAMPLE's DROP_DRQ, the timer then fires once more
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		r.port(0x0f); r.md(0); run_to(r, 115);     // LAST_SAMPLE at 114: 0x10 > 0x0f -> post state IDLE, 28 - 21 = 7
		EXPECT(d->m_state == 1 && d->m_post_drq_state == 0 && d->m_post_drq_clocks == 7, "LAST_SAMPLE with req > last: DROP_DRQ -> IDLE / 7");
		run_to(r, 136);                            // DROP_DRQ at 135: IDLE, clocks 7, timer re-armed (old state was DROP_DRQ)
		EXPECT(d->m_state == 0 && d->m_clocks_left == 7 && r.timer_steps() == 7, "idle, the timer still runs 7 more clocks: %d %lld",
		       d->m_clocks_left, (long long)r.timer_steps());
		EXPECT(r.busy() == 1, "busy_r() = 1 when idle");
		run_to(r, 143);                            // fires at 142: IDLE advance sets clocks 4, not re-armed (IDLE -> IDLE)
		EXPECT(d->m_clocks_left == 4 && r.timer_steps() == -1, "IDLE advance: clocks 4, timer stopped");
	}
	{   // header 0x40 with sample rate 1: MSN waits 4 clocks -> post-DRQ wait 4 - 21 = -17 -> timer = (u32)-17 clocks
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		// bytes: last=0xff @114, (dummy1 ignores) , msb @174, lsb @174+44=218, dummy2 @218+36=254 (no read), header @254+36=290
		r.md(0);
		run_to(r, 100); r.port(0xff);
		run_to(r, 280); r.port(0x40);              // 0x40: 256 nibbles, rate (0 & 0x3f) + 1 = 1
		run_to(r, 291);
		EXPECT(d->m_block_header == 0x40 && d->m_sample_rate == 1 && d->m_nibbles_left == 256, "header 0x40 at 290: %02x %d %d", d->m_block_header, d->m_sample_rate, d->m_nibbles_left);
		run_to(r, 312);                            // DROP_DRQ at 311 -> NIBBLE_MSN with 36 - 21 = 15; MSN at 326
		run_to(r, 327);                            // MSN: clocks 1 * 4 = 4 -> post 4 - 21 = -17
		EXPECT(d->m_state == 1 && d->m_post_drq_clocks == -17, "MSN with rate 1: post-DRQ clocks -17 (%d)", d->m_post_drq_clocks);
		run_to(r, 348);                            // DROP_DRQ at 347: clocks_left = -17 -> timer = (u32)-17 = 4294967279 clocks
		EXPECT(d->m_clocks_left == -17 && r.timer_steps() == 4294967279LL, "negative wait: timer %lld", (long long)r.timer_steps());
	}

	// ---------------------------------------------------------------- stand-alone mode (stream-driven)
	{
		for (auto &b : rom) b = 0;
		rom[0] = 0;                                // last sample 0
		rom[5] = 0x01; rom[6] = 0x00;              // sample 0: offset (0x01 << 9) | (0x00 << 1) = 0x200, header at 0x201
		rom[0x201] = 0x42; rom[0x202] = 0x77;      // 256 nibbles at rate 3, first data byte 0x77
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		run_to(r, 1);
		r.port(0); r.start(0); r.start(1);         // before step 1: START now, advanced by the next output sample (step 4)
		EXPECT(d->m_state == 2 && r.busy() == 0, "start falling while idle: STATE_START, busy");
		run_to(r, 4);
		EXPECT(d->m_state == 2, "still START until the next output sample");
		run_to(r, 5);                              // step 4: pool 4; START (clocks 0) -> FIRST_REQ 70, 4 spent -> 66
		EXPECT(d->m_state == 3 && d->m_clocks_left == 66, "output sample at step 4: FIRST_REQ, 66 left (%d %d)", d->m_state, d->m_clocks_left);
		// pool time t (t = 1 at step 4's first clock) is spent in the output sample at step 4 + 4 * ((t - 1) / 4).
		// FIRST_REQ at t = 70 (step 72), DROP_DRQ at 91 (step 92), LAST_SAMPLE at 91 + 23 = 114 (step 116) reads address 0
		u64 rd0 = 0;
		for (u64 s = 5; s < 200 && !rd0; s++) { d->m_rd_log.clear(); r.step(); for (u32 a : d->m_rd_log) if (a == 0) rd0 = s; }
		EXPECT(rd0 == 116, "first ROM read (address 0) in the output sample of step 116: %llu", (unsigned long long)rd0);
		EXPECT(r.drq_pin == 0 && r.drq_calls == 0, "stand-alone mode never calls the DRQ callback");
		// ADDR_MSB at 114+28+32 = 174 reads 5, ADDR_LSB at 218 reads 6, DUMMY2 at 254, header at 290 reads 0x201
		std::vector<std::pair<u64, u32>> rd;
		for (u64 s = 117; s < 400; s++) { d->m_rd_log.clear(); r.step(); for (u32 a : d->m_rd_log) rd.push_back({s, a}); }
		EXPECT(rd.size() >= 3 && rd[0].second == 5 && rd[1].second == 6 && rd[2].second == 0x201, "reads 5, 6, 0x201");
		EXPECT(rd.size() >= 3 && rd[0].first == 176 && rd[1].first == 220 && rd[2].first == 292,
		       "read steps 176 / 220 / 292 (pool times 174 / 218 / 290): %llu %llu %llu", (unsigned long long)rd[0].first,
		       (unsigned long long)rd[1].first, (unsigned long long)rd[2].first);
		// header 0x42 at 290 (rate 3) -> MSN at 290 + 36 = 326 reads 0x202 = 0x77: nibble 7 at state 0 -> +10, state 3;
		// MSN waits 12 -> post-DRQ 12 - 21 = -9 -> LSN at 326 + 21 = 347 (9 clocks credited): nibble 7 at state 3 -> +19,
		// state 6; MSN at 347 + 12 - 9 = 350 reads 0x203 = 0x00: nibbles 0 add step[6][0] = 0, step[5][0] = 0 ... -> 29
		run_to(r, 400);
		EXPECT(d->m_sample == 29, "first nibbles decoded: 10 + 19 = 29 (%d)", d->m_sample);
		// stream value = m_sample at the start of the output sample (MAME's float x 256); output samples at steps 0 mod 4
		run_to(r, 404);
		int before = d->m_sample; u64 cnt = r.stream_count(); r.step();
		EXPECT(r.stream_out() == before && r.stream_count() == cnt + 1, "output sample at step 404 = m_sample before it");
		cnt = r.stream_count(); r.step();
		EXPECT(r.stream_count() == cnt, "no output sample at step 405");
	}
	{   // start is ignored while busy, in reset, and in slave mode; /MD is ignored in reset; the 16B same-write order
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		r.reset(0); r.start(0); r.start(1);
		EXPECT(d->m_state == 0, "start ignored in reset");
		r.md(0);
		EXPECT(d->m_state == 0 && d->m_md == 0, "/MD ignored in reset (line state kept)");
		r.md(1); r.reset(1);
		r.md(0); r.reset(0);                       // same write: /MD falls (START) then /RESET falls (device_reset)
		EXPECT(d->m_state == 0 && r.timer_steps() == -1 && d->m_mode == 1, "md + reset in one write: no sample, timer cancelled");
		r.md(1); r.reset(1); r.md(0);              // slave sample running
		r.start(0); r.start(1);
		EXPECT(d->m_mode == 0 && d->m_state == 2, "start ignored in slave mode");
	}
	{   // device_reset clears DRQ through the callback
		ref775x r; r.init(false, 0, rom.data());
		r.md(0); run_to(r, 71);
		EXPECT(r.drq_pin == 1, "DRQ up at 70");
		r.reset(0);
		EXPECT(r.drq_pin == 0 && r.dev->m_drq == 0, "reset drops DRQ via the callback");
	}
	{   // uPD7756: sample offsets are not shifted (msb << 8 | lsb), start delay adds to FIRST_REQ's wait
		for (auto &b : rom) b = 0;
		rom[0] = 1; rom[7] = 0x12; rom[8] = 0x34;  // sample 1: offset 0x1234, header at 0x1235
		ref775x r; r.init(true, 250, rom.data());
		auto *d = r.dev.get();
		r.port(1); r.start(0); r.start(1);
		run_to(r, 1);
		EXPECT(d->m_clocks_left == 70 + 250 - 4, "start delay 250: FIRST_REQ waits 320 (%d left after 4)", d->m_clocks_left);
		run_to(r, 2000);
		EXPECT(d->m_sample_offset_shift == 0 && (d->m_offset & 0x1ffff) >= 0x1235, "7756 offset unshifted: %05x", d->m_offset & 0x1ffff);
	}
	{   // header 0x00 before the first valid header is a silence (1024 clocks), not the end; 0xC1 repeats the next block twice
		ref775x r; r.init(false, 0, rom.data());
		auto *d = r.dev.get();
		r.md(0);
		run_to(r, 100); r.port(0xff);
		run_to(r, 280); r.port(0x00);              // first header 0x00, first_valid_header = 0
		run_to(r, 291);
		EXPECT(d->m_state == 1 && d->m_post_drq_state == 9 && d->m_post_drq_clocks == 1024 - 21, "0x00 first: silence, stays BLOCK_HEADER");
		run_to(r, 312 + 1003 - 10); r.port(0xc1);  // next header at 290 + 1024 = 1314
		run_to(r, 1315);
		EXPECT(d->m_repeat_count == 2 && d->m_first_valid_header == 1, "0xC1: repeat count 2 (%d)", d->m_repeat_count);
		run_to(r, 1340); r.port(0x00);             // next header at 1314 + 36 = 1350: repeat_count 2 -> 1, then 0x00 = end
		run_to(r, 1351);
		EXPECT(d->m_repeat_count == 1 && d->m_post_drq_state == 0, "0x00 after a valid header ends the sample (repeat count left at 1)");
	}

	printf("ref_selftest: %d / %d checks passed\n", checks - fails, checks);
	return fails ? 1 : 0;
}
