// acia_ref.h — line-for-line C++ transcription of MAME acia6850_device (src/devices/machine/6850acia.cpp / .h,
// copyright-holders: smf, BSD-3-Clause). Independent of rtl/acia6850.sv. Source md5: 6850acia.cpp d0e0565e, 6850acia.h 4bf873a9.
// Omitted: logging, save_item, devcb plumbing (outputs are captured in m_txd / m_rts / m_irq_pin), scheduler.
// The scheduler.synchronize() of output_irq is the sync() method: the bench calls it at the end of every clk
// (MAME runs the callback at the same instant, after the event that scheduled it).
// Differences, all marked:
//   BENCH   m_cr (raw control byte) is kept for the state compare; m_rdr starts 0 (MAME leaves it uninitialised).
//   GUARD   `1 << m_rx_bits` only for m_rx_bits < 8 (bits above 7 never reach the uint8_t m_rdr).
//   DATASHEET status_r(): RDRF reads empty while the DCD pin is high (MC6850 data sheet, p3-500).
#pragma once
#include <cstdint>

struct acia_ref
{
    enum { SR_RDRF = 0x01, SR_TDRE = 0x02, SR_DCD = 0x04, SR_CTS = 0x08, SR_FE = 0x10, SR_OVRN = 0x20, SR_PE = 0x40, SR_IRQ = 0x80 };
    enum serial_state { STATE_START, STATE_DATA, STATE_STOP };
    enum parity_type { PARITY_NONE, PARITY_ODD, PARITY_EVEN };
    enum dcd_irq_state { DCD_IRQ_NONE = 0, DCD_IRQ_READ_DATA, DCD_IRQ_READ_STATUS };

    static inline constexpr int counter_divide_select[4] = { 1, 16, 64, 0 };
    static inline constexpr int word_select[8][3] = {
        { 7, PARITY_EVEN, 2 }, { 7, PARITY_ODD, 2 }, { 7, PARITY_EVEN, 1 }, { 7, PARITY_ODD, 1 },
        { 8, PARITY_NONE, 2 }, { 8, PARITY_NONE, 1 }, { 8, PARITY_EVEN, 1 }, { 8, PARITY_ODD, 1 } };
    static inline constexpr int transmitter_control[4][3] = { { 0, 0, 0 }, { 0, 0, 1 }, { 1, 0, 0 }, { 0, 1, 0 } };

    // handler outputs (what the txd / rts / irq handlers were last called with; irq is !m_irq as MAME's handler gets it)
    int m_txd_out, m_rts_out, m_irq_out;
    bool m_sync_pending;

    uint8_t m_status, m_tdr, m_rdr;
    bool m_first_master_reset;
    int m_dcd_irq_pending;
    bool m_overrun_pending;
    int m_divide, m_bits, m_stopbits, m_parity, m_brk;
    int m_rts, m_dcd, m_irq;
    int m_txc, m_txd, m_tx_state, m_tx_bits, m_tx_shift, m_tx_parity, m_tx_counter, m_tx_irq_enable;
    int m_rxc, m_rxd, m_rx_state, m_rx_bits, m_rx_shift, m_rx_parity, m_rx_counter, m_rx_irq_enable;
    uint8_t m_cr;   // BENCH

    acia_ref() { construct(); device_reset(); sync(); }
    void reset() { construct(); device_reset(); sync(); }

    void construct()
    {
        m_txd_out = 1; m_rts_out = 1; m_irq_out = 0; m_sync_pending = false;   // handler outputs: the pins' power-up levels
        m_status = SR_TDRE; m_tdr = 0; m_rdr = 0;
        m_first_master_reset = true; m_dcd_irq_pending = false; m_overrun_pending = false;
        m_divide = 0; m_bits = 0; m_stopbits = 0; m_parity = 0; m_brk = 0;
        m_rts = 0; m_dcd = 0; m_irq = 0;
        m_txc = 0; m_txd = 0; m_tx_state = 0; m_tx_bits = 0; m_tx_shift = 0; m_tx_parity = 0; m_tx_counter = 0; m_tx_irq_enable = false;
        m_rxc = 0; m_rxd = 1; m_rx_state = 0; m_rx_bits = 0; m_rx_shift = 0; m_rx_parity = 0; m_rx_counter = 0; m_rx_irq_enable = false;
        m_cr = 3;
    }

    // the scheduler: runs the synchronize callbacks queued by output_irq
    void sync()
    {
        if (m_sync_pending) { m_sync_pending = false; delayed_output_irq(); }
    }

