#!/bin/bash
# #364: a escolha manual nunca cai para outra fonte; sonda sem URL completa.
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fonteescolha.XXXXXX")
trap 'rm -rf "$dir"' EXIT
sani=""; [ "${SANITIZE:-0}" = 1 ] && sani="-fsanitize=address,undefined"
cc -O1 -g -Wall -Isrc $sani \
  src/fontesonda.c tests/fonteescolha.c -o "$dir/t"
"$dir/t"
# A fiacao em app.c: a escolha manual continua com o prazo manual, e a sonda
# roda nos dois caminhos de erro.
# Casa (2026-12-27): since e6544a115 a source picked by hand opens on its own path, with no fallback to the next one.
grep -q '^        abrirFonteManualDireta(s);' src/app.c
grep -q 'if (!player_id_canal()\[0\]) fonteManualDesde = SDL_GetTicks();' src/app.c
test "$(grep -c 'sondarAposRecusa();' src/app.c)" -ge 2
echo "ok fiacao app.c"
