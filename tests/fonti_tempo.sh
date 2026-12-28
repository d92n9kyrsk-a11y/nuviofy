#!/bin/bash
# Casa (2026-12-28): cost of one frame of the list of sources, see tests/fonti_tempo.c. A measure, it does not pass or fail.
#   bash tests/fonti_tempo.sh [another tree]     e.g. a copy of 2.1.7, to compare
set -euo pipefail
qui="$(cd "$(dirname "$0")/.." && pwd)"; cd "${1:-$qui}"
D="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonti-tempo.XXXXXX")"; trap 'rm -rf "$D"' EXIT
export NUVIO_DADOS="$D/dados" NUVIO_TESTE_DIR="$D/dados"; mkdir -p "$D/dados"
sources=(); for s in src/*.c src/dts/*.c; do [ "$s" = src/main.c ] || sources+=("$s"); done
nuova=(); if grep -q stream_folha_nova src/streams.h; then nuova=(-DNUOVA); fi
read -r -a F <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"; read -r -a L <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
cc "${sources[@]}" "$qui/tests/fonti_tempo.c" -std=gnu11 -O2 -w -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP "${nuova[@]}" -Isrc "${F[@]}" \
  -Wl,--wrap=glDrawArrays -Wl,--wrap=glDrawElements -Wl,--wrap=glTexImage2D \
  -Wl,--wrap=TTF_SizeUTF8 -Wl,--wrap=TTF_RenderUTF8_Blended -Wl,--wrap=TTF_OpenFont -Wl,--wrap=TTF_OpenFontRW -o "$D/t" "${L[@]}" -lz -lGLESv2 -pthread -lm -ldl
run=(); [ -n "${DISPLAY:-}" ] || run=(xvfb-run -a -s "-screen 0 1920x1080x24")
"${run[@]}" "$D/t" "$qui/tests/fixtures/versioni_vere.json" | grep -E "^(cpu|pixel)|chosen"
