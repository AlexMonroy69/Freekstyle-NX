#!/usr/bin/env python3
"""Desensamblador mínimo de microcódigo VU0/VU1 (PS2).
Uso: vudis.py codigo.bin [pc_inicio_hex] [max_instrucciones]
Se detiene tras el bit E (más la ranura de retardo)."""
import struct, sys

BC = 'xyzw'
def dest(v):
    d = (v >> 21) & 0xF
    return ''.join(c for c, b in zip('xyzw', (8, 4, 2, 1)) if d & b)

UPPER = {}
for i, n in enumerate(['ADD', 'SUB', 'MADD', 'MSUB', 'MAX', 'MINI', 'MUL']):
    for b in range(4):
        UPPER[i * 4 + b] = (n + BC[b], 'bc')
UPPER.update({0x1C: ('MULq', 'q'), 0x1D: ('MAXi', 'i'), 0x1E: ('MULi', 'i'), 0x1F: ('MINIi', 'i'),
              0x20: ('ADDq', 'q'), 0x21: ('MADDq', 'q'), 0x22: ('ADDi', 'i'), 0x23: ('MADDi', 'i'),
              0x24: ('SUBq', 'q'), 0x25: ('MSUBq', 'q'), 0x26: ('SUBi', 'i'), 0x27: ('MSUBi', 'i'),
              0x28: ('ADD', '3'), 0x29: ('MADD', '3'), 0x2A: ('MUL', '3'), 0x2B: ('MAX', '3'),
              0x2C: ('SUB', '3'), 0x2D: ('MSUB', '3'), 0x2E: ('OPMSUB', '3'), 0x2F: ('MINI', '3')})
USPEC = {}
for i, n in enumerate(['ADDA', 'SUBA', 'MADDA', 'MSUBA']):
    for b in range(4):
        USPEC[i * 4 + b] = (n + BC[b], 'abc')
for b in range(4):
    USPEC[0x18 + b] = ('MULA' + BC[b], 'abc')
USPEC.update({0x10: ('ITOF0', '2'), 0x11: ('ITOF4', '2'), 0x12: ('ITOF12', '2'), 0x13: ('ITOF15', '2'),
              0x14: ('FTOI0', '2'), 0x15: ('FTOI4', '2'), 0x16: ('FTOI12', '2'), 0x17: ('FTOI15', '2'),
              0x1C: ('MULAq', 'aq'), 0x1D: ('ABS', '2'), 0x1E: ('MULAi', 'ai'), 0x1F: ('CLIPw', 'clip'),
              0x20: ('ADDAq', 'aq'), 0x21: ('MADDAq', 'aq'), 0x22: ('ADDAi', 'ai'), 0x23: ('MADDAi', 'ai'),
              0x24: ('SUBAq', 'aq'), 0x25: ('MSUBAq', 'aq'), 0x26: ('SUBAi', 'ai'), 0x27: ('MSUBAi', 'ai'),
              0x28: ('ADDA', 'a3'), 0x29: ('MADDA', 'a3'), 0x2A: ('MULA', 'a3'), 0x2C: ('SUBA', 'a3'),
              0x2D: ('MSUBA', 'a3'), 0x2E: ('OPMULA', 'a3'), 0x2F: ('NOP', 'nop'), 0x30: ('NOP', 'nop')})

