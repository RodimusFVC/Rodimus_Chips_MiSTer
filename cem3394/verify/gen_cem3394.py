#!/usr/bin/env python3
"""gen_cem3394.py -- generator for the cem3394 chip: tables, constants, the micro-programs and their two renderings.

  python3 -B -I gen_cem3394.py          (writes ../rtl/cem3394_gen.sv and ./cem_prog.h)

One source of truth for what the datapath computes: the DSL programs below (audio sample program, eight control
programs).  The programs are rendered twice:
  * ../rtl/cem3394_gen.sv : microcode ROM, constant ROM, table ROM, table-index decode, shift mux (RTL)
  * ./cem_prog.h          : straight-line C++ (one statement per micro-op) + the same tables (fixed-point model)
Algorithm correctness is judged against the double-precision MAME transcription (cem_ref.h) by SNR; the RTL is
judged against the straight-line C++ bit for bit (lockstep).  Defaults: Sente 6VB board (comps in sente6vb.cpp).
"""
import math, os, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
RTL_OUT = os.path.join(HERE, "..", "rtl", "cem3394_gen.sv")
CPP_OUT = os.path.join(HERE, "cem_prog.h")

# ---------------------------------------------------------------------------------------------------- parameters
CLK_HZ = 40_000_000
FS_DIV = int(os.environ.get("CEM_FS_DIV", "1000"))
FS = CLK_HZ / FS_DIV
R_VCO, C_VCO, C_VCF, C_AC = 301e3, 2e-9, 33e-9, 10e-6            # sente6vb.cpp comps
R_AC = 11e3                                                     # cem3394.cpp internal AC coupling resistor
F0V = 1.3 / (5.0 * R_VCO * C_VCO)                               # m_vco_zero_freq
FZV = 4.3e-5 / C_VCF                                            # m_filter_zero_freq
K_AC = 1.0 - math.exp(-1.0 / (R_AC * C_AC) / FS)                # flt_rc recalc()
W = 36
ONE = 1 << 30                                                   # S format: Q5.30
NCO_BITS = 39                                                   # calibration NCO accumulator width
PULSE_V = 0.25
SAW_V = PULSE_V * float(np.float32(1.27))
TRI_V = SAW_V * float(np.float32(1.27))
EXT_V = PULSE_V
FMAX_HZ = min(0.75 * FS / 2.0, 16000.0)                          # va_lpf4 bounded prewarp w_max / 2pi
FMAXQ = FMAX_HZ / FS                                            # fc/Fs at the prewarp bound
GM = math.tan(math.pi * FMAXQ)                                  # g at the bound


def s_(v, frac):                       # real -> fixed int
    return int(round(v * (1 << frac)))


def powf(b, e):
    return float(np.power(np.float32(b), np.float32(e)))


def compute_db(v):
    if v >= 4.0:
        return 0.0
    if v <= 0.0:
        return 90.0
    if v >= 2.5:
        return (4.0 - v) * (1.0 / 1.5) * 20.0
    t = 20.0 * 2.0 ** (2.5 - v)
    return 90.0 if t > 90.0 else t


def compute_db_volume(v):
    return powf(0.891251, compute_db(v))


def pfun(x):                           # poly_blamp(x*step)/(step/15), 0 <= x < 1 (both branches)
    return -(2.0 - x) ** 5 + 4.0 * (1.0 - x) ** 5


# first dac code whose final gain exceeds 0.1 (m_volume > 0.1)
def dac_volt(code):
    return code * (8.0 / 4096.0) - 4.0


QF_THRESH = next(c for c in range(4096) if compute_db_volume(dac_volt(c)) > 0.1)

# ---------------------------------------------------------------------------------------------------- tables
# (name, N, tsh, mode(0 clamp,1 mask), tb, lerp, fn(i)->real)
def _g1(i):                            # H(f) = G(f)/f, f = fc/Fs = i/1024 (smooth, so the lerp is accurate at small f)
    f = i / 1024.0
    if i == 0:
        return math.pi
    g = math.tan(math.pi * f); return g / (1 + g) / f
def _g2(i):
    y = GM * (FMAXQ + i / 32.0) / FMAXQ; return y / (1 + y)
FQ_FRAC = 30                           # fc/Fs format: Q5.30 (clamped to 14.5 so fc = ff(1 + modg*tri) < 32)
FFQ_MAX = s_(14.5, FQ_FRAC)

