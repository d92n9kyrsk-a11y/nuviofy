#!/bin/bash
# Casa (2026-12-28): the step cap of the movements and the [passaggio] trace line (src/anim.h, src/passaggio.h).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-passo"
cc tests/passo.c -Isrc -lm -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function
"$out"
