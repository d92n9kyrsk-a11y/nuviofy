// Casa (2026-12-22): THE TV'S OWN HOME SCREEN (Reddit Medium_Wrap_4026, R49). Android TV lets an app put a row of
// cards on the system's home screen. With ajustes_canal_tv() on, Nuviofy keeps one such row there with the titles
// of "Continue watching" of the profile in use; a card opens the title page (never playback) through
// nuviofy://meta/... . Off by default: whoever turns the TV on sees that row.
//
// The row is written by CanaisTv.kt, which owns the TvProvider part. Here only the text of the row is built, on the
// main thread, and handed over when it really changed. Launchers that ignore app channels (Google TV shows only its
// own rows on many devices) simply do not show it.
#ifndef NV_CANAISTV_H
#define NV_CANAISTV_H
#include <SDL2/SDL.h>
#include <stddef.h>

// Once per frame, with where the app is. Costs nothing between checks.
enum {
  CTV_SAIU = -1,     // nobody signed in: the titles of who was here must not stay on the TV's home screen
  CTV_ESPERA,        // another screen: leave the row as it is
  CTV_HOME,          // on the Home, still loading: titles may go out, an empty row may not
  CTV_CHEIA,         // on the Home, all loaded
};
void canaistv_passo(Uint32 agora, int estado);
// The text handed to Android: first line the row's name, then one title per line (see canaistv.c). Returns how many
// titles went in. Separate from the step so the test can read it.
int canaistv_montar(char *dst, size_t n);
#endif