    void device_reset()
    {
        output_txd(1);
        output_rts(1);
        output_irq(1);
    }

    uint8_t status_r(bool side_effects)
    {
        uint8_t status = m_status;

        if (m_divide == 0 || (status & SR_CTS))
        {
            status &= ~SR_TDRE;
        }
        if (m_dcd)                                  // DATASHEET
            status &= ~SR_RDRF;

        if (side_effects)
        {
            if (m_dcd_irq_pending == DCD_IRQ_READ_STATUS)
            {
                m_dcd_irq_pending = DCD_IRQ_READ_DATA;
            }
        }

        return status;
    }

    void control_w(uint8_t data)
    {
        m_cr = data;   // BENCH

        // CR0 & CR1
        int counter_divide_select_bits = (data >> 0) & 3;
        m_divide = counter_divide_select[counter_divide_select_bits];

        // CR2, CR3 & CR4
        int word_select_bits = (data >> 2) & 7;
        m_bits = word_select[word_select_bits][0];
        m_parity = word_select[word_select_bits][1];
        m_stopbits = word_select[word_select_bits][2];

        // CR5 & CR6
        int transmitter_control_bits = (data >> 5) & 3;
        int rts = transmitter_control[transmitter_control_bits][0];
        m_brk = transmitter_control[transmitter_control_bits][1];
        m_tx_irq_enable = transmitter_control[transmitter_control_bits][2];

        // CR7
        m_rx_irq_enable = (data >> 7) & 1;

        if (m_divide == 0)
        {
            if (m_first_master_reset)
            {
                rts = 1;
                m_first_master_reset = false;
            }

            m_dcd_irq_pending = DCD_IRQ_NONE;
            m_overrun_pending = false;

            m_rx_state = STATE_START;
            m_rx_counter = 0;

            m_tx_state = STATE_START;
            output_txd(1);

            m_status |= SR_TDRE;

            m_status &= SR_CTS | SR_TDRE;

            if (m_dcd)
            {
                m_status |= SR_DCD;
            }
        }

        output_rts(rts);

        update_irq();
    }

    int calculate_txirq()
    {
        return !(m_tx_irq_enable && m_divide && (m_status & SR_TDRE) && !(m_status & SR_CTS));
    }

    int calculate_rxirq()
    {
        return !(m_rx_irq_enable && m_divide && ((m_status & SR_RDRF) || m_dcd_irq_pending != DCD_IRQ_NONE));
    }

    void update_irq()
    {
        output_irq(calculate_txirq() && calculate_rxirq());
    }

    void data_w(uint8_t data)
    {
        if (m_divide == 0)
        {
            // ACIA data write while in reset
        }
        else
        {
            m_tdr = data;
            m_status &= ~SR_TDRE;
        }

        update_irq();
    }

    uint8_t data_r(bool side_effects)
    {
        if (side_effects)
        {
            if (m_overrun_pending)
            {
                m_status |= SR_OVRN;
                m_overrun_pending = false;
            }
            else
            {
                m_status &= ~SR_OVRN;
                m_status &= ~SR_RDRF;
            }

            if (m_dcd_irq_pending == DCD_IRQ_READ_DATA)
            {
                m_dcd_irq_pending = DCD_IRQ_NONE;
            }

            update_irq();
        }

        return m_rdr;
    }

    void write(unsigned offset, uint8_t data) { if (offset & 1) data_w(data); else control_w(data); }
    uint8_t read(unsigned offset, bool side_effects) { return (offset & 1) ? data_r(side_effects) : status_r(side_effects); }

    void write_cts(int state)
    {
        if (state)
        {
            m_status |= SR_CTS;
        }
        else
        {
            m_status &= ~SR_CTS;
        }
    }

    void write_dcd(int state)
    {
        m_dcd = state;
    }

