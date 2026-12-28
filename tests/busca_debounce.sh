#!/bin/bash
# BUSCA (#368): debounce de rede, 1 lote di catalogo per risposta e, dal 27/12/2026, risultati subito e fermi (busca_debounce.c).
#   bash tests/busca_debounce.sh
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-deb-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
# Casa (2026-12-27): it linked only on macOS.
if [[ "$(uname -s)" == Darwin ]]; then
  plat=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  plat=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
flags=(-O1 -g -Isrc "${plat[@]}" -Wno-deprecated-declarations)
redir=(-Dcat_acrescentar_lote=teste_cat_lote -DSDL_GetTicks=teste_ticks)
for f in desc_buscar desc_busca_n_alvos desc_busca_alvo_n desc_busca_alvo_item desc_busca_alvo_titulo \
         desc_busca_alvo_addon desc_busca_alvo_nuvio desc_busca_n_fontes desc_busca_base_oculta \
         desc_busca_n desc_busca_chegou desc_buscando spotpessoa_pendente spotpessoa_n spotpessoa_geracao spotpessoa_item; do
  redir+=("-D$f=teste_$f")
done
cc -c src/busca.c -DNV_BUSCA_TESTE "${redir[@]}" "${flags[@]}" -o "$tmp/busca.o"
# NUVIO_OBJ: a folder of objects shared between tests.
obj="${NUVIO_OBJ:-$tmp/obj}"; mkdir -p "$obj"
objs=()
for s in src/*.c src/dts/*.c; do
  case "$s" in src/main.c|src/busca.c) continue;; esac
  o="$obj/$(basename "$s" .c).o"
  objs+=("$o")
  [ "$o" -nt "$s" ] || cc -c "$s" "${flags[@]}" -o "$o" &
  while [ "$(jobs -rp | wc -l)" -ge 2 ]; do wait -n; done
done
wait
cc "${objs[@]}" "$tmp/busca.o" tests/busca_debounce.c "${flags[@]}" "${libs[@]}" -o "$tmp/t"
run=()
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then run=(xvfb-run -a -s "-screen 0 1920x1080x24"); fi
for estilo in 0 1; do
  mkdir -p "$tmp/dados$estilo"
  NUVIO_ESTILO=$estilo NUVIO_DADOS="$tmp/dados$estilo" SDL_AUDIODRIVER=dummy ${run[@]+"${run[@]}"} "$tmp/t"
done
