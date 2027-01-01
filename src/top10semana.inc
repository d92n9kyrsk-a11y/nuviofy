// nuvioX: "Top 10 series/movies of the week" Home rows.
//
// SOURCE: TMDB /trending/tv/week and /trending/movie/week (the owner's TMDB
// key, interface language, so titles/overviews arrive in Arabic and the usual
// localization pass swaps in the Arabic poster). Each candidate is read once
// more for its IMDb id (/tv/<id>/external_ids, /movie/<id>), which the title
// page and the sources need; a title without one is skipped and the next
// trending title takes its place, until each row has 10.
//
// REFRESH: weekly. The list lives in memory and in
// dados_dir()/top10-semana.txt (raw TMDB objects, so a cold start paints the
// rows without network) and is fetched again at most every 7 days, or when
// the language changes. A failed run retries in 15 minutes and never erases
// the old list. No TMDB key: no thread; descoberta.c builds the rows from
// the catalogs' own trending/popular rows instead (fallback there).
//
// Included by descoberta.c, so it sees its static helpers (deMetaTmdb,
// tmdb_baixar, js_*), exactly like embreve.inc.

#define TOP10S_VALIDADE (7 * 24 * 3600)
#define TOP10S_FALHA_RETRY 900
#define TOP10S_ARQ "top10-semana.txt"
#define TOP10S_N 10

static pthread_mutex_t t10Trava = PTHREAD_MUTEX_INITIALIZER;
static int t10Rodando, t10DiscoLido;
static int t10N[2];                        // 0 = series, 1 = movies
static time_t t10Quando;                   // when the list in memory was fetched (0 = never)
static time_t t10Prova;                    // last attempt, apart from the list (see embreve.inc)
static char t10Ident[32];                  // language the list belongs to
static char t10ProvaIdent[32];
static CatItem t10Itens[2][TOP10S_N];

static int t10TipoIdx(const char *tipo) { return !strcmp(tipo, "movie") ? 1 : 0; }

// One cached/fetched entry becomes the CatItem of the row. `bruto` is the TMDB list object.
static int t10Item(const char *bruto, size_t n, const char *tipo, const char *imdb, int ranking, CatItem *d) {
  if (!deMetaTmdb(bruto, bruto + n, tipo, d)) return 0;
  snprintf(d->tipo, sizeof d->tipo, "%s", tipo);
  snprintf(d->imdb, sizeof d->imdb, "%s", imdb);
  d->ranking = ranking;
  return 1;
}

// Once per process: the list of the last run, if it is of this language.
static void t10LerDisco(void) {
  char *b, *linha, *prox;
  long quando = 0;
  int versao = 0;
  if (t10DiscoLido) return;
  t10DiscoLido = 1;
  b = dados_ler(TOP10S_ARQ);
  if (!b) return;
  linha = b;
  prox = strchr(linha, '\n');
  if (prox) *prox++ = 0;
  { char id[32] = "";
    if (sscanf(linha, "%d\t%31s\t%ld", &versao, id, &quando) != 3 || versao != 1 ||
        strcmp(id, desc_tmdb_idioma())) { free(b); return; } }
  for (linha = prox; linha && *linha; linha = prox) {
    char tipo[8] = "", imdb[24] = "", *t1, *t2;
    int ti;
    prox = strchr(linha, '\n');
    if (prox) *prox++ = 0;
    t1 = strchr(linha, '\t');
    if (!t1) continue;
    t2 = strchr(t1 + 1, '\t');
    if (!t2) continue;
    snprintf(tipo, sizeof tipo, "%.*s", (int)(t1 - linha), linha);
    snprintf(imdb, sizeof imdb, "%.*s", (int)(t2 - t1 - 1), t1 + 1);
    ti = t10TipoIdx(tipo);
    if (strncmp(imdb, "tt", 2) || t10N[ti] >= TOP10S_N) continue;
    if (!t10Item(t2 + 1, strlen(t2 + 1), tipo, imdb, t10N[ti] + 1, &t10Itens[ti][t10N[ti]])) continue;
    t10N[ti]++;
  }
  free(b);
  t10Quando = (time_t)quando;
  snprintf(t10Ident, sizeof t10Ident, "%s", desc_tmdb_idioma());
  printf("[top10] disco: %d serie(s), %d filme(s)\n", t10N[0], t10N[1]);
  fflush(stdout);
}

