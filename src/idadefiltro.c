// Casa (2026-12-27): R81, see idadefiltro.h.
#include "idadefiltro.h"
#include "dados.h"
#include "descoberta.h"
#include "js.h"
#include "perfilinfantil.h"
#include "rede.h"
#include "seloidade.h"
#include "trakt.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#define IF_VAGAS 16384u           // power of two
#define IF_CHEIA 12000            // above this the older half goes
#define IF_FILA  4096u            // power of two
#define IF_FIOS  2
#define IF_LOTE_MS 2000
#define IF_DIA 86400L
#define IF_VALE_COM (180L * IF_DIA)   // a rated title
#define IF_VALE_SEM (14L * IF_DIA)    // nobody rated it yet: worth asking again
#define IF_RETENTA 60L                // no network
static const char ARQ[] = "idades.txt";

enum { E_VAZIO = 0, E_PEDIDO, E_FEITO, E_FALHOU };
typedef struct {
  char id[20];
  unsigned t;          // when it was answered (or failed), in seconds
  signed char idade;   // -1 = no rating
  unsigned char serie, familia, estado, naFila;
} Vaga;
typedef struct { char id[20]; int serie; } Pedido;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  cv = PTHREAD_COND_INITIALIZER;
static Vaga *tab;
static int nTab;
static Pedido fila[IF_FILA];
static unsigned filaIni, filaFim;   // free running
#ifndef IDADEF_TESTE
static int fios;
#endif
static int voando, mudou, novas, sujo;   // novas: answers since the last step, whatever they said
static unsigned rev;
static long long revMs, falhaMs, falhaUltMs;   // when the first and the last of the pending failures happened (falhaMs 0 = none)

static long long agoraMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}
static void falhar(void) { falhaUltMs = agoraMs(); if (!falhaMs) falhaMs = falhaUltMs; }

// --- pure parts ----------------------------------------------------------------
int idadef_chave(const char *id, char *dst, unsigned cap) {
  const char *p, *pre;
  unsigned n = 0, k;
  if (cap) dst[0] = 0;
  if (!id || cap < 8) return 0;
  if (id[0] == 't' && id[1] == 't' && isdigit((unsigned char)id[2])) { pre = "tt"; p = id + 2; }
  else if (!strncmp(id, "tmdb:", 5)) {
    pre = "tmdb:"; p = id + 5;
    while (*p && !isdigit((unsigned char)*p)) p++;
    if (!*p) return 0;
  } else return 0;
  while (isdigit((unsigned char)p[n])) n++;
  k = (unsigned)strlen(pre);
  if (k + n >= cap) return 0;
  memcpy(dst, pre, k); memcpy(dst + k, p, n); dst[k + n] = 0;
  return 1;
}

int idadef_trakt(const char *corpo, int *familia) {
  char cert[16] = "";
  const char *g, *f;
  *familia = 0;
  if (!corpo) return -1;
  js_texto_raiz(corpo, "certification", cert, sizeof cert);
  g = strstr(corpo, "\"genres\"");
  f = g ? strchr(g, ']') : NULL;
  if (f) {
    const char *a = strstr(g, "\"children\""), *b = strstr(g, "\"family\"");
    if (a && a < f) *familia |= 2;
    if (b && b < f) *familia |= 1;
  }
  return seloidade_idade(cert, "US");
}

