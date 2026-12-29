// Casa (2026-12-29): links Emby and Jellyfin to addons.c as extra origins of sources, as plexaddons.c does for Plex. Without
// it a connected server gave sources only to the titles of its own Home rows: a title from any other row never asked it.
// A file of its own, so jellyfin.c is tested without the add-on module.
#include "addons.h"
#include "jellyfin.h"
#include "plex.h"
#include "streams.h"
#include "tituloficha.h"
#include <string.h>

static int titulo(const char *id, const char *tipo, JfTitulo *t) {
  memset(t, 0, sizeof *t);
  if (!tipo) return 0;
  t->serie = !strcmp(tipo, "series") || !strcmp(tipo, "tv");
  if (!t->serie && strcmp(tipo, "movie")) return 0;
  if (!px_id_titulo(id, t->imdb, &t->tmdb, &t->temp, &t->ep)) return 0;
  // A series without an episode in the id means "the first one", as in addons.c.
  if (t->serie && t->ep <= 0) { t->temp = t->temp > 0 ? t->temp : 1; t->ep = 1; }
  return 1;
}

static void acrescentar(JfTitulo *t, const char *nome) {
  if (nome[0] && t->nt < JF_TITULOS_MAX) strcpy(t->titulos[t->nt++], nome);   // same size in all of them
}
// Names in the order most likely to be the server's: the one on screen, the English one, the original.
static void completar(JfTitulo *t, void *u) {
  char nomes[8][160];
  TituloFicha f;
  int i, n = stream_titulos(u, nomes);
  for (i = 0; i < n; i++) acrescentar(t, nomes[i]);
  if (!titulo_ficha(t->imdb, t->tmdb, t->serie, &f)) return;
  t->tmdb = f.tmdb;
  for (i = 0; i < 2; i++) acrescentar(t, f.t[i]);
}

#define ORIGEM(P)                                                                                       \
  static int P##Origem(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,           \
                       OrigemAviso aviso, void *avisoU, void *saida) {                                  \
    JfTitulo t;                                                                                         \
    (void)aviso; (void)avisoU;   /* one quiet lookup, no per-source progress rows */                    \
    *(Stream **)saida = NULL;                                                                           \
    return titulo(id, tipo, &t) ? P##_consultar(&t, completar, (void *)id, cancelado, ctx, saida) : 0;  \
  }                                                                                                     \
  static void *P##Capturar(void) { return P##_preparo_capturar(); }                                     \
  static int P##Atual(const void *p) { return P##_preparo_atual(p); }                                   \
  static int P##Consultar(const void *p, const char *id, const char *tipo, int (*cancelado)(void *),    \
                          void *ctx, OrigemAviso aviso, void *avisoU, Stream **saida) {                 \
    JfTitulo t;                                                                                         \
    (void)aviso; (void)avisoU;                                                                          \
    *saida = NULL;                                                                                      \
    return titulo(id, tipo, &t) ? P##_preparo_consultar(p, &t, completar, (void *)id, cancelado, ctx, saida) : 0; \
  }
ORIGEM(emby)
ORIGEM(jellyfin)
static void liberar(void *p) { jf_preparo_liberar(p); }

void mediaservidores_ligar_aos_addons(void) {
  static const OrigemPreparoOps em = { embyCapturar, embyAtual, embyConsultar, liberar };
  static const OrigemPreparoOps jf = { jellyfinCapturar, jellyfinAtual, jellyfinConsultar, liberar };
  addons_definir_origem_extra(embyOrigem, emby_conectado);
  addons_definir_origem_extra_preparo(embyOrigem, &em);
  addons_origem_extra_vazio_certo(embyOrigem);
  addons_definir_origem_extra(jellyfinOrigem, jellyfin_conectado);
  addons_definir_origem_extra_preparo(jellyfinOrigem, &jf);
  addons_origem_extra_vazio_certo(jellyfinOrigem);
}