typedef struct { char lingua[16]; } T10Pedido;

static void *fioTop10Semana(void *u) {
  T10Pedido *pd = u;
  const char *chave = desc_chave_tmdb();
  static const char *const TIPOS[2] = { "series", "movie" };
  static const char *const ROTAS[2] = { "tv", "movie" };
  CatItem *tmp = calloc(2 * TOP10S_N, sizeof *tmp);
  char *bruto[2][TOP10S_N];
  int n[2] = { 0, 0 }, lidas = 0, falhas = 0, ti, i;
  time_t agora = time(NULL);
  memset(bruto, 0, sizeof bruto);
  for (ti = 0; ti < 2 && tmp && chave[0]; ti++) {
    char url[640], *corpo;
    const char *p;
    snprintf(url, sizeof url, "%s/trending/%s/week?api_key=%s&language=%s",
             TMDB, ROTAS[ti], chave, pd->lingua);
    corpo = tmdb_baixar(url, 10);
    if (!corpo) { falhas++; continue; }
    lidas++;
    for (p = js_array(corpo, NULL, "results"); p && n[ti] < TOP10S_N; p = js_prox(js_fim(p))) {
      const char *fp = js_fim(p);
      char url2[512], imdb[24] = "", *det;
      long id;
      if (!fp) break;
      id = (long)js_num(p, fp, "id", 0);
      if (id <= 0) continue;
      // No poster or no title: out before paying for the second request.
      if (!deMetaTmdb(p, fp, TIPOS[ti], &tmp[ti * TOP10S_N + n[ti]])) continue;
      if (ti == 0)
        snprintf(url2, sizeof url2, "%s/tv/%ld/external_ids?api_key=%s", TMDB, id, chave);
      else
        snprintf(url2, sizeof url2, "%s/movie/%ld?api_key=%s", TMDB, id, chave);
      det = rede_baixar(url2, 10);
      if (!det) { falhas++; continue; }
      js_texto_raiz(det, "imdb_id", imdb, sizeof imdb);
      free(det);
      if (strncmp(imdb, "tt", 2)) continue;   // no IMDb id: the title page could not open it
      bruto[ti][n[ti]] = strndup(p, (size_t)(fp - p));
      if (!bruto[ti][n[ti]] ||
          !t10Item(bruto[ti][n[ti]], strlen(bruto[ti][n[ti]]), TIPOS[ti], imdb, n[ti] + 1,
                   &tmp[ti * TOP10S_N + n[ti]])) {
        free(bruto[ti][n[ti]]); bruto[ti][n[ti]] = NULL; continue;
      }
      n[ti]++;
    }
    free(corpo);
  }
  pthread_mutex_lock(&t10Trava);
  for (ti = 0; ti < 2; ti++) {
    if (n[ti] > 0) {
      for (i = 0; i < n[ti]; i++) t10Itens[ti][i] = tmp[ti * TOP10S_N + i];
      t10N[ti] = n[ti];
    } else if (lidas == 2 && !falhas) {
      t10N[ti] = 0;   // TMDB answered with nothing: no row (fallback in montar)
    }
    // An empty result made of failed requests is a network failure: the old list stays.
  }
  if (n[0] + n[1] > 0 || (lidas == 2 && !falhas)) {
    snprintf(t10Ident, sizeof t10Ident, "%s", pd->lingua);
    // A partial list is shown but retried in 15 minutes, not kept a week.
    t10Quando = (lidas == 2 && !falhas && n[0] == TOP10S_N && n[1] == TOP10S_N)
              ? agora : agora - TOP10S_VALIDADE + TOP10S_FALHA_RETRY;
  }
  t10Prova = agora;
  snprintf(t10ProvaIdent, sizeof t10ProvaIdent, "%s", pd->lingua);
  t10Rodando = 0;
  pthread_mutex_unlock(&t10Trava);
  if (n[0] + n[1] > 0) {
    size_t tam = 64, u = 0;
    char *arq;
    for (ti = 0; ti < 2; ti++)
      for (i = 0; i < n[ti]; i++) tam += strlen(bruto[ti][i]) + 64;
    arq = malloc(tam);
    if (arq) {
      u += (size_t)snprintf(arq + u, tam - u, "1\t%s\t%ld\n", pd->lingua, (long)t10Quando);
      for (ti = 0; ti < 2; ti++)
        for (i = 0; i < n[ti]; i++)
          u += (size_t)snprintf(arq + u, tam - u, "%s\t%s\t%s\n",
                                TIPOS[ti], tmp[ti * TOP10S_N + i].imdb, bruto[ti][i]);
      dados_gravar_leve(TOP10S_ARQ, arq);
      free(arq);
    }
  }
  printf("[top10] semana: %d serie(s), %d filme(s) (%s)\n", n[0], n[1], pd->lingua);
  fflush(stdout);
  for (ti = 0; ti < 2; ti++)
    for (i = 0; i < n[ti]; i++) free(bruto[ti][i]);
  free(tmp);
  free(pd);
  return NULL;
}

