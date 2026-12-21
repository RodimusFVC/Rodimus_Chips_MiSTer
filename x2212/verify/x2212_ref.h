// x2212_ref.h — line-for-line C++ transcription of MAME x2212_device (src/devices/machine/x2212.cpp / .h,
// copyright-holders: smf, Barry Rodewald, BSD-3-Clause). Independent of rtl/x2212.sv. Source md5: x2212.cpp bf855052, x2212.h e730bd61.
// Omitted: nvram file handling (nvram_read / nvram_write = the nv port), save_item, address-space unmap bits.
// BENCH additions: m_ops counts do_store / do_recall calls. Array power-up contents as MAME (sram 0xff in device_start,
// e2prom 0xff in nvram_default). reset() only clears the edge flags (RTL rst does the same; the arrays are RAM).
#pragma once
#include <cstdint>
#include <algorithm>

struct x2212_ref
{
    static constexpr int m_size_data = 0x100;
    uint8_t m_sram[0x100], m_e2prom[0x100];
    bool m_store = false, m_array_recall = false;
    unsigned m_ops = 0;   // BENCH

    x2212_ref() { std::fill_n(&m_sram[0], m_size_data, 0xff); std::fill_n(&m_e2prom[0], m_size_data, 0xff); }
    void reset() { m_store = false; m_array_recall = false; }

    void do_store() { m_ops++; std::copy_n(&m_sram[0], m_size_data, &m_e2prom[0]); }
    void do_recall() { m_ops++; std::copy_n(&m_e2prom[0], m_size_data, &m_sram[0]); }

    void write(unsigned offset, uint8_t data) { m_sram[offset] = data & 0x0f; }
    uint8_t read(unsigned offset) { return m_sram[offset] & 0x0f; }

    void store(int state)
    {
        if (state != 0 && !m_store)
            do_store();
        m_store = (state != 0);
    }

    void recall(int state)
    {
        if (state != 0 && !m_array_recall)
            do_recall();
        m_array_recall = (state != 0);
    }
};
