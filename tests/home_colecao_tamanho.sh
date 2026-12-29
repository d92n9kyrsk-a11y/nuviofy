#!/bin/bash
# Casa (2026-12-29): GitHub #41, the folders of a collection row are as large as the posters of the rows around them.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-home-colecao.XXXXXX"); trap 'rm -rf "$T"' EXIT
if [ "$(uname -s)" = Darwin ]; then LK=(-Wl,-dead_strip); else LK=(-Wl,--gc-sections -lm -pthread); fi
cc $(pkg-config --cflags sdl2 SDL2_ttf SDL2_image) src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/catordem.c src/fileiras.c src/artehero.c src/cwordem.c src/cwretido.c src/curadoria.c src/homeplano.c \
  tests/home_colecao_tamanho.c tests/stub_casa.c tests/amigosfil_stub.c -Isrc -O1 -g -w -ffunction-sections -fdata-sections \
  -DNV_LINUX_DESKTOP -DCURADORIA_TESTE -DHOMEPLANO_TESTE "${LK[@]}" -o "$T/t"
"$T/t"
