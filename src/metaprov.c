#include "metaprov.h"
#include "ajustes.h"
#include "rede.h"
#include "marco.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

// After a NETWORK failure (no response or 5xx) Nuvio rests for one minute: without this,
// each title card would wait 5 s before going to Cinemeta, and Continue Watching (several
// requests in parallel) would be 5 s slower per request. 404/invalid JSON do NOT count:
// an unknown id is not a provider that is down.
static pthread_mutex_t pausaTrava = PTHREAD_MUTEX_INITIALIZER;
static time_t pausaAte;
// Casa (2026-12-27): the pause alone gave the wait back every minute: on the Mi Box each title opened after it lost 3 s to
// a catalogue that was not answering, and the cast showed up 4 s after the page. After a failure Nuvio is "in doubt" until
// it has answered METAPROV_FIDUCIA times in a row: meanwhile Cinemeta is asked at the same time and whoever is valid first
// wins. nuvioDubbio = answers still missing; 0 = trusted, one request only, as always. sondaViva: one probe at a time.
static int nuvioDubbio, sondaViva;

static int nuvioPausado(void) {
  int p;
  pthread_mutex_lock(&pausaTrava);
  p = pausaAte && time(NULL) < pausaAte;
  pthread_mutex_unlock(&pausaTrava);
  return p;
}
static void nuvioPausar(void) {
  pthread_mutex_lock(&pausaTrava);
  pausaAte = time(NULL) + METAPROV_PAUSA_S;
  nuvioDubbio = METAPROV_FIDUCIA;
  pthread_mutex_unlock(&pausaTrava);
}
static void nuvioRispose(void) {
  pthread_mutex_lock(&pausaTrava);
  if (nuvioDubbio > 0) nuvioDubbio--;
  pthread_mutex_unlock(&pausaTrava);
}
static int nuvioInDubbio(void) {
  int d;
  pthread_mutex_lock(&pausaTrava);
  d = nuvioDubbio > 0;
  pthread_mutex_unlock(&pausaTrava);
  return d;
}
void metaprov_zerar_pausa(void) {
  pthread_mutex_lock(&pausaTrava);
  pausaAte = 0;
  nuvioDubbio = 0;
  pthread_mutex_unlock(&pausaTrava);
}

// rede_baixar delivers NULL for everything that is not 2xx, so here "no body" = st 0,
// which pauses Nuvio. That is why only the id that its manifest declares (idDoNuvio) goes
// to Nuvio: an unknown "tt..." id returns 200 with {"meta":{}} (measured), and a "kitsu:"/
// "mal:" anime id does not even leave here, since a 404 from it would pause the provider
// for one minute for everyone.
char *metaprov_get_rede(const char *url, int seg, int *st, void *ctx) {
  Uint32 desde = SDL_GetTicks();
  char msg[240];
  const char *host = strstr(url, "://");
  host = host ? host + 3 : "local";
  size_t nHost = strcspn(host, "/?#");
  const char *at = memchr(host, '@', nHost);
  if (at) { nHost -= (size_t)(at + 1 - host); host = at + 1; }
  char *c = rede_baixar(url, seg);
  (void)ctx;
  snprintf(msg, sizeof msg, "meta: origem fonte=rede host=%.*s total_ms=%u ok=%d",
           (int)nHost, host, (unsigned)(SDL_GetTicks() - desde), c != NULL);
  marco(msg);
  if (st) *st = c ? 200 : 0;
  return c;
}

// idPrefixes do manifesto (catalog.nuvio.tv/manifest.json): "tt" e "tmdb:".
static int idDoNuvio(const char *id) {
  return id && (!strncmp(id, "tt", 2) || !strncmp(id, "tmdb:", 5));
}

// Only [A-Za-z0-9-]: the code goes inside JSON and URLs.
static int idiomaOk(const char *l) {
  size_t i;
  if (!l || !l[0] || strlen(l) > 11) return 0;
  for (i = 0; l[i]; i++) {
    char c = l[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '-')) return 0;
  }
  return 1;
}

const char *metaprov_idioma(void) {
  const char *l = ajustes_tmdb_idioma();
  return idiomaOk(l) ? l : "en-US";
}

