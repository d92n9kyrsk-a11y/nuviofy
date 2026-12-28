#!/usr/bin/env python3
# Casa (2026-12-22): R38. Rasterises ONE Lucide icon without sips or ImageMagick.
#
# tools/icones-lucide.sh needs macOS (sips) and ImageMagick; the home server that builds Nuviofy has
# neither, and no Pillow. This does the same job for a single icon with the standard library only:
# deploy/app/art/icones/lucide/<name>.svg (the upstream file, untouched) becomes
# deploy/app/art/icones/aj_<name>.png, 128x128, WHITE on transparent with the shape in the ALPHA
# (gfx_icone tints by the alpha), stroke 2 on the 24 grid with round caps and joins.
#
# How: every path is flattened to short segments and each pixel takes its coverage from the distance
# to the nearest segment. A round-capped, round-joined stroke IS the set of points within half the
# stroke width of the path, so the distance gives the exact shape and a clean one-pixel edge.
#
# Only <path> with M L H V A C Z (both cases) and <rect> are read: enough for the icons added so far. Anything
# else stops with an error instead of drawing a wrong icon.
#
# Use: python3 tools/icone-lucide.py trophy
import math
import re
import struct
import sys
import zlib
from pathlib import Path

LADO = 128
GRADE = 24.0
TRACO = 2.0
RAIZ = Path(__file__).resolve().parent.parent
DIR = RAIZ / "deploy/app/art/icones"


def arco(x1, y1, rx, ry, phi, grande, horario, x2, y2):
    """SVG endpoint arc -> points (W3C implementation notes, F.6.5)."""
    if rx == 0 or ry == 0 or (x1 == x2 and y1 == y2):
        return [(x2, y2)]
    rx, ry = abs(rx), abs(ry)
    c, s = math.cos(phi), math.sin(phi)
    dx, dy = (x1 - x2) / 2.0, (y1 - y2) / 2.0
    xp, yp = c * dx + s * dy, -s * dx + c * dy
    lam = xp * xp / (rx * rx) + yp * yp / (ry * ry)
    if lam > 1.0:
        k = math.sqrt(lam)
        rx, ry = rx * k, ry * k
    num = rx * rx * ry * ry - rx * rx * yp * yp - ry * ry * xp * xp
    den = rx * rx * yp * yp + ry * ry * xp * xp
    co = math.sqrt(max(0.0, num / den)) * (-1.0 if grande == horario else 1.0)
    cxp, cyp = co * rx * yp / ry, -co * ry * xp / rx
    cx = c * cxp - s * cyp + (x1 + x2) / 2.0
    cy = s * cxp + c * cyp + (y1 + y2) / 2.0
    t1 = math.atan2((yp - cyp) / ry, (xp - cxp) / rx)
    t2 = math.atan2((-yp - cyp) / ry, (-xp - cxp) / rx)
    dt = t2 - t1
    if horario and dt < 0:
        dt += 2 * math.pi
    if not horario and dt > 0:
        dt -= 2 * math.pi
    n = max(4, int(abs(dt) / (math.pi / 24)) + 1)
    pts = []
    for i in range(1, n + 1):
        t = t1 + dt * i / n
        ex, ey = rx * math.cos(t), ry * math.sin(t)
        pts.append((c * ex - s * ey + cx, s * ex + c * ey + cy))
    pts[-1] = (x2, y2)
    return pts


def cubica(p0, p1, p2, p3):
    pts = []
    for i in range(1, 17):
        t = i / 16.0
        u = 1.0 - t
        pts.append((u * u * u * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t * t * t * p3[0],
                    u * u * u * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t * t * t * p3[1]))
    return pts


def segmentos(d):
    """One path's `d` -> list of ((x1, y1), (x2, y2))."""
    fichas = re.findall(r"[MmLlHhVvAaCcZz]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?", d)
    resto = re.sub(r"[MmLlHhVvAaCcZz]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?|[\s,]+", "", d)
    if resto:
        raise SystemExit("path command not supported: %r" % resto)
    segs, i, cmd = [], 0, None
    x = y = x0 = y0 = 0.0

    def num():
        nonlocal i
        v = float(fichas[i])
        i += 1
        return v

    def flag():
        # Arc flags may be glued to the next number ("a1 1 0 01-1 1"): one digit each.
        nonlocal i
        f = fichas[i]
        if len(f) > 1 and f[0] in "01":
            fichas[i] = f[1:]
            return int(f[0])
        i += 1
        return int(float(f))

    def ate(nx, ny):
        nonlocal x, y
        segs.append(((x, y), (nx, ny)))
        x, y = nx, ny

    while i < len(fichas):
        if re.match(r"[A-Za-z]", fichas[i]):
            cmd = fichas[i]
            i += 1
            if cmd in "Zz":
                ate(x0, y0)
                continue
        rel = cmd.islower()
        bx, by = (x, y) if rel else (0.0, 0.0)
        c = cmd.upper()
        if c == "M":
            x, y = bx + num(), by + num()
            x0, y0 = x, y
            segs.append(((x, y), (x, y)))   # a lone "M" still leaves a round dot
            cmd = "l" if rel else "L"       # further pairs are line-tos
        elif c == "L":
            nx, ny = bx + num(), by + num()
            ate(nx, ny)
        elif c == "H":
            ate(bx + num(), y)
        elif c == "V":
            ate(x, by + num())
        elif c == "A":
            rx, ry, rot = num(), num(), math.radians(num())
            grande, horario = flag(), flag()
            nx, ny = bx + num(), by + num()
            for p in arco(x, y, rx, ry, rot, grande, horario, nx, ny):
                ate(*p)
        elif c == "C":
            p1 = (bx + num(), by + num())
            p2 = (bx + num(), by + num())
            p3 = (bx + num(), by + num())
            for p in cubica((x, y), p1, p2, p3):
                ate(*p)
        else:
            raise SystemExit("path command not supported: %s" % cmd)
    return segs


