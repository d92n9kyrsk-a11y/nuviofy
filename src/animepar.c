// See animepar.h.
#include "animepar.h"
#include "dados.h"
#include "idbase.h"
#include "js.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// ------------------------------------------------------------ the match

#define AP_EP_MAX 400      // longest entry looked at; One Piece has more and is one entry = one series anyway
#define AP_DATAS_MIN 3     // fewer dated episodes than this prove nothing
#define AP_SEM_DIA (-1000000L)

typedef struct { int temp, ep; long dia; } ApEp;

static int porOrdem(const void *a, const void *b) {
  const ApEp *x = a, *y = b;
  return x->temp != y->temp ? x->temp - y->temp : x->ep - y->ep;
}

static long diaDe(const char *p, const char *f) {
  char v[48];
  long long ms;
  if (!js_texto(p, f, "released", v, sizeof v) && !js_texto(p, f, "firstAired", v, sizeof v)) return AP_SEM_DIA;
  ms = js_ms_iso(v);
  return ms > 0 ? (long)(ms / 86400000LL) : AP_SEM_DIA;
}

// The regular episodes (season >= 1) of a /meta, in order, without repeats. *v is the caller's to free.
static int episodios(const char *corpo, ApEp **v) {
  const char *p;
  int n = 0, cap = 0, i, k;
  *v = NULL;
  if (js_videos_temporadas_falsas(corpo)) return 0;
  for (p = js_array(corpo, NULL, "videos"); p; ) {
    const char *f = js_fim(p);
    int e = (int)js_num(p, f, "episode", 0), t = (int)js_num(p, f, "season", -1);
    if (t < 0 && e > 0) t = 1;   // same rule as videoTemporada (descoberta.c): the entry is already the season
    if (t >= 1 && e >= 1) {
      if (n == cap) {
        ApEp *m = realloc(*v, sizeof *m * (size_t)(cap ? cap * 2 : 64));
        if (!m) { free(*v); *v = NULL; return 0; }
        *v = m; cap = cap ? cap * 2 : 64;
      }
      (*v)[n].temp = t; (*v)[n].ep = e; (*v)[n].dia = diaDe(p, f);
      n++;
    }
    p = js_prox(f);
  }
  if (!n) return 0;
  qsort(*v, (size_t)n, sizeof **v, porOrdem);
  for (i = k = 1; i < n; i++)
    if ((*v)[i].temp != (*v)[k - 1].temp || (*v)[i].ep != (*v)[k - 1].ep) (*v)[k++] = (*v)[i];
  return k;
}

// "24 min", "1h 30min", "2h": minutes; 0 when the sheet does not say.
static int minutos(const char *corpo) {
  const char *m = strstr(corpo, "\"meta\"");
  char v[32], *p = v;
  int tot = 0;
  if (!js_texto_raiz_em(m ? m : corpo, NULL, "runtime", v, sizeof v)) return 0;
  while (*p) {
    char *f;
    long n = strtol(p, &f, 10);
    if (f == p) { p++; continue; }
    if (n < 0 || n > 1000) return 0;
    while (*f == ' ') f++;
    tot += (int)n * (*f == 'h' || *f == 'H' ? 60 : 1);
    p = f;
  }
  return tot;
}
static int extra(const char *parte, const char *inteira) {
  const char *m = strstr(parte, "\"meta\"");
  char tipo[24] = "";
  int a = minutos(parte), b = minutos(inteira);
  js_texto_raiz_em(m ? m : parte, NULL, "animeType", tipo, sizeof tipo);
  return animepar_midia_extra(tipo) || (a > 0 && b > 0 && a * 2 < b);
}
int animepar_midia_extra(const char *t) {
  return t && (!strcasecmp(t, "special") || !strcasecmp(t, "ova") || !strcasecmp(t, "music") || !strcasecmp(t, "movie"));
}

int animepar_casar(const char *parte, const char *inteira, int *temp, int *ini, int *n) {
  ApEp *a = NULL, *b = NULL;
  int na, nb, datados = 0, i, k, achou = -1, quantas = 0, r = -1;
  if (!parte || !inteira) return -1;
  if (extra(parte, inteira)) return 0;
  na = episodios(parte, &a);
  nb = episodios(inteira, &b);
  // The entry: one season, numbered 1..na with no gap, dated from the first episode on (the ones still to be
  // announced, at the end, may have no date).
  if (na < AP_DATAS_MIN || na > AP_EP_MAX || nb <= na) goto fim;   // nb == na: the page already shows everything
  for (i = 0; i < na; i++) if (a[i].temp != 1 || a[i].ep != i + 1) goto fim;
  while (datados < na && a[datados].dia != AP_SEM_DIA) datados++;
  for (i = datados; i < na; i++) if (a[i].dia != AP_SEM_DIA) goto fim;
  if (datados < AP_DATAS_MIN) goto fim;
  // Every place of the series, not only the first: two places = not certain (a season released all in one day).
  for (k = 0; k + datados <= nb; k++) {
    for (i = 0; i < datados; i++) {
      long d = b[k + i].dia - a[i].dia;
      if (b[k + i].temp != b[k].temp || b[k + i].ep != b[k].ep + i ||
          b[k + i].dia == AP_SEM_DIA || d < -1 || d > 1) break;
    }
    if (i == datados) { achou = k; quantas++; }
  }
  r = quantas == 1;
  if (r) {
    if (temp) *temp = b[achou].temp;
    if (ini) *ini = b[achou].ep;
    if (n) *n = na;
  }
fim:
  free(a); free(b);
  return r;
}

