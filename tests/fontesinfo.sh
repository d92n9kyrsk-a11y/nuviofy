#!/bin/bash
# Casa (2026-12-29): what the list says about each source, with file names as add-ons really send them. See tests/fontesinfo.c.
#   bash tests/fontesinfo.sh [folder]      with a folder it leaves the images
exec env TESTE=fontesinfo bash "$(dirname "$0")/fontesnova.sh" "$@"
