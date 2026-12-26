// Casa (2026-12-22): see apptitolo.h.
#include "apptitolo.h"
#include "descoberta.h"   /* desc_chave_tmdb_reserva */
#include "js.h"
#include "rede.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// The four packages on the Mi Box declare these addresses (dumpsys package, 22/12/2026). For Netflix it is /title/
// and never /watch/, which starts playing. HBO Max is out: the ids Wikidata has are of the old app.
static const struct { const char *chave, *prop[2], *url[2]; } SERV[] = {   // [0] film, [1] series
  { "netflix",    { "P1874", "P1874" }, { "https://www.netflix.com/title/%s", "https://www.netflix.com/title/%s" } },
  { "disneyplus", { "P7595", "P7596" }, { "https://www.disneyplus.com/movies/wd/%s", "https://www.disneyplus.com/series/wp/%s" } },
  { "primevideo", { "P8055", "P8055" }, { "https://watch.amazon.com/detail?asin=%s", "https://watch.amazon.com/detail?asin=%s" } },
  { "appletv",    { "P9586", "P9751" }, { "https://tv.apple.com/movie/%s", "https://tv.apple.com/show/%s" } },
};
#define N_SERV ((int)(sizeof SERV / sizeof SERV[0]))
#define ID_MAX 64
#define VALE_S 3600      // an answer, even "no id"
#define FALHA_S 300      // a network failure is tried again after this

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  long tmdb; int serie; unsigned ger;
  int pedidos, prontos;          // one bit per service
  time_t vence[N_SERV];
  char id[N_SERV][ID_MAX];
  int fio;                       // a thread is running
} T;

// The id goes into an address handed to another app: letters, digits, '.', '_' and '-' only.
static int idValido(const char *s) {
  if (!*s) return 0;
  for (; *s; s++)
    if (!isalnum((unsigned char)*s) && *s != '.' && *s != '_' && *s != '-') return 0;
  return 1;
}

int apptitolo_id(const char *json, const char *prop, char *dst, unsigned tam) {
  const char *p = json ? js_array(json, NULL, prop) : NULL;
  int achou = 0;
  if (!dst || !tam) return 0;
  dst[0] = 0;
  while (p) {
    const char *f = js_fim(p);
    char v[ID_MAX + 8] = "", rank[16] = "", tipo[16] = "";
    if (!f) break;
    js_texto(p, f, "rank", rank, sizeof rank);
    // "somevalue" and "novalue" carry no id of their own: the first "value" would be one of the references.
    js_texto(p, f, "snaktype", tipo, sizeof tipo);
    if (!strcmp(tipo, "value")) js_texto(p, f, "value", v, sizeof v);
    // Several ids are the same title in other regions: the preferred one, else the first.
    if (strcmp(rank, "deprecated") && strlen(v) < ID_MAX && strlen(v) < tam && idValido(v) &&
        (!achou || !strcmp(rank, "preferred"))) {
      snprintf(dst, tam, "%s", v);
      achou = 1;
      if (!strcmp(rank, "preferred")) break;
    }
    p = js_prox(f);
  }
  return achou;
}

// The Wikidata item of the title ("Q117425241"). 1 = the answer came (q empty when TMDB has none).
static int itemWikidata(long tmdb, int serie, char *q, unsigned tam) {
  const char *chave = desc_chave_tmdb_reserva();
  char url[256], *corpo;
  q[0] = 0;
  if (!chave || !chave[0]) return 0;
  snprintf(url, sizeof url, "https://api.themoviedb.org/3/%s/%ld/external_ids?api_key=%s", serie ? "tv" : "movie", tmdb, chave);
  corpo = rede_baixar(url, 12);
  if (!corpo) return 0;
  js_texto(corpo, NULL, "wikidata_id", q, tam);
  if (q[0] != 'Q' || !idValido(q)) q[0] = 0;
  free(corpo);
  return 1;
}

// One thread serves every request: it takes the title and the service of the moment on each turn, so changing title
// while it works needs no second one.
static void *fio(void *u) {
  char q[24] = "";
  unsigned qGer = 0;
  int qOk = 0;
  (void)u;
  for (;;) {
    char id[ID_MAX] = "";
    long tmdb;
    int serie, s, ok;
    unsigned ger;
    pthread_mutex_lock(&trava);
    for (s = 0; s < N_SERV && !(T.pedidos & ~T.prontos & (1 << s)); s++) {}
    if (s == N_SERV) { T.fio = 0; pthread_mutex_unlock(&trava); return NULL; }
    tmdb = T.tmdb; serie = T.serie; ger = T.ger;
    pthread_mutex_unlock(&trava);

    if (!qOk || qGer != ger) { qOk = itemWikidata(tmdb, serie, q, sizeof q); qGer = ger; }
    ok = qOk;
    if (q[0]) {
      char url[200], *corpo;
      snprintf(url, sizeof url, "https://www.wikidata.org/w/api.php?action=wbgetclaims&entity=%s&property=%s&format=json", q, SERV[s].prop[serie]);
      corpo = rede_baixar(url, 12);
      // An error (rate limit) comes with status 200 and no "claims".
      ok = corpo && strstr(corpo, "\"claims\"") != NULL;
      if (ok) apptitolo_id(corpo, SERV[s].prop[serie], id, sizeof id);
      free(corpo);
    }
    pthread_mutex_lock(&trava);
    if (ger == T.ger) {
      snprintf(T.id[s], sizeof T.id[s], "%s", id);
      T.vence[s] = time(NULL) + (ok ? VALE_S : FALHA_S);
      T.prontos |= 1 << s;
    }
    pthread_mutex_unlock(&trava);
    printf("[apptitolo] %s tmdb=%ld: %s\n", SERV[s].chave, tmdb, id[0] ? id : ok ? "no id" : "failed");
    fflush(stdout);
  }
}

int apptitolo_link(const char *servico, long tmdb, int serie, char *dst, unsigned tam) {
  int s, ok = 0, criar = 0;
  serie = serie != 0;
  if (!servico || tmdb <= 0 || !dst || !tam) return 0;
  dst[0] = 0;
  for (s = 0; s < N_SERV && strcmp(SERV[s].chave, servico); s++) {}
  if (s == N_SERV) return 0;
  pthread_mutex_lock(&trava);
  if (T.tmdb != tmdb || T.serie != serie) {
    T.tmdb = tmdb; T.serie = serie; T.ger++;
    T.pedidos = T.prontos = 0;
  }
  // A missing id is asked again past its time; a known one does not change.
  if ((T.prontos & (1 << s)) && time(NULL) >= T.vence[s] && !T.id[s][0]) T.prontos &= ~(1 << s);
  if (T.prontos & (1 << s)) {
    if (T.id[s][0]) {
      int n = snprintf(dst, tam, SERV[s].url[serie], T.id[s]);
      ok = n > 0 && (unsigned)n < tam;
      if (!ok) dst[0] = 0;
    }
  } else {
    T.pedidos |= 1 << s;
    if (!T.fio) T.fio = criar = 1;
  }
  pthread_mutex_unlock(&trava);
  if (criar) {
    pthread_t t;
    if (pthread_create(&t, NULL, fio, NULL) == 0) pthread_detach(t);
    else {
      pthread_mutex_lock(&trava);
      T.fio = 0; T.id[s][0] = 0; T.vence[s] = time(NULL) + FALHA_S; T.prontos |= 1 << s;
      pthread_mutex_unlock(&trava);
    }
  }
  return ok;
}
