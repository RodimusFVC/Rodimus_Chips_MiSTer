#!/usr/bin/env python3
"""expand_6809.py -- the MC6809 datasheet cycle-by-cycle flowchart (Figure 18, + Figures 9 / 10 for interrupts) as
segments, and the expansion of an instruction into its bus cycles.

The segments below are a machine form of ../../verify/datasheet/mc6809_cycles.txt (same names, same steps, in order);
that file is the transcription of record, this is its encoding.  Symbolic addresses:
  O+k    opcode address + k, where O = the address of the LAST opcode byte (after any $10 / $11 prefix), so the
         datasheet's "NNNN+1(2)" is O+1 for both forms; the prefix byte itself is O-1.
  FFFF   dead cycle ("Don't Care @ FFFF": R/W = 1, BS = 0)
  EA EA+1   effective address (sheet 5)          SUB  subroutine destination (JSR: EA, BSR / LBSR: branch target)
  S-     stack write with pre-decrement (push)   S+   stack read with post-increment (pull)   S  stack, no change
         (the stack is U for PSHU / PULU, S otherwise)
  IP IP+1   indirect pointer XXXX                VEC VEC+1  vector (FFFX)                PC  current PC (interrupts)
Run: python3 -B -I expand_6809.py [--rows out.txt]   (writes one row list per page / opcode / addressing form)
Written 2026-12-02 for m6809sv.
"""
import sys

R, W = 'R', 'W'

def st(addr, rw=R, what='DC'):
    return (addr, rw, what)

def dc(n=1):
    return [st('FFFF')] * n

