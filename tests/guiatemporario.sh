#!/bin/bash
# Casa (2026-12-29): the TV guide where tmpfile() always fails (Android 11 and older). See tests/guiatemporario.c.
#   bash tests/guiatemporario.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guiatemporario.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/guiatemporario.c \
  src/ltv.c src/js.c src/idcanal.c src/dados.c src/marco.c src/guiaaddons.c src/guiafiltro.c \
  src/epg.c src/xtepg.c src/lembrete.c src/guialembrete.c src/fontecache.c src/cachearte.c src/cachedisco.c \
  -Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf) -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -Wl,--wrap=tmpfile -O1 -g -Wno-macro-redefined -lpthread -lm -o "$work/test"
NUVIO_DADOS="$work/dados" "$work/test" "$work/dados"
