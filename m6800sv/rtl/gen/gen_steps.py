#!/usr/bin/env python3
# gen_steps.py -- builds the m6800sv sequence-step ROM (rtl/m6800sv_seq_<isa>.sv) and the class list
# (rtl/m6800sv_cls_<isa>.svh-free: emitted as a localparam block inside the same file) from a transcribed datasheet
# cycle table (verify/datasheet/<chip>_cycles.txt).  Every bus cycle the CPU makes is one table row.
#
# usage: python3 -B -I gen_steps.py <isa> <table.txt> [more tables...] <out.sv>
#   isa: 6800 | 6801 | 6301   (6301: Hitachi framing, see verify/datasheet/hd6301_cycles.txt: classes start after the
#   op-code fetch; the FETCH row loads the prefetch register and the core decodes it at the instruction boundary)
#
# Control word (one per {class, step}), field widths in CW_* below:
#   asrc  address source            rw / vma   pins            last   final step of the class
#   din   where the read data goes  wsrc  write-data source    pc / sp  register side effects after the step
#   act   datapath action after the step (EA forming, ALU execute, PC load, vectors)
# The mapping table -> control word is by the row's symbols (address, data, R/W); actions that the table does not
# show (when the ALU result is formed, when SP moves) follow fixed rules below, asserted per class.
import sys, re, collections

ASRC = ['PC', 'PCM1', 'SP', 'X', 'EA', 'EA1', 'XNC', 'FFFF', 'VEC', 'VEC1', 'TGT', 'SUBNC', 'RES', 'SP1']
DIN = ['NONE', 'OPC', 'EAH', 'EAL', 'OPH', 'OPL', 'OFF', 'PCH', 'PCL', 'CC', 'A', 'B', 'XH', 'XL', 'PF', 'IMM']
WSRC = ['NONE', 'PCL', 'PCH', 'XL', 'XH', 'A', 'B', 'CC', 'ACC', 'RGH', 'RGL', 'RES']
PCOP = ['KEEP', 'INC', 'LOAD_EA', 'LOAD_OP', 'LOAD_TGT', 'DEC']
SPOP = ['KEEP', 'DEC', 'INC']
ACT = ['NONE', 'EA_DIR', 'EA_IDX', 'EA_IDXNC', 'EXEC', 'EXEC16', 'BRANCH', 'SETI', 'REGADDR', 'EA_IDXD', 'VECSEL']

def bits(n):
    return max(1, (len(n) - 1).bit_length())

# data symbol -> din (reads)
DSYM_READ = {
    'OPC': 'OPC', 'NEXTOPC': 'NONE', 'IRR': 'NONE', 'IGNORED': 'NONE', 'RSTL': 'NONE', '?': 'NONE',
    'OPD': 'OPL', 'OPDH': 'OPH', 'OPDL': 'OPL', 'CUR': 'OPL',
    'EAH': 'EAH', 'EAL': 'EAL', 'SUBH': 'EAH', 'SUBL': 'EAL', 'JMPH': 'EAH', 'JMPL': 'EAL',
    'OFF': 'OFF', 'BROFF': 'OFF', 'SUBOPC': 'NONE',
    'NEXTH': 'PCH', 'NEXTL': 'PCL', 'CC': 'CC', 'A': 'A', 'B': 'B', 'XH': 'XH', 'XL': 'XL',
    'ACC': 'NONE',          # 6800 PSH cycle 4: dead cycle printed with "Accumulator Data"
    'FETCH': 'PF', 'IMM': 'IMM',   # 6301: next op code into the prefetch register / AIM-OIM-EIM-TIM immediate byte
}
# data symbol -> wsrc (writes)
DSYM_WRITE = {
    'ACC': 'ACC', 'OPD': 'ACC', 'REGH': 'RGH', 'REGL': 'RGL', 'RETL': 'PCL', 'RETH': 'PCH',
    'XL': 'XL', 'XH': 'XH', 'A': 'A', 'B': 'B', 'CC': 'CC', 'NEW': 'RES',
}