int idadef_tmdb(const char *corpo, int serie, const char *regiao, int *familia) {
  const char *fim, *res = NULL, *g, *p;
  int lo = -1, us = -1, maior = -1;
  *familia = 0;
  if (!corpo) return -1;
  fim = corpo + strlen(corpo);
  p = strstr(corpo, "\"adult\"");
  if (p) {
    for (p += 7; *p == ':' || *p == ' '; p++) ;
    if (!strncmp(p, "true", 4)) return 18;
  }
  for (g = js_array(corpo, fim, "genres"); g; g = js_prox(js_fim(g))) {
    int id = (int)js_num(g, js_fim(g), "id", 0.0);
    if (id == 10751) *familia |= 1;
    if (id == 10762) *familia |= 2;
  }
  p = strstr(corpo, serie ? "\"content_ratings\"" : "\"release_dates\"");
  if (p) p = strchr(p, '{');
  if (p) res = js_array(p, js_fim(p), "results");
  for (; res; res = js_prox(js_fim(res))) {
    const char *rf = js_fim(res);
    char pais[8] = "", c[16] = "";
    int v = -1;
    js_texto(res, rf, "iso_3166_1", pais, sizeof pais);
    if (serie) { js_texto(res, rf, "rating", c, sizeof c); v = seloidade_idade(c, pais); }
    else {
      const char *d = js_array(res, rf, "release_dates");
      for (; d; d = js_prox(js_fim(d))) {   // several cuts of a film: the strictest
        int i;
        c[0] = 0;
        js_texto(d, js_fim(d), "certification", c, sizeof c);
        i = seloidade_idade(c, pais);
        if (i > v) v = i;
      }
    }
    if (v < 0) continue;
    if (regiao && regiao[0] && !strcmp(pais, regiao)) lo = v;
    if (!strcmp(pais, "US")) us = v;
    if (v > maior) maior = v;
  }
  return lo >= 0 ? lo : us >= 0 ? us : maior;
}

static int temPalavra(const char *s, const char *chave) {
  size_t n = strlen(chave);
  const int c = tolower((unsigned char)chave[0]);
  for (; s && *s; s++) if (tolower((unsigned char)*s) == c && !strncasecmp(s, chave, n)) return 1;
  return 0;
}
int idadef_canal_adulto(const char *titulo, const char *grupo) {
  static const char *const P[] = { "xxx", "adult", "18+", "+18", "porn", "erotic", "erotik",
    "playboy", "hustler", "brazzers", "dorcel", "penthouse", "\xd0\xb2\xd0\xb7\xd1\x80\xd0\xbe\xd1\x81\xd0\xbb", "\xd0\x92\xd0\xb7\xd1\x80\xd0\xbe\xd1\x81\xd0\xbb", "\xd0\x92\xd0\x97\xd0\xa0\xd0\x9e\xd0\xa1\xd0\x9b" };   // "for adults" in Russian, in the three ways it is written
  size_t i;
  for (i = 0; i < sizeof P / sizeof P[0]; i++)
    if (temPalavra(titulo, P[i]) || temPalavra(grupo, P[i])) return 1;
  return 0;
}

