// Casa (22/12/2026, B40): placeholder "art" for a card whose custom poster is still being resolved
// (posterprov waits for the IMDb id of a TMDB-only item). Drawing code sees no texture and no failure,
// so it paints the loading skeleton instead of flashing the stock TMDB poster and then swapping it.
// tex_cache never downloads, decodes or marks it: every entry point that would start work returns early.
// Kept apart from tex_cache.h so that posterprov.c and its tests do not pull in GL.
#ifndef NV_ARTESPERA_H
#define NV_ARTESPERA_H
#include <string.h>
#define TEX_URL_ESPERA "nv-espera:poster"
static inline int tex_url_espera(const char *c) {
  return c && strncmp(c, TEX_URL_ESPERA, sizeof TEX_URL_ESPERA - 1) == 0;
}
#endif
