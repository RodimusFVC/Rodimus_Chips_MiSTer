// ref_api.h -- the bench's only view of the reference: MAME's own ym2413_device (src/devices/sound/ymopl.cpp, on
// ymfm's opll_base / fm_engine_base<opll_registers>), compiled unmodified from verify/mame/ behind verify/shim/.
// No MAME or ymfm header is included here, so the bench / Verilator code never sees the access macros.
#ifndef YM_REF_API_H
#define YM_REF_API_H
#include <cstdint>

struct ym_ref_state
{
	// per operator (ymfm operator index 0..17 = channel * 2 + {modulator, carrier})
	uint32_t phase[18];         // fm_operator::m_phase (10.10)
	uint16_t att[18];           // m_env_attenuation
	uint8_t  egst[18];          // m_env_state (0 DEPRESS, 1 ATTACK, 2 DECAY, 3 SUSTAIN, 4 RELEASE)
	uint8_t  key[18];           // m_key_state
	uint8_t  live[18];          // m_keyon_live (bit 0 normal, bit 1 rhythm, bit 2 CSM)
	uint8_t  ssginv[18];        // m_ssg_inverted
	// cache (filled by prepare(); only meaningful right after a prepare -- used for coverage only)
	uint32_t c_phase_step[18], c_total_level[18], c_block_freq[18], c_multiple[18], c_eg_sustain[18];
	uint8_t  c_eg_rate[18][6];
	uint8_t  c_waveform[18];    // 0 / 1 (which ymfm waveform table)
	// per channel
	int16_t  fb0[9], fb1[9], fbin[9];  // fm_channel::m_feedback[0..1], m_feedback_in
	// engine
	uint32_t env_counter;       // fm_engine_base::m_env_counter
	uint32_t prepare_count;     // m_prepare_count
	uint32_t active;            // m_active_channels
	uint32_t modified;          // m_modified_channels
	uint8_t  total_clocks;      // m_total_clocks
	uint8_t  status;            // m_status
	uint8_t  clock_prescale;    // m_clock_prescale
	// opll_registers
	uint16_t am_counter;        // m_lfo_am_counter
	uint16_t pm_counter;        // m_lfo_pm_counter
	uint32_t noise;             // m_noise_lfsr
	uint8_t  lfo_am;            // m_lfo_am
	uint8_t  regs[0x40];        // m_regdata
	uint8_t  instdata[0x90];    // m_instdata
	// opll_base
	uint8_t  address;           // m_address
};

struct ym_ref;

// construct + device_start + device_reset, as MAME starts a machine; instruments = the 0x90-byte "internal" region
ym_ref  *ym_ref_create(uint32_t clock, const uint8_t *instruments);
void     ym_ref_destroy(ym_ref *r);
void     ym_ref_reset(ym_ref *r);                          // device_reset()
void     ym_ref_write(ym_ref *r, int offset, uint8_t data); // ym2413_device::write(offset, data)
// one sound_stream_update() of one sample: out = the integers put_int() received, max = their divisors, f = MAME's
// float samples (output 0 = melody, 1 = rhythm)
void     ym_ref_sample(ym_ref *r, int32_t out[2], int32_t max[2], float f[2]);
void     ym_ref_get_state(ym_ref *r, ym_ref_state *s);
uint32_t ym_ref_stream_rate(ym_ref *r);                    // the rate stream_alloc() got
uint32_t ym_ref_outputs(ym_ref *r);                        // stream output count
// ymfm's built-in YM2413 table (ymfm::ym2413::s_default_instruments), 0x90 bytes
const uint8_t *ym_ref_ymfm_default_instruments();

#endif
