#!/usr/bin/env python3
# Casa (2026-12-27): the Settings icons with the bite for the blue dot of what is new (src/menu.c, novidadeIcone).
#   python3 tools/icone-novita.py        rewrites deploy/app/art/icones/{mt_ajustes,menu_settings}_nov.png
# The gear stops 3 px before the 14 px dot: empty space, not a rim. Sizes are those of the 26 px icon of the bar on top;
# menu.c draws the dot with the same fractions. The filled gear leaves a margin in its file: dot closer. Only the standard library: the server has no PIL.
import os, struct, zlib

LADO, PONTO, VAO, DX, DY = 26.0, 14.0, 3.0, 13.0, -11.0
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'deploy', 'app', 'art', 'icones')

def ler(p):
    b = open(p, 'rb').read(); i = 8; idat = b''
    while i < len(b):
        n, t = struct.unpack('>I4s', b[i:i + 8]); c = b[i + 8:i + 8 + n]; i += 12 + n
        if t == b'IHDR': w, h, bits, cor, _, _, ent = struct.unpack('>IIBBBBB', c)
        if t == b'IDAT': idat += c
    assert (bits, cor, ent) == (8, 6, 0), p + ': 8 bit RGBA expected'
    r = zlib.decompress(idat); s = w * 4; ant = bytearray(s); px = []
    for y in range(h):
        f = r[y * (s + 1)]; l = bytearray(r[y * (s + 1) + 1:(y + 1) * (s + 1)])
        for x in range(s):
            a = l[x - 4] if x > 3 else 0; u = ant[x]; d = ant[x - 4] if x > 3 else 0
            if f == 4:
                q = a + u - d; pa, pb, pc = abs(q - a), abs(q - u), abs(q - d)
                v = a if pa <= pb and pa <= pc else u if pb <= pc else d
            else: v = (0, a, u, (a + u) // 2)[f]
            l[x] = (l[x] + v) & 255
        px.append(l); ant = l
    return w, h, px

def gravar(p, w, h, px):
    def pedaco(t, c): return struct.pack('>I', len(c)) + t + c + struct.pack('>I', zlib.crc32(t + c))
    open(p, 'wb').write(b'\x89PNG\r\n\x1a\n' + pedaco(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
                        + pedaco(b'IDAT', zlib.compress(b''.join(b'\0' + bytes(l) for l in px), 9)) + pedaco(b'IEND', b''))

for nome, f in (('mt_ajustes', 1.0), ('menu_settings', 0.8)):
    w, h, px = ler(os.path.join(D, nome + '.png'))
    k = w / LADO; cx, cy, r = w * 0.5 + DX * f * k, h * 0.5 + DY * f * k, (PONTO * 0.5 + VAO) * k
    for y in range(h):
        for x in range(w):
            d = ((x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2) ** 0.5
            px[y][x * 4 + 3] = int(px[y][x * 4 + 3] * min(1.0, max(0.0, d - r + 0.5)) + 0.5)
    gravar(os.path.join(D, nome + '_nov.png'), w, h, px)