TABLES = [
    # name      N     tsh mode tb lerp  fn
    ("P",       128,  23, 0, 0, True,  lambda i: pfun(i / 128.0)),
    ("T",       1024, 24, 0, 8, True,  lambda i: math.tanh(-8.0 + i / 64.0)),
    ("R",       512,  24, 0, 0, True,  lambda i: 1.0 / (1.0 + i / 64.0)),
    ("G1",      512,  20, 0, 0, True,  _g1),
    ("G2",      1024, 25, 0, 0, True,  _g2),
    ("VOL",     512,  23, 0, 0, True,  lambda i: compute_db_volume(i / 128.0)),
]
LERP_FRAC = 30                         # value scale of the lerp tables (S)
# exponent tables: 2^(m/384) = 2^(h/6) * 2^(l/384), m = 64 h + l
M_OFF0 = 384 * 7 + 2048                # m  = 4736 - code
N_OFF3 = 192 * 11 + 2048               # n  = 4160 - code
KS = F0V / FS * 2 ** 32                # step at code 2048 (Q0.32)
def _clipw(v):
    return min(int(round(v)), (1 << 35) - 1)
EXPT = [
    ("ELO384",   64, 0, 1, lambda i: 2 ** 32 * 2 ** (i / 384.0)),
    ("ELO384N",  64, 0, 1, lambda i: 2 ** 32 * 2 ** (-i / 384.0)),
    ("ELO192",   64, 0, 1, lambda i: 2 ** 32 * 2 ** (i / 192.0)),
    ("EHI_STEP", 75, 6, 0, lambda h: KS * 2 ** (h / 6.0 - 7)),
    ("EHI_INV",  75, 6, 0, lambda h: (2.0 ** 54 / KS) * 2 ** (7 - h / 6.0)),
    ("EHI_CALV", 75, 6, 0, lambda h: (F0V * 2 ** NCO_BITS / CLK_HZ) * 2 ** (h / 6.0 - 7)),
    ("EHI_FF",   66, 6, 0, lambda h: min((FZV / FS * 2 ** FQ_FRAC) * 2 ** (h / 3.0 - 11), FFQ_MAX)),   # clip: keeps hi*lo < 2^35
    ("EHI_CALF", 66, 6, 0, lambda h: (FZV * 2 ** NCO_BITS / CLK_HZ) * 2 ** (h / 3.0 - 11)),
]

TAB = {}                   # name -> dict(id,N,tsh,mode,tb,off_b,off_d,lerp)
ROM = []
for tid, (nm, N, tsh, mode, tb, lerp, fn) in enumerate(TABLES):
    base = [s_(fn(i), LERP_FRAC) for i in range(N)]
    dl = [s_(fn(i + 1), LERP_FRAC) - s_(fn(i), LERP_FRAC) for i in range(N)]
    TAB[nm] = dict(id=tid, N=N, tsh=tsh, mode=mode, tb=tb, lerp=True, off_b=len(ROM), off_d=len(ROM) + N)
    ROM += base + dl
for k, (nm, N, tsh, mode, fn) in enumerate(EXPT):
    TAB[nm] = dict(id=len(TABLES) + k, N=N, tsh=tsh, mode=mode, tb=0, lerp=False, off_b=len(ROM), off_d=len(ROM))
    ROM += [_clipw(fn(i)) for i in range(N)]
for v in ROM:
    assert -(1 << 35) <= v < (1 << 35)
ROM_AW = max(1, (len(ROM) - 1).bit_length())

# ---------------------------------------------------------------------------------------------------- constants
CONST_DEF = [
    ("ZERO", 0), ("ONE", ONE), ("TWO", 2 * ONE), ("HALF", 1 << 31), ("K2048", 2048), ("CK0", M_OFF0), ("CK3", N_OFF3),
    ("K2_21", 1 << 21), ("C355", s_(3.55, 30)), ("K0125", s_(0.1125, 30)),
    ("KTRI", s_(TRI_V, 30)), ("KSAW", s_(SAW_V, 30)), ("KPUL", s_(PULSE_V, 30)), ("KEXT", s_(EXT_V, 30)),
    ("K15", s_(1 / 60.0, 30)), ("KR", s_(1 / 320.0, 30)), ("K02", s_(0.2, 30)),
    ("KM", s_(0.99 / (3.49 * 512), 30)), ("KMOFF", -s_(0.99 * 0.01 / 3.49, 30)), ("C6", 6), ("C1792", 1792),
    ("MODMAX", s_(0.99, 30)), ("CM257", -257), ("C973", 973), ("C179", 179), ("C960", 960), ("CQT", QF_THRESH - 1),
    ("P2_32", 1 << 32), ("FMAXQ", s_(FMAXQ, FQ_FRAC)), ("FFQMAX", FFQ_MAX), ("KAC", s_(K_AC, 30)),
]
CONST = {n: i for i, (n, v) in enumerate(CONST_DEF)}
CONSTV = [v for n, v in CONST_DEF]

