// Copyright (C) 2026 Rodimus
// ref_api.h -- the bench's only view of the reference: MAME's own ym2608_device (src/devices/sound/ymopn.cpp on
// ymfm's ym2608 = fm_engine_base<opna_registers> + ssg_engine + ssg_resampler + adpcm_a_engine + adpcm_b_engine),
// compiled unmodified from verify/mame/ behind verify/shim/. No MAME or ymfm header is included here, so the bench /
// Verilator code never sees the access macros. Adapted from ym2203sv/verify/ref_api.h (ours).
//
// Time: the reference runs on the shim's exact clock, in HALF chip clocks (chip clock k at time 2k). The bench moves
// it forward with ym_ref_advance(), which fires MAME's timers (timer A / B) that are due, in time order.
#ifndef YM_REF_API_H
#define YM_REF_API_H
#include <cstdint>
#include <functional>

struct ym_ref_state
{
	// per operator, ymfm operator index 0..23 (register offset = (op % 12) + (op % 12) / 3 + 0x100 x (op / 12))
	uint32_t phase[24];         // fm_operator::m_phase (10.10, full 32 bits)
	uint16_t att[24];           // m_env_attenuation
	uint8_t  egst[24];          // m_env_state (1 ATTACK, 2 DECAY, 3 SUSTAIN, 4 RELEASE)
	uint8_t  inv[24];           // m_ssg_inverted
	uint8_t  key[24];           // m_key_state
	uint8_t  live[24];          // m_keyon_live (bit 0 normal, bit 2 CSM)
	// per channel 0..5
	int16_t  fb0[6], fb1[6], fbin[6];
	// engine
	uint32_t env_counter, prepare_count, active, modified, lfo_counter;
	uint8_t  lfo_am;
	uint8_t  total_clocks, status, irq_mask, irq_state, timer_running[2], clock_prescale;
	uint8_t  regs[0x200];       // opna_registers::m_regdata
	// chip
	uint16_t address;
	uint8_t  fm_spo, fidelity, irq_enable, flag_control;
	int32_t  last_fm[2];
	// SSG
	uint8_t  sregs[16];
	uint32_t tone_count[3], tone_state[3], env_count, env_state, noise_count, noise_state;
	// resampler
	uint32_t sampindex;
	int32_t  rs_last[3];
	// ADPCM-A
	uint8_t  aregs[0x30];
	uint32_t a_playing[6], a_curnibble[6], a_curbyte[6], a_curaddress[6];
	int32_t  a_accumulator[6], a_step_index[6];
	// ADPCM-B
	uint8_t  bregs[0x11];
	uint32_t b_status, b_buffer, b_nibbles, b_position, b_curaddress;
	int32_t  b_accumulator, b_output, b_prev_output, b_adpcm_step;
	// device / shim
	int64_t  busy_end;
	uint8_t  tmr_en[2];
	int64_t  tmr_exp[2];
	int      irq_line;
	uint64_t irq_calls;
};

struct ym_ref_bus_state
{
	uint8_t  status, irq_state, irq_line, irq_mask, timer_running[2], tmr_en[2], prescale;
	uint16_t address;
	int64_t  tmr_exp[2], busy_end;
	uint8_t  r24, r25, r26, r27, total_clocks, irq_enable, flag_control, b_status;
	uint32_t sampindex;         // resampler m_sampindex
	uint8_t  sreg7, sreg14, sreg15;
	uint8_t  port[2];           // last value given to port A / B write callbacks
	uint64_t port_calls[2];
};

struct ym_ref;

ym_ref  *ym_ref_create(uint32_t clock, const uint8_t *rhythm_rom);   // construct + device_start + device_reset at time 0
void     ym_ref_destroy(ym_ref *r);
void     ym_ref_advance(ym_ref *r, int64_t t);             // fire timers due at or before t, then time = t
void     ym_ref_reset(ym_ref *r);                          // device_reset()
void     ym_ref_write(ym_ref *r, int offset, uint8_t data);
uint8_t  ym_ref_read(ym_ref *r, int offset);               // MAME's read, side effects included
uint8_t  ym_ref_peek(ym_ref *r, int offset);               // the same value without side effects (ports 2 / 3 rebuilt)
void     ym_ref_set_port_in(int port, uint8_t v);          // value the port read callbacks return
void     ym_ref_set_mem(std::function<uint8_t(uint32_t)> rd, std::function<void(uint32_t, uint8_t)> wr);   // ADPCM-B space
// one sound_stream_update() of one sample: out[3] = MAME's outputs 0-2 (SSG, FM + ADPCM left, right), max = divisor
void     ym_ref_sample(ym_ref *r, int32_t *out, int32_t *max);
void     ym_ref_get_state(ym_ref *r, ym_ref_state *s);
void     ym_ref_get_bus(ym_ref *r, ym_ref_bus_state *b);
uint32_t ym_ref_stream_rate(ym_ref *r);
uint32_t ym_ref_outputs(ym_ref *r);

#endif
