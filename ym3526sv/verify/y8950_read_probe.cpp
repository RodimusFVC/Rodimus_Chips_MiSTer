// y8950_read_probe.cpp -- evidence for the Y8950 STOP item (STATUS.md): MAME's y8950_device, ADPCM memory read through the
// data port (ROM mode, MEMDATA set, no execute). `make y8950probe`.
#include <cstdio>
#include <cstdint>
#include "ref_api.h"
int main()
{
	static uint8_t mem[1 << 21];
	for (int i = 0; i < (1 << 21); i++) mem[i] = uint8_t(i * 7 + 3);
	ym_ref_set_hooks(nullptr, nullptr, [](uint32_t a) { return mem[a]; }, [](uint32_t a, uint8_t d) { mem[a] = d; });
	ym_ref *r = ym_ref_create(2, 3579545);
	auto wr = [&](int a, int d) { ym_ref_write(r, 0, a); ym_ref_write(r, 1, d); };
	wr(0x08, 0x01);            // ROM (8-bit units, shift 5)
	wr(0x09, 0x02); wr(0x0a, 0x00);   // start unit 2 -> byte 0x40
	wr(0x0b, 0xff); wr(0x0c, 0xff);   // stop
	wr(0x07, 0x20);            // MEMDATA (external), no start, no record
	for (int a : { 0x0f, 0x09, 0x1a })
	{
		printf("reads at data-port address %02x:", a);
		ym_ref_write(r, 0, a);
		for (int k = 0; k < 6; k++) printf(" %02x", ym_ref_read(r, 1));
		printf("\n");
	}
	printf("memory from byte 0x40:");
	for (int k = 0; k < 6; k++) printf(" %02x", mem[0x40 + k]);
	printf("\n");
	return 0;
}