# ---------------------------------------------------------------- segments (mc6809_cycles.txt)
SEG = {
    # sheet 1
    'BRANCH8':  [st('O+1', R, 'Offset')] + dc(),
    'BRANCH16': [st('O+1', R, 'Offset High'), st('O+2', R, 'Offset Low')] + dc(),   # + [taken: DC @ FFFF]
    'BSR_TAIL': [st('SUB'), st('FFFF'), st('S-', W, 'Return Addr Low'), st('S-', W, 'Return Addr High')],
    # sheet 2
    'ABX':      [st('O+1')] + dc(),
    'RTS':      [st('O+1'), st('S+', R, 'PC High'), st('S+', R, 'PC Low')] + dc(),
    'INH2':     [st('O+1')],
    'MUL':      [st('O+1')] + dc(9),
    'SWI':      [st('O+1')] + dc() + [st('S-', W, w) for w in
                 ('PC Low', 'PC High', 'U Low', 'U High', 'Y Low', 'Y High', 'X Low', 'X High', 'DP', 'B', 'A', 'CC')]
                + dc() + [st('VEC', R, 'Vector High'), st('VEC+1', R, 'Vector Low')] + dc(),
    'RTI_HEAD': [st('O+1'), st('S+', R, 'CCR')],
    'RTI_E':    [st('S+', R, w) for w in ('A', 'B', 'DP', 'X High', 'X Low', 'Y High', 'Y Low', 'U High', 'U Low')],
    'RTI_TAIL': [st('S+', R, 'PC High'), st('S+', R, 'PC Low'), st('S')],
    # sheet 3
    'TFR':      [st('O+1', R, 'Post Byte')] + dc(4),
    'EXG':      [st('O+1', R, 'Post Byte')] + dc(6),
    'PUL_HEAD': [st('O+1', R, 'Post Byte')] + dc(2),
    'PUL_TAIL': [st('S')],
    'PSH_HEAD': [st('O+1', R, 'Post Byte')] + dc(2) + [st('S')],
    'DIRECT':   [st('O+1', R, 'Address Low')] + dc(),
    'EXTENDED': [st('O+1', R, 'Address High'), st('O+2', R, 'Address Low')] + dc(),
    # sheet 4 (after Post Byte @ O+1)
    'IDX_0':      [st('O+2')],
    'IDX_5':      [st('O+2')] + dc(),
    'IDX_8':      [st('O+2', R, 'Offset')] + dc(),
    'IDX_16':     [st('O+2', R, 'Offset High'), st('O+3', R, 'Offset Low'), st('O+4')] + dc(2),
    'IDX_AB':     [st('O+2')] + dc(),
    'IDX_D':      [st('O+2'), st('O+3'), st('O+4')] + dc(2),
    'IDX_INC1':   [st('O+2')] + dc(2),
    'IDX_INC2':   [st('O+2')] + dc(3),
    'IDX_PC16':   [st('O+2', R, 'Offset High'), st('O+3', R, 'Offset Low'), st('O+4')] + dc(3),
    'IDX_EXTIND': [st('O+2', R, 'Address High'), st('O+3', R, 'Address Low'), st('O+4')],
    'IDX_PC8':    [st('O+2', R, 'Offset')] + dc(),
    'INDIRECT':   [st('IP', R, 'Indirect High'), st('IP+1', R, 'Indirect Low')] + dc(),
    # sheet 5
    'ANDCC_ORCC': [st('O+1', R, 'Data'), st('O+2')],
    'JMP':        [],
    'READ8':      [st('EA', R, 'Data')],
    'STORE8':     [st('EA', W, 'Register')],
    'LOAD16':     [st('EA', R, 'Register High'), st('EA+1', R, 'Register Low')],
    'STORE16':    [st('EA', W, 'Register High'), st('EA+1', W, 'Register Low')],
    'RMW':        [st('EA', R, 'Data'), st('FFFF'), st('EA', W, 'Data')],
    'TST':        [st('EA', R, 'Data')] + dc(2),
    'ARITH16':    [st('EA', R, 'Data High'), st('EA+1', R, 'Data Low')] + dc(),
    'JSR':        [st('SUB'), st('FFFF'), st('S-', W, 'PC Low'), st('S-', W, 'PC High')],
    'LEA':        dc(),
    # Figures 9 / 10 (cycle m = first cycle after the last cycle of the current instruction)
    'IRQ_NMI':    [st('PC'), st('PC')] + dc() + [st('S-', W, w) for w in
                   ('PCL', 'PCH', 'USL', 'USH', 'IYL', 'IYH', 'IXL', 'IXH', 'DP', 'ACCB', 'ACCA', 'CCR')]
                  + dc() + [st('VEC', R, 'new PCH'), st('VEC+1', R, 'new PCL')] + dc(),
    'FIRQ':       [st('PC'), st('PC')] + dc() + [st('S-', W, w) for w in ('PCL', 'PCH', 'CCR')]
                  + dc() + [st('VEC', R, 'new PCH'), st('VEC+1', R, 'new PCL')] + dc(),
}

# Hitachi HD6309 / HD63B09 data book (U70-B 1987, Figure 19, pp. 324-328) differs from Motorola's chart (MC6809 Figure 18
# and MC6809E Figure 17 agree with each other) in exactly these steps: BSR / LBSR's "DC @ Sub. Dest. Addr." is
# "DC @ FFFF", and the "DC @ NNNN+4(5)" step of 16-bit offset / D offset / PC 16-bit offset / extended indirect is
# "DC @ FFFF".  Everything else in the two charts is the same.  MODEL selects the chart (style='hitachi' for HD6309).
#
# DECISION 2026-12-02 (#unverified on silicon): the "DC @ NNNN+4(5)" box is taken as a Motorola FLOWCHART error for all
# four forms, so both styles use FFFF there: Motorola's own MC6809E Figure 12 (BUSY timing, ASL [extended indirect],
# p. 3-278) prints $FFFF in that cycle (m+4, after $0203), as do the Hitachi chart and MAME.  SEG_FLOWCHART keeps the
# flowchart as printed (for the record / ds_vs_mame.py --style flowchart).
SEG_FLOWCHART = dict(SEG)
for _k in ('IDX_16', 'IDX_D', 'IDX_PC16', 'IDX_EXTIND'):
    SEG[_k] = [st('FFFF') if a == 'O+4' else (a, rw, w) for a, rw, w in SEG[_k]]
