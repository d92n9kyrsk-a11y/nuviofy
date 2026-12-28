#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonte-troca.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
python3 - "$dir/fonte_troca_app.inc" <<'EXTRACT'
from pathlib import Path
import sys
s = Path('src/app.c').read_text()
start = s.index('      int titulo=player_aberto()?player_indice():detail_indice(), t=0,e=0;')
end = s.index('      stream_definir_atual(fonte);', start)
# Casa (2026-12-28): the point is read at the top of the pick, before the lines that close the session.
point = '    const double pontoTroca = player_ponto_troca();\n'
pick = s.index('stream_folha_escolheu(&fonte)')
assert s.count(point) == 1 and pick < s.index(point) < s.index('partes_sessao_parar("another source picked")') < start
# The two places the C test cannot run: a file of the source's list, and the note taken by every frame of the player.
part = s[s.index('static void parteTocar('):s.index('static void abrirParte(')]
assert 'player_definir_retomada_fonte(pos);\n  player_ponto_de_parte();' in part
file = s[s.index('static void abrirParte('):s.index('static int tocarParteGuardada(void) {')]
assert file.index('pontoTroca = player_ponto_troca()') < file.index('player_encerrar_fonte()') < file.index('tocT = t; tocE = e;') < file.index('consumirFolhaTocar(&t, &e)')
assert 'if (serie && e > 0 && t == tocT && e == tocE && pontoTroca > 1.0) partePos = pontoTroca;' in file
p = Path('src/player.c').read_text()
frame = p[p.index('\nvoid player_atualizar('):]
assert frame.index('duracaoReal = 1;') < frame.index('pontoBomAnotar();') < frame.index('durFonteAtualizar(')
Path(sys.argv[1]).write_text(point + s[start:end])
EXTRACT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c) continue;; esac
  sources+=("$source")
done
flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
libs=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs+=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a depflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a deplibs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=(-DNV_LINUX_DESKTOP "${depflags[@]}")
  libs+=("${deplibs[@]}" -ldl -pthread -lm)
fi
cc "${sources[@]}" tests/fonte_troca.c -I"$dir" "${flags[@]}" -o "$dir/test" "${libs[@]}"
"$dir/test"
