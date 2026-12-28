#!/usr/bin/env python3
"""The `cc` that testi_schermate.sh puts in front of the real one: compiles the sources of the app once per set of
flags, turns the macOS flags of the screen tests into the Linux ones, and links the ear (testi_schermate.c)."""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
CC = os.environ.get("TESTI_CC", "/usr/bin/cc")
CACHE = os.environ["TESTI_CACHE"]
pk = lambda x: subprocess.check_output(["pkg-config", x, "sdl2", "SDL2_image", "SDL2_ttf"], text=True).split()
src, outros, flags, out, soC, i, a = [], [], [], "a.out", False, 0, sys.argv[1:]
while i < len(a):
    x = a[i]
    if x == "-o": out = a[i + 1]; i += 1
    elif x == "-framework": i += 1
    elif x == "-c": soC = True
    elif x in ("-I", "-D"): flags.append(x + a[i + 1]); i += 1
    elif x.startswith(("-I/opt/homebrew", "-L", "-l", "-W", "-O", "-g", "-pthread")): pass
    elif x.startswith("-"): flags.append(x)
    elif x.endswith(".c") and x.startswith("src/"): src.append(x)
    else: outros.append(x)
    i += 1
if "-DNV_LINUX_DESKTOP" not in flags: flags.append("-DNV_LINUX_DESKTOP")
if "-Isrc" not in flags: flags.append("-Isrc")
flags = sorted(set(flags)) + pk("--cflags") + ["-O1", "-w"]
if soC: sys.exit(subprocess.call([CC, *flags, "-c", *src, *outros, "-o", out]))
d = os.path.join(CACHE, hashlib.md5(" ".join(flags).encode()).hexdigest()[:10])
os.makedirs(d, exist_ok=True)
def um(s):
    o = os.path.join(d, s.replace("/", "_")[:-2] + ".o")
    if os.path.exists(o): return o
    r = subprocess.run([CC, *flags, "-c", s, "-o", o + ".p"])
    if r.returncode: return None
    os.replace(o + ".p", o); return o
with ThreadPoolExecutor(2) as p: objs = list(p.map(um, src))
if None in objs: sys.exit(1)
sys.exit(subprocess.call([CC, *flags, *objs, *outros, "tests/testi_schermate.c", "-o", out,
    "-Wl,--wrap=i18n,--wrap=ajustes_idioma", *pk("--libs"), "-lz", "-lGLESv2", "-lEGL", "-pthread", "-lm", "-ldl"]))
