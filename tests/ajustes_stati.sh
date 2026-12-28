#!/bin/bash
# The rows of the Settings while they are being changed: no red that ignores the accent, nothing that moves (ajustes_stati.inc).
#   bash tests/ajustes_stati.sh [folder]     (FOTO=1: only the pictures; LINGUAS=it,de; OBJ=<folder> keeps the objects)
MODO=stati exec bash "$(dirname "$0")/ajustes_cenas.sh" "${1:-/tmp/stati}"