SEG_HITACHI = dict(SEG)
SEG_HITACHI['BSR_TAIL'] = [st('FFFF')] + SEG['BSR_TAIL'][1:]

# ---------------------------------------------------------------- opcode classes (sheet 5 lists + sheet 2/3 names)
READ8 = {'ADCA', 'ADCB', 'ADDA', 'ADDB', 'ANDA', 'ANDB', 'BITA', 'BITB', 'CMPA', 'CMPB', 'EORA', 'EORB', 'LDA', 'LDB',
         'ORA', 'ORB', 'SBCA', 'SBCB', 'SUBA', 'SUBB'}
STORE8 = {'STA', 'STB'}
LOAD16 = {'LDD', 'LDS', 'LDU', 'LDX', 'LDY'}
STORE16 = {'STD', 'STS', 'STU', 'STX', 'STY'}
RMW = {'ASL', 'LSL', 'ASR', 'CLR', 'COM', 'DEC', 'INC', 'LSR', 'NEG', 'ROL', 'ROR'}
ARITH16 = {'ADDD', 'CMPD', 'CMPS', 'CMPU', 'CMPX', 'CMPY', 'SUBD'}
LEA = {'LEAS', 'LEAU', 'LEAX', 'LEAY'}
IMM16 = LOAD16 | ARITH16
VECTORS = {'SWI': 0xFFFA, 'SWI2': 0xFFF4, 'SWI3': 0xFFF2, 'IRQ': 0xFFF8, 'FIRQ': 0xFFF6, 'NMI': 0xFFFC}

def op_segment(mn):
    for s, name in ((READ8, 'READ8'), (STORE8, 'STORE8'), (LOAD16, 'LOAD16'), (STORE16, 'STORE16'), (RMW, 'RMW'),
                    (ARITH16, 'ARITH16'), (LEA, 'LEA')):
        if mn in s:
            return name
    if mn in ('TST', 'JMP', 'JSR'):
        return mn
    return None

# indexed postbyte -> (form segment, indirect?, operand bytes after the postbyte); None = illegal
def idx_form(pb):
    if not pb & 0x80:
        return ('IDX_5', False, 0)
    ind = bool(pb & 0x10)
    m = pb & 0x0F
    t = {0x0: ('IDX_INC1', 0), 0x1: ('IDX_INC2', 0), 0x2: ('IDX_INC1', 0), 0x3: ('IDX_INC2', 0), 0x4: ('IDX_0', 0),
         0x5: ('IDX_AB', 0), 0x6: ('IDX_AB', 0), 0x8: ('IDX_8', 1), 0x9: ('IDX_16', 2), 0xB: ('IDX_D', 0),
         0xC: ('IDX_PC8', 1), 0xD: ('IDX_PC16', 2), 0xF: ('IDX_EXTIND', 2)}.get(m)
    if t is None or (ind and m in (0x0, 0x2)) or (m == 0xF and not ind):
        return None
    return (t[0], ind, t[1])

