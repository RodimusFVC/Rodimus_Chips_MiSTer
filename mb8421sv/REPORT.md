# mb8421sv — report (2026-12-10)

Lockstep vs MAME's own `dual_port_mailbox_ram_base` (verify/ref_mb8421.h: the class template pasted verbatim by
gen_ref.py; shim for devcb / device_t only), two configurations at once: `<u16, 11, 16>` (M72's MB8421 + MB8431 pair)
vs RTL AW 11, `<u8, 10, 8>` (IDT7130) vs RTL AW 10. Random left / right reads and writes biased to the two mailbox
words, device resets; both flags compared every clock.

| Seeds | Clocks | Accesses | Result |
|---|---|---|---|
| 1, 2, 3 | 3 x 20 M | 39.98 M | 0 mismatches |

Mutants (`run_mutants.py`, 2 M clocks seed 1): 6 / 6 caught. Lint: Verilator 4.204 `-Wall` clean (chip, tb_top, fleet
wrapper against the master package). Open: Quartus / HW.
