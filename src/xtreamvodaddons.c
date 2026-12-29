// Casa (2026-12-28): links the films and series of the Xtream accounts to addons.c as a spare origin of sources. A file
// of its own, as plexaddons.c, so xtreamvod.c is tested without the add-on module.
#include "addons.h"
#include "descoberta.h"
#include "js.h"
#include "perfisessao.h"
#include "player.h"
#include "plex.h"
#include "rede.h"
#include "xtreamvod.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// All the spare search, TMDB included. The other sources never wait for it (it has no progress row), but the search only
// ends when it does.
#define XV_PRAZO_MS 6000

// TMDB id, year and names of a title, asked once. The last ones are kept: the next episode is the same series.
typedef struct { char id[24]; int serie; long tmdb; int ano; char t[2][160]; } Ficha;
static Ficha fichas[16];
static int nFicha;
static pthread_mutex_t fichaTrava = PTHREAD_MUTEX_INITIALIZER;

static int ficha(const char *imdb, long tmdb, int serie, Ficha *o) {
  char url[320], *corpo;
  const char *chave = desc_chave_tmdb_reserva(), *p, *f;
  char base[24], data[16] = "";
  if (imdb[0]) snprintf(base, sizeof base, "%s", imdb); else snprintf(base, sizeof base, "%ld", tmdb);
  pthread_mutex_lock(&fichaTrava);
  for (int i = 0; i < 16; i++) if (fichas[i].tmdb && fichas[i].serie == serie && !strcmp(fichas[i].id, base)) {
    *o = fichas[i]; pthread_mutex_unlock(&fichaTrava); return 1;
  }
  pthread_mutex_unlock(&fichaTrava);
  if (!chave || !chave[0]) return 0;
  // The URL carries the key: never in the log.
  if (imdb[0]) snprintf(url, sizeof url, "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id", imdb, chave);
  else snprintf(url, sizeof url, "https://api.themoviedb.org/3/%s/%ld?api_key=%s", serie ? "tv" : "movie", tmdb, chave);
  corpo = rede_baixar(url, 3);
  if (!corpo) return 0;
  p = imdb[0] ? js_array(corpo, NULL, serie ? "tv_results" : "movie_results") : corpo;
  f = p && *p == '{' ? js_fim(p) : NULL;
  if (!f) { free(corpo); return 0; }
  memset(o, 0, sizeof *o);
  snprintf(o->id, sizeof o->id, "%s", base);
  o->serie = serie;
  // "id" is also inside genres and the like, which come first in the full record; there the id is the one asked for.
  o->tmdb = imdb[0] ? (long)js_num(p, f, "id", 0) : tmdb;
  js_texto_raiz_em(p, f, serie ? "first_air_date" : "release_date", data, sizeof data);
  o->ano = atoi(data);
  js_texto_raiz_em(p, f, serie ? "name" : "title", o->t[0], sizeof o->t[0]);
  js_texto_raiz_em(p, f, serie ? "original_name" : "original_title", o->t[1], sizeof o->t[1]);
  free(corpo);
  if (!o->tmdb) return 0;
  pthread_mutex_lock(&fichaTrava);
  fichas[nFicha] = *o; nFicha = (nFicha + 1) % 16;
  pthread_mutex_unlock(&fichaTrava);
  return 1;
}

static int buscar(const XvConta *contas, int nc, uint64_t sessao, const char *id, const char *tipo,
                  int (*cancelado)(void *), void *ctx, Stream **saida) {
  XvPedido p;
  Ficha fi;
  char imdb[16], t[XV_TITULOS_MAX][160];
  Uint32 t0 = SDL_GetTicks();
  int gasto;
  *saida = NULL;
  memset(&p, 0, sizeof p);
  if (!tipo || (strcmp(tipo, "movie") && strcmp(tipo, "series"))) return 0;
  p.serie = tipo[0] == 's';
  if (nc < 1 || !px_id_titulo(id, imdb, &p.tmdb, &p.temp, &p.ep)) return 0;
  if (p.serie && p.ep < 1) return 0;
  if (ficha(imdb, p.tmdb, p.serie, &fi)) {
    p.tmdb = fi.tmdb; p.ano = fi.ano;
    for (int i = 0; i < 2; i++) if (fi.t[i][0]) memcpy(p.titulos[p.nt++], fi.t[i], sizeof fi.t[i]);
  }
  { int n = stream_titulos(id, t);
    for (int i = 0; i < n && p.nt < XV_TITULOS_MAX; i++) memcpy(p.titulos[p.nt++], t[i], sizeof t[i]); }
  if (!p.tmdb && !p.nt) return 0;
  if (cancelado && cancelado(ctx)) return -1;
  gasto = (int)(SDL_GetTicks() - t0);
  return xtreamvod_consultar(contas, nc, &p, sessao, gasto < XV_PRAZO_MS - 1000 ? XV_PRAZO_MS - gasto : 1000, cancelado, ctx, saida);
}

static int origem(const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                  OrigemAviso aviso, void *avisoU, void *saida) {
  XvConta c[XV_CONTAS_MAX];
  uint64_t s = nv_perfil_sessao_ler();
  (void)aviso; (void)avisoU;   // no progress row: nobody waits for a spare source
  return buscar(c, xtreamvod_contas(c, XV_CONTAS_MAX), s, id, tipo, cancelado, ctx, saida);
}

typedef struct { uint64_t sessao; int n; XvConta c[XV_CONTAS_MAX]; } Preparo;
static void *preparoCapturar(void) {
  Preparo *p = calloc(1, sizeof *p);
  if (p) { p->sessao = nv_perfil_sessao_ler(); p->n = xtreamvod_contas(p->c, XV_CONTAS_MAX); }
  return p;
}
static int preparoAtual(const void *v) {
  const Preparo *p = v;
  Preparo q;
  memset(&q, 0, sizeof q);
  q.n = xtreamvod_contas(q.c, XV_CONTAS_MAX);
  return nv_perfil_sessao_atual(p->sessao) && p->n == q.n && !memcmp(p->c, q.c, sizeof q.c);
}
static int preparoConsultar(const void *v, const char *id, const char *tipo, int (*cancelado)(void *), void *ctx,
                            OrigemAviso aviso, void *avisoU, Stream **saida) {
  const Preparo *p = v;
  (void)aviso; (void)avisoU;
  return buscar(p->c, p->n, p->sessao, id, tipo, cancelado, ctx, saida);
}
static void preparoLiberar(void *p) { free(p); }

void xtreamvod_ligar_aos_addons(void) {
  static const OrigemPreparoOps ops = { preparoCapturar, preparoAtual, preparoConsultar, preparoLiberar };
  addons_definir_origem_extra(origem, xtreamvod_ativo);
  addons_definir_origem_extra_preparo(origem, &ops);
  addons_origem_extra_de_reserva(origem);
  xtreamvod_definir_ocupado(player_aberto);
}
