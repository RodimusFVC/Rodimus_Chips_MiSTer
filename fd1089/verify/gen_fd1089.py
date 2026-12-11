#!/usr/bin/env python3
"""FD1089 table generator / checker.  Source of truth for the tables = MAME src/mame/sega/fd1089.cpp
(license:BSD-3-Clause, copyright-holders: Nicola Salmoria, Andreas Naive, Charles MacDonald).

  python3 -B -I gen_fd1089.py --write      [MAME_FD1089_CPP]   rewrite the GENERATED blocks in rtl/fd1089.sv
  python3 -B -I gen_fd1089.py --check      [MAME_FD1089_CPP]   re-parse fd1089.cpp, compare with the blocks in rtl/fd1089.sv
  python3 -B -I gen_fd1089.py --check-ref  [MAME_FD1089_CPP]   verify/fd1089_ref.h carries MAME's tables and
                                                               function bodies verbatim (whitespace-normalised)
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RTL = os.path.join(HERE, "..", "rtl", "fd1089.sv")
REFH = os.path.join(HERE, "fd1089_ref.h")
DEFAULT_CPP = "/Work/Projects/verilator_local_files/Arcade-SegaSystem16_MiSTer/api/fd1089/mame/fd1089.cpp"


def block_of(src, start_pat):
    """text from the line matching start_pat through the matching closing brace / '};'"""
    m = re.search(start_pat, src)
    if not m:
        raise SystemExit("pattern not found: " + start_pat)
    i = src.index("{", m.start())
    depth, j = 0, i
    while True:
        c = src[j]
        depth += (c == "{") - (c == "}")
        j += 1
        if depth == 0:
            break
    end = src.index(";", j) + 1 if src[j:].lstrip().startswith(";") else j
    return src[m.start():end]


def parse_tables(cpp):
    src = open(cpp).read()
    base = [int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", block_of(src, r"s_basetable_fd1089\[0x100\]\s*=").split("=", 1)[1])]
    assert len(base) == 256, len(base)

    def params(name):
        b = block_of(src, name + r"\[16\]\s*=")
        rows = re.findall(r"\{\s*0x([0-9a-f]{2})((?:\s*,\s*\d){8})\s*\}", b)
        out = [(int(x, 16), [int(v) for v in s.replace(",", " ").split()]) for x, s in rows]
        assert len(out) == 16
        return out
    return base, params("s_addr_params"), params("s_data_params_a")


def gen_blocks(base, addr, data):
    out = {}
    L = []
    L.append("    function [7:0] base(input [7:0] i);")
    L.append("        case (i)")
    for i, v in enumerate(base):
        L.append("            8'h%02x: base = 8'h%02x;" % (i, v))
    L.append("        endcase")
    L.append("    endfunction")
    out["base"] = L

    def pfunc(fname, rows):
        L = ["    function [31:0] %s(input [3:0] i);" % fname, "        case (i)"]
        for i, (x, s) in enumerate(rows):
            L.append("            4'd%-2d: %s = { 8'h%02x, %s };" % (i, fname, x, ", ".join("3'd%d" % v for v in s)))
        L.append("        endcase")
        L.append("    endfunction")
        return L
    out["addr_param"] = pfunc("addr_param", addr)
    out["data_param"] = pfunc("data_param", data)
    return out


def blocks_in(rtl):
    got = {}
    for m in re.finditer(r"    // GENERATED-BEGIN (\w+)[^\n]*\n(.*?)    // GENERATED-END \1", rtl, re.S):
        got[m.group(1)] = m.group(2).rstrip("\n").split("\n") if m.group(2).strip() else []
    return got


def norm(s):
    return re.sub(r"\s+", " ", re.sub(r"//[^\n]*", "", s)).strip()


REF_ITEMS = [
    r"const uint8_t fd1089_base_device::s_basetable_fd1089\[0x100\]\s*=",
    r"const fd1089_base_device::decrypt_parameters fd1089_base_device::s_addr_params\[16\]\s*=",
    r"const fd1089_base_device::decrypt_parameters fd1089_base_device::s_data_params_a\[16\]\s*=",
    r"uint8_t fd1089_base_device::rearrange_key\(",
    r"uint8_t fd1089a_device::decode\(",
    r"uint8_t fd1089b_device::decode\(",
    r"uint16_t fd1089_base_device::decrypt_one\(",
    r"void fd1089_base_device::decrypt\(",
]

REF_PRE = """// fd1089_ref.h — MAME's FD1089A / FD1089B decryption, compiled standalone as the verification reference.
// license:BSD-3-Clause
// copyright-holders: Nicola Salmoria, Andreas Naive, Charles MacDonald  (MAME src/mame/sega/fd1089.cpp / fd1089.h)
//
// The tables and function bodies below are MAME's text, extracted mechanically from fd1089.cpp by
// `gen_fd1089.py --write-ref` (and re-checked by `--check-ref`).  Only the shell is ours: MAME's m68000_device base,
// memory regions and address maps are replaced by plain members, and BIT / bitswap / the integer types by the shims
// at the top.  Nothing in a function body was retyped or changed.
#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