static void escapar(const char *s, char *dst, size_t n, int manterDoisPontos) {
  static const char HEX[] = "0123456789ABCDEF";
  size_t o = 0;
  if (!n) return;
  for (; s && *s && o + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~' ||
        (manterDoisPontos && c == ':')) {
      dst[o++] = (char)c;
    } else {
      dst[o++] = '%'; dst[o++] = HEX[c >> 4]; dst[o++] = HEX[c & 15];
    }
  }
  dst[o] = 0;
}

void metaprov_base_nuvio(char *dst, size_t n, const char *lang) {
  if (!idiomaOk(lang)) lang = "en-US";
  snprintf(dst, n, "%s/%%7B%%22language%%22%%3A%%22%s%%22%%7D",
           METAPROV_NUVIO_HOST, lang);
}

void metaprov_url_meta(char *dst, size_t n, int prov, const char *tipo,
                       const char *id, const char *lang) {
  char base[160], eid[200];
  escapar(id, eid, sizeof eid, 1);
  if (prov == METAPROV_NUVIO) metaprov_base_nuvio(base, sizeof base, lang);
  else snprintf(base, sizeof base, "%s", METAPROV_CINEMETA_URL);
  snprintf(dst, n, "%s/meta/%s/%s.json", base, tipo ? tipo : "", eid);
}

void metaprov_url_busca(char *dst, size_t n, int prov, const char *tipo,
                        const char *termo, const char *lang) {
  char base[160], esc[300];
  const char *cat;
  escapar(termo, esc, sizeof esc, 0);
  if (prov == METAPROV_NUVIO) {
    metaprov_base_nuvio(base, sizeof base, lang);
    cat = (tipo && !strcmp(tipo, "series")) ? "popular-series" : "popular-movies";
  } else {
    snprintf(base, sizeof base, "%s", METAPROV_CINEMETA_URL);
    cat = "top";
  }
  snprintf(dst, n, "%s/catalog/%s/%s/search=%s.json", base, tipo ? tipo : "", cat, esc);
}

void metaprov_duracao(char *s, size_t n) {
  int v = 0, k = 0;
  const char *p;
  if (!s || !n) return;
  for (p = s; *p >= '0' && *p <= '9' && k < 5; p++, k++) v = v * 10 + (*p - '0');
  if (!k || v <= 0) return;
  while (*p == ' ') p++;
  if (*p == 'm' && (!p[1] || !strcmp(p, "min"))) snprintf(s, n, "%d min", v);
}

void metaprov_chave(char *dst, size_t n, const char *tipo, const char *id) {
  snprintf(dst, n, "nuvio:%s/%s/%s", metaprov_idioma(), tipo ? tipo : "",
           id ? id : "");
}

static const char *pulaEsp(const char *p);
char *metaprov_logo_sem_pais(char *corpo, const char *base) {
  char *p = corpo;
  if (!corpo || !base || !strstr(base, "catalog.nuvio.tv") || strncmp(metaprov_idioma(), "pt", 2)) return corpo;
  while ((p = strstr(p, "\"logo\"")) != NULL) {
    if (*pulaEsp(p + 6) == ':') p[1] = 'L';
    p += 6;
  }
  return corpo;
}

static const char *pulaEsp(const char *p) {
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  return p;
}

int metaprov_meta_valido(const char *corpo) {
  const char *m, *p;
  if (!corpo || !(m = strstr(corpo, "\"meta\""))) return 0;
  p = pulaEsp(m + 6);
  if (*p != ':') return 0;
  p = pulaEsp(p + 1);
  if (*p != '{') return 0;               // null, string, array: nada
  p = pulaEsp(p + 1);
  if (*p == '}') return 0;               // {} vazio
  return strstr(p, "\"name\"") != NULL;  // without a title it is not a usable card
}

int metaprov_busca_valida(const char *corpo) {
  const char *m, *p;
  if (!corpo || !(m = strstr(corpo, "\"metas\""))) return 0;
  p = pulaEsp(m + 7);
  if (*p != ':') return 0;
  return *pulaEsp(p + 1) == '[';
}

static int falhaDeRede(int st) { return st == 0 || st >= 500; }

