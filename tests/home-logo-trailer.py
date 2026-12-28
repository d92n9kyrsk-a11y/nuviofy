#!/usr/bin/env python3
"""B64: how much of the open card's logo is left while a trailer plays, with "Hide the logo" off and on.
Runs the production lines of pintarCartaoCorpo, not a copy of them. An older commit can be given as argument."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

home = (subprocess.check_output(['git', 'show', sys.argv[1] + ':src/home.c'], text=True)
        if len(sys.argv) > 1 else Path('src/home.c').read_text())
end = home.index('          if (hcAberto) {', home.index('static void pintarCartaoCorpo('))
start = home.rindex('gfx_opacidade_grupo = ogCartao;\n', 0, end) + len('gfx_opacidade_grupo = ogCartao;\n')
lines = home[start:end]
assert 'aLogoTit' in lines
# The value must reach the drawing of the logo, or measuring it says nothing.
assert re.search(r'gfx_rect\(rl, tl, m,[^;]*\baLogoTit\)', home[end:end + 6000])
code = r'''
#include <math.h>
#include <stdio.h>
typedef struct { int comTitulo; float trailer; } Card;
static int hide;
static int ajustes_esconder_logo_trailer(void) { return hide; }
static float logo(const Card *k) {
''' + lines + r'''
  return aLogoTit;
}
static int bad;
static void want(const char *what, int opt, int titled, float trailer, float v) {
  Card k = { titled, trailer };
  hide = opt;
  float got = logo(&k);
  int ok = fabsf(got - v) < 0.0001f;
  bad += !ok;
  printf("%s %s: %.2f%s", ok ? "ok    " : "FAILED", what, got, ok ? "\n" : "");
  if (!ok) printf(" (wanted %.2f)\n", v);
}
int main(void) {
  want("off, before the trailer", 0, 0, 0.0f, 1.0f);
  want("off, over the trailer", 0, 0, 1.0f, 1.0f);
  want("off, poster with its own title, over the trailer", 0, 1, 1.0f, 1.0f);
  want("on, before the trailer", 1, 0, 0.0f, 1.0f);
  want("on, the trailer coming in", 1, 0, 0.25f, 0.75f);
  want("on, over the trailer", 1, 0, 1.0f, 0.0f);
  want("on, poster with its own title, before", 1, 1, 0.0f, 0.0f);
  want("on, poster with its own title, half way", 1, 1, 0.5f, 0.0f);
  want("on, poster with its own title, over the trailer", 1, 1, 1.0f, 0.0f);
  return bad != 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    (Path(d) / 'p.c').write_text(code)
    subprocess.run(['cc', d + '/p.c', '-o', d + '/p', '-lm', '-Wno-unused-variable'], check=True)
    sys.exit(subprocess.run([d + '/p']).returncode)
