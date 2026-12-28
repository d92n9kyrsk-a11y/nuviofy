#!/bin/bash
# Exibicoes da pagina de colecao (vertudo.c): automatico, geometria, D-pad e a
# escolha gravada por perfil. Sem janela e sem rede.
set -euo pipefail
cd "$(dirname "$0")/.."
sources=()
flags=(-O1 -g)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/vertudo.c) continue;; esac
  sources+=("$source")
done
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-colecao-exibicao.XXXXXXXX")"
trap 'rm -f "$bin"' EXIT
# Casa (2026-12-26): also on Linux (GLES2, virtual screen), as in busca_genero.sh.
run=()
if [ "$(uname -s)" = Darwin ]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
  if [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
fi
"${CC:-cc}" "${sources[@]}" tests/colecao_exibicao.c -Isrc -o "$bin" "${flags[@]}" "${plat[@]}" \
  -Wall -Wextra -Wno-deprecated-declarations "${libs[@]}" 2>&1 \
  | { grep -E "colecao_exibicao|vertudo|error" || true; }
if [ "$#" -gt 0 ]; then
  ${run[@]+"${run[@]}"} "$bin" "$1"
else
  ${run[@]+"${run[@]}"} "$bin" tvptr
fi