def asrc_of(sym, mode):
    s = sym
    if s == 'SPPEEK':                      return 'SP1'    # 6301 undocumented $12 / $13: (SP+1), SP unchanged
    if s in ('OP',):                       return 'PC'
    if s in ('OP+1', 'OP+2', 'OP+3', 'NEXTPC'): return 'PC'   # PC walks forward with pc=INC
    if s.startswith('SP'):                 return 'SP'      # SP walks with sp=DEC / INC
    if s in ('X', 'PREVREG', 'NEWREG', 'NEWX', 'NEWSP'):    return 'X' if s in ('X',) else 'RES'
    if s in ('EA', 'SUBADDR'):             return 'EA'
    if s == 'EA+1':                        return 'EA1'
    if s == 'X+OFFNC':                     return 'XNC'
    if s == 'X+OFF':                       return 'EA'
    if s == 'X+OFF+1':                     return 'EA1'
    if s == 'FFFF':                        return 'FFFF'
    if s in ('VEC', 'FFFA', 'FFFE'):       return 'VEC'
    if s in ('VEC+1', 'FFFB'):             return 'VEC1'
    if s in ('BRADDR',):                   return 'TGT'
    if s == 'RETADDR':                     return 'PC'
    if s == 'SUBR_NC':                     return 'SUBNC'
    if s == '?':                           return 'PC'
    raise SystemExit(f'unknown address symbol {s!r}')

def load(path):
    groups = collections.OrderedDict()
    for line in open(path):
        if not line.strip() or line.startswith('#'):
            continue
        f = [x.strip() for x in line.split('|')]
        assert len(f) == 8, line
        groups.setdefault((f[0], f[1]), []).append(f)
    return groups