// Casa (2026-12-27): the Nuvio request made while the catalogue is in doubt (see nuvioDubbio). It belongs to two threads,
// the caller and the probe: whoever leaves last frees it. The probe goes on alone when Cinemeta was faster, because its
// outcome is what tells whether Nuvio can be trusted again.
typedef struct {
  pthread_mutex_t trava;
  pthread_cond_t fim;
  int pronta, donos, seg;
  char *corpo;              // valid body, or NULL
  char url[400];
  MetaprovGet get;
  void *ctx;
} Sonda;

static void sondaLasciare(Sonda *s) {
  int resta;
  pthread_mutex_lock(&s->trava);
  resta = --s->donos;
  pthread_mutex_unlock(&s->trava);
  if (resta) return;
  pthread_cond_destroy(&s->fim);
  pthread_mutex_destroy(&s->trava);
  free(s->corpo);
  free(s);
}

static void *sondaFio(void *u) {
  Sonda *s = u;
  int st = 0;
  char *c = s->get(s->url, s->seg, &st, s->ctx);
  if (c && metaprov_meta_valido(c)) nuvioRispose();
  else { free(c); c = NULL; if (falhaDeRede(st)) nuvioPausar(); }
  pthread_mutex_lock(&pausaTrava);
  sondaViva = 0;
  pthread_mutex_unlock(&pausaTrava);
  pthread_mutex_lock(&s->trava);
  s->corpo = c; s->pronta = 1;
  pthread_cond_signal(&s->fim);
  pthread_mutex_unlock(&s->trava);
  sondaLasciare(s);
  return NULL;
}

// NULL = no probe (one is already out, or no thread): the caller goes on with Cinemeta alone.
static Sonda *sondaPartire(const char *url, int seg, MetaprovGet get, void *ctx) {
  Sonda *s;
  pthread_t f;
  int occupata;
  pthread_mutex_lock(&pausaTrava);
  occupata = sondaViva;
  sondaViva = 1;
  pthread_mutex_unlock(&pausaTrava);
  if (occupata) return NULL;
  s = calloc(1, sizeof *s);
  if (s) {
    pthread_mutex_init(&s->trava, NULL);
    pthread_cond_init(&s->fim, NULL);
    snprintf(s->url, sizeof s->url, "%s", url);
    s->seg = seg; s->get = get; s->ctx = ctx; s->donos = 2;
    if (pthread_create(&f, NULL, sondaFio, s) == 0) { pthread_detach(f); return s; }
    pthread_cond_destroy(&s->fim);
    pthread_mutex_destroy(&s->trava);
    free(s);
  }
  pthread_mutex_lock(&pausaTrava);
  sondaViva = 0;
  pthread_mutex_unlock(&pausaTrava);
  return NULL;
}

// Takes the probe's body and leaves it. `aspetta` = wait for the answer (the request has its own deadline), else only look.
static char *sondaCorpo(Sonda *s, int aspetta) {
  char *c;
  pthread_mutex_lock(&s->trava);
  while (aspetta && !s->pronta) pthread_cond_wait(&s->fim, &s->trava);
  c = s->corpo; s->corpo = NULL;
  pthread_mutex_unlock(&s->trava);
  sondaLasciare(s);
  return c;
}

