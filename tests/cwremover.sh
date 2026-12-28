#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# "Tirar de Continuar assistindo" sai NA HORA e nao volta com o remoto velho.
#
#   bash tests/cwremover.sh
#
# Dois binarios, porque descoberta.c e home.c nao cabem no mesmo #include:
#   tests/cwremover.c      — fileira publicada, refacao com o "Trakt" falso
#                            (paused_at mais velho fica fora, mais novo volta),
#                            publicacao em voo, remontagem sem rede;
#   tests/cwremover_home.c tests/amigosfil_stub.c — a HOME remonta no mesmo quadro (guarda curto da
#                            1.4 em sincronizarFileiras).
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/progresso.c src/cwordem.c src/cwretido.c tests/cwremover.c src/cotacat.c \
  src/js.c src/equipe.c src/generocat.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -o ${TMPDIR:-/tmp}/nuvio-cwremover-tests -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined -Wno-unused-function -lm
${TMPDIR:-/tmp}/nuvio-cwremover-tests
# Casa (2026-12-28): on Linux, as tests/cwthumb.sh: every module but main.c and home.c, and the fixture's own stubs win.
# The short list below never linked there (-dead_strip is Apple's).
if [ "$(uname -s)" != Darwin ]; then
  sources=(tests/cwremover_home.c tests/amigosfil_stub.c)
  for source in src/*.c src/dts/*.c; do
    case "$source" in src/main.c|src/home.c) continue;; esac
    sources+=("$source")
  done
  cc ${flags[@]+"${flags[@]}"} -Wl,--allow-multiple-definition "${sources[@]}" -Isrc -I/usr/include/SDL2 -DCURADORIA_TESTE \
    -o ${TMPDIR:-/tmp}/nuvio-cwremover-home-tests -O1 -g -Wno-deprecated-declarations -Wno-macro-redefined \
    -lSDL2 -lSDL2_image -lSDL2_ttf -lz -lGLESv2 -pthread -lm -ldl
  ${TMPDIR:-/tmp}/nuvio-cwremover-home-tests
  exit 0
fi
cc ${flags[@]+"${flags[@]}"} src/catalogo.c src/progresso.c src/focus.c src/ajustes.c src/posterprov.c src/redeurl.c src/colecoes.c src/js.c src/generocat.c src/metaprov.c src/catordem.c src/fileiras.c src/artehero.c src/cwordem.c src/cwretido.c src/fonteregra.c src/regexjs.c src/ajlog.c src/curadoria.c tests/cwremover_home.c tests/amigosfil_stub.c \
  -Isrc -DCURADORIA_TESTE -o ${TMPDIR:-/tmp}/nuvio-cwremover-home-tests -O1 -g -ffunction-sections -fdata-sections \
  -Wl,-dead_strip -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-cwremover-home-tests
