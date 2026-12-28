#!/bin/bash
# Casa (2026-12-28): Back from a title reopened with its right type (G600). Linux only: the network is replaced with --wrap.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tipo-indietro-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/app.c) continue;; esac
  sources+=("$source")
done
wrap=
for f in rede_baixar rede_baixar_com rede_baixar_st rede_baixar_st_retry; do wrap+=",--wrap=$f"; done
cc -Wl,--allow-multiple-definition"$wrap" "${sources[@]}" tests/tipo_indietro.c -Isrc -I/usr/include/SDL2 -o "$tmp/teste" -O1 -g -w \
  -lSDL2 -lSDL2_image -lSDL2_ttf -lz -lGLESv2 -pthread -lm -ldl
mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/teste"
