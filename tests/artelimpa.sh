#!/bin/bash
# Sfondi con numero, genere e logo gia' stampati (src/artelimpa.h): mai su Continua a guardare, hero e pagina del titolo.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-artelimpa.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc -fsanitize=address,undefined src/catalogo.c src/artehero.c tests/artelimpa.c tests/catalogo_boundary_stub.c \
  -Isrc -o "$work/t" -O1 -g -Wall -Wextra -Wno-deprecated-declarations -Wno-macro-redefined -Wno-format-truncation -lm -pthread
"$work/t"