// --- the table (always under the lock) -------------------------------------------
static unsigned hashDe(const char *id, int serie) {
  unsigned h = serie ? 2166136261u : 84696351u;
  for (; *id; id++) h = (h ^ (unsigned char)*id) * 16777619u;
  return h ^ (h >> 15);
}
static Vaga *achar(const char *id, int serie, int criar) {
  unsigned i;
  if (!tab) return NULL;
  for (i = hashDe(id, serie) & (IF_VAGAS - 1);; i = (i + 1) & (IF_VAGAS - 1)) {
    Vaga *v = &tab[i];
    if (!v->id[0]) {
      if (!criar) return NULL;
      snprintf(v->id, sizeof v->id, "%s", id);
      v->serie = serie ? 1 : 0; v->idade = -1; nTab++;
      return v;
    }
    if (v->serie == (serie ? 1 : 0) && !strcmp(v->id, id)) return v;
  }
}
static int cmpT(const void *a, const void *b) {
  unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
  return x < y ? -1 : x > y;
}
// Too many titles: the half answered longest ago leaves (it is asked for again if it comes back on screen).
static void podar(void) {
  Vaga *velha = tab, *nova;
  unsigned *t, i, n = 0, corte;
  if (nTab < IF_CHEIA) return;
  nova = calloc(IF_VAGAS, sizeof *nova);
  t = malloc((size_t)nTab * sizeof *t);
  if (!nova || !t) { free(nova); free(t); return; }
  for (i = 0; i < IF_VAGAS; i++) if (velha[i].id[0]) t[n++] = velha[i].t;
  qsort(t, n, sizeof *t, cmpT);
  corte = t[n / 2];
  tab = nova; nTab = 0;
  for (i = 0; i < IF_VAGAS; i++)
    if (velha[i].id[0] && (velha[i].naFila || velha[i].t > corte)) *achar(velha[i].id, velha[i].serie, 1) = velha[i];
  free(velha); free(t);
}
static void ler(void) {
  char *txt, *p;
  if (tab) return;
  tab = calloc(IF_VAGAS, sizeof *tab);
  if (!tab) return;
  txt = dados_ler(ARQ);
  for (p = txt; p && *p && nTab < IF_CHEIA;) {
    char id[20], tipo;
    int idade, fam, k = 0;
    unsigned t;
    if (sscanf(p, "%19s %c %d %d %u%n", id, &tipo, &idade, &fam, &t, &k) == 5 && k > 0) {
      Vaga *v = achar(id, tipo == 's', 1);
      v->idade = (signed char)(idade < -1 ? -1 : idade > 21 ? 21 : idade);
      v->familia = (unsigned char)fam; v->t = t; v->estado = E_FEITO;
    }
    p = strchr(p, '\n');
    if (p) p++;
  }
  free(txt);
}
// Returns the text to write (freed by the caller): the disk is not touched under the lock.
static char *texto(void) {
  size_t cap = (size_t)(nTab + 1) * 48, n = 0;
  char *b = malloc(cap);
  unsigned i;
  if (!b) return NULL;
  b[0] = 0;
  for (i = 0; i < IF_VAGAS; i++) {
    const Vaga *v = &tab[i];
    if (!v->id[0] || v->estado != E_FEITO || n + 48 >= cap) continue;
    n += (size_t)snprintf(b + n, cap - n, "%s %c %d %d %u\n", v->id, v->serie ? 's' : 'm', v->idade, v->familia, v->t);
  }
  return b;
}
static int visivel(const Vaga *v) {
  if (v->idade >= 0) return v->idade < IDADEF_CORTE;
  // Nobody rated it. "Family" on a series also means dramas about a family: a series needs the children's genre.
  return v->serie ? (v->familia & 2) != 0 : v->familia != 0;
}
static void responder(const char *id, int serie, int idade, int familia, int falhou) {
  char k[20];
  Vaga *v;
  int antes;
  if (!idadef_chave(id, k, sizeof k)) return;
  v = achar(k, serie, 1);
  if (!v) return;
  antes = v->estado == E_FEITO && visivel(v);
  v->naFila = 0;
  v->t = (unsigned)time(NULL);
  if (falhou) falhar();
  if (falhou) { if (v->estado != E_FEITO) v->estado = E_FALHOU; return; }   // an old answer is better than none
  v->estado = E_FEITO; v->idade = (signed char)idade; v->familia = (unsigned char)familia;
  sujo++; novas = 1;
  if (visivel(v) != antes) mudou = 1;
}

// --- the network -------------------------------------------------------------------
// 1 = answered (even "not there"), 0 = try again later.
static int serviu(int status) { return (status >= 200 && status < 300) || status == 404; }

static int buscar(const Pedido *p, int *idade, int *familia, char *outro, size_t nOutro) {
  char url[400], chave[140], tk[140], regiao[4] = "";
  const char *cab[3], *li, *h;
  char *corpo;
  long tmdb = !strncmp(p->id, "tmdb:", 5) ? atol(p->id + 5) : 0;
  int st = 0, fam = 0, respostas = 0, falhas = 0;
  *idade = -1; *familia = 0; outro[0] = 0;
  if (!tmdb && trakt_cabecalhos_publicos(cab, chave, sizeof chave)) {
    snprintf(url, sizeof url, "https://api.trakt.tv/%s/%s?extended=full", p->serie ? "shows" : "movies", p->id);
    corpo = rede_baixar_st(url, 8, cab, &st);
    if (corpo && serviu(st)) {
      respostas++;
      if (st != 404) {
        const char *ids = strstr(corpo, "\"ids\"");
        *idade = idadef_trakt(corpo, familia);
        if (ids) tmdb = (long)js_num(ids, strchr(ids, '}'), "tmdb", 0.0);
        if (tmdb > 0) snprintf(outro, nOutro, "tmdb:%ld", tmdb);
      }
    } else falhas++;
    free(corpo);
    if (*idade >= 0) return 1;
  }
  snprintf(tk, sizeof tk, "%s", desc_chave_tmdb());
  if (tk[0]) {
    li = desc_tmdb_idioma(); h = li ? strchr(li, '-') : NULL;
    if (h && h[1] && h[2]) { regiao[0] = h[1]; regiao[1] = h[2]; regiao[2] = 0; }
    if (!tmdb) {
      snprintf(url, sizeof url, "https://api.themoviedb.org/3/find/%s?api_key=%s&external_source=imdb_id", p->id, tk);
      corpo = rede_baixar_st(url, 8, NULL, &st);
      if (corpo && serviu(st)) {
        const char *v = js_array(corpo, NULL, p->serie ? "tv_results" : "movie_results");
        respostas++;
        if (v) tmdb = (long)js_num(v, js_fim(v), "id", 0.0);
      } else falhas++;
      free(corpo);
    }
    if (tmdb > 0) {
      snprintf(url, sizeof url, "https://api.themoviedb.org/3/%s/%ld?api_key=%s&append_to_response=%s", p->serie ? "tv" : "movie",
               tmdb, tk, p->serie ? "content_ratings,external_ids" : "release_dates");
      corpo = rede_baixar_st(url, 8, NULL, &st);
      if (corpo && serviu(st)) {
        respostas++;
        if (st != 404) {
          *idade = idadef_tmdb(corpo, p->serie, regiao, &fam);
          *familia |= fam;
          if (p->id[0] == 't' && p->id[1] == 't') snprintf(outro, nOutro, "tmdb:%ld", tmdb);
          else js_texto(corpo, NULL, "imdb_id", outro, nOutro);
        }
      } else falhas++;
      free(corpo);
    }
  }
  // One of the two did not answer and the other knows nothing: not known, not "unrated".
  return respostas > 0 && (*idade >= 0 || !falhas);
}

