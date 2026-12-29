#!/bin/bash
# Casa (2026-12-28): Arabic lines with a font added by the user (7ax4, Reddit), see tests/arabe_importada.c.
# Runs in legacy-shot:1. NV_TEST_FONT=<file.ttf> tries another added font (with presentation forms).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-arabe-importada.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 tests/font_sem_formas.py deploy/app/fonts/NotoNaskhArabic-Regular.ttf "$work/sem-formas.ttf"
cc src/bidi.c src/dobra.c tests/arabe_importada.c -Isrc -o "$work/test" -O1 -g -DNV_LINUX_DESKTOP -w \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 zlib) -pthread -lm
NUVIO_SEM_RESERVA_DE_SISTEMA=1 NUVIO_DADOS="$work" "$work/test" \
  "${NV_TEST_FONT:-deploy/app/fonts/NotoNaskhArabic-Regular.ttf}" "$work/sem-formas.ttf"
