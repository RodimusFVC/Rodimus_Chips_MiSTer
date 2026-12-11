// oki_ref.h — C++ reference for the okim6295 lockstep bench: MAME src/devices/sound/okim6295.cpp / .h (Mirko Buffoni,
// Aaron Giles, BSD-3-Clause) and src/devices/sound/okiadpcm.cpp / .h (Andrew Gardner, Aaron Giles, BSD-3-Clause).
// Source md5: okim6295.cpp 57500c24e73b3ba314611c8cd2b30836, okim6295.h 47b5ef691f0e81b096c43b0c91d0adb9,
//             okiadpcm.cpp 264cd9e099dcb40a906b11044289c2e1, okiadpcm.h f062cce3d19a34c35cac837328ad55d4.
//
// Line-for-line transcription of okim6295_device::write, read, device_reset, okim_voice::generate_adpcm and
// oki_adpcm_state::reset / clock / compute_tables, with MAME's member names. Replaced, mechanically:
//   - the stream: one generate_adpcm sample per tick; a tick = every (pin7 ? 132 : 165)-th chip clock (cen), counted
//     as the RTL does (counter 0..131 / 164, a tick when it has reached the end, so a pin7 change mid-count ends the
//     current period at the new length or at once);
//   - stream.add_int(0, i, signal * volume, 2048) summed over the voices -> the integer sum of signal x volume step,
//     volume step = s_volume_table x 32 (0x20, 0x16, ...: exact), i.e. MAME's float output x 65536;
//   - read_byte(a) -> rom[a & 0x3ffff] (the device_rom_interface's 18 address bits).
// Omitted: logerror, save state, set_pin7's stream rate change (the tick counter above is the rate).
//
// clock(): one fabric clock in the RTL's fixed order — reset (power-on), voice reset (device_reset), write, tick.
#pragma once
#include <cmath>
#include <cstdint>
#include <deque>
typedef uint8_t u8; typedef uint32_t offs_t;

struct oki_adpcm_state {
	int32_t m_signal = 0;
	int32_t m_step = 0;
	static const int8_t s_index_shift[8];
	static int s_diff_lookup[49 * 16];
	static bool s_tables_computed;

	void reset() { m_signal = 0; m_step = 0; }

	int16_t clock(u8 nibble)
	{
		// update the signal
		m_signal += s_diff_lookup[m_step * 16 + (nibble & 15)];

		// clamp to the maximum
		if (m_signal > 2047)
			m_signal = 2047;
		else if (m_signal < -2048)
			m_signal = -2048;

		// adjust the step size and clamp
		m_step += s_index_shift[nibble & 7];
		if (m_step > 48)
			m_step = 48;
		else if (m_step < 0)
			m_step = 0;

		// return the signal
		return m_signal;
	}

