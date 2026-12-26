#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Casa (2026-12-26): the wall of posters behind the profile choice drifts as an endless ring,
# with no jump when a column wraps, and late posters fade in. No window, no SDL, no network:
# the stand-ins record what psestilos_desenhar asks the GPU (see the .c).
#
#   bash tests/psestilos_parede_anel.sh
#   PSESTILOS_C=/path/to/old/psestilos.c bash tests/psestilos_parede_anel.sh   (to see it fail)
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc ${flags[@]+"${flags[@]}"} "${PSESTILOS_C:-src/psestilos.c}" tests/psestilos_parede_anel.c \
  -Isrc -o ${TMPDIR:-/tmp}/nuvio-psestilos-parede-anel -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined -lm
${TMPDIR:-/tmp}/nuvio-psestilos-parede-anel