def gen6301(ci, mode, mn, steps, rows):
    # Hitachi framing (verify/datasheet/hd6301_cycles.txt).  Every class ends with / contains one FETCH (prefetch of the
    # next op code; PC must already hold its address: jumps load PC in the step before).
    n = len(steps)
    first = mn.split()[0]
    pcpos, sppos = 1, 0
    ws = []
    fetches = [i for i, f in enumerate(steps) if f[7] == 'FETCH']
    assert len(fetches) <= 1, (mode, mn)
    for i, f in enumerate(steps):
        _, _, nn, k, vma, addr, rw, data = f
        k = int(k)
        w = dict(asrc=None, rw=rw == '1', vma=True, last=k == n,
                 din='NONE', wsrc='NONE', pc='KEEP', sp='KEEP', act='NONE')
        if rw == '1': w['din'] = DSYM_READ[data]
        else:         w['wsrc'] = DSYM_WRITE[data]
        m = re.fullmatch(r'OP\+(\d)', addr)
        if data == 'FETCH':
            w['asrc'] = 'PC'; w['pc'] = 'INC'
            if m and int(m.group(1)) != pcpos:
                raise SystemExit(f'{mode} {mn} step {k}: fetch at {addr} with PC at OP+{pcpos}')
            # where PC was loaded for a non-sequential fetch (checked against the address symbol)
            if not m:
                prev = ws[-1] if ws else None
                if addr in ('EA', 'X+OFF'):           prev['pc'] = 'LOAD_EA'
                elif addr == 'BRADDR':                prev['pc'] = 'LOAD_TGT'
                elif addr in ('RETADDR', 'SUBADDR'):  assert prev['pc'] in ('LOAD_EA',) or prev['din'] == 'PCL', (mode, mn)
                else: raise SystemExit(f'{mode} {mn}: fetch address {addr}')
        elif m:
            off = int(m.group(1))
            if off != pcpos: raise SystemExit(f'{mode} {mn} step {k}: {addr} with PC at OP+{pcpos}')
            w['asrc'] = 'PC'
            if data not in ('NEXTOPC', 'IGNORED'): w['pc'] = 'INC'
        elif addr.startswith('SP+') or addr == 'SP' or addr.startswith('SP-'):
            mm = re.fullmatch(r'SP(?:([+-])(\d))?', addr)
            off = int(mm.group(2) or 0) * (-1 if mm.group(1) == '-' else 1)
            if rw == '0':                       # push: write at SP, post-decrement
                if off != sppos: raise SystemExit(f'{mode} {mn} step {k}: {addr} with SP at {sppos:+d}')
                w['asrc'] = 'SP'; w['sp'] = 'DEC'; sppos -= 1
            else:                               # pull: read at SP + 1, increment
                if off != sppos + 1: raise SystemExit(f'{mode} {mn} step {k}: {addr} with SP at {sppos:+d}')
                w['asrc'] = 'SP1'; w['sp'] = 'INC'; sppos += 1
        else:
            w['asrc'] = asrc_of(addr, mode)
            if addr == 'FFFF' and data == 'SUBL': w['asrc'] = 'VEC1'
        # datapath actions
        if data == 'EAL' and mode == 'DIR':      w['act'] = 'EA_DIR'
        if data == 'OFF':                        w['act'] = 'EA_IDXD'
        if data == 'BROFF':                      w['act'] = 'BRANCH'
        if data in ('CUR', 'OPD'):               w['act'] = 'EXEC'
        if data == 'OPDL':                       w['act'] = 'EXEC16'
        if data == 'JMPL':                       w['pc'] = 'LOAD_EA'
        if w['asrc'] == 'VEC1':                  w['pc'] = 'LOAD_EA'
        if w['asrc'] == 'VEC' and data == 'SUBH': w['act'] = 'SETI'
        if mode == 'INH' and n == 1:             w['act'] = 'EXEC'      # 1-cycle group: execute with the fetch
        if mode == 'INH' and w['last'] and data == 'RSTL': w['act'] = 'EXEC'   # DAA XGDX MUL
        if (mode == 'IRQ' and k == 9) or (mode == 'WAIX' and k == 1):
            w['act'] = 'VECSEL'                 # vector chosen (priority encoder), I set: CC already stacked
        if mode == 'IRQ' and k == 2:
            w['pc'] = 'DEC'                     # stack the address of the prefetched (not executed) op code
        if w['pc'] == 'INC': pcpos += 1
        ws.append(w)
    for i, (w, f) in enumerate(zip(ws, steps)):
        rows.append((ci, int(f[3]), w, f'{mode} {first} {f[3]}/{n} {f[5]} {f[7]}'))

