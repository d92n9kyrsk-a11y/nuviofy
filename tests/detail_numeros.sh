#!/bin/bash
# Casa (2026-12-29): "Temporada em números" (Settings, Title page, Ratings): everything, only the episode ratings, off, with 1 to 22
# seasons. Checks and pictures (<prefix>-<choice>-<seasons>.png) are in tests/detail_secoes_shot.c.
#   bash tests/detail_numeros.sh [prefix]
set -eu
cd "$(dirname "$0")/.."
saida="${1:-$(mktemp -d "${TMPDIR:-/tmp}/nuvio-detnum.XXXXXX")/n}"
NV_NUMEROS_ONLY=1 bash tests/detail_secoes_shot.sh "$saida"
