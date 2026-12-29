// Casa (2026-12-29): BACKGROUNDS WITH THE RANK, THE GENRE AND THE LOGO ALREADY PRINTED ON THEM.
//
// Reddit (plsgivefreexboxlive): with "ranking posters" on, the number and the genre also showed on Continue watching and
// behind the title page, under our own logo. The poster services (Pictorium, XRDB/ERDB, PostersPlus, RPDB...) render a 16:9
// picture too, and a metadata add-on set up with them sends it in `background`. That picture is a finished poster, not a
// photo: our name, buttons and plot are drawn over it a second time.
//
// The portrait poster (CatItem.poster) and the 16:9 poster of the rows (CatItem.paisagem) are what the person asked those
// services for: they are never touched here. Only the BACKGROUND is replaced, with the clean one of the same title. What the
// add-on sent stays in backdropCatalogo, so "Catalog" and "Add-on background" in Settings still give exactly that.
//
// Header only and without state: catalogo.c, descoberta.c and artehero.c share the rule, and the tests that build one of them
// alone keep linking.
#ifndef NV_ARTELIMPA_H
#define NV_ARTELIMPA_H
#include "artereserva.h"
#include "catalogo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__)
#define ARL_FN static __attribute__((unused))
#else
#define ARL_FN static
#endif

// The host of `h` (n bytes) is `s` or a subdomain of it.
ARL_FN int arl_host(const char *h, size_t n, const char *s) {
  size_t k = strlen(s);
  return n >= k && !strncmp(h + n - k, s, k) && (n == k || h[n - k - 1] == '.');
}
ARL_FN int arl_contem(const char *h, size_t n, const char *s) {
  size_t k = strlen(s), i;
  for (i = 0; i + k <= n; i++) if (!strncmp(h + i, s, k)) return 1;
  return 0;
}
// A title id written in the address: "tt" and 5+ digits, or "tmdb:", at the start of a word (also after %2F and %3A).
ARL_FN int arl_temId(const char *p) {
  const char *q;
  for (q = p; (q = strstr(q, "tt")) != NULL; q += 2) {
    int inicio = q == p || !isalnum((unsigned char)q[-1]) || (q - p >= 3 && q[-3] == '%');
    if (inicio && strspn(q + 2, "0123456789") >= 5) return 1;
  }
  return strstr(p, "tmdb:") != NULL || strstr(p, "tmdb%3A") != NULL || strstr(p, "tmdb%3a") != NULL;
}

// 1 = this address is a picture RENDERED for one title (text on it), not a photo. By the address alone: no network, no pixels.
ARL_FN int arte_estampada(const char *url) {
  // Photo archives: the common case, answered first.
  static const char *const fotos[] = {
    "tmdb.org", "metahub.space", "trakt.tv", "fanart.tv", "thetvdb.com", "kitsu.io", "kitsu.app", "anilist.co",
    "myanimelist.net", "mzstatic.com", "media-amazon.com", "simkl.in", "simkl.com", "tvmaze.com", "strem.io",
    "nuvio.invalid", NULL };
  // Poster services, by a piece of the host. The self-hosted copies are caught by the shape of the path below.
  static const char *const servicos[] = {
    "xrdb", "erdb", "ratingposterdb", "rpdb", "openposterdb", "extendedratings", "pictorium", "posterium", "postersplus",
    "posters-plus", "betterposter", "btttr.cc", "top-streaming.stream", "top-poster", "toposter", "aiopostr",
    "spatial-posters", "spatialposters", NULL };
  static const char *const pastas[] = {
    "/poster/", "/backdrop/", "/background/", "/landscape/", "/thumbnail/", "/api/poster/", "/backdrop-default/",
    "/poster-default/", NULL };
  const char *h, *p, *a;
  size_t n;
  int i;
  if (!url || strncmp(url, "http", 4) || !(h = strstr(url, "://"))) return 0;
  h += 3;
  n = strcspn(h, "/?#");
  p = h + n;
  if ((a = memchr(h, '@', n)) != NULL) { n -= (size_t)(a + 1 - h); h = a + 1; }
  { const char *porta = memchr(h, ':', n); if (porta) n = (size_t)(porta - h); }
  for (i = 0; fotos[i]; i++) if (arl_host(h, n, fotos[i])) return 0;
  for (i = 0; servicos[i]; i++) if (arl_contem(h, n, servicos[i])) return 1;
  if (!arl_temId(p) && !strstr(p, "/api/poster/")) return 0;
  // An id alone is not enough: an add-on may keep plain photos as /backdrops/tt123.jpg. A renderer has the kind of picture as
  // a folder, or options after the "?".
  if (strchr(p, '?')) return 1;
  for (i = 0; pastas[i]; i++) if (strstr(p, pastas[i])) return 1;
  return 0;
}

// The clean background of the title: metahub by IMDb id (textless, and tex_cache already goes to TMDB when metahub does not
// have it), or TMDB by its own id. 0 when the title has neither.
ARL_FN int arte_fundo_limpo(const CatItem *c, char *dst, size_t n) {
  size_t k;
  long id = c->tmdb;
  if (!strncmp(c->imdb, "tt", 2) && (k = strspn(c->imdb + 2, "0123456789")) > 0) {
    snprintf(dst, n, "https://images.metahub.space/background/medium/%.*s/img", (int)(k + 2), c->imdb);
    return 1;
  }
  if (!strncmp(c->imdb, "tmdb:", 5)) id = atol(c->imdb + 5 + strcspn(c->imdb + 5, "0123456789"));
  if (id <= 0) return 0;
  snprintf(dst, n, "%stmdb/w1280/tmdb:%ld/%c%ld", ARTE_VIRTUAL_PREFIXO, id, !strcmp(c->tipo, "series") ? 't' : 'm', id);
  return 1;
}

// Swaps a printed background for the clean one. 1 = changed. Same result when called again.
ARL_FN int arte_item_limpar(CatItem *c) {
  char u[sizeof c->backdrop];
  if (!c || !arte_estampada(c->backdrop) || !arte_fundo_limpo(c, u, sizeof u)) return 0;
  if (!c->backdropCatalogo[0]) snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", c->backdrop);
  snprintf(c->backdrop, sizeof c->backdrop, "%s", c->backdropTmdb[0] ? c->backdropTmdb : u);
  return 1;
}

// A background that arrives later (the metadata add-on, for Continue watching). A printed one is only remembered as the
// add-on's own; the one on screen stays. 1 = changed.
ARL_FN int arte_item_fundo(CatItem *c, const char *fundo) {
  int mudou = 0;
  if (!fundo || !fundo[0]) return 0;
  if (!arte_estampada(fundo)) {
    if (!strcmp(fundo, c->backdrop)) return 0;
    snprintf(c->backdrop, sizeof c->backdrop, "%s", fundo);
    snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", fundo);
    return 1;
  }
  if (strcmp(fundo, c->backdropCatalogo)) {
    snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", fundo);
    mudou = 1;
  }
  if (!c->backdrop[0]) { snprintf(c->backdrop, sizeof c->backdrop, "%s", fundo); mudou = 1; }
  return arte_item_limpar(c) || mudou;
}
#endif