static void *laco(void *ignorado) {
  (void)ignorado;
  for (;;) {
    Pedido p;
    char outro[24], *gravar = NULL;
    int idade, familia, ok;
    pthread_mutex_lock(&trava);
    while (filaIni == filaFim) pthread_cond_wait(&cv, &trava);
    p = fila[filaIni++ & (IF_FILA - 1)];
    if (!idadef_ativo()) {   // another profile now: the rest is not needed
      Vaga *v = achar(p.id, p.serie, 0);
      if (v) { v->naFila = 0; if (v->estado == E_PEDIDO) v->estado = E_FALHOU; v->t = 0; }
      pthread_mutex_unlock(&trava);
      continue;
    }
    voando++;
    pthread_mutex_unlock(&trava);
    ok = buscar(&p, &idade, &familia, outro, sizeof outro);
    pthread_mutex_lock(&trava);
    voando--;
    responder(p.id, p.serie, idade, familia, !ok);
    if (ok && outro[0]) responder(outro, p.serie, idade, familia, 0);   // the page opens under the other id
    if (sujo && (sujo >= 200 || (filaIni == filaFim && !voando))) { sujo = 0; gravar = texto(); }
    pthread_mutex_unlock(&trava);
    if (gravar) { dados_gravar_leve(ARQ, gravar); free(gravar); }
    if (!ok) { struct timespec d = { 0, 300000000 }; nanosleep(&d, NULL); }   // no network: not a storm of failures
  }
  return NULL;
}

static void pedir(Vaga *v) {
  if (v->naFila) return;
  if (filaFim - filaIni >= IF_FILA) { falhar(); return; }   // full: like a failure, asked for again later
#ifndef IDADEF_TESTE
  while (fios < IF_FIOS) {
    pthread_t t;
    if (pthread_create(&t, NULL, laco, NULL)) break;
    pthread_detach(t);
    fios++;
  }
  if (!fios) return;
#endif
  snprintf(fila[filaFim & (IF_FILA - 1)].id, sizeof fila[0].id, "%s", v->id);
  fila[filaFim++ & (IF_FILA - 1)].serie = v->serie;
  v->naFila = 1;
  if (v->estado == E_VAZIO || v->estado == E_FALHOU) v->estado = E_PEDIDO;
  pthread_cond_signal(&cv);
}

// --- what the screens ask ------------------------------------------------------------
int idadef_ativo(void) { return perfil_infantil_ativo(); }

