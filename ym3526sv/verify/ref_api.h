// ref_api.h -- the bench's only view of the reference: MAME's own ym3526_device / ym3812_device / y8950_device
// (src/devices/sound/ymopl.cpp on ymfm's ym3526 / ym3812 / y8950 and fm_engine_base<opl_registers / opl2_registers>),
// compiled unmodified from verify/mame/ behind verify/shim/. No MAME or ymfm header is included here, so the bench /
// Verilator code never sees the access macros.
//
// Time: the reference runs on the shim's exact clock, in HALF chip clocks (chip clock k at time 2k). The bench moves
// it forward with ym_ref_advance(), which fires MAME's timers (timer A / B) that are due, in time order.
#ifndef YM_REF_API_H
#define YM_REF_API_H
#include <cstdint>
#include <functional>

struct ym_ref_state
{
	// per operator (ymfm operator index 0..17; register offset = op + 2 * (op / 6))
	uint32_t phase[18];         // fm_operator::m_phase (10.10)
	uint16_t att[18];           // m_env_attenuation
	uint8_t  egst[18];          // m_env_state (1 ATTACK, 2 DECAY, 3 SUSTAIN, 4 RELEASE)
	uint8_t  key[18];           // m_key_state
	uint8_t  live[18];          // m_keyon_live (bit 0 normal, bit 1 rhythm, bit 2 CSM)
	uint8_t  ssginv[18];        // m_ssg_inverted
	// cache (filled by prepare(); used for coverage only)
	uint32_t c_phase_step[18], c_total_level[18], c_block_freq[18], c_multiple[18], c_eg_sustain[18];
	uint8_t  c_eg_rate[18][6];
	uint8_t  c_waveform[18];    // which ymfm waveform table (0..3)
	// per channel
	int16_t  fb0[9], fb1[9], fbin[9];  // fm_channel::m_feedback[0..1], m_feedback_in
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
	// opl_registers_base
	uint16_t am_counter;        // m_lfo_am_counter
	uint16_t pm_counter;        // m_lfo_pm_counter
	uint32_t noise;             // m_noise_lfsr
	uint8_t  lfo_am;            // m_lfo_am
	uint8_t  regs[0x100];       // m_regdata
	// chip
	uint8_t  address;           // m_address
	uint8_t  io_ddr;            // y8950 m_io_ddr (0 otherwise)
	// shim / device
	uint8_t  tmr_en[2];         // MAME emu_timer armed
	int64_t  tmr_exp[2];        // its expiry time (half chip clocks)
	int      irq_line;          // last value given to the IRQ callback (1 = asserted)
	uint64_t irq_calls;         // number of IRQ callback calls
	// y8950 ADPCM-B (adpcm_b_channel / adpcm_b_registers; zero otherwise)
	uint32_t ab_status, ab_buffer, ab_nibbles, ab_position, ab_curaddress;
	int32_t  ab_accumulator, ab_output, ab_prev_output, ab_adpcm_step;
	uint8_t  ab_regs[0x11];     // adpcm_b_registers::m_regdata
};

// bus side only (cheap, read every clk): status / IRQ / timers / timer registers / address / sample count
struct ym_ref_bus_state
{
	uint8_t  status, irq_state, irq_line, timer_running[2], tmr_en[2];
	int64_t  tmr_exp[2];
	uint8_t  r02, r03, r04, total_clocks, address;
};

struct ym_ref;

// TYPE 0 = ym3526_device, 1 = ym3812_device, 2 = y8950_device. Construct + device_start + device_reset at time 0.
ym_ref  *ym_ref_create(int type, uint32_t clock);
void     ym_ref_destroy(ym_ref *r);
// fire every armed timer due at or before t (half chip clocks), in time order; then the reference's time = t
void     ym_ref_advance(ym_ref *r, int64_t t);
void     ym_ref_reset(ym_ref *r);                          // device_reset()
void     ym_ref_write(ym_ref *r, int offset, uint8_t data); // device write(offset, data)
uint8_t  ym_ref_read(ym_ref *r, int offset);               // device read(offset)
// one sound_stream_update() of one sample: out = the integer put_int() received, max = its divisor, f = MAME's float
void     ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max, float *f);
void     ym_ref_get_state(ym_ref *r, ym_ref_state *s);
void     ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b);
uint32_t ym_ref_stream_rate(ym_ref *r);
uint32_t ym_ref_outputs(ym_ref *r);
// bench hooks for the Y8950's ports (index 0 = I/O, 1 = keyboard) and ADPCM-B memory
void     ym_ref_set_hooks(std::function<uint8_t(int)> io_rd, std::function<void(int, uint8_t)> io_wr,
                          std::function<uint8_t(uint32_t)> mem_rd, std::function<void(uint32_t, uint8_t)> mem_wr);

#endif