typedef uint32_t offs_t;

// --- shims (MAME src/lib/util/bitmanip.h semantics) ---
template <typename T, typename U> constexpr T BIT(T x, U n) noexcept { return (x >> n) & T(1); }
template <unsigned N, typename T, typename... Bs> static T bitswap(T val, Bs... bits)
{
	const int b[] = { int(bits)... };
	static_assert(sizeof...(Bs) == N, "bitswap: N selectors");
	T r = 0;
	for (unsigned i = 0; i < N; i++)
		r = T((r << 1) | ((val >> b[i]) & 1));
	return r;
}

// --- the part of fd1089.h the bodies need (m68000_device base and regions removed) ---
class fd1089_base_device
{
public:
	virtual ~fd1089_base_device() {}
	void set_key(const uint8_t *key) { m_key = key; }
	uint8_t rearrange_key(uint8_t table, bool opcode);
	virtual uint8_t decode(uint8_t val, uint8_t key, bool opcode) = 0;
	uint16_t decrypt_one(offs_t addr, uint16_t val, const uint8_t *key, bool opcode);
	void decrypt(offs_t baseaddr, uint32_t size, const uint16_t *srcptr, uint16_t *opcodesptr, uint16_t *dataptr);

	const uint8_t *m_key = nullptr;

	struct decrypt_parameters
	{
		uint8_t xorval;
		uint8_t s7,s6,s5,s4,s3,s2,s1,s0;
	};

	static const uint8_t s_basetable_fd1089[0x100];
	static const decrypt_parameters s_addr_params[16];
	static const decrypt_parameters s_data_params_a[16];
};

class fd1089a_device : public fd1089_base_device
{
public:
	uint8_t decode(uint8_t val, uint8_t key, bool opcode) override;
};

class fd1089b_device : public fd1089_base_device
{
public:
	uint8_t decode(uint8_t val, uint8_t key, bool opcode) override;
};

// --- MAME's definitions, verbatim from fd1089.cpp ---
"""


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    mode = [a for a in sys.argv[1:] if a.startswith("--")]
    cpp = args[0] if args else DEFAULT_CPP
    if len(mode) != 1 or mode[0] not in ("--write", "--check", "--check-ref", "--write-ref"):
        raise SystemExit(__doc__)
    mode = mode[0]
    if mode == "--write-ref":
        mame = open(cpp).read()
        txt = REF_PRE + "\n\n".join(block_of(mame, p) for p in REF_ITEMS) + "\n"
        open(REFH, "w").write(txt)
        print("wrote", REFH)
        return 0
    base, addr, data = parse_tables(cpp)
    want = gen_blocks(base, addr, data)

    if mode == "--write":
        rtl = open(RTL).read()
        for name, lines in want.items():
            pat = re.compile(r"(    // GENERATED-BEGIN %s[^\n]*\n).*?(    // GENERATED-END %s)" % (name, name), re.S)
            assert pat.search(rtl), name
            rtl = pat.sub(lambda m: m.group(1) + "\n".join(lines) + "\n" + m.group(2), rtl)
        open(RTL, "w").write(rtl)
        print("wrote", ", ".join(want))
        return 0

    if mode == "--check":
        got = blocks_in(open(RTL).read())
        bad = [n for n in want if got.get(n) != want[n]]
        # independent re-parse of the generated text back into numbers (guards the generator's own formatting)
        rtl_txt = "\n".join(got.get("base", []))
        b2 = [int(v, 16) for _, v in re.findall(r"8'h([0-9a-f]{2}): base = 8'h([0-9a-f]{2});", rtl_txt)]
        if b2 != base:
            bad.append("base-roundtrip")
        for fn, rows in (("addr_param", addr), ("data_param", data)):
            t = "\n".join(got.get(fn, []))
            rx = re.compile(fn + r" = \{ 8'h([0-9a-f]{2}), " + ", ".join([r"3'd(\d)"] * 8) + r" \};")
            r2 = [(int(m[0], 16), [int(v) for v in m[1:]]) for m in rx.findall(t)]
            if r2 != rows:
                bad.append(fn + "-roundtrip")
            for x, s in rows:                       # each row is a permutation of 0..7
                assert sorted(s) == list(range(8)), (fn, s)
        print("base %d entries, addr_param 16, data_param 16: %s" % (len(base), "OK" if not bad else "MISMATCH " + ", ".join(bad)))
        return 1 if bad else 0

    # --check-ref
    mame = open(cpp).read()
    ref = open(REFH).read()
    bad = 0
    refn = norm(ref)
    for p in REF_ITEMS:
        b = norm(block_of(mame, p))
        ok = b in refn
        bad += not ok
        print("%-6s %s" % ("OK" if ok else "DIFF", p))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
