// ref_api.h -- the bench's only view of the reference: MAME's own ym2151_device (src/devices/sound/ymopm.cpp on
// ymfm's ym2151 and fm_engine_base<opm_registers>), compiled unmodified from verify/mame/ behind verify/shim/. No MAME
// or ymfm header is included here, so the bench / Verilator code never sees the access macros.
// Adapted from ym3526sv/verify/ref_api.h (ours).
//
// Time: the reference runs on the shim's exact clock, in HALF chip clocks (chip clock k at time 2k). The bench moves
// it forward with ym_ref_advance(), which fires MAME's timers (timer A / B) that are due, in time order.
#ifndef YM_REF_API_H
#define YM_REF_API_H
#include <cstdint>

struct ym_ref_state
{
	// per operator (ymfm operator index 0..31 = register offset)
	uint32_t phase[32];         // fm_operator::m_phase (10.10, full 32 bits)
	uint16_t att[32];           // m_env_attenuation
	uint8_t  egst[32];          // m_env_state (1 ATTACK, 2 DECAY, 3 SUSTAIN, 4 RELEASE)
	uint8_t  key[32];           // m_key_state
	uint8_t  live[32];          // m_keyon_live (bit 0 normal, bit 2 CSM)
	// cache (filled by prepare(); coverage only)
	uint32_t c_phase_step[32], c_total_level[32], c_block_freq[32], c_multiple[32], c_eg_sustain[32];
	int32_t  c_detune[32];
	uint8_t  c_eg_rate[32][6];
	// per channel
	int16_t  fb0[8], fb1[8], fbin[8];  // fm_channel::m_feedback[0..1], m_feedback_in
	// engine
	uint32_t env_counter;       // fm_engine_base::m_env_counter
	uint32_t prepare_count;     // m_prepare_count
	uint32_t active;            // m_active_channels
	uint32_t modified;          // m_modified_channels
	uint8_t  total_clocks;      // m_total_clocks
	uint8_t  status;            // m_status
	uint8_t  irq_mask;          // m_irq_mask
	uint8_t  irq_state;         // m_irq_state
	uint8_t  timer_running[2];  // m_timer_running
	uint8_t  clock_prescale;    // m_clock_prescale
	// opm_registers
	uint32_t lfo_counter;       // m_lfo_counter
	uint32_t noise_lfsr;        // m_noise_lfsr
	uint8_t  noise_counter;     // m_noise_counter
	uint8_t  noise_state;       // m_noise_state
	uint8_t  noise_lfo;         // m_noise_lfo (never written by ymfm)
	uint8_t  lfo_am;            // m_lfo_am
	uint8_t  regs[0x100];       // m_regdata
	uint8_t  nwave[256];        // m_lfo_waveform[3][i] low byte (the noise LFO waveform, filled while running)
	uint16_t nwave_full[256];   // ... whole entry (low byte == high byte when written)
	// chip
	uint8_t  address;           // m_address
	// device / shim
	uint8_t  reset_state;       // ym2151_device::m_reset_state
	int64_t  busy_end;          // ym_generic_device::m_busy_end (half chip clocks)
	uint8_t  tmr_en[2];         // MAME emu_timer armed
	int64_t  tmr_exp[2];        // its expiry time (half chip clocks)
	int      irq_line;          // last value given to the IRQ callback (1 = asserted)
	uint64_t irq_calls;         // number of IRQ callback calls
};

// bus side only (cheap, read every clk)
struct ym_ref_bus_state
{
	uint8_t  status, irq_state, irq_line, timer_running[2], tmr_en[2];
	int64_t  tmr_exp[2];
	int64_t  busy_end;
	uint8_t  r10, r11, r12, r14, total_clocks, address, reset_state;
	uint8_t  port;              // last value given to the output port callback (data >> 6), 0 before any
	uint64_t port_calls;
};

struct ym_ref;

// ym2151_device; construct + device_start + device_reset at time 0
ym_ref  *ym_ref_create(uint32_t clock);
void     ym_ref_destroy(ym_ref *r);
// fire every armed timer due at or before t (half chip clocks), in time order; then the reference's time = t
void     ym_ref_advance(ym_ref *r, int64_t t);
void     ym_ref_reset(ym_ref *r);                          // device_reset()
void     ym_ref_ic(ym_ref *r, int state);                  // reset_w(state): /IC pin
void     ym_ref_write(ym_ref *r, int offset, uint8_t data); // device write(offset, data)
uint8_t  ym_ref_read(ym_ref *r, int offset);               // device read(offset)
// one sound_stream_update() of one sample: out[2] = the integers put_int() received (outputs 0 / 1), max = divisor,
// f[2] = MAME's floats
void     ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max, float *f);
void     ym_ref_get_state(ym_ref *r, ym_ref_state *s);
void     ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b);
uint32_t ym_ref_stream_rate(ym_ref *r);
uint32_t ym_ref_outputs(ym_ref *r);

#endif
