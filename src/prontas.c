// Casa (2026-12-22): see prontas.h.
#include "prontas.h"
#include "ajustes.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "js.h"
#include "ondever.h"
#include "rede.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PR_ARQ      "prontas.txt"
#define PR_CAB      "prontas1"
#define PR_TMDB     "https://api.themoviedb.org/3"
#define PR_CADA_MS  3000u
#define PR_DIA_S    (24 * 3600)
#define PR_RETRY_MS (10u * 60u * 1000u)
#define PR_PAIS_MS  30000u   // how long to wait for the country before using the one of the language
#define PR_MIN      4        // fewer titles than this is not a row worth opening
#define PR_VOTOS    5        // TMDB is full of entries nobody has seen
#define PR_TEXTO    4096

// The subscription services, in the order the row shows them: the big ones first, then those of one country. `ids`
// are TMDB's provider ids, all the plans of the same service together (the first one present gives the icon). A
// service that TMDB does not list for the country is simply skipped; shops and "channels" inside other apps are left
// out on purpose. Checked against /watch/providers on 22/12/2026.
static const struct { const char *nome; int ids[4]; } SERVICOS[] = {
  { "Netflix",           { 8, 1796 } },
  { "Prime Video",       { 119, 9, 2100 } },
  { "Disney+",           { 337 } },
  { "HBO Max",           { 1899 } },
  { "Apple TV",          { 350 } },
  { "Paramount+",        { 531, 2303, 2616 } },
  { "NOW",               { 39 } },
  { "WOW",               { 30 } },
  { "Hulu",              { 15 } },
  { "Peacock",           { 386, 387 } },
  { "SkyShowtime",       { 1773 } },
  { "Movistar Plus+",    { 2241 } },
  { "Canal+",            { 381 } },
  { "RTL+",              { 2750 } },
  { "Joyn",              { 304, 421 } },
  { "Globoplay",         { 307 } },
  { "RaiPlay",           { 222 } },
  { "Mediaset Infinity", { 359 } },
  { "BBC iPlayer",       { 38 } },
  { "ITVX",              { 41 } },
  { "Channel 4",         { 103 } },
  { "Viaplay",           { 76 } },
  { "Videoland",         { 72 } },
  { "Crave",             { 230 } },
  { "Stan",              { 21 } },
  { "BINGE",             { 385 } },
  { "JioHotstar",        { 2336 } },
  { "U-NEXT",            { 84 } },
  { "Crunchyroll",       { 283 } },
  { "MUBI",              { 11 } },
};
#define PR_N ((int)(sizeof SERVICOS / sizeof *SERVICOS))

// What the worker hands over: text, the same that is kept on disk.
//   prontas1 IT 1797897600
//   8|340|253|/icon.png|/backdrop.jpg        first id | movies | series | icon | picture for the banner
static char prTexto[PR_TEXTO];
static pthread_mutex_t prTrava = PTHREAD_MUTEX_INITIALIZER;
static atomic_int prEstado;                // 0 idle, 1 working, 2 new text ready, 3 failed

typedef struct { char pais[3], chave[64]; } PrPedido;

static void idsDe(int s, char *dst, size_t n) {
  dst[0] = 0;
  for (int i = 0; i < 4 && SERVICOS[s].ids[i]; i++)
    snprintf(dst + strlen(dst), n - strlen(dst), "%s%d", i ? "|" : "", SERVICOS[s].ids[i]);
}