static IdadefEstado estadoDe(const char *id, int serie) {
  char k[20];
  IdadefEstado r = IDADEF_ESPERA;
  const unsigned t = (unsigned)time(NULL);
  Vaga *v;
  if (!idadef_chave(id, k, sizeof k)) return IDADEF_OCULTO;
  pthread_mutex_lock(&trava);
  ler();
  if (nTab >= IF_CHEIA) podar();
  v = achar(k, serie, 1);
  if (!v) { pthread_mutex_unlock(&trava); return IDADEF_OCULTO; }
  if (v->estado == E_FEITO) {
    r = visivel(v) ? IDADEF_VISIVEL : IDADEF_OCULTO;
    // Old: asked for again, and what was known holds meanwhile. (A clock that is behind, as at start-up, asks for nothing.)
    if (t > v->t && (long)(t - v->t) > (v->idade >= 0 ? IF_VALE_COM : IF_VALE_SEM)) pedir(v);
  } else if (v->estado == E_VAZIO || (v->estado == E_FALHOU && (t < v->t || (long)(t - v->t) >= IF_RETENTA))) pedir(v);
  else if (v->estado == E_FALHOU) r = IDADEF_OCULTO;
  pthread_mutex_unlock(&trava);
  return r;
}

IdadefEstado idadef_estado(const CatItem *it) {
  static const char *const VIVO[] = { "channel", "tv", "channels", "live", "iptv", "events" };
  char k[20];
  int i;
  if (!it || !idadef_ativo()) return IDADEF_VISIVEL;
  if (!idadef_chave(it->imdb, k, sizeof k)) {
    for (i = 0; i < (int)(sizeof VIVO / sizeof VIVO[0]); i++)
      if (!strcmp(it->tipo, VIVO[i])) return idadef_canal_adulto(it->titulo, it->genero) ? IDADEF_OCULTO : IDADEF_VISIVEL;
  }
  // The rating the list itself brought (a media server does). A bare "14" is the one the app used to invent (#243), and a
  // bare "A" is "for all" in one country and "adults" in another: neither says anything.
  if (it->classificacao[0] && strcmp(it->classificacao, "14") && strcmp(it->classificacao, "A")) {
    int idade = seloidade_idade(it->classificacao, NULL);
    if (idade >= 0) return idade < IDADEF_CORTE ? IDADEF_VISIVEL : IDADEF_OCULTO;
  }
  return estadoDe(it->imdb, strcmp(it->tipo, "movie") != 0);
}
int idadef_oculto(const CatItem *it) { return idadef_estado(it) != IDADEF_VISIVEL; }
int idadef_oculto_id(const char *id, int serie) {
  return idadef_ativo() && estadoDe(id, serie) != IDADEF_VISIVEL;
}
int idadef_espera_id(const char *id, int serie) { return idadef_ativo() && estadoDe(id, serie) == IDADEF_ESPERA; }

int idadef_chegando(void) {
  int r;
  if (!idadef_ativo()) return 0;
  pthread_mutex_lock(&trava);
  r = filaIni != filaFim || voando || mudou || novas;
  pthread_mutex_unlock(&trava);
  return r;
}

unsigned idadef_revisao(void) {
  unsigned r;
  long long t;
  if (!idadef_ativo()) return 0;
  t = agoraMs();
  pthread_mutex_lock(&trava);
  // With the queue empty any answer counts: a list where everything was hidden must know that nothing is on its way any more.
  { const int vazia = filaIni == filaFim && !voando;
    if ((mudou && (t - revMs >= IF_LOTE_MS || vazia)) || (novas && vazia)) { mudou = novas = 0; rev++; revMs = t; } }
  // The lists ask when they are built: after a failure they are built once more, or a title would stay hidden for good.
  // The ones that failed later than the first are not old enough yet: another step waits for them.
  if (falhaMs && t - falhaMs >= (IF_RETENTA + 1) * 1000) { falhaMs = falhaUltMs > falhaMs ? falhaUltMs : 0; rev++; }
  r = rev + 1u;
  pthread_mutex_unlock(&trava);
  return r;
}

#ifdef IDADEF_TESTE
void idadef_teste_falha(long haMs) {   // a failure that happened haMs ago
  pthread_mutex_lock(&trava);
  falhar();
  if (falhaMs == falhaUltMs) falhaMs -= haMs;
  falhaUltMs -= haMs;
  pthread_mutex_unlock(&trava);
}
void idadef_teste_por(const char *id, int serie, int idade, int familia) {
  pthread_mutex_lock(&trava);
  ler();
  responder(id, serie, idade, familia, 0);
  pthread_mutex_unlock(&trava);
}
#endif