def upper(u):
    op = u & 0x3F
    ft, fs, fd = (u >> 16) & 31, (u >> 11) & 31, (u >> 6) & 31
    d = dest(u)
    flags = ''.join(f for f, b in (('[I]', 31), ('[E]', 30), ('[M]', 29), ('[D]', 28), ('[T]', 27)) if u >> b & 1)
    if op >= 0x3C:
        idx = (((u >> 6) & 31) << 2) | (u & 3)
        n, k = USPEC.get(idx, ('?u%02x' % idx, '?'))
        if k == 'nop': s = 'NOP'
        elif k == 'abc': s = '%s.%s ACC, vf%d, vf%d%s' % (n, d, fs, ft, BC[u & 3])
        elif k == '2': s = '%s.%s vf%d, vf%d' % (n, d, ft, fs)
        elif k in ('aq', 'ai'): s = '%s.%s ACC, vf%d, %s' % (n, d, fs, k[1].upper())
        elif k == 'clip': s = 'CLIPw.%s vf%d, vf%dw' % (d, fs, ft)
        elif k == 'a3': s = '%s.%s ACC, vf%d, vf%d' % (n, d, fs, ft)
        else: s = n
    else:
        n, k = UPPER.get(op, ('?U%02x' % op, '?'))
        if k == 'bc': s = '%s.%s vf%d, vf%d, vf%d%s' % (n, d, fd, fs, ft, BC[u & 3])
        elif k in ('q', 'i'): s = '%s.%s vf%d, vf%d, %s' % (n, d, fd, fs, k.upper())
        else: s = '%s.%s vf%d, vf%d, vf%d' % (n, d, fd, fs, ft)
    return (s + ' ' + flags).strip()

LSPEC = {0x30: 'MOVE', 0x31: 'MR32', 0x34: 'LQI', 0x35: 'SQI', 0x36: 'LQD', 0x37: 'SQD', 0x38: 'DIV', 0x39: 'SQRT',
         0x3A: 'RSQRT', 0x3B: 'WAITQ', 0x3C: 'MTIR', 0x3D: 'MFIR', 0x3E: 'ILWR', 0x3F: 'ISWR', 0x40: 'RNEXT',
         0x41: 'RGET', 0x42: 'RINIT', 0x43: 'RXOR', 0x64: 'MFP', 0x68: 'XTOP', 0x69: 'XITOP', 0x6C: 'XGKICK',
         0x70: 'ESADD', 0x71: 'ERSADD', 0x72: 'ELENG', 0x73: 'ERLENG', 0x74: 'EATANxy', 0x75: 'EATANxz',
         0x76: 'ESUM', 0x78: 'ESQRT', 0x79: 'ERSQRT', 0x7A: 'ERCPR', 0x7B: 'WAITP', 0x7C: 'ESIN', 0x7D: 'EATAN',
         0x7E: 'EEXP'}
LOP = {0x00: 'LQ', 0x01: 'SQ', 0x04: 'ILW', 0x05: 'ISW', 0x08: 'IADDIU', 0x09: 'ISUBIU', 0x10: 'FCEQ', 0x11: 'FCSET',
       0x12: 'FCAND', 0x13: 'FCOR', 0x14: 'FSEQ', 0x15: 'FSSET', 0x16: 'FSAND', 0x17: 'FSOR', 0x18: 'FMEQ',
       0x1A: 'FMAND', 0x1B: 'FMOR', 0x1C: 'FCGET', 0x20: 'B', 0x21: 'BAL', 0x24: 'JR', 0x25: 'JALR', 0x28: 'IBEQ',
       0x29: 'IBNE', 0x2C: 'IBLTZ', 0x2D: 'IBGTZ', 0x2E: 'IBLEZ', 0x2F: 'IBGEZ'}

