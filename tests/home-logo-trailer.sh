#!/bin/bash
# B64: "Hide the logo while a trailer plays" on the open card of the home.
#   bash tests/home-logo-trailer.sh [older commit]
set -eu
cd "$(dirname "$0")/.."
python3 tests/home-logo-trailer.py "$@"
