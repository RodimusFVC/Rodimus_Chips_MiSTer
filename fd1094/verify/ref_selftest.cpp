// ref_selftest.cpp -- sanity checks of fd1094_ref.h against values derived by hand from the MAME source (so a broken
// extraction / shim shows up before the lockstep). g++ only.
#include <cstdio>
#include <initializer_list>
#include "fd1094_ref.h"

static int n = 0, bad = 0;
#define CHECK(cond) do { n++; if (!(cond)) { bad++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

// reference bitswap<> vs the definition "result bit i = source bit b_i, first argument = MSB"
static void t_bitswap() {
    CHECK((bitswap<16>((uint16_t)0x8000, 15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0)) == 0x8000);       // identity
    CHECK((bitswap<16>((uint16_t)0x0001, 0,14,13,12,11,10,9,8,7,6,5,4,3,2,1,15)) == 0x8000);       // bit0 -> bit15
    CHECK((bitswap<16>((uint16_t)0x1000, 12,15,14,13,11,10,9,8,7,6,5,4,3,2,1,0)) == 0x8000);       // final step of decrypt_one
    CHECK((bitswap<16>((uint16_t)0x8000, 12,15,14,13,11,10,9,8,7,6,5,4,3,2,1,0)) == 0x4000);
}

// state machine, from fd1094.h state() and fd1094.cpp change_state()
static void t_state() {
    uint8_t key[8192] = {0}; key[0] = 0x5a;
    fd1094_device d(key);
    CHECK(d.m_state == 0 && !d.m_irqmode && d.state() == 0);                       // reset: state 0
    d.cmp_callback(0, 0x00330000u | 0xffff); CHECK(d.m_state == 0x33 && !d.m_irqmode && d.state() == 0x33);  // 0x00xx
    d.cmp_callback(0, 0x02000000u | 0xffff); CHECK(d.m_irqmode && d.m_state == 0x33 && d.state() == 0x5a);    // 0x02xx -> key[0]
    d.cmp_callback(0, 0x00440000u | 0xffff); CHECK(d.m_irqmode && d.m_state == 0x44 && d.state() == 0x5a);    // 0x00xx keeps IRQ mode
    d.cmp_callback(0, 0x01770000u | 0xffff); CHECK(!d.m_irqmode && d.m_state == 0x77 && d.state() == 0x77);   // 0x01xx select + leave
    d.cmp_callback(0, 0x0200ffffu);          CHECK(d.m_irqmode);
    d.cmp_callback(0, 0x0300ffffu);          CHECK(!d.m_irqmode && d.m_state == 0x77);                         // 0x03xx leave
    d.cmp_callback(1, 0x0200ffffu);          CHECK(!d.m_irqmode);                                              // not D0: ignored
    d.cmp_callback(0, 0x0200fffeu);          CHECK(!d.m_irqmode);                                              // low word != FFFF: ignored
    d.cmp_callback(0, 0x0200ffffu | 0xa4000000u); CHECK(d.m_irqmode);                                          // bits above 0x3ff ignored
    device_t dv; int v = d.irq_callback(dv, 5);
    CHECK(v == (0x60 + 5 * 4) / 4);                                                                           // vector address
    d.rte_callback(1);                       CHECK(!d.m_irqmode);
    int vv = d.irq_callback(dv, 2);          CHECK(d.m_irqmode && vv == (0x60 + 2 * 4) / 4);
    d.device_reset();                        CHECK(d.m_state == 0 && !d.m_irqmode);
}

// decrypt_one by hand: a word below 0x2000 skips the four conditional blocks, so only the final bitswap
// (bit 12 -> 15, 15 -> 14, 14 -> 13, 13 -> 12), the three fix-ups and the masking act: independent of the key bytes.
static void t_decrypt() {
    uint8_t key[8192]; for (int i = 0; i < 8192; i++) key[i] = (uint8_t)(i * 37 + 11);
    fd1094_device d(key);
    for (int st : {0x00, 0x5a, 0xff}) for (int a : {0x10, 0x1234, 0x1000}) for (int vec : {0, 1}) {
        // 0x0000 -> bitswap 0x0000 -> fix-up 3 ((v & 0xb100) == 0): ^0x4000 -> 0x4000 (not masked)
        CHECK(d.decrypt_one(a, 0x0000, key, st, vec) == 0x4000);
        // 0x1000 -> 0x8000 -> fix-up 1 ^0x4000 = 0xc000 -> fix-up 2 ^0x0080 = 0xc080 (not masked)
        CHECK(d.decrypt_one(a, 0x1000, key, st, vec) == 0xc080);
        // 0x013a is in s_masked_opcodes -> FFFF, for key_F = 0 and 1
        CHECK(d.decrypt_one(a, 0x013a, key, st, vec) == 0xffff);
        // 0x0100 -> 0x0100: fix-up 3 does not apply ((v & 0xb100) = 0x0100), fix-up 1 / 2 no
        CHECK(d.decrypt_one(a, 0x0100, key, st, vec) == 0x0100);
    }
    // MAME's decrypt() wrapper: vector = byte address < 8
    CHECK(d.word_at_state(0, 0x0100, 0) == d.decrypt_one(0, 0x0100, key, 0, true));
    CHECK(d.word_at_state(8, 0x0100, 0) == d.decrypt_one(4, 0x0100, key, 0, false));
    // the masked table: 0x013a (list) is masked with both tables; 0x6000 and 0x4e80 only in the aggressive one
    CHECK((d.m_masked_opcodes_lookup[0][0x013a >> 4] >> ((0x013a >> 1) & 7)) & 1);
    CHECK((d.m_masked_opcodes_lookup[1][0x013a >> 4] >> ((0x013a >> 1) & 7)) & 1);
    CHECK(!((d.m_masked_opcodes_lookup[0][0x6000 >> 4] >> ((0x6000 >> 1) & 7)) & 1));
    CHECK((d.m_masked_opcodes_lookup[1][0x6000 >> 4] >> ((0x6000 >> 1) & 7)) & 1);
    CHECK((d.m_masked_opcodes_lookup[1][0x4e80 >> 4] >> ((0x4e80 >> 1) & 7)) & 1);
    CHECK((d.m_masked_opcodes_lookup[1][0x50c8 >> 4] >> ((0x50c8 >> 1) & 7)) & 1);
    CHECK(!((d.m_masked_opcodes_lookup[0][0x4e80 >> 4] >> ((0x4e80 >> 1) & 7)) & 1));
}

int main() {
    t_bitswap(); t_state(); t_decrypt();
    printf("ref_selftest: %d checks, %d failed\n", n, bad);
    return bad ? 1 : 0;
}