# ---------------------------------------------------------------------------------------------------- registers
PERSIST = ["P", "RC", "PC", "TC", "S0", "S1", "S2", "S3", "HM",            # state
           "CODE", "EXT", "NSE", "OUT",                                       # io
           "STEP", "INVS", "S15", "NS15", "PW", "HPW", "NHPW", "PHI", "PLO", "TG", "SG", "PG", "EG", "TRIEN", "SAWEN",
           "MIXI", "MIXE", "FFQ", "FFMQ", "MODG", "RES", "NRES", "GCS", "VOL", "QF", "R3", "CALV", "CALF", "CALW"]
REG = {n: i for i, n in enumerate(PERSIST)}
TEMP_BASE = 48
N_REG_MAX = 128

OPS = dict(NOP=0, MUL=1, MAC=2, ADD=3, SUB=4, AND=5, OR=6, SEL=7, CLT=8, ABS=9, MIN=10, MAX=11, TABB=12, TABD=13)
SHL1, SHR1 = 1, 2


class Prog:
    def __init__(self, name):
        self.name = name
        self.ins = []
        self.n = 0

    def tmp(self):
        self.n += 1
        return "_t%d" % self.n

    def emit(self, op, a=None, b=None, c=None, dst=None, **f):
        d = dst or self.tmp()
        self.ins.append(dict(op=op, a=a, b=b, c=c, d=d, sh=f.get("sh", 0), asel=f.get("asel", 0), w32=f.get("w32", 0),
                             tab=f.get("tab"), bm=f.get("bm", 0), cm=f.get("cm", "")))
        return d

    # operations
    def mul(self, a, b, sh, dst=None): return self.emit("MUL", a, b, dst=dst, sh=sh)
    def mac(self, a, b, c, sh, bm=0, dst=None): return self.emit("MAC", a, b, c, dst=dst, sh=sh, bm=bm)
    def add(self, a, b, asel=0, w32=0, dst=None): return self.emit("ADD", a, b, dst=dst, asel=asel, w32=w32)
    def sub(self, a, b, asel=0, w32=0, dst=None): return self.emit("SUB", a, b, dst=dst, asel=asel, w32=w32)
    def and_(self, a, b, dst=None): return self.emit("AND", a, b, dst=dst)
    def or_(self, a, b, dst=None): return self.emit("OR", a, b, dst=dst)
    def sel(self, a, b, c, dst=None): return self.emit("SEL", a, b, c, dst=dst)
    def clt(self, a, b, dst=None): return self.emit("CLT", a, b, dst=dst)
    def abs_(self, a, dst=None): return self.emit("ABS", a, dst=dst)
    def min_(self, a, b, dst=None): return self.emit("MIN", a, b, dst=dst)
    def max_(self, a, b, dst=None): return self.emit("MAX", a, b, dst=dst)
    def tabb(self, tab, a, dst=None): return self.emit("TABB", a, tab=tab, dst=dst)
    def tabd(self, tab, a, dst=None): return self.emit("TABD", a, tab=tab, dst=dst)

    def lerp(self, tab, x, dst=None):
        t = TAB[tab]
        b = self.tabb(tab, x)
        d = self.tabd(tab, x)
        return self.mac(d, x, b, t["tsh"], bm=t["tsh"], dst=dst)

    def mark(self, text):
        if self.ins:
            self.ins[-1]["cm"] = (self.ins[-1]["cm"] + " " + text).strip()


