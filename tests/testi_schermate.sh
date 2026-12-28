#!/bin/bash
# Casa (2026-12-27): Portuguese left on the screens of an app in Italian (B67). tests/i18n.sh reads the tables and the
# source; a line glued together before the drawing ("Diretor · Nascido em …") passes both. This one opens the screens
# through the screen tests that already exist, in Italian, and lists the drawn lines that are still Portuguese.
# Linux only (needs --wrap of the GNU linker), meant for the throwaway container: it leaves its temporary folder there.
# The list includes what the tests themselves write in Portuguese as content: it has to be read.
#
#   bash tests/testi_schermate.sh                    # the main screens
#   bash tests/testi_schermate.sh agenda perfil      # only these (tests/<name>_shot.sh)
set -uo pipefail
cd "$(dirname "$0")/.."
lista=("$@")
[ ${#lista[@]} -gt 0 ] || lista=(ajustes busca biblioteca agenda detail_secoes episodios perfil guia explorar vertudo
  spotlight central descanso social amigos_lista ctxinfo diagnostico atualizacao novidades20 salvosorg pessoas
  temporadas_grafico player_pausa legendas teclado abertura top10 enquete)
T=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-testi.XXXXXX")
: "${TESTI_USCITA:=$T/uscita}"
mkdir -p "$T/bin" "$T/shot" "$TESTI_USCITA"
export TESTI_CACHE="${TESTI_CACHE:-$T/obj}" SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}" PYTHONDONTWRITEBYTECODE=1
printf '#!/bin/sh\nexec python3 "%s/tests/testi_schermate_cc.py" "$@"\n' "$PWD" > "$T/bin/cc"
chmod +x "$T/bin/cc"
rotte=0
for n in "${lista[@]}"; do
  export NUVIO_TESTI="$TESTI_USCITA/$n.txt"; : > "$NUVIO_TESTI"
  PATH="$T/bin:$PATH" timeout "${TESTI_TEMPO:-240}" bash "tests/${n}_shot.sh" "$T/shot" > "$TESTI_USCITA/$n.log" 2>&1
  st=$?
  [ $st = 0 ] || [ $st = 124 ] || rotte=$((rotte + 1))
  echo "-- $n: $(wc -l < "$NUVIO_TESTI") lines heard, exit $st $([ $st = 0 ] || tail -1 "$TESTI_USCITA/$n.log" | cut -c1-160)"
done
python3 tests/testi_schermate.py "$TESTI_USCITA"
echo "screens that did not run to the end: $rotte"
