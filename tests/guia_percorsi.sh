#!/bin/bash
# Casa (2026-12-27): the paths written in the usage guide exist in the settings, and the .inc is what the JSON generates.
# Reads the sources only: no SDL, no build.
#   bash tests/guia_percorsi.sh
set -eu
cd "$(dirname "$0")/.."
python3 tools/guia_inc.py --conferir
