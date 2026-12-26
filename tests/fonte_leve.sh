#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-leve.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# Casa (2026-12-24): stream_mais_leve_vod (lighter link when a heavy file is silent). Same link line as fonte_ordem_addon.sh.
# Casa (2026-12-18): streams.c now calls the real auto queue, score and throughput helpers (fonteauto, fontenota, vazao).
cc "${flags[@]}" tests/fonte_leve.c src/fontesmortas.c src/stream_parse.c src/fontefiltro.c src/fontetitulo.c src/linguas.c src/js.c src/badges.c src/streamfit.c src/naovideo.c \
  src/fonteauto.c src/fontenota.c src/vazao.c -pthread -o "$dir/test"
"$dir/test"