def audio():
    p = Prog("audio")
    # ---- phase, ramp (va_vco: ramp_wave + polyBLEP at the reset)
    pn = p.add("P", "STEP", w32=1); p.mark("phase after this sample")
    cr = p.clt(pn, "STEP"); p.mark("reset (wrap) happens in this sample")
    rw = p.sub("P", "ONE", asel=SHR1); p.mark("ramp_wave = 2p-1")
    u = p.mul(pn, "INVS", 24); p.mark("u = distance past the reset / step")
    u2 = p.mul(u, u, 30)
    w = p.sub("ONE", u)
    w2 = p.mul(w, w, 30)
    cu = p.and_(u2, cr)
    t1 = p.add(rw, "RC")
    ramp = p.sub(t1, cu); p.mark("ramp = naive + carried corr + current corr")
    p.and_(w2, cr, dst="RC"); p.mark("next-sample corr")
    # ---- pulse (triangle derived, dc compensated)
    q1n = p.add(pn, "HPW", w32=1)
    c1 = p.clt(q1n, "STEP")
    ph1 = p.add("P", "HPW", w32=1)
    lt = p.clt(ph1, "PW")
    pw0 = p.sel("PHI", "PLO", lt); p.mark("naive pulse (dc compensated)")
    q2n = p.add(pn, "NHPW", w32=1)
    c2 = p.clt(q2n, "STEP")
    ua = p.mul(q1n, "INVS", 24); ua2 = p.mul(ua, ua, 30); wa = p.sub("ONE", ua); wa2 = p.mul(wa, wa, 30)
    ub = p.mul(q2n, "INVS", 24); ub2 = p.mul(ub, ub, 30); wb = p.sub("ONE", ub); wb2 = p.mul(wb, wb, 30)
    cura = p.and_(ua2, c1); curb = p.and_(ub2, c2)
    nxa = p.and_(wa2, c1); nxb = p.and_(wb2, c2)
    cur = p.sub(cura, curb)
    nxt = p.sub(nxb, nxa)
    t2 = p.add(pw0, "PC")
    pulse = p.add(t2, cur)
    p.add(nxt, "ZERO", dst="PC")
    # ---- triangle (polyBLAMP)
    q3n = p.add(pn, "HALF", w32=1)
    c3 = p.clt(q3n, "STEP")
    ar = p.abs_(rw)
    ntw = p.sub(ar, "ONE", asel=SHL1); p.mark("-(tri_wave) = 2|2p-1| - 1")
    xa = p.and_(pn, cr); xb = p.and_(q3n, c3); xs = p.or_(xa, xb)
    valid = p.or_(cr, c3)
    sc = p.sel("NS15", "S15", cr); p.mark("corner * step/15 (reset = bottom corner)")
    ut = p.mul(xs, "INVS", 24)
    ut = p.min_(ut, "ONE", dst=ut)
    a_ = p.sub("ONE", ut)
    pc_ = p.lerp("P", a_); pn_ = p.lerp("P", ut)
    cc = p.mul(pc_, sc, 30); cn = p.mul(pn_, sc, 30)
    cc2 = p.and_(cc, valid); cn2 = p.and_(cn, valid)
    t3 = p.add("TC", cc2)
    tri = p.sub(t3, ntw)
    p.add(cn2, "ZERO", dst="TC")
    p.add(pn, "ZERO", dst="P"); p.mark("phase <- phase + step")
    # ---- mixer (route gains) + noise + bass gain compensation
    m1 = p.mul(tri, "TG", 30)
    m2 = p.mac(ramp, "SG", m1, 30)
    m3 = p.mac(pulse, "PG", m2, 30)
    m4 = p.mac("EXT", "EG", m3, 30)
    x0 = p.add(m4, "NSE")
    x = p.mul(x0, "GCS", 30)
    # ---- filter frequency: fc = ff + ff*modg*tri ; G = g/(1+g)
    fc = p.mac("FFMQ", tri, "FFQ", 30); p.mark("fc/Fs, Q5.30")
    sel2 = p.clt("FMAXQ", fc); p.mark("above the prewarp bound")
    h1 = p.lerp("G1", fc)
    g1 = p.mul(h1, fc, 30); p.mark("G = H(f) * f")
    d2 = p.sub(fc, "FMAXQ")
    g2 = p.lerp("G2", d2)
    G = p.sel(g2, g1, sel2)
    Gs = p.mul(G, G, 30); G3 = p.mul(Gs, G, 30); G4 = p.mul(G3, G, 30)
    omG = p.sub("ONE", G); p.mark("1/(1+g)")
    b0 = p.mul(G3, omG, 30); b1 = p.mul(Gs, omG, 30); b2 = p.mul(G, omG, 30)
    rg = p.mul("RES", G4, 30)
    r0 = p.lerp("R", rg)
    den = p.add("ONE", rg)
    mm = p.mul(den, r0, 30)
    ee = p.sub("TWO", mm)
    a0 = p.mul(r0, ee, 30); p.mark("alpha0 = 1/(1+res*G4): table seed + one Newton step")
    # ---- 4-pole ladder
    s1 = p.mul(b0, "S0", 30); s2 = p.mac(b1, "S1", s1, 30); s3 = p.mac(b2, "S2", s2, 30); sg = p.mac(omG, "S3", s3, 30)
    v = p.mac("NRES", sg, x, 30); p.mark("x - res*sigma")
    uu = p.mul(v, a0, 30)
    th = p.lerp("T", uu); p.mark("tanh")
    u_in = th
    for k in range(4):
        s = "S%d" % k
        d = p.sub(u_in, s)
        vn = p.mul(d, G, 30)
        un = p.add(s, vn)
        p.add(vn, s, asel=SHL1, dst=s)
        u_in = un
    # ---- ac coupling (flt_rc highpass) and vca
    o = p.sub(u_in, "HM")
    tt = p.mul(o, "KAC", 30)
    p.add("HM", tt, dst="HM")
    p.mul(o, "VOL", 30, dst="OUT")
    return p