def png(caminho, alfa):
    linhas = bytearray()
    for yy in range(LADO):
        linhas.append(0)
        for xx in range(LADO):
            linhas += bytes((255, 255, 255, alfa[yy * LADO + xx]))

    def bloco(tipo, dados):
        return struct.pack(">I", len(dados)) + tipo + dados + struct.pack(">I", zlib.crc32(tipo + dados) & 0xFFFFFFFF)

    caminho.write_bytes(b"\x89PNG\r\n\x1a\n" + bloco(b"IHDR", struct.pack(">IIBBBBB", LADO, LADO, 8, 6, 0, 0, 0)) +
                        bloco(b"IDAT", zlib.compress(bytes(linhas), 9)) + bloco(b"IEND", b""))


def main():
    if len(sys.argv) != 2:
        raise SystemExit("use: icone-lucide.py <lucide name>")
    nome = sys.argv[1]
    svg = (DIR / "lucide" / (nome + ".svg")).read_text(encoding="utf-8")
    outros = set(re.findall(r"<(circle|line|polyline|polygon|ellipse)\b", svg))
    if outros:
        raise SystemExit("element not supported: %s" % ", ".join(sorted(outros)))
    k = LADO / GRADE
    segs = []
    for d in re.findall(r'<path[^>]*\sd="([^"]+)"', svg):
        for (ax, ay), (bx, by) in segmentos(d):
            segs.append((ax * k, ay * k, bx * k, by * k))
    # Casa (2026-12-27): R85, `lock`: a <rect> with round corners is the same stroke, written as a path.
    for t in re.findall(r"<rect\b[^>]*>", svg):
        v = {a: float(b) for a, b in re.findall(r'\b(x|y|width|height|rx|ry)="([^"]+)"', t)}
        x, y, w, h = v.get("x", 0.0), v.get("y", 0.0), v["width"], v["height"]
        r = v.get("rx", v.get("ry", 0.0))
        d = "M%g %gH%gA%g %g 0 0 1 %g %gV%gA%g %g 0 0 1 %g %gH%gA%g %g 0 0 1 %g %gV%gA%g %g 0 0 1 %g %gZ" % (
            x + r, y, x + w - r, r, r, x + w, y + r, y + h - r, r, r, x + w - r, y + h, x + r, r, r, x, y + h - r,
            y + r, r, r, x + r, y)
        for (ax, ay), (bx, by) in segmentos(d):
            segs.append((ax * k, ay * k, bx * k, by * k))
    if not segs:
        raise SystemExit("no path in " + nome)
    meio = TRACO * k / 2.0
    alfa = bytearray(LADO * LADO)
    for py in range(LADO):
        cy = py + 0.5
        perto = [s for s in segs if min(s[1], s[3]) - meio - 1 <= cy <= max(s[1], s[3]) + meio + 1]
        for px in range(LADO):
            cx = px + 0.5
            melhor = 1e9
            for ax, ay, bx, by in perto:
                dx, dy = bx - ax, by - ay
                l2 = dx * dx + dy * dy
                t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((cx - ax) * dx + (cy - ay) * dy) / l2))
                ex, ey = cx - (ax + t * dx), cy - (ay + t * dy)
                d2 = ex * ex + ey * ey
                if d2 < melhor:
                    melhor = d2
            cob = meio + 0.5 - math.sqrt(melhor)   # one pixel of ramp across the edge
            alfa[py * LADO + px] = int(round(255 * max(0.0, min(1.0, cob))))
    png(DIR / ("aj_" + nome + ".png"), alfa)
    print("aj_%s.png: %d segments" % (nome, len(segs)))


if __name__ == "__main__":
    main()