// -365 / 0 days from now, as TMDB writes dates.
static void diaDe(int dias, char dst[12]) {
  time_t t = time(NULL) + (time_t)dias * PR_DIA_S;
  struct tm tmv;
  dst[0] = 0;
  if (gmtime_r(&t, &tmv)) snprintf(dst, 12, "%04d-%02d-%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
}

// Icon of the first id of service `s` found in a /watch/providers answer. 0 = the service is not there.
static int iconeDe(const char *corpo, int s, char *dst, size_t n) {
  const char *fim = corpo + strlen(corpo);
  for (int i = 0; i < 4 && SERVICOS[s].ids[i]; i++)
    for (const char *p = js_array(corpo, fim, "results"); p; p = js_prox(js_fim(p))) {
      const char *f = js_fim(p);
      if ((int)js_num(p, f, "provider_id", 0) != SERVICOS[s].ids[i]) continue;
      if (!js_texto(p, f, "logo_path", dst, n) || dst[0] != '/') dst[0] = 0;
      return 1;
    }
  return 0;
}

// How many titles the folder's list has, and the first backdrop of it. -1 = the network failed.
static int contar(const PrPedido *q, int s, int tv, char *fundo, size_t n) {
  char url[700], ids[64], de[12], ate[12], *corpo;
  const char *fim, *campo = tv ? "first_air_date" : "primary_release_date";
  int total;
  idsDe(s, ids, sizeof ids); diaDe(-365, de); diaDe(0, ate);
  // Same query as fontesDaPasta(), so the count is that of the list that will open.
  snprintf(url, sizeof url, PR_TMDB "/discover/%s?api_key=%s&sort_by=popularity.desc&vote_count.gte=%d"
           "&watch_region=%s&with_watch_providers=%s&with_watch_monetization_types=flatrate|free|ads&%s.gte=%s&%s.lte=%s",
           tv ? "tv" : "movie", q->chave, PR_VOTOS, q->pais, ids, campo, de, campo, ate);
  corpo = rede_baixar(url, 15);
  if (!corpo) return -1;
  fim = corpo + strlen(corpo);
  total = strstr(corpo, "\"total_results\"") ? (int)js_num(corpo, fim, "total_results", 0) : -1;
  for (const char *p = js_array(corpo, fim, "results"); p && !fundo[0]; p = js_prox(js_fim(p)))
    if (!js_texto(p, js_fim(p), "backdrop_path", fundo, n) || fundo[0] != '/') fundo[0] = 0;
  free(corpo);
  return total;
}

static void *fio(void *arg) {
  PrPedido *q = arg;
  char url[256], novo[PR_TEXTO], *filmes, *series;
  int n = 0, ok;
  size_t u;
  snprintf(url, sizeof url, PR_TMDB "/watch/providers/movie?api_key=%s&watch_region=%s", q->chave, q->pais);
  filmes = rede_baixar(url, 15);
  snprintf(url, sizeof url, PR_TMDB "/watch/providers/tv?api_key=%s&watch_region=%s", q->chave, q->pais);
  series = rede_baixar(url, 15);
  ok = filmes && series && strstr(filmes, "\"results\"") && strstr(series, "\"results\"");
  u = (size_t)snprintf(novo, sizeof novo, "%s %s %ld\n", PR_CAB, q->pais, (long)time(NULL));
  for (int s = 0; ok && s < PR_N && n < PRONTAS_MAX; s++) {
    char icone[96] = "", fundo[96] = "";
    int nf, ns, k;
    if (!iconeDe(filmes, s, icone, sizeof icone) && !iconeDe(series, s, icone, sizeof icone)) continue;
    if (!icone[0]) continue;                 // without its icon the card would be a grey square
    nf = contar(q, s, 0, fundo, sizeof fundo);
    ns = nf < 0 ? -1 : contar(q, s, 1, fundo, sizeof fundo);
    if (nf < 0 || ns < 0) { ok = 0; break; }  // half a row would replace a whole one: better the old one
    if (nf < PR_MIN && ns < PR_MIN) continue;
    k = snprintf(novo + u, sizeof novo - u, "%d|%d|%d|%s|%s\n", SERVICOS[s].ids[0], nf, ns, icone, fundo);
    if (k < 0 || (size_t)k >= sizeof novo - u) { novo[u] = 0; break; }
    u += (size_t)k; n++;
  }
  free(filmes); free(series);
  printf("[prontas] country=%s services=%d %s\n", q->pais, n, ok ? "ok" : "failed");
  if (ok) {
    pthread_mutex_lock(&prTrava);
    memcpy(prTexto, novo, sizeof prTexto);
    pthread_mutex_unlock(&prTrava);
    dados_gravar_leve(PR_ARQ, novo);
  }
  free(q);
  atomic_store(&prEstado, ok ? 2 : 3);
  return NULL;
}

// Country and time of a kept text. 0 = not one of ours.
static int cabecalho(const char *t, char pais[3], long *quando) {
  char p[4] = "";
  long q = 0;
  if (!t || sscanf(t, PR_CAB " %3s %ld", p, &q) != 2 || strlen(p) != 2) return 0;
  memcpy(pais, p, 3); *quando = q;
  return 1;
}

// WHERE AN OFFICIAL CHART WOULD GO: one more ColSource in front of these, with its own `prov`.
static int fontesDaPasta(ColSource *f, int s, const char *pais, int nf, int ns) {
  char ids[64];
  int n = 0;
  idsDe(s, ids, sizeof ids);
  for (int tv = 0; tv < 2; tv++) {
    if ((tv ? ns : nf) < PR_MIN) continue;
    memset(&f[n], 0, sizeof f[n]);
    snprintf(f[n].prov, sizeof f[n].prov, "tmdb");
    snprintf(f[n].type, sizeof f[n].type, "%s", tv ? "series" : "movie");   // gives the tab its name
    snprintf(f[n].midia, sizeof f[n].midia, "%s", tv ? "TV" : "MOVIE");
    snprintf(f[n].ordenar, sizeof f[n].ordenar, "popularity.desc");
    // Dates in days from today: resolved when the page is asked for, so the source (and with it the Home's
    // signature) stays the same from one day to the next.
    snprintf(f[n].filtros, sizeof f[n].filtros,
             "{\"withWatchProviders\":\"%s\",\"watchRegion\":\"%s\",\"watchMonetization\":\"flatrate|free|ads\","
             "\"releaseDateGte\":\"-365d\",\"releaseDateLte\":\"-0d\",\"voteCountGte\":%d}", ids, pais, PR_VOTOS);
    n++;
  }
  return n;
}

int prontas_montar(const char *texto, ColFolder *pastas, ColSource *fontes, int max) {
  char pais[3];
  long quando;
  const char *l;
  int n = 0;
  if (!cabecalho(texto, pais, &quando)) return 0;
  for (l = strchr(texto, '\n'); l && l[1] && n < max; l = strchr(l + 1, '\n')) {
    int id = 0, nf = 0, ns = 0, s;
    char icone[96] = "", fundo[96] = "";
    ColFolder *v = &pastas[n];
    if (sscanf(l + 1, "%d|%d|%d|%95[^|\n]|%95[^|\n]", &id, &nf, &ns, icone, fundo) < 4 || icone[0] != '/') continue;
    for (s = 0; s < PR_N && SERVICOS[s].ids[0] != id; s++) {}
    if (s == PR_N) continue;
    memset(v, 0, sizeof *v);
    v->sources = fontes + n * 2;
    v->nSources = fontesDaPasta(v->sources, s, pais, nf, ns);
    if (!v->nSources) continue;
    v->forma = COL_FORMA_QUADRADO;           // the icon is square, and fills the card
    snprintf(v->id, sizeof v->id, "pronta_%d", id);
    snprintf(v->title, sizeof v->title, "%s", SERVICOS[s].nome);
    snprintf(v->group, sizeof v->group, "%s", i18n("Populares agora"));
    snprintf(v->groupId, sizeof v->groupId, "%s", PRONTAS_GRUPO_ID);
    snprintf(v->cover, sizeof v->cover, "https://image.tmdb.org/t/p/w500%s", icone);
    if (fundo[0] == '/') snprintf(v->hero, sizeof v->hero, "https://image.tmdb.org/t/p/w1280%s", fundo);
    n++;
  }
  return n;
}

// ---------------------------------------------------------------- main thread

static char prNoAr[PR_TEXTO];               // text of what is published; "" = nothing
static char prTitulo[64];                   // the row's name it was published with

static void publicar(const char *texto) {
  static ColFolder pastas[PRONTAS_MAX];
  static ColSource fontes[PRONTAS_MAX * 2];
  const char *corpo = strchr(texto, '\n'), *antes = strchr(prNoAr, '\n');
  int n = texto[0] ? prontas_montar(texto, pastas, fontes, PRONTAS_MAX) : 0;
  // Same folders as before (only the hour in the first line changed): the Home is not touched.
  int igual = corpo && antes && !strcmp(corpo, antes) && !strncmp(texto, prNoAr, sizeof PR_CAB + 2) &&
              !strcmp(prTitulo, i18n("Populares agora"));
  if (texto != prNoAr) snprintf(prNoAr, sizeof prNoAr, "%s", texto);
  if (igual) return;
  snprintf(prTitulo, sizeof prTitulo, "%s", i18n("Populares agora"));
  col_prontas_definir(pastas, n);
  printf("[prontas] row with %d folders\n", n);
}

static int ligadas(void) { return ajustes_populares() && ajustes_tmdb_ligado(); }

// Without asking for the TMDB key: at startup and right after a profile change the key is not loaded yet, and the first
// Home reconciles the rows (fil_colecoes_reconciliar) right away. A row that is missing then loses its place for good.
void prontas_iniciar(void) {
  char *t, pais[3];
  long quando;
  if (!ligadas()) {
    if (prNoAr[0]) { col_prontas_definir(NULL, 0); prNoAr[0] = 0; }   // the profile just opened does not use it
    return;
  }
  if (prNoAr[0]) return;
  t = dados_ler(PR_ARQ);
  if (cabecalho(t, pais, &quando) && strlen(t) < sizeof prNoAr) publicar(t);
  free(t);
}

void prontas_passo(Uint32 agora) {
  static Uint32 ultimo, falhou, semPais;
  static int lido;                           // the kept text was already looked for
  char pais[3] = "", temPais[3] = "";
  long quando = 0, t;
  int e;
  if (ultimo && agora - ultimo < PR_CADA_MS) return;
  ultimo = agora ? agora : 1;
  // The same gate as every other TMDB source: with the integration off the folders could not open.
  if (!ligadas()) { prontas_iniciar(); lido = 0; return; }
  e = atomic_load(&prEstado);
  if (e == 1) return;
  if (e == 2) {
    static char novo[PR_TEXTO];
    pthread_mutex_lock(&prTrava);
    memcpy(novo, prTexto, sizeof novo);
    pthread_mutex_unlock(&prTrava);
    atomic_store(&prEstado, 0);
    falhou = 0;
    publicar(novo);
    return;
  }
  if (e == 3) { atomic_store(&prEstado, 0); falhou = agora ? agora : 1; return; }
  if (!prNoAr[0] && !lido) { lido = 1; prontas_iniciar(); }   // turned on now: what was kept, at once
  if (prNoAr[0] && strcmp(prTitulo, i18n("Populares agora"))) publicar(prNoAr);   // the language changed
  if (!desc_chave_tmdb()[0]) return;   // the kept row stays; a key that is late or missing only stops the update
  ondever_pais(pais, sizeof pais);
  t = (long)time(NULL);
  cabecalho(prNoAr, temPais, &quando);
  // Until the network says where the TV is, the country is a guess from the language: it never replaces a row of
  // another country, and with no row yet it is used only after waiting for the answer.
  if (!ondever_pais_certo()) {
    if (!semPais) semPais = ultimo;
    if (prNoAr[0] ? strcmp(pais, temPais) != 0 : agora - semPais < PR_PAIS_MS) return;
  }
  if (prNoAr[0] && !strcmp(pais, temPais) && t >= quando && t - quando < PR_DIA_S) return;
  if (falhou && agora - falhou < PR_RETRY_MS) return;
  { PrPedido *q = calloc(1, sizeof *q);
    pthread_t f;
    if (!q) return;
    memcpy(q->pais, pais, sizeof q->pais);
    snprintf(q->chave, sizeof q->chave, "%s", desc_chave_tmdb());
    atomic_store(&prEstado, 1);
    if (pthread_create(&f, NULL, fio, q) == 0) pthread_detach(f);
    else { free(q); atomic_store(&prEstado, 3); } }
}
