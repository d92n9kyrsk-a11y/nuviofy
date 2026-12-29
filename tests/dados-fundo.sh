#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/dados"
${CC:-cc} -std=c11 -D_DEFAULT_SOURCE -g ${SANITIZE_FLAGS:-} -pthread tests/dados-fundo.c -o "$tmp/dados-fundo"
NUVIO_DADOS="$tmp/dados" "$tmp/dados-fundo"
