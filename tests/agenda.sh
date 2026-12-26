#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Agenda: parse do corpo /tv/<id> do TMDB, a frase da tela de titulo, e os
# lembretes em disco (sobrevivencia e isolamento por perfil).
#
#   bash tests/agenda.sh
#
# NUVIO_DADOS APONTA PARA UMA PASTA TEMPORARIA, e o teste ABORTA se dados_dir()
# nao for exatamente ela. Um teste deste repositorio ja escreveu por cima dos
# dados reais do dono; a pasta some no fim, deu certo ou nao.
set -eu
cd "$(dirname "$0")/.."

NUVIO_DADOS=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-agenda-dados.XXXXXX)
export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/agenda.c) continue;; esac
  sources+=("$source")
done
# src/agenda.c e INCLUIDO pelo teste: `lerCorpoTv` e estatico e e o parse de
# verdade, o mesmo que extras.c executa com o corpo vindo da rede.
# Casa (2026-12-26): runs on the Linux server too, with the same flags as tests/ajustes_iptv.sh.
if [ "$(uname -s)" = Darwin ]; then
  flags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a flags <<< "-std=gnu11 -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -pthread -lm -ldl"
fi
cc "${sources[@]}" tests/agenda.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-agenda \
  -O0 -g "${flags[@]}" "${libs[@]}" -w
${TMPDIR:-/tmp}/nuvio-agenda "$@"
