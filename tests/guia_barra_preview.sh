#!/bin/bash
# Casa (2026-12-23): top bar over the TV page with the preview playing (tests/guia_barra_preview.c). The guard is
# taken from the real app.c, so the test fails again if the rule loses its preview exception. It also checks that
# sidebar_permitida() still allows the bar over the guide's preview and that guia.c still asks for it on UP.
#
#   bash tests/guia_barra_preview.sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nv-guia-barra-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp" <<'PY'
import re, sys
from pathlib import Path
app = Path('src/app.c').read_text()
m = re.search(r'\n  if \(player_mini_ativo\(\)[^\n]*menu_aberto\(\)\) \{\n    menu_fechar\(\);\n    return;\n  \}', app)
if not m:
    sys.exit('guard "player_mini_ativo() ... menu_aberto()" not found in app.c')
Path(sys.argv[1], 'guarda_mini.inc').write_text(m.group(0).replace('return;', 'return 0;'))
s = app.index('static int sidebar_permitida(void) {')
corpo = app[s:app.index('\n}', s)]
if 'tela == TELA_GUIA && ajustes_menu_topo()' not in corpo or 'player_mini_no_guia_ativo()' not in corpo:
    sys.exit('sidebar_permitida() no longer allows the top bar over the guide preview')
guia = Path('src/guia.c').read_text()
if not re.search(r'if \(k == SDLK_UP\) \{\n\s*if \(!e->key.repeat && ajustes_menu_topo\(\)[^\n]*\n\s*querSair = 1;', guia):
    sys.exit('guia.c: UP from the header no longer asks for the top bar')
PY
cc tests/guia_barra_preview.c -I"$tmp" -o "$tmp/t" -O1 -g -Wall
"$tmp/t"