static char *metaDe(const char *tipo, const char *id, int seg_cine,
                    MetaprovGet get, void *ctx, int *prov) {
  char url[400], *c;
  int st = 0, segN = seg_cine > 0 && seg_cine < METAPROV_NUVIO_S ? seg_cine
                                                                 : METAPROV_NUVIO_S;
  if (!get) get = metaprov_get_rede;
  if (prov) *prov = -1;
  if (!tipo || !id || !id[0]) return NULL;
  if (idDoNuvio(id) && !nuvioPausado() && nuvioInDubbio()) {   // Casa (2026-12-27): see nuvioDubbio
    Sonda *s;
    metaprov_url_meta(url, sizeof url, METAPROV_NUVIO, tipo, id, metaprov_idioma());
    s = sondaPartire(url, segN, get, ctx);
    metaprov_url_meta(url, sizeof url, METAPROV_CINEMETA, tipo, id, NULL);
    c = get(url, seg_cine, &st, ctx);
    if (s) {
      // The localised record wins when it is already here; it is waited for only when Cinemeta has nothing.
      char *n = sondaCorpo(s, !c || !metaprov_meta_valido(c));
      if (n) {
        free(c);
        if (prov) *prov = METAPROV_NUVIO;
        printf("[meta] %s/%s: catalogo do Nuvio (%s), em paralelo\n", tipo, id, metaprov_idioma());
        return n;
      }
    } else if (!c || !metaprov_meta_valido(c)) {
      // No probe of our own (another title's is out) and Cinemeta has nothing: Nuvio is asked here, or the title is lost.
      char *n;
      metaprov_url_meta(url, sizeof url, METAPROV_NUVIO, tipo, id, metaprov_idioma());
      n = get(url, segN, &st, ctx);
      if (n && metaprov_meta_valido(n)) {
        free(c);
        nuvioRispose();
        if (prov) *prov = METAPROV_NUVIO;
        return n;
      }
      free(n);
      if (falhaDeRede(st)) nuvioPausar();
    }
    if (c) {
      if (prov) *prov = METAPROV_CINEMETA;
      printf("[meta] %s/%s: Cinemeta, em paralelo com o Nuvio\n", tipo, id);
    }
    return c;
  }
  if (idDoNuvio(id) && !nuvioPausado()) {
    metaprov_url_meta(url, sizeof url, METAPROV_NUVIO, tipo, id, metaprov_idioma());
    c = get(url, segN, &st, ctx);
    if (c && metaprov_meta_valido(c)) {
      if (prov) *prov = METAPROV_NUVIO;
      printf("[meta] %s/%s: catalogo do Nuvio (%s)\n", tipo, id, metaprov_idioma());
      return c;
    }
    free(c);
    if (falhaDeRede(st)) nuvioPausar();
    printf("[meta] %s/%s: catalogo do Nuvio sem ficha (http %d); Cinemeta\n",
           tipo, id, st);
  }
  metaprov_url_meta(url, sizeof url, METAPROV_CINEMETA, tipo, id, NULL);
  c = get(url, seg_cine, &st, ctx);
  if (c) {
    if (prov) *prov = METAPROV_CINEMETA;
    printf("[meta] %s/%s: Cinemeta\n", tipo, id);
  }
  return c;
}

char *metaprov_meta_com(const char *tipo, const char *id, int seg_cine,
                        MetaprovGet get, void *ctx, int *prov) {
  int p = -1;
  char *c = metaDe(tipo, id, seg_cine, get, ctx, &p);
  if (prov) *prov = p;
  return p == METAPROV_NUVIO ? metaprov_logo_sem_pais(c, METAPROV_NUVIO_HOST) : c;
}

// Validate the entire response before either positive or negative caching.
// The shared metadata readers intentionally tolerate incomplete JSON.
static const char *cineJson(const char *p, int depth, const char **meta, int *error) {
  const char *q;
  char close;
  if (depth > 64) return NULL;
  p = pulaEsp(p);
  if (*p == '"') {
    for (p++; *p && *p != '"'; p++) {
      if ((unsigned char)*p < 32) return NULL;
      if (*p == '\\') {
        p++;
        if (!*p) return NULL;
        if (*p == 'u') {
          for (int i = 0; i < 4; i++) {
            p++;
            if (!*p || !strchr("0123456789abcdefABCDEF", *p)) return NULL;
          }
        } else if (!strchr("\"\\/bfnrt", *p)) return NULL;
      }
    }
    return *p == '"' ? p + 1 : NULL;
  }
  if (*p == '{' || *p == '[') {
    close = *p == '{' ? '}' : ']';
    p = pulaEsp(p + 1);
    if (*p == close) return p + 1;
    for (;;) {
      if (close == '}') {
        if (*p != '"' || !(q = cineJson(p, depth + 1, NULL, NULL))) return NULL;
        int isMeta = meta && q - p == 6 && !memcmp(p, "\"meta\"", 6);
        if (error && q - p == 7 && !memcmp(p, "\"error\"", 7)) *error = 1;
        p = pulaEsp(q);
        if (*p != ':') return NULL;
        p = pulaEsp(p + 1);
        if (isMeta) *meta = p;
      }
      if (!(p = cineJson(p, depth + 1, NULL, NULL))) return NULL;
      p = pulaEsp(p);
      if (*p == close) return p + 1;
      if (*p != ',') return NULL;
      p = pulaEsp(p + 1);
    }
  }
  if (!strncmp(p, "null", 4) || !strncmp(p, "true", 4)) return p + 4;
  if (!strncmp(p, "false", 5)) return p + 5;
  if (*p == '-') p++;
  if (*p == '0') p++;
  else {
    if (*p < '1' || *p > '9') return NULL;
    do { p++; } while (*p >= '0' && *p <= '9');
  }
  if (*p == '.') {
    p++;
    if (*p < '0' || *p > '9') return NULL;
    do { p++; } while (*p >= '0' && *p <= '9');
  }
  if (*p == 'e' || *p == 'E') {
    p++;
    if (*p == '+' || *p == '-') p++;
    if (*p < '0' || *p > '9') return NULL;
    do { p++; } while (*p >= '0' && *p <= '9');
  }
  return p;
}

