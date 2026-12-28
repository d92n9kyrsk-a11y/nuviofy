// Casa (2026-12-22): THE TV'S OWN HOME SCREEN (Reddit Medium_Wrap_4026, R49). Android TV lets an app put a row of
// cards on the system's home screen. With ajustes_canal_tv() on, Nuviofy keeps one such row there with the titles
// of "Continue watching" of one profile; a card opens the title page (never playback) through
// nuviofy://meta/... . Off by default: whoever turns the TV on sees that row.
//
// The row is written by CanaisTv.kt, which owns the TvProvider part. Here only the text of the row is built, on the
// main thread, and handed over when it really changed. Launchers that ignore app channels (Google TV shows only its
// own rows on many devices) simply do not show it.
//
// Casa (2026-12-28): WHOSE ROW. The setting is one per profile, the home screen is one for everybody. The row belongs
// to the profile that turned it on last (canal-tv-perfil.txt) and only that profile writes or removes it: opening
// another profile neither shows its titles there nor deletes the row (making the channel again may leave it hidden,
// the launcher shows without asking only the first one of an app).
//
// Casa (2026-12-28): WHEN. Every few seconds on every screen, the title being played first, and at once when the app
// goes to the background (canaistv_fundo): whoever presses Home in the middle of a film finds it in the row.
#ifndef NV_CANAISTV_H
#define NV_CANAISTV_H
#include <SDL2/SDL.h>
#include <stddef.h>

// Once per frame, with where the app is. Costs nothing between checks.
enum {
  CTV_SAIU = -1,     // nobody signed in: the titles of who was here must not stay on the TV's home screen
  CTV_ESPERA,        // leave the row as it is
  CTV_HOME,          // the catalog is still loading: titles may go out, an empty row may not
  CTV_CHEIA,         // all loaded
};
// vendo: catalog index of the film or episode in the player, -1 = none.
void canaistv_passo(Uint32 agora, int estado, int vendo);
// The app is going to the background (after the player saved its progress).
void canaistv_fundo(void);
// The text handed to Android: first line the row's name, then one title per line (see canaistv.c). Returns how many
// titles went in. Separate from the step so the test can read it.
int canaistv_montar(char *dst, size_t n, int vendo);
#endif