	static void compute_tables()
	{
		if (s_tables_computed)
			return;
		s_tables_computed = true;

		// nibble to bit map
		static const int8_t nbl2bit[16][4] =
		{
			{ 1, 0, 0, 0}, { 1, 0, 0, 1}, { 1, 0, 1, 0}, { 1, 0, 1, 1},
			{ 1, 1, 0, 0}, { 1, 1, 0, 1}, { 1, 1, 1, 0}, { 1, 1, 1, 1},
			{-1, 0, 0, 0}, {-1, 0, 0, 1}, {-1, 0, 1, 0}, {-1, 0, 1, 1},
			{-1, 1, 0, 0}, {-1, 1, 0, 1}, {-1, 1, 1, 0}, {-1, 1, 1, 1}
		};

		// loop over all possible steps
		for (int step = 0; step <= 48; step++)
		{
			// compute the step value
			int stepval = floor(16.0 * pow(11.0 / 10.0, (double)step));

			// loop over all nibbles and compute the difference
			for (int nib = 0; nib < 16; nib++)
			{
				s_diff_lookup[step*16 + nib] = nbl2bit[nib][0] *
					(stepval   * nbl2bit[nib][1] +
					 stepval/2 * nbl2bit[nib][2] +
					 stepval/4 * nbl2bit[nib][3] +
					 stepval/8);
			}
		}
	}
};
inline const int8_t oki_adpcm_state::s_index_shift[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
inline int oki_adpcm_state::s_diff_lookup[49 * 16];
inline bool oki_adpcm_state::s_tables_computed = false;

struct okim6295_ref {
	static const int OKIM6295_VOICES = 4;
	// s_volume_table x 0x20 (MAME: sample_t(n) / sample_t(0x20))
	static constexpr int s_volume_table[16] = { 0x20, 0x16, 0x10, 0x0b, 0x08, 0x06, 0x04, 0x03, 0x02,
	                                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	struct okim_voice {
		oki_adpcm_state m_adpcm;
		bool    m_playing = false;
		offs_t  m_base_offset = 0;
		offs_t  m_sample = 0;
		offs_t  m_count = 0;
		int     m_volume = 0;
	};
	okim_voice m_voice[OKIM6295_VOICES];
	int32_t m_command = -1;
	const u8 *rom;                                 // 256 KB
	// stream replacement
	int div = 0;
	std::deque<int32_t> out;                       // one entry per tick: sum of signal x volume step
	// bench observation (not MAME): coverage counters, filled by generate() / write()
	int last_start = -1;                           // last second byte: -1 none, 0 invalid phrase, 1 started
	uint64_t ticks = 0;
	uint64_t cov_diff[49 * 16] = {};               // decodes per (step, nibble)
	uint64_t cov_sig_hi = 0, cov_sig_lo = 0, cov_stp_hi = 0, cov_stp_lo = 0, cov_end = 0;

	explicit okim6295_ref(const u8 *r) : rom(r) { oki_adpcm_state::compute_tables(); }

	u8 read_byte(offs_t a) const { return rom[a & 0x3ffff]; }

	// device_start (m_command = -1, all voices stopped) + device_reset; the RTL's reset also restarts the tick counter
	void power_on()
	{
		m_command = -1;
		for (auto &elem : m_voice) elem.m_playing = false;
		div = 0;
	}

	// device_reset (the chip's vrst): every voice stops; m_command is not touched
	void device_reset()
	{
		for (auto &elem : m_voice)
			elem.m_playing = false;
	}

	u8 read() const
	{
		u8 result = 0xf0;    // naname expects bits 4-7 to be 1
		for (int voicenum = 0; voicenum < OKIM6295_VOICES; voicenum++)
			if (m_voice[voicenum].m_playing)
				result |= 1 << voicenum;
		return result;
	}

	void write(u8 command)
	{
		// if a command is pending, process the second half
		if (m_command != -1)
		{
			int voicemask = command >> 4;
			last_start = -1;

			// determine which voice(s) (voice is set by a 1 bit in the upper 4 bits of the second byte)
			for (int voicenum = 0; voicenum < OKIM6295_VOICES; voicenum++, voicemask >>= 1)
			{
				if (voicemask & 1)
				{
					okim_voice &voice = m_voice[voicenum];

					if (!voice.m_playing) // fixes Got-cha and Steel Force
					{
						// determine the start/stop positions
						offs_t base = m_command * 8;

						offs_t start = read_byte(base + 0) << 16;
						start |= read_byte(base + 1) << 8;
						start |= read_byte(base + 2) << 0;
						start &= 0x3ffff;

						offs_t stop = read_byte(base + 3) << 16;
						stop |= read_byte(base + 4) << 8;
						stop |= read_byte(base + 5) << 0;
						stop &= 0x3ffff;

						if (start < stop)
						{
							// set up the voice to play this sample
							voice.m_playing = true;
							voice.m_base_offset = start;
							voice.m_sample = 0;
							voice.m_count = 2 * (stop - start + 1);

							// also reset the ADPCM parameters
							voice.m_adpcm.reset();
							voice.m_volume = s_volume_table[command & 0x0f];
							last_start = 1;
						}
						// invalid samples go here
						else
							last_start = 0;
					}
				}
			}

			// reset the command
			m_command = -1;
		}

		// if this is the start of a command, remember the sample number for next time
		else if (command & 0x80)
			m_command = command & 0x7f;

		// otherwise, see if this is a silence command
		else
		{
			// determine which voice(s) (voice is set by a 1 bit in bits 3-6 of the command
			int voicemask = command >> 3;

			for (int voicenum = 0; voicenum < OKIM6295_VOICES; voicenum++, voicemask >>= 1)
				if (voicemask & 1)
					m_voice[voicenum].m_playing = false;
		}
	}

	// okim_voice::generate_adpcm for one sample, summed over the voices (sound_stream_update)
	int32_t generate()
	{
		int32_t sum = 0;
		for (auto &v : m_voice)
		{
			// skip if not active
			if (!v.m_playing)
				continue;

			// fetch the next sample byte
			int nibble = read_byte(v.m_base_offset + v.m_sample / 2) >> (((v.m_sample & 1) << 2) ^ 4);

			// bench observation: which table entry and which clamps this decode hits
			{
				int n = nibble & 15, s = v.m_adpcm.m_step, pre = v.m_adpcm.m_signal + oki_adpcm_state::s_diff_lookup[s * 16 + n];
				int ps = s + oki_adpcm_state::s_index_shift[n & 7];
				cov_diff[s * 16 + n]++;
				cov_sig_hi += pre > 2047; cov_sig_lo += pre < -2048; cov_stp_hi += ps > 48; cov_stp_lo += ps < 0;
			}

			// output to the buffer, scaling by the volume
			sum += v.m_adpcm.clock(nibble) * v.m_volume;

			// next!
			if (++v.m_sample >= v.m_count)
			{
				v.m_playing = false;
				cov_end++;                             // bench observation
			}
		}
		return sum;
	}

	// one fabric clock: reset, then the voice reset, the write, the tick
	bool clock(bool reset, bool cen, bool pin7, bool vrst, bool wr, u8 din)
	{
		if (reset) { power_on(); return false; }
		if (vrst) device_reset();
		if (wr) write(din);
		bool tick = false;
		if (cen) {
			int end = pin7 ? 131 : 164;
			if (div >= end) { tick = true; div = 0; } else div++;
		}
		if (tick) { out.push_back(generate()); ticks++; }
		return tick;
	}
};
inline constexpr int okim6295_ref::s_volume_table[16];      // out-of-class definition (pre-C++17 builds)