def gains(p):
    t1 = p.mul("MIXI", "KTRI", 30); p.and_(t1, "TRIEN", dst="TG")
    t2 = p.mul("MIXI", "KSAW", 30); p.and_(t2, "SAWEN", dst="SG")
    p.mul("MIXI", "KPUL", 30, dst="PG")
    p.mul("MIXE", "KEXT", 30, dst="EG")


def calw(p):
    c = p.sel("CALF", "CALV", "R3"); p.and_(c, "QF", dst="CALW")


def ctrl(reg):
    p = Prog("ctrl%d" % reg)
    if reg == 0:                       # vco frequency
        m = p.sub("CK0", "CODE")
        hs = p.tabb("EHI_STEP", m); lo = p.tabb("ELO384", m)
        p.mul(hs, lo, 32, dst="STEP")
        hi_ = p.tabb("EHI_INV", m); ln = p.tabb("ELO384N", m)
        p.mul(hi_, ln, 32, dst="INVS")
        p.mul("STEP", "K15", 30, dst="S15")
        p.sub("ZERO", "S15", dst="NS15")
        hc = p.tabb("EHI_CALV", m)
        p.mul(hc, lo, 32, dst="CALV")
        calw(p)
    elif reg == 1:                     # final gain
        x = p.sub("CODE", "K2048")
        v = p.mul(x, "K2_21", 0)
        p.lerp("VOL", v, dst="VOL")
        p.clt("CQT", "CODE", dst="QF")
        calw(p)
    elif reg == 2:                     # filter resonance
        x = p.sub("CODE", "K2048")
        r0 = p.mul(x, "KR", 0)
        p.max_(r0, "ZERO", dst="RES")
        p.sub("ZERO", "RES", dst="NRES")
        p.mac("RES", "K02", "ONE", 30, dst="GCS")
        p.clt("C960", x, dst="R3")
        calw(p)
    elif reg == 3:                     # filter frequency
        n = p.sub("CK3", "CODE")
        hf = p.tabb("EHI_FF", n); lf = p.tabb("ELO192", n)
        ff0 = p.mul(hf, lf, 32)
        p.min_(ff0, "FFQMAX", dst="FFQ")
        p.mul("FFQ", "MODG", 30, dst="FFMQ")
        hcf = p.tabb("EHI_CALF", n)
        p.mul(hcf, lf, 32, dst="CALF")
        calw(p)
    elif reg == 4:                     # mixer balance
        x = p.sub("CODE", "K2048")
        cv = p.mul(x, "K2_21", 0)
        cp = p.max_(cv, "ZERO"); cn = p.min_(cv, "ZERO")
        t = p.mac(cn, "K0125", cp, 30)
        vi = p.sub("C355", t)
        t2 = p.mac(cp, "K0125", cn, 30)
        ve = p.add("C355", t2)
        p.lerp("VOL", vi, dst="MIXI")
        p.lerp("VOL", ve, dst="MIXE")
        gains(p)
    elif reg == 5:                     # modulation amount
        x = p.sub("CODE", "K2048")
        lin = p.mac(x, "KM", "KMOFF", 0)
        mlo = p.clt(x, "C6"); mhi = p.clt("C1792", x)
        t = p.sel("ZERO", lin, mlo)
        p.sel("MODMAX", t, mhi, dst="MODG")
        p.mul("FFQ", "MODG", 30, dst="FFMQ")
    elif reg == 6:                     # pulse width
        x = p.sub("CODE", "K2048")
        # pw = x/1024 in Q0.32: x * 2^22
        raw = p.mul(x, "K2_22", 0)
        mn = p.min_(raw, "P2_32")
        p.max_(mn, "ZERO", dst="PW")
        p.add("PW", "ZERO", asel=SHR1, dst="HPW")
        p.sub("ZERO", "HPW", w32=1, dst="NHPW")
        p.sub("ZERO", "HPW", dst="PLO")
        p.sub("TWO", "HPW", dst="PHI")
    elif reg == 7:                     # wave select
        x = p.sub("CODE", "K2048")
        a = p.clt("CM257", x); b = p.clt(x, "C973")
        p.and_(a, b, dst="TRIEN")
        p.clt("C179", x, dst="SAWEN")
        gains(p)
    return p


CONST_DEF_EXTRA = [("K2_22", 1 << 22)]
for n, v in CONST_DEF_EXTRA:
    CONST[n] = len(CONSTV); CONSTV.append(v)