    void write_rxc(int state)
    {
        if (m_rxc != state)
        {
            m_rxc = state;

            if (state && m_divide > 0)
            {
                if (m_dcd)
                {
                    if (!(m_status & SR_DCD))
                    {
                        m_status |= SR_DCD;
                        m_dcd_irq_pending = DCD_IRQ_READ_STATUS;
                    }

                    m_rx_state = STATE_START;
                    m_rx_counter = 0;
                }
                else
                {
                    if (m_dcd_irq_pending == DCD_IRQ_NONE)
                    {
                        m_status &= ~SR_DCD;
                    }

                    m_rx_counter++;

                    switch (m_rx_state)
                    {
                    case STATE_START:
                        if (m_rxd == 0)
                        {
                            if (m_rx_counter >= m_divide / 2)
                            {
                                m_rx_state = STATE_DATA;
                                m_rx_counter = 0;
                                m_rx_shift = 0;
                                m_rx_parity = 0;
                                m_rx_bits = 0;
                            }
                        }
                        else
                        {
                            m_rx_counter = 0;
                        }
                        break;

                    case STATE_DATA:
                        if (m_rx_counter == m_divide)
                        {
                            m_rx_counter = 0;

                            if (m_rxd)
                            {
                                if (m_rx_bits < 8) m_rx_shift |= 1 << m_rx_bits;   // GUARD
                            }

                            m_rx_bits++;

                            m_rx_parity ^= m_rxd;

                            if ((m_rx_bits == m_bits && m_parity == PARITY_NONE) ||
                                (m_rx_bits == (m_bits + 1) && m_parity != PARITY_NONE))
                            {
                                if (m_status & SR_RDRF)
                                {
                                    m_overrun_pending = true;
                                }
                                else
                                {
                                    if (m_parity == PARITY_ODD)
                                    {
                                        m_rx_parity = !m_rx_parity;
                                    }

                                    if (m_parity != PARITY_NONE && m_rx_parity)
                                    {
                                        m_status |= SR_PE;
                                    }
                                    else
                                    {
                                        m_status &= ~SR_PE;
                                    }

                                    m_rdr = m_rx_shift;

                                    if (m_bits == 7 && m_parity != PARITY_NONE)
                                    {
                                        m_rdr &= 0x7f;
                                    }

                                    m_status |= SR_RDRF;
                                }

                                m_rx_state = STATE_STOP;
                            }
                        }
                        break;

                    case STATE_STOP:
                        if (m_rx_counter == m_divide)
                        {
                            m_rx_counter = 0;

                            if (!m_rxd)
                            {
                                m_status |= SR_FE;
                            }
                            else
                            {
                                m_status &= ~SR_FE;
                            }

                            m_rx_state = STATE_START;
                        }
                        break;
                    }
                }

                update_irq();
            }
        }
    }

    void write_rxd(int state)
    {
        m_rxd = state;
    }

    void write_txc(int state)
    {
        if (m_txc != state)
        {
            m_txc = state;

            if (!state && m_divide > 0)
            {
                m_tx_counter++;

                switch (m_tx_state)
                {
                case STATE_START:
                    m_tx_counter = 0;

                    if (!(m_status & SR_TDRE) && !(m_status & SR_CTS))
                    {
                        m_tx_state = STATE_DATA;
                        m_tx_shift = m_tdr;
                        m_tx_bits = 0;
                        m_tx_parity = 0;
                        m_status |= SR_TDRE;

                        output_txd(0);
                    }
                    else
                    {
                        output_txd(!m_brk);
                    }
                    break;

                case STATE_DATA:
                    if (m_tx_counter == m_divide)
                    {
                        m_tx_counter = 0;

                        if (m_tx_bits < m_bits)
                        {
                            output_txd((m_tx_shift >> m_tx_bits) & 1);

                            m_tx_bits++;
                            m_tx_parity ^= m_txd;
                        }
                        else if (m_tx_bits == m_bits && m_parity != PARITY_NONE)
                        {
                            m_tx_bits++;

                            if (m_parity == PARITY_ODD)
                            {
                                m_tx_parity = !m_tx_parity;
                            }

                            output_txd(m_tx_parity);
                        }
                        else
                        {
                            m_tx_state = STATE_STOP;
                            m_tx_bits = 0;

                            output_txd(1);
                        }
                    }
                    break;

                case STATE_STOP:
                    if (m_tx_counter == m_divide)
                    {
                        m_tx_counter = 0;

                        m_tx_bits++;

                        if (m_tx_bits == m_stopbits)
                        {
                            m_tx_state = STATE_START;
                        }
                    }
                    break;
                }
            }

            update_irq();
        }
    }

    void output_txd(int txd)
    {
        if (m_txd != txd)
        {
            m_txd = txd;
            m_txd_out = m_txd;
        }
    }

    void output_rts(int rts)
    {
        if (m_rts != rts)
        {
            m_rts = rts;
            m_rts_out = m_rts;
        }
    }

    void output_irq(int irq)
    {
        if (m_irq != irq)
        {
            m_irq = irq;
            m_sync_pending = true;      // machine().scheduler().synchronize(delayed_output_irq)
        }
    }

    void delayed_output_irq()
    {
        if (m_irq)
        {
            m_status &= ~SR_IRQ;
        }
        else
        {
            m_status |= SR_IRQ;
        }

        m_irq_out = !m_irq;
    }
};