def sx(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v

def lower(l, pc):
    top = l >> 25
    it, is_, id_ = (l >> 16) & 31, (l >> 11) & 31, (l >> 6) & 31
    d = dest(l)
    if top == 0x40:
        f = l & 0x3F
        if f >= 0x3C:
            idx = (((l >> 6) & 31) << 2) | (l & 3)
            n = LSPEC.get(idx, '?l%02x' % idx)
            fsf, ftf = BC[(l >> 21) & 3], BC[(l >> 23) & 3]
            if n == 'MOVE' and l == 0x8000033C: return 'NOP'
            if n in ('MOVE', 'MR32'): return '%s.%s vf%d, vf%d' % (n, d, it, is_)
            if n in ('LQI', 'LQD'): return '%s.%s vf%d, (vi%d%s)' % (n, d, it, is_, '++' if n == 'LQI' else '--')
            if n in ('SQI', 'SQD'): return '%s.%s vf%d, (vi%d%s)' % (n, d, is_, it, '++' if n == 'SQI' else '--')
            if n == 'DIV': return 'DIV Q, vf%d%s, vf%d%s' % (is_, fsf, it, ftf)
            if n in ('SQRT', 'RSQRT'): return '%s Q, %svf%d%s' % (n, ('vf%d%s, ' % (is_, fsf)) if n == 'RSQRT' else '', it, ftf)
            if n == 'MTIR': return 'MTIR vi%d, vf%d%s' % (it, is_, fsf)
            if n == 'MFIR': return 'MFIR.%s vf%d, vi%d' % (d, it, is_)
            if n in ('ILWR', 'ISWR'): return '%s.%s vi%d, (vi%d)' % (n, d, it, is_)
            if n in ('XTOP', 'XITOP'): return '%s vi%d' % (n, it)
            if n == 'XGKICK': return 'XGKICK vi%d' % is_
            if n == 'MFP': return 'MFP.%s vf%d, P' % (d, it)
            if n.startswith('E'): return '%s P, vf%d' % (n, is_)
            return n
        n = {0x30: 'IADD', 0x31: 'ISUB', 0x32: 'IADDI', 0x34: 'IAND', 0x35: 'IOR'}.get(f, '?L%02x' % f)
        if n == 'IADDI': return 'IADDI vi%d, vi%d, %d' % (it, is_, sx((l >> 6) & 31, 5))
        return '%s vi%d, vi%d, vi%d' % (n, id_, is_, it)
    n = LOP.get(top, '?op%02x' % top)
    imm11 = sx(l & 0x7FF, 11)
    if n in ('LQ', 'SQ'):
        return ('LQ.%s vf%d, %d(vi%d)' % (d, it, imm11, is_)) if n == 'LQ' else ('SQ.%s vf%d, %d(vi%d)' % (d, is_, imm11, it))
    if n in ('ILW', 'ISW'): return '%s.%s vi%d, %d(vi%d)' % (n, d, it, imm11, is_)
    if n in ('IADDIU', 'ISUBIU'):
        imm15 = (l & 0x7FF) | (((l >> 21) & 0xF) << 11)
        return '%s vi%d, vi%d, %d' % (n, it, is_, imm15)
    tgt = pc + 8 + imm11 * 8
    if n in ('B', 'BAL'): return '%s 0x%x%s' % (n, tgt, (' vi%d' % it) if n == 'BAL' else '')
    if n in ('IBEQ', 'IBNE'): return '%s vi%d, vi%d, 0x%x' % (n, it, is_, tgt)
    if n.startswith('IB'): return '%s vi%d, 0x%x' % (n, is_, tgt)
    if n in ('JR', 'JALR'): return '%s vi%d' % (n, is_)
    if n in ('FCAND', 'FCOR', 'FCEQ', 'FCSET'): return '%s vi1, 0x%06x' % (n, l & 0xFFFFFF)
    if n in ('FMAND', 'FMOR', 'FMEQ'): return '%s vi%d, vi%d' % (n, it, is_)
    if n in ('FSAND', 'FSOR', 'FSEQ', 'FSSET'): return '%s vi%d, 0x%x' % (n, it, ((l >> 10) & 0x800) | (l & 0x7FF))
    if n == 'FCGET': return 'FCGET vi%d' % it
    return n

def main():
    code = open(sys.argv[1], 'rb').read()
    pc = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0
    maxn = int(sys.argv[3]) if len(sys.argv) > 3 else 2000
    ending = False
    for _ in range(maxn):
        if pc + 8 > len(code): break
        lo, up = struct.unpack_from('<II', code, pc)
        lstr = 'LOI 0x%08x (%g)' % (lo, struct.unpack('<f', struct.pack('<I', lo))[0]) if up >> 31 & 1 else lower(lo, pc)
        print('%04x: %-42s | %s' % (pc, upper(up), lstr))
        pc += 8
        if ending: break
        if up >> 30 & 1: ending = True

if __name__ == '__main__':
    main()