# ---------------------------------------------------------------------------------------------------- allocation
def allocate(p):
    """virtual temps (_tN) -> physical regs; returns list of instrs with 'pa','pb','pc','pd' operand codes"""
    last = {}
    for i, ins in enumerate(p.ins):
        for k in ("a", "b", "c"):
            if ins[k] and ins[k].startswith("_t"):
                last[ins[k]] = i
    free = list(range(TEMP_BASE, N_REG_MAX))
    phys = {}
    out = []
    peak = 0
    for i, ins in enumerate(p.ins):
        o = dict(ins)
        for k in ("a", "b", "c"):
            nm = ins[k]
            if nm is None:
                o["p" + k] = 0
            elif nm in CONST:
                o["p" + k] = 0x80 | CONST[nm]
            elif nm.startswith("_t"):
                o["p" + k] = phys[nm]
            else:
                o["p" + k] = REG[nm]
        # free sources whose last use is here (their register may be reused as this op's destination)
        for k in ("a", "b", "c"):
            nm = ins[k]
            if nm and nm.startswith("_t") and last.get(nm) == i and phys[nm] not in free:
                free.insert(0, phys[nm])
        d = ins["d"]
        if d.startswith("_t"):
            if d not in phys:
                phys[d] = free.pop(0)
            if d not in last:                       # result never read (should not happen)
                free.insert(0, phys[d])
            o["pd"] = phys[d]
        else:
            o["pd"] = REG[d]
        peak = max(peak, N_REG_MAX - len(free))
        out.append(o)
    return out, peak


def encode(o, last):
    opn = OPS[o["op"]]
    tab = TAB[o["tab"]] if o.get("tab") else None
    shc = SHIFTS.index(o["sh"]) if o["op"] in ("MUL", "MAC") else 0
    w = 0
    w |= (1 if last else 0) << 0
    w |= opn << 1
    w |= o["pa"] << 5
    w |= o["pb"] << 13
    w |= o["pc"] << 21
    w |= o["pd"] << 29
    w |= shc << 36
    w |= o["asel"] << 39
    w |= o["w32"] << 41
    w |= (tab["id"] if tab else 0) << 42
    w |= (tab["tsh"] if tab else 0) << 46
    w |= (tab["tb"] if tab else 0) << 52
    w |= o["bm"] << 56
    return w


PROGS = [audio()] + [ctrl(r) for r in range(8)]
SHIFTS = sorted({i["sh"] for p in PROGS for i in p.ins if i["op"] in ("MUL", "MAC")})
assert len(SHIFTS) <= 8, SHIFTS
ALLOC = [allocate(p) for p in PROGS]

# ---------------------------------------------------------------------------------------------------- emit RTL
def u36(v):
    return v & ((1 << 36) - 1)