def expand(page, mn, mode, pb=None, taken=False, e_flag=False, style='motorola'):
    """Bus cycles of one instruction: list of (addr_symbol, rw, meaning, segment, index in segment).  pb = PSH/PUL/indexed postbyte.
    style: 'motorola' (MC6809 / MC6809E / KONAMI-1), 'hitachi' (HD6309 emulation-mode chart) or 'flowchart'
    (Motorola's Figure 18 exactly as printed, NNNN+4(5) boxes included)."""
    T = {'motorola': globals()['SEG'], 'hitachi': SEG_HITACHI, 'flowchart': SEG_FLOWCHART}[style]
    SEG = {k: [(a, rw, w, k, i) for i, (a, rw, w) in enumerate(v)] for k, v in T.items()}
    def dc(n=1):
        return [('FFFF', R, 'DC', 'DC', i) for i in range(n)]
    rows = ([('O-1', R, 'Opcode (prefix)', 'FETCH', 0), ('O+0', R, 'Opcode 2nd byte', 'PREFIX', 0)] if page
            else [('O+0', R, 'Opcode', 'FETCH', 0)])
    if mode == 'rel':
        rows += SEG['BRANCH8']
        if mn == 'BSR':
            rows += SEG['BSR_TAIL']
    elif mode == 'lrel':
        rows += SEG['BRANCH16']
        if mn in ('LBRA', 'LBSR') or taken:
            rows += dc()
        if mn == 'LBSR':
            rows += SEG['BSR_TAIL']
    elif mode == 'inh':
        if mn in ('ABX', 'RTS', 'MUL'):
            rows += SEG[mn]
        elif mn in ('SWI', 'SWI2', 'SWI3'):
            rows += SEG['SWI']
        elif mn == 'RTI':
            rows += SEG['RTI_HEAD'] + (SEG['RTI_E'] if e_flag else []) + SEG['RTI_TAIL']
        elif mn in ('TFR', 'EXG'):
            rows += SEG[mn]
        elif mn in ('PSHS', 'PSHU'):
            rows += SEG['PSH_HEAD']
            for bit, regs in ((7, ('PC Low', 'PC High')), (6, ('U/S Low', 'U/S High')), (5, ('Y Low', 'Y High')),
                              (4, ('X Low', 'X High')), (3, ('DP',)), (2, ('B',)), (1, ('A',)), (0, ('CC',))):
                if pb >> bit & 1:
                    rows += [('S-', W, r, 'PSH', 0) for r in regs]
        elif mn in ('PULS', 'PULU'):
            rows += SEG['PUL_HEAD']
            for bit, regs in ((0, ('CC',)), (1, ('A',)), (2, ('B',)), (3, ('DP',)), (4, ('X High', 'X Low')),
                              (5, ('Y High', 'Y Low')), (6, ('U/S High', 'U/S Low')), (7, ('PC High', 'PC Low'))):
                if pb >> bit & 1:
                    rows += [('S+', R, r, 'PUL', 0) for r in regs]
            rows += SEG['PUL_TAIL']
        elif mn in ('SYNC', 'CWAI'):
            raise ValueError('SYNC / CWAI: interrupt-dependent, expanded by the bench')
        else:
            rows += SEG['INH2']
    elif mode == 'imm':
        if mn in ('ANDCC', 'ORCC'):
            rows += SEG['ANDCC_ORCC']
        else:
            seg = op_segment(mn)
            assert seg in ('READ8', 'LOAD16', 'ARITH16'), (mn, seg)
            rows += [(a.replace('EA+1', 'O+2').replace('EA', 'O+1'), rw, w, g, i) for a, rw, w, g, i in SEG[seg]]
    elif mode in ('dir', 'ext', 'idx'):
        seg = op_segment(mn)
        assert seg is not None, mn
        if mode == 'dir':
            rows += SEG['DIRECT']
        elif mode == 'ext':
            rows += SEG['EXTENDED']
        else:
            f = idx_form(pb)
            assert f is not None, hex(pb)
            rows += [('O+1', R, 'Post Byte', 'POSTBYTE', 0)] + SEG[f[0]] + (SEG['INDIRECT'] if f[1] else [])
        rows += SEG[seg]
    else:
        raise ValueError(mode)
    return rows

def operand_len(page, mn, mode, pb=None):
    """Bytes after the last opcode byte."""
    if mode == 'inh':
        return 1 if mn in ('TFR', 'EXG', 'PSHS', 'PSHU', 'PULS', 'PULU', 'CWAI') else 0
    if mode == 'rel' or mode == 'dir':
        return 1
    if mode in ('lrel', 'ext'):
        return 2
    if mode == 'imm':
        return 2 if mn in IMM16 else 1
    if mode == 'idx':
        return 1 + idx_form(pb)[2]
    raise ValueError(mode)

if __name__ == '__main__':
    print('expand_6809.py: %d segments' % len(SEG))
