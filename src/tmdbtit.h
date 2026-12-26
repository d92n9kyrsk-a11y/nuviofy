// Casa (2026-12-23): TMDB answers without titles the app cannot draw.
//
// When nobody translated a title into the language of the app, TMDB answers with the ORIGINAL one: the Hindi film King
// came as "किंग" and the card showed four squares. tmdb_baixar is rede_baixar plus one look at the titles: the ones in an
// alphabet without a font (legivel.h) take the English title of the same request, then the one of another translation in
// Latin letters; the original stays only when there is neither.
//
// WHAT IT COSTS: nothing for an answer whose titles can all be read (no request more, one pass over the text). Otherwise
// one request, plus at most TMDB_TIT_TRAD for the titles English does not have either; one that turned out to have no
// translation at all is not asked again until the app restarts.
//
// Header only, on top of rede.h and js.h, which every module that asks TMDB already links. A module that swaps
// rede_baixar with a macro in its test includes this file after the macro.
#ifndef NV_TMDBTIT_H
#define NV_TMDBTIT_H

#include "js.h"
#include "rede.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TMDB_TIT_TRAD 3

// The same address in English. 0 = it has no language, or it is English already.
static inline int tmdb_url_ingles(const char *url, char *dst, size_t tam) {
  const char *p = strstr(url, "?language="), *q = strstr(url, "&language="), *f;
  int w;
  if (!p || (q && q < p)) p = q;
  if (!p) return 0;
  p += strlen("?language=");
  if (!strncmp(p, "en", 2)) return 0;
  f = p + strcspn(p, "&");
  w = snprintf(dst, tam, "%.*sen-US%s", (int)(p - url), url, f);
  return w > 0 && (size_t)w < tam;
}

// The titles nobody translated. por = 1 writes one down, 0 asks. Each module has its own short list, and losing one only
// costs a request.
static inline int tmdb_sem_traducao(long id, int serie, int por) {
  static long v[16];
  static unsigned prox;
  const long k = id * 2 + (serie != 0);
  int i;
  for (i = 0; i < 16; i++) if (__atomic_load_n(&v[i], __ATOMIC_RELAXED) == k) return 1;
  if (por) __atomic_store_n(&v[__atomic_fetch_add(&prox, 1u, __ATOMIC_RELAXED) % 16u], k, __ATOMIC_RELAXED);
  return 0;
}

// Works on an answer already downloaded from `url` and gives it back, moved if it changed. `trocados` (may be NULL)
// receives how many titles are no longer the original ones.
static inline char *tmdb_titulos(char *corpo, const char *url, int segundos, int *trocados) {
  char u[1024], *outro;
  const char *chave;
  int n = 0, pular = 0, i = 0, serie = 0;
  long id = 0;
  if (trocados) *trocados = 0;
  if (!corpo || !js_titulos_ilegiveis(corpo)) return corpo;
  if (segundos > 8) segundos = 8;                 // a help, never a reason to wait long
  if (tmdb_url_ingles(url, u, sizeof u) && (outro = rede_baixar(u, segundos))) {
    n = js_titulos_trocar(&corpo, outro);
    free(outro);
  }
  chave = strstr(url, "api_key=");
  while (chave && i < TMDB_TIT_TRAD && js_titulo_ilegivel(corpo, pular, &id, &serie)) {
    char tit[200], falso[520];
    size_t k;
    const char *t;
    int agora = 0;
    if (tmdb_sem_traducao(id, serie, 0)) { pular++; continue; }
    i++;
    snprintf(u, sizeof u, "https://api.themoviedb.org/3/%s/%ld/translations?%.*s", serie ? "tv" : "movie", id,
             (int)strcspn(chave, "&"), chave);
    outro = rede_baixar(u, segundos);
    if (outro && js_titulo_traducao(outro, serie, tit, sizeof tit)) {
      // js_titulos_trocar wants an answer: this is the smallest one with that title.
      k = (size_t)snprintf(falso, sizeof falso, "{\"id\":%ld,\"original_%s\":\"\",\"%s\":\"", id,
                           serie ? "name" : "title", serie ? "name" : "title");
      for (t = tit; *t && k + 5 < sizeof falso; t++) {
        if (*t == '"' || *t == '\\') falso[k++] = '\\';
        falso[k++] = *t;
      }
      snprintf(falso + k, sizeof falso - k, "\"}");
      agora = js_titulos_trocar(&corpo, falso);
    } else if (outro) tmdb_sem_traducao(id, serie, 1);
    free(outro);
    if (agora) n += agora; else pular++;
  }
  if (trocados) *trocados = n;
  return corpo;
}

static inline char *tmdb_baixar(const char *url, int segundos) {
  return tmdb_titulos(rede_baixar(url, segundos), url, segundos, NULL);
}

#endif