def emit_rtl():
    L = []
    A = L.append
    A("//============================================================================")
    A("//  cem3394_gen.sv -- GENERATED by verify/gen_cem3394.py (do not edit): microcode, constants, tables")
    A("//  Copyright (C) 2026 Rodimus")
    A("//  SPDX-License-Identifier: BSD-3-Clause")
    A("//  Ported from MAME devices/sound/cem3394.cpp (Aaron Giles, m1macrophage, BSD-3-Clause) and the va_vco / va_vcf /")
    A("//  va_vca / flt_rc devices it is built from (m1macrophage, Olivier Galibert, Derrick Renaud, Couriersud, BSD-3-Clause)")
    A("//  Defaults: Sente 6VB comps, Fs = clk / %d, clk = %d Hz" % (FS_DIV, CLK_HZ))
    A("//============================================================================")
    A("")
    # microcode ROM
    words = []
    entries = []
    for p, (al, peak) in zip(PROGS, ALLOC):
        entries.append(len(words))
        for i, o in enumerate(al):
            words.append(encode(o, i == len(al) - 1))
    nw = len(words)
    A("// One module: micro-program ROM (audio sample program at 0, control programs per register at CTRL_ENTRY),")
    A("// constant ROM, post-multiply shift, table index decode + table ROM.")
    A("module cem3394_gen (")
    A("    input             clk,")
    A("    input      [7:0]  pc,          // micro-program address (word valid on uw one clk later)")
    A("    output reg [61:0] uw,")
    A("    input      [2:0]  job_r,       // control register -> program entry")
    A("    output reg [7:0]  entry_pc,")
    A("    input      [6:0]  ka_i, kb_i, kc_i,   // constant indices (combinational)")
    A("    output     [35:0] ka_q, kb_q, kc_q,")
    A("    input      [67:0] prod,        // multiplier output (low 68 bits)")
    A("    input      [2:0]  sc,          // shift code")
    A("    output reg [35:0] shq,")
    A("    input      [35:0] ta,          // table index operand")
    A("    input      [3:0]  tab,")
    A("    input      [5:0]  tsh,")
    A("    input      [3:0]  tb,")
    A("    input             delta,")
    A("    output reg [35:0] trq          // table value, valid one clk after ta / tab / tsh / tb / delta")
    A(");")
    A("    // micro-program ROM")
    A("    reg [61:0] umem [0:%d];" % (nw - 1))
    A("    initial begin")
    for i_, w in enumerate(words):
        A("        umem[%d] = 62'h%016x;" % (i_, w))
    A("    end")
    A("    always @(posedge clk) uw <= umem[pc];")
    A("    always @* begin")
    A("        case (job_r)")
    for r in range(8):
        A("            3'd%d: entry_pc = 8'd%d;" % (r, entries[1 + r]))
    A("        endcase")
    A("    end")
    A("    // constants")
    A("    function [35:0] kconst(input [6:0] a);")
    A("        case (a)")
    for i_, v in enumerate(CONSTV):
        A("            7'd%d: kconst = 36'h%09x;" % (i_, u36(v)))
    A("            default: kconst = 36'h0;")
    A("        endcase")
    A("    endfunction")
    A("    assign ka_q = kconst(ka_i);")
    A("    assign kb_q = kconst(kb_i);")
    A("    assign kc_q = kconst(kc_i);")
    A("    // post-multiply shift (right), selected by the 3-bit shift code; result = bits [35:0] of prod >>> n")
    A("    always @* begin")
    A("        case (sc)")
    for i_ in range(8):
        n = SHIFTS[i_] if i_ < len(SHIFTS) else 0
        A("            3'd%d: shq = prod[%d:%d];" % (i_, n + 35, n))
    A("        endcase")
    A("    end")
    A("    // table address: clamp / mask the index of table `tab`, add the ROM offset (delta = 1 selects the delta half)")
    A("    wire signed [39:0] tv = {{4{ta[35]}}, ta} + {6'd0, tb, 30'd0};")
    A("    wire signed [39:0] qs = tv >>> tsh;")
    A("    reg  [%d:0] idx;" % (ROM_AW - 1))
    A("    reg  [%d:0] nm1;" % (ROM_AW - 1))
    A("    reg         msk;")
    A("    reg  [%d:0] taddr;" % (ROM_AW - 1))
    A("    always @* begin")
    A("        nm1 = 0; msk = 1'b0;")
    A("        case (tab)")
    for nm, t in TAB.items():
        A("            4'd%d: begin nm1 = %d'd%d; msk = 1'b%d; end   // %s" %
          (t["id"], ROM_AW, t["N"] - 1, t["mode"], nm))
    A("            default: ;")
    A("        endcase")
    A("        if (msk)                 idx = qs[%d:0] & nm1;" % (ROM_AW - 1))
    A("        else if (qs[39])         idx = 0;")
    A("        else if (qs[38:%d] != 0 || qs[%d:0] > nm1) idx = nm1;" % (ROM_AW, ROM_AW - 1))
    A("        else                     idx = qs[%d:0];" % (ROM_AW - 1))
    A("        case (tab)")
    for nm, t in TAB.items():
        A("            4'd%d: taddr = idx + (delta ? %d'd%d : %d'd%d);   // %s" %
          (t["id"], ROM_AW, t["off_d"], ROM_AW, t["off_b"], nm))
    A("            default: taddr = idx;")
    A("        endcase")
    A("    end")
    A("    // table ROM (inferred M10K)")
    A("    reg [35:0] tmem [0:%d];" % (len(ROM) - 1))
    A("    initial begin")
    for i_, v in enumerate(ROM):
        A("        tmem[%d] = 36'h%09x;" % (i_, u36(v)))
    A("    end")
    A("    always @(posedge clk) trq <= (taddr < %d'd%d) ? tmem[taddr] : 36'd0;" % (ROM_AW, len(ROM)))
    A("endmodule")
    open(RTL_OUT, "w").write("\n".join(L) + "\n")
    return entries, len(words)


