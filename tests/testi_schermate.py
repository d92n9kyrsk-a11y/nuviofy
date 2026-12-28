#!/usr/bin/env python3
"""Reads what the ear wrote down and says which lines carry Portuguese on an Italian screen.
Usage: testi_schermate.py <folder with one .txt per screen>"""
import pathlib, re, sys
S = pathlib.Path(__file__).resolve().parent.parent / "src"
q = r'"((?:[^"\\]|\\.)*)"'
un = lambda s: s.replace('\\"', '"').replace("\\n", " ").replace("\\\\", "\\")
en = {un(a): un(b) for a, b in re.findall(r'\{ ?' + q + ', ' + q + r' ?\}', (S / "idioma_tab.h").read_text())}
it = {un(a): un(b) for a, b in re.findall(r'\(' + q + ', ?' + q + r'\)', (S / "idioma_it.h").read_text())}
if len(en) < 5000 or len(it) < 5000: sys.exit("tables not read: %d en, %d it" % (len(en), len(it)))
P = re.compile(r"[^\W\d_]{4,}")
dopo = {w.lower() for t in (en, it) for v in t.values() for w in P.findall(v)}
prima = {w.lower() for k in en for w in P.findall(k)} - dopo
baixo = {k.lower() for k in en if it.get(k, k).lower() != k.lower()}
valori = {v.lower() for v in it.values()}
tot = 0
for f in sorted(pathlib.Path(sys.argv[1]).glob("*.txt")):
    righe = []
    for l in dict.fromkeys(f.read_text(errors="replace").splitlines()):
        l = l.strip()
        if not l or l in en or l.lower() in valori: continue
        por = [s for s in re.split(r"\s*(?:·|•|\||: | – |,|\(|\))\s*", l) if s.lower() in baixo and s.lower() not in valori]
        por += [w for w in P.findall(l) if w.lower() in prima]
        if not por and re.search(r"[ãõçêôÃÕÇÊÔ]", l): por = ["?"]
        if por: righe.append((l, por))
    print("== %s: %d" % (f.stem, len(righe)))
    for l, por in righe: print("   %s   <- %s" % (l[:160], ", ".join(dict.fromkeys(por))[:60]))
    tot += len(righe)
print("testi_schermate: %d lines" % tot)
