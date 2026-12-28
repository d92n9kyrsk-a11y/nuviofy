// Casa (2026-12-28): B71, see animepar.h. What was watched and left half way under an anime entry ("kitsu:50021") taken to the
// series it belongs to ("tt27432264"), so opening the whole series loses nothing. Main thread.
#ifndef NV_ANIMELEVAR_H
#define NV_ANIMELEVAR_H
#include "animepar.h"
#include "progresso.h"

// Copies, never moves: the entry's own records stay on the disk. A newer record of the series always wins. The entry
// leaves "Continue watching" only when the series took its place there. How many positions were copied; `ultimo`
// (optional) is the series' most recent record afterwards, with contentId "" when it has none.
int animelevar(const AnimePar *p, ProgRegistro *ultimo);
#endif