def main():
    isa, out = sys.argv[1], sys.argv[-1]
    tables = sys.argv[2:-1]
    table = ' + '.join(t.split('/')[-1] for t in tables)
    groups = collections.OrderedDict()
    for t in tables:
        groups.update(load(t))
    rows = []        # (class index, step, fields dict, comment)
    classes = []
    for ci, ((mode, mn), steps) in enumerate(groups.items()):
        cname = (mode + '_' + mn.split()[0] + ('_ETC' if len(mn.split()) > 1 else '')).upper()
        cname = re.sub(r'[^A-Z0-9_]', '_', cname)
        while cname in [c[0] for c in classes]:
            cname += '_'
        classes.append((cname, mode, mn, len(steps)))
        pcpos = 1 if isa == '6301' else 0  # PC = opcode address + pcpos at this step (6301: prefetched -> OP+1)
        sppos = 0                         # SP = SP at instruction start + sppos
        if isa == '6301':
            gen6301(ci, mode, mn, steps, rows)
            continue
        for f in steps:
            _, _, n, k, vma, addr, rw, data = f
            k = int(k); n = int(n)
            bang = addr.endswith('!')
            addr = addr.rstrip('!')
            a = asrc_of(addr, mode)
            m = re.fullmatch(r'OP(?:\+(\d))?', addr)
            if m:                                             # OP+n relative to where PC is now
                off = int(m.group(1) or 0)
                if off == pcpos:   a = 'PC'
                elif off == pcpos - 1: a = 'PCM1'
                else: raise SystemExit(f'{mode} {mn} step {k}: {addr} with PC at OP+{pcpos}')
            if addr == 'RETADDR' and a == 'PC':
                pass
            m = re.fullmatch(r'SP(?:([+-])(\d))?', addr)
            if m:
                off = int(m.group(2) or 0) * (-1 if m.group(1) == '-' else 1)
                if off != sppos:
                    raise SystemExit(f'{mode} {mn} step {k}: {addr} with SP at {sppos:+d}')
            if addr == 'FFFF' and data == 'SUBL':
                a = 'VEC1'
            w = dict(asrc=a, rw=rw == '1', vma=vma != '0', last=k == n,
                     din='NONE', wsrc='NONE', pc='KEEP', sp='KEEP', act='NONE')
            if rw == '1':
                w['din'] = DSYM_READ[data]
            else:
                w['wsrc'] = DSYM_WRITE[data]
            # PC walks: every read of the instruction stream advances PC
            if re.fullmatch(r'OP(\+\d)?', addr) and rw == '1' and data not in ('NEXTOPC', 'IRR', '?', 'IGNORED') \
                    and a == 'PC':
                w['pc'] = 'INC'
            # SP walks: pushes post-decrement, pulls pre-increment (address SP then SP+1 ...)
            if addr.startswith('SP'):
                nxt = steps[k] [5] if k < n else ''
                if nxt.startswith('SP-') or (rw == '0' and not nxt.startswith('SP')):
                    w['sp'] = 'DEC'
                elif nxt.startswith('SP+'):
                    w['sp'] = 'INC'
            # EA forming after the address bytes / offset arrive
            if mn.split()[0] in ('JSR', 'JSRDIR') and mode in ('DIR', 'UND') and k == 2:
                w['din'] = 'EAL'; data = 'EAL'
                if isa == '6801' and mode == 'DIR':
                    w['pc'] = 'INC'               # 6801 Table F-1 prints "Irrelevant Data": it is the address byte
            if data == 'EAL' and mode in ('DIR', 'UND') and mn.split()[0] in ('JSR', 'JSRDIR') or (data == 'EAL' and mode == 'DIR'):
                w['act'] = 'EA_DIR'
            if data == 'OFF':
                # 6801: no "X + offset without carry" cycle; EA = X + offset (with carry) from the byte as it arrives
                w['act'] = 'EA_IDXD' if isa == '6801' else 'EA_IDXNC'
            if isa == '6801' and mode == 'REL' and addr == 'SUBADDR':
                w['asrc'] = 'TGT'                 # BSR cycle 4: the subroutine (branch target) address
            if addr == 'X+OFFNC':
                w['act'] = 'EA_IDX'
            if data == 'BROFF':
                w['act'] = 'BRANCH'
            if mn.split()[0] in ('DES', 'TSX', 'TXS') and k == 3:
                w['act'] = 'EXEC'           # DES / INS / INX / DEX / TSX / TXS: register moves after cycle 3
            if data == 'CUR':
                w['act'] = 'EXEC'           # RMW: result formed between the read and the write
            if w['last'] and w['act'] == 'NONE' and rw == '1' and data in ('OPD', 'OPDL', 'NEXTOPC'):
                w['act'] = 'EXEC16' if data in ('OPDL',) else 'EXEC'
            if data in ('JMPL',) or (data == 'SUBL' and w['last']):
                w['pc'] = 'LOAD_EA'
            if a == 'VEC1':
                w['pc'] = 'LOAD_EA'
            if a == 'VEC' and data == 'SUBH':
                w['act'] = 'SETI'
            if mode == 'REL' and w['last']:
                w['pc'] = 'LOAD_TGT'                  # gated by the branch condition in the core (BSR / BRA: always)
            if mn.split()[0] == 'JMP' and w['last'] and mode == 'IDX':
                w['pc'] = 'LOAD_EA'                   # EA formed this step (X + offset)
            if mn.split()[0] in ('JSR', 'JSRDIR') and mode in ('IDX', 'DIR', 'UND') and w['last']:
                w['pc'] = 'LOAD_EA'
            if isa == '6801':
                if data == 'OPDL' and w['act'] == 'NONE':
                    w['act'] = 'EXEC16'           # CPX / SUBD / ADDD: operand complete (their last cycle is FFFF)
                if mode == 'INH' and w['last'] and w['act'] == 'NONE' and rw == '1' and data == 'RSTL':
                    w['act'] = 'EXEC'             # ABX ASLD LSRD INX DEX MUL: execute in the final (FFFF) cycle
                if mn.split()[0] == 'JSR' and mode == 'EXT' and w['last']:
                    w['pc'] = 'LOAD_EA'
                if (mode == 'IRQ' and k == 10) or (mode == 'WAIX' and k == 1):
                    w['act'] = 'VECSEL'           # cycle 10 / WAI exit n+2: I set, vector from the priority encoder
            if bang: w['pc'] = 'INC'
            if w['pc'] == 'INC': pcpos += 1
            if w['sp'] == 'DEC': sppos -= 1
            if w['sp'] == 'INC': sppos += 1
            rows.append((ci, k, w, f'{mode} {mn.split()[0]} {k}/{n} {addr} {data}'))
    CLSB = (len(classes) - 1).bit_length()
    STPB = 4
    o = []
    o.append(f'// m6800sv_seq_{isa}.sv -- GENERATED by rtl/gen/gen_steps.py from {table}. Do not edit.')
    o.append('// Sequence-step ROM: {class, step} -> control word.  One row per datasheet bus cycle.')
    o.append(f'module m6800sv_seq_{isa} (')
    o.append(f'    input  logic [{CLSB-1}:0] cls,')
    o.append(f'    input  logic [{STPB-1}:0] step,')
    for nm, lst in (('asrc', ASRC), ('din', DIN), ('wsrc', WSRC), ('pcop', PCOP), ('spop', SPOP), ('act', ACT)):
        o.append(f'    output logic [{bits(lst)-1}:0] {nm},')
    o.append('    output logic        rw,')
    o.append('    output logic        vma,')
    o.append('    output logic        last')
    o.append(');')
    for ci, (cn, mode, mn, n) in enumerate(classes):
        o.append(f'    // class {ci:2d} = {mode} {mn} ({n} cycles)')
    o.append('    always_comb begin')
    o.append('        asrc = \'0; din = \'0; wsrc = \'0; pcop = \'0; spop = \'0; act = \'0; rw = 1\'b1; vma = 1\'b0;'
             ' last = 1\'b1;')
    o.append('        case ({cls, step})')
    for ci, k, w, c in rows:
        key = f"{{{CLSB}'d{ci}, {STPB}'d{k}}}"
        o.append(f"            {key}: begin asrc = {ASRC.index(w['asrc'])}; din = {DIN.index(w['din'])}; "
                 f"wsrc = {WSRC.index(w['wsrc'])}; pcop = {PCOP.index(w['pc'])}; spop = {SPOP.index(w['sp'])}; "
                 f"act = {ACT.index(w['act'])}; rw = 1'b{int(w['rw'])}; vma = 1'b{int(w['vma'])}; "
                 f"last = 1'b{int(w['last'])}; end  // {c}")
    o.append('            default: ;')
    o.append('        endcase')
    o.append('    end')
    o.append('endmodule')
    open(out, 'w').write('\n'.join(o) + '\n')
    print(f'{out}: {len(classes)} classes, {len(rows)} steps')

if __name__ == '__main__':
    main()
