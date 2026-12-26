#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-apptitolo.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/apptitolo.c src/js.c -Isrc -std=gnu11 -O1 -g -pthread -Wall -Wextra -Wno-unused-function ${NV_CFLAGS:-} -o "$work/test"
"$work/test"
