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
# The Android build defines NV_TTF_HARFBUZZ=1 (vendored harfbuzz in SDL_ttf):
# a GSUB-only font must then draw itself, shaped RTL/Arab. Only meaningful
# when this SDL_ttf really links harfbuzz; say so instead of skipping mute.
if ldd "$work/test" 2>/dev/null | grep -qi harfbuzz || otool -L "$work/test" 2>/dev/null | grep -qi harfbuzz; then
  cc src/bidi.c src/dobra.c tests/arabe_importada.c -Isrc -o "$work/test-hb" -O1 -g -DNV_LINUX_DESKTOP -DNV_TTF_HARFBUZZ=1 -w \
    $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 zlib) -pthread -lm
  NUVIO_SEM_RESERVA_DE_SISTEMA=1 NUVIO_DADOS="$work" "$work/test-hb" \
    "${NV_TEST_FONT:-deploy/app/fonts/NotoNaskhArabic-Regular.ttf}" "$work/sem-formas.ttf"
else
  echo "arabe_importada: SDL_ttf sem harfbuzz aqui, variante NV_TTF_HARFBUZZ nao rodada"
fi
