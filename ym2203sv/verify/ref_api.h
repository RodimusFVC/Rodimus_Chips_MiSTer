// ref_api.h -- the bench's only view of the reference: MAME's own ym2203_device (src/devices/sound/ymopn.cpp on
// ymfm's ym2203 = fm_engine_base<opn_registers> + ssg_engine + ssg_resampler), compiled unmodified from verify/mame/
// behind verify/shim/. No MAME or ymfm header is included here, so the bench / Verilator code never sees the access
// macros. Adapted from ym2151sv/verify/ref_api.h (ours).
//
// Time: the reference runs on the shim's exact clock, in HALF chip clocks (chip clock k at time 2k). The bench moves
// it forward with ym_ref_advance(), which fires MAME's timers (timer A / B) that are due, in time order.
#ifndef YM_REF_API_H
#define YM_REF_API_H
#include <cstdint>

struct ym_ref_state
{
	// per operator, ymfm operator index 0..11 (register offset = op + op / 3)
	uint32_t phase[12];         // fm_operator::m_phase (10.10, full 32 bits)
	uint16_t att[12];           // m_env_attenuation
	uint8_t  egst[12];          // m_env_state (1 ATTACK, 2 DECAY, 3 SUSTAIN, 4 RELEASE)
	uint8_t  inv[12];           // m_ssg_inverted
	uint8_t  key[12];           // m_key_state
	uint8_t  live[12];          // m_keyon_live (bit 0 normal, bit 2 CSM)
	// per channel
	int16_t  fb0[3], fb1[3], fbin[3];
	// engine
	uint32_t env_counter, prepare_count, active, modified;
	uint8_t  total_clocks, status, irq_mask, irq_state, timer_running[2], clock_prescale;
	uint8_t  regs[0x100];       // opn_registers::m_regdata
	// chip
	uint8_t  address, fm_spo, fidelity;
	int32_t  last_fm;
	// SSG
	uint8_t  sregs[16];
	uint32_t tone_count[3], tone_state[3], env_count, env_state, noise_count, noise_state;
	// resampler
	uint32_t sampindex;
	int32_t  rs_last[3];
	// device / shim
	int64_t  busy_end;
	uint8_t  tmr_en[2];
	int64_t  tmr_exp[2];
	int      irq_line;
	uint64_t irq_calls;
};

struct ym_ref_bus_state
{
	uint8_t  status, irq_state, irq_line, timer_running[2], tmr_en[2], prescale, address;
	int64_t  tmr_exp[2], busy_end;
	uint8_t  r24, r25, r26, r27, total_clocks;
	uint8_t  port[2];           // last value given to port A / B write callbacks
	uint64_t port_calls[2];
};

struct ym_ref;

ym_ref  *ym_ref_create(uint32_t clock);                    // construct + device_start + device_reset at time 0
void     ym_ref_destroy(ym_ref *r);
void     ym_ref_advance(ym_ref *r, int64_t t);             // fire timers due at or before t, then time = t
void     ym_ref_reset(ym_ref *r);                          // device_reset()
void     ym_ref_write(ym_ref *r, int offset, uint8_t data);
uint8_t  ym_ref_read(ym_ref *r, int offset);
void     ym_ref_set_port_in(int port, uint8_t v);          // value the port read callbacks return
// one sound_stream_update() of one sample: out[4] = MAME's outputs 0-3 (SSG A, B, C, FM), max = divisor
void     ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max);
void     ym_ref_get_state(ym_ref *r, ym_ref_state *s);
void     ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b);
uint32_t ym_ref_stream_rate(ym_ref *r);
uint32_t ym_ref_outputs(ym_ref *r);

#endif