// Called at the start of each discovery cycle (network thread), beside
// emBreveLargar. Reads the disk once, then starts a refresh when the list is
// older than a week or of another language. Both rows hidden: no requests.
static void top10SemanaLargar(void) {
  T10Pedido *pd;
  pthread_t fio;
  pthread_mutex_lock(&t10Trava);
  t10LerDisco();
  if (t10Rodando || !desc_chave_tmdb()[0] ||
      (fil_oculta(DESC_TOP10_SERIES_CHAVE) && fil_oculta(DESC_TOP10_FILMES_CHAVE)) ||
      (!strcmp(t10Ident, desc_tmdb_idioma()) && time(NULL) - t10Quando < TOP10S_VALIDADE) ||
      (!strcmp(t10ProvaIdent, desc_tmdb_idioma()) && time(NULL) - t10Prova < TOP10S_FALHA_RETRY)) {
    pthread_mutex_unlock(&t10Trava);
    return;
  }
  pd = malloc(sizeof *pd);
  if (!pd) { pthread_mutex_unlock(&t10Trava); return; }
  snprintf(pd->lingua, sizeof pd->lingua, "%s", desc_tmdb_idioma());
  t10Rodando = 1;
  pthread_mutex_unlock(&t10Trava);
  if (pthread_create(&fio, NULL, fioTop10Semana, pd) == 0) pthread_detach(fio);
  else {
    pthread_mutex_lock(&t10Trava);
    t10Rodando = 0;
    pthread_mutex_unlock(&t10Trava);
    free(pd);
  }
}

// 1 while the first list ever is still on its way (nothing in memory to show yet).
static int top10SemanaEsperando(void) {
  int r;
  pthread_mutex_lock(&t10Trava);
  r = t10Rodando && t10N[0] == 0 && t10N[1] == 0;
  pthread_mutex_unlock(&t10Trava);
  return r;
}

// The row's titles for montar(); 0 without a key or when the list is of another language.
static int top10SemanaCopiar(const char *tipo, CatItem *dst, int max) {
  int ti = t10TipoIdx(tipo), n = 0;
  if (!desc_chave_tmdb()[0]) return 0;
  pthread_mutex_lock(&t10Trava);
  if (!strcmp(t10Ident, desc_tmdb_idioma())) {
    n = t10N[ti] < max ? t10N[ti] : max;
    if (n > 0) memcpy(dst, t10Itens[ti], sizeof *dst * (size_t)n);
  }
  pthread_mutex_unlock(&t10Trava);
  return n;
}