// ------------------------------------------------------------ the known pairs

#define AP_MAX 128
#define AP_ARQ "animepar.txt"
static AnimePar pares[AP_MAX];   // oldest first
static int nPares, lido;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static int parValido(const AnimePar *p) {
  return p->de[0] && !idbase_e_imdb(p->de) && idbase_e_imdb(p->tt) && p->temp >= 1 && p->ini >= 1 &&
         p->n >= 1 && p->n <= AP_EP_MAX;
}

static void carregar(void) {
  char *txt, *l, *resto = NULL;
  if (lido) return;
  lido = 1; nPares = 0;
  txt = dados_ler(AP_ARQ);
  for (l = txt ? strtok_r(txt, "\n", &resto) : NULL; l && nPares < AP_MAX; l = strtok_r(NULL, "\n", &resto)) {
    AnimePar p;
    memset(&p, 0, sizeof p);
    if (sscanf(l, "%23s %23s %d %d %d", p.de, p.tt, &p.temp, &p.ini, &p.n) == 5 && parValido(&p)) pares[nPares++] = p;
  }
  free(txt);
}

static void gravar(void) {
  char *txt = malloc((size_t)nPares * 96 + 1);
  size_t u = 0;
  int i;
  if (!txt) return;
  txt[0] = 0;
  for (i = 0; i < nPares; i++)
    u += (size_t)snprintf(txt + u, 96, "%s %s %d %d %d\n", pares[i].de, pares[i].tt, pares[i].temp, pares[i].ini, pares[i].n);
  dados_gravar(AP_ARQ, txt);
  free(txt);
}

void animepar_guardar(const AnimePar *p) {
  int i;
  if (!p || !parValido(p)) return;
  pthread_mutex_lock(&trava);
  carregar();
  for (i = 0; i < nPares; i++) if (!strcmp(pares[i].de, p->de)) break;
  if (i < nPares && !strcmp(pares[i].tt, p->tt) && pares[i].temp == p->temp && pares[i].ini == p->ini && pares[i].n == p->n) {
    pthread_mutex_unlock(&trava);
    return;
  }
  if (i == nPares && nPares == AP_MAX) i = 0;   // full: the oldest leaves
  if (i < nPares) { memmove(&pares[i], &pares[i + 1], sizeof *pares * (size_t)(nPares - i - 1)); nPares--; }
  pares[nPares++] = *p;
  gravar();
  pthread_mutex_unlock(&trava);
}

int animepar_da_parte(const char *id, AnimePar *p) {
  char base[24];
  int i, ok = 0;
  if (!id) return 0;
  idbase_copiar(id, base, sizeof base);
  pthread_mutex_lock(&trava);
  carregar();
  for (i = 0; i < nPares && !ok; i++)
    if (!strcmp(pares[i].de, base)) { if (p) *p = pares[i]; ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

int animepar_id_episodio_n(const char *id, int k, char *dst, size_t tam) {
  char base[24];
  int i, t = 0, e = 0;
  if (!id || !idbase_e_imdb(id) || !dst || !tam) return 0;
  idbase_copiar(id, base, sizeof base);
  idbase_episodio(id, &t, &e);
  if (t < 1 || e < 1) return 0;
  pthread_mutex_lock(&trava);
  carregar();
  for (i = nPares - 1; i >= 0; i--)   // the newest first
    if (!strcmp(pares[i].tt, base) && pares[i].temp == t && e >= pares[i].ini && e < pares[i].ini + pares[i].n && k-- <= 0) break;
  if (i >= 0) snprintf(dst, tam, "%s:%d", pares[i].de, e - pares[i].ini + 1);
  pthread_mutex_unlock(&trava);
  return i >= 0;
}

int animepar_id_episodio(const char *id, char *dst, size_t tam) { return animepar_id_episodio_n(id, 0, dst, tam); }

void animepar_esquecer(const char *id) {
  char base[24];
  int i;
  if (!id) return;
  idbase_copiar(id, base, sizeof base);
  pthread_mutex_lock(&trava);
  carregar();
  for (i = 0; i < nPares && strcmp(pares[i].de, base); i++) {}
  if (i < nPares) {
    memmove(&pares[i], &pares[i + 1], sizeof *pares * (size_t)(nPares - i - 1));
    nPares--;
    gravar();
  }
  pthread_mutex_unlock(&trava);
}

void animepar_invalidar(void) {
  pthread_mutex_lock(&trava);
  lido = 0; nPares = 0;
  pthread_mutex_unlock(&trava);
}