char *metaprov_meta_cinemeta_com(const char *tipo, const char *id, int seg,
                                 MetaprovGet get, void *ctx, MetaprovCineResult *result) {
  char url[400], *c;
  int st = 0;
  if (result) *result = METAPROV_CINE_RETRY;
  if (!get) get = metaprov_get_rede;
  if (!tipo || !id || !id[0]) return NULL;
  metaprov_url_meta(url, sizeof url, METAPROV_CINEMETA, tipo, id, NULL);
  c = get(url, seg, &st, ctx);
  if (c && st >= 200 && st < 300) {
    int error = 0;
    const char *meta = NULL, *root = pulaEsp(c);
    const char *end = *root == '{' ? cineJson(root, 0, &meta, &error) : NULL;
    if (!end || *pulaEsp(end) || error || !meta || *meta != '{') {
      free(c); return NULL;
    }
    if (*pulaEsp(meta + 1) == '}') {
      if (result) *result = METAPROV_CINE_ABSENT;
      free(c); c = NULL;
    } else if (!metaprov_meta_valido(c)) {
      free(c); c = NULL;
    } else if (result) *result = METAPROV_CINE_FOUND;
  } else { free(c); c = NULL; }
  return c;
}

// Casa (2026-12-27): in doubt = metaprov_meta already asks Cinemeta at once, a request of one's own would only double it.
int metaprov_nuvio_primeiro(const char *id) { return idDoNuvio(id) && !nuvioPausado() && !nuvioInDubbio(); }

char *metaprov_meta(const char *tipo, const char *id, int seg_cine, int *prov) {
  return metaprov_meta_com(tipo, id, seg_cine, metaprov_get_rede, NULL, prov);
}

char *metaprov_busca_com(const char *tipo, const char *termo, int seg_nuvio,
                         int seg_cine, MetaprovGet get, void *ctx, int *prov) {
  char url[600], *c;
  int st = 0;
  if (!get) get = metaprov_get_rede;
  if (prov) *prov = -1;
  if (!tipo || !termo) return NULL;
  if (!nuvioPausado()) {
    metaprov_url_busca(url, sizeof url, METAPROV_NUVIO, tipo, termo, metaprov_idioma());
    c = get(url, seg_nuvio > 0 ? seg_nuvio : METAPROV_NUVIO_S, &st, ctx);
    if (c && metaprov_busca_valida(c)) {
      if (prov) *prov = METAPROV_NUVIO;
      return metaprov_logo_sem_pais(c, METAPROV_NUVIO_HOST);
    }
    free(c);
    if (falhaDeRede(st)) nuvioPausar();
    printf("[meta] busca %s: Nuvio falhou (http %d); Cinemeta\n", tipo, st);
  }
  if (seg_cine < 0) return NULL;   // #231: Cinemeta fora da busca
  metaprov_url_busca(url, sizeof url, METAPROV_CINEMETA, tipo, termo, NULL);
  c = get(url, seg_cine, &st, ctx);
  if (c && !metaprov_busca_valida(c)) { free(c); c = NULL; }
  if (c && prov) *prov = METAPROV_CINEMETA;
  return c;
}