# ---------------------------------------------------------------------------------------------------- emit C++
def emit_cpp(entries, nwords):
    L = []
    A = L.append
    A("// GENERATED by gen_cem3394.py -- do not edit. Fixed-point model programs (one statement per micro-op).")
    A("#pragma once")
    A('#include "cem_prims.h"')
    A("namespace cemgen {")
    A("static const int FS_DIV = %d;" % FS_DIV)
    A("static const int CLK_HZ = %d;" % CLK_HZ)
    A("static const int NCO_BITS = %d;" % NCO_BITS)
    A("static const int QF_THRESH = %d;" % QF_THRESH)
    A("static const int ROM_N = %d;" % len(ROM))
    A("static const int NREG = %d;" % N_REG_MAX)
    A("static const int UCODE_WORDS = %d;" % nwords)
    for nm, i in REG.items():
        A("static const int R_%s = %d;" % (nm, i))
    A("static const int64_t CONSTV[%d] = {%s};" % (len(CONSTV), ",".join("%dLL" % v for v in CONSTV)))
    A("static const int64_t ROMV[%d] = {%s};" % (len(ROM), ",".join("%dLL" % v for v in ROM)))
    A("struct TabInfo { int N, tsh, mode, tb, off_b, off_d; };")
    ntab = max(t["id"] for t in TAB.values()) + 1
    rows = [None] * ntab
    for nm, t in TAB.items():
        rows[t["id"]] = "{%d,%d,%d,%d,%d,%d}" % (t["N"], t["tsh"], t["mode"], t["tb"], t["off_b"], t["off_d"])
    A("static const TabInfo TABS[%d] = {%s};" % (ntab, ",".join(rows)))
    for nm, t in TAB.items():
        A("static const int T_%s = %d;" % (nm, t["id"]))
    A("static const int NSHIFT = %d;" % len(SHIFTS))
    A("static const int SHIFTV[%d] = {%s};" % (len(SHIFTS), ",".join(str(s) for s in SHIFTS)))
    A("static const int CTRL_LEN[8] = {%s};" % ",".join(str(len(ALLOC[1 + r][0])) for r in range(8)))
    A("static const int AUDIO_LEN = %d;" % len(ALLOC[0][0]))
    A("static const int CTRL_ENTRY[8] = {%s};" % ",".join(str(entries[1 + r]) for r in range(8)))

    A("static inline int64_t op_tab(int64_t a, int tab, int delta) {")
    A("    const TabInfo &t = TABS[tab];")
    A("    __int128 v = (__int128)a + ((__int128)t.tb << 30);")
    A("    int64_t q = (int64_t)(v >> t.tsh), idx;")
    A("    if (t.mode) idx = q & (t.N - 1); else idx = q < 0 ? 0 : (q > t.N - 1 ? t.N - 1 : q);")
    A("    return ROMV[(delta ? t.off_d : t.off_b) + idx];")
    A("}")

    def ref(k, o):
        c = o["p" + k]
        return ("CONSTV[%d]" % (c & 0x7F)) if c & 0x80 else ("R[%d]" % c)

    for p, (al, peak) in zip(PROGS, ALLOC):
        A("// %s: %d ops, %d temps live at peak" % (p.name, len(al), peak - 0))
        A("static inline void prog_%s(int64_t *R) {" % p.name)
        for o in al:
            op = o["op"]
            cm = ("  // " + o["cm"]) if o["cm"] else ""
            d = "R[%d]" % o["pd"]
            if op == "MUL":
                s = "op_mul(%s, %s, %d)" % (ref("a", o), ref("b", o), o["sh"])
            elif op == "MAC":
                s = "op_mac(%s, %s, %s, %d, %d)" % (ref("a", o), ref("b", o), ref("c", o), o["sh"], o["bm"])
            elif op in ("ADD", "SUB"):
                s = "op_%s(%s, %s, %d, %d)" % (op.lower(), ref("a", o), ref("b", o), o["asel"], o["w32"])
            elif op in ("AND", "OR", "CLT", "MIN", "MAX"):
                s = "op_%s(%s, %s)" % (op.lower(), ref("a", o), ref("b", o))
            elif op == "SEL":
                s = "op_sel(%s, %s, %s)" % (ref("a", o), ref("b", o), ref("c", o))
            elif op == "ABS":
                s = "op_abs(%s)" % ref("a", o)
            elif op in ("TABB", "TABD"):
                s = "op_tab(%s, T_%s, %d)" % (ref("a", o), o["tab"], 1 if op == "TABD" else 0)
            A("    %s = %s;%s" % (d, s, cm))
        A("}")
    A("static inline void run_ctrl(int reg, int64_t *R) {")
    A("    switch (reg) {")
    for r in range(8):
        A("    case %d: prog_ctrl%d(R); break;" % (r, r))
    A("    }")
    A("}")
    A("}  // namespace cemgen")
    open(CPP_OUT, "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    ent, nw = emit_rtl()
    emit_cpp(ent, nw)
    print("FS = %.1f Hz (clk/%d)  F0V=%.4f FZV=%.4f K_AC=%.6g  FMAX=%.0f Hz GM=%.4f  QF_THRESH=%d" %
          (FS, FS_DIV, F0V, FZV, K_AC, FMAX_HZ, GM, QF_THRESH))
    print("shifts:", SHIFTS, " rom words:", len(ROM), " addr bits:", ROM_AW, " const:", len(CONSTV))
    for p, (al, peak) in zip(PROGS, ALLOC):
        print("%-7s %3d ops   temp regs peak index %d" % (p.name, len(al), peak))
