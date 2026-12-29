#!/usr/bin/env python3
"""Casa (2026-12-28): copy a TrueType font without the Arabic presentation forms (U+FB50-FEFF) in its cmap, like the
fonts that join letters only through GSUB. Usage: font_sem_formas.py in.ttf out.ttf"""
import struct
import sys

b = open(sys.argv[1], 'rb').read()
nt = struct.unpack('>H', b[4:6])[0]
rec = next(12 + 16 * i for i in range(nt) if b[12 + 16 * i:16 + 16 * i] == b'cmap')
o = struct.unpack('>I', b[rec + 8:rec + 12])[0]
glyph = {}
for i in range(struct.unpack('>H', b[o + 2:o + 4])[0]):
    s = o + struct.unpack('>I', b[o + 8 + 8 * i:o + 12 + 8 * i])[0]
    if struct.unpack('>H', b[s:s + 2])[0] != 4:
        continue
    n = struct.unpack('>H', b[s + 6:s + 8])[0] // 2
    arr = lambda k, off: struct.unpack('>%dH' % n, b[off:off + 2 * n])
    fim, ini, delta, ro = arr(n, s + 14), arr(n, s + 16 + 2 * n), arr(n, s + 16 + 4 * n), s + 16 + 6 * n
    for k in range(n):
        r = struct.unpack('>H', b[ro + 2 * k:ro + 2 * k + 2])[0]
        for c in range(ini[k], min(fim[k], 0xFFFE) + 1):
            g = c if not r else struct.unpack('>H', b[ro + 2 * k + r + 2 * (c - ini[k]):][:2])[0]
            if g or not r:
                glyph[c] = (g + delta[k]) & 0xFFFF
    break
assert 0x0645 in glyph and 0xFEE1 in glyph, 'the source font needs both letters and presentation forms'
cps = sorted(c for c in glyph if not 0xFB50 <= c <= 0xFEFF)
sub = struct.pack('>HHIII', 12, 0, 16 + 12 * len(cps), 0, len(cps))
sub += b''.join(struct.pack('>III', c, c, glyph[c]) for c in cps)
novo = struct.pack('>HHHHI', 0, 1, 3, 10, 12) + sub
b += b'\0' * (-len(b) % 4)
b = b[:rec + 8] + struct.pack('>II', len(b), len(novo)) + b[rec + 16:] + novo
open(sys.argv[2], 'wb').write(b)
