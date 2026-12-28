// Casa (2026-12-27): SAVED ART IS LOOKED AT AGAIN (B65). Included by tex_cache.c, native builds only.
//
// A file in the art cache was good forever: an addon that redraws a poster under the same address (Pictorium,
// RPDB and the like) kept showing the old one until the cache was emptied by hand. The mtime cannot tell the age,
// because acertoDisco rewrites it at every use (it is the pruning's LRU), so the date of the download lives in a
// small table of its own, `.arte-datas` in the cache folder.
//
// Nobody waits for any of this. The saved file is always used at once; when it is old, its address goes to one
// background thread that starts well after the opening, takes one image at a time with a pause in between, stays
// still while a video is open, and replaces the file only if the new body is different. If the network fails the
// old file stays, and it is tried again the next day. The new picture shows the next time the art is loaded.
#ifndef NV_RIC_ATTESA_MS
#define NV_RIC_ATTESA_MS 60000     /* after the first art of the session: the opening has the network to itself */
#endif
#ifndef NV_RIC_PAUSA_MS
#define NV_RIC_PAUSA_MS 4000
#endif
#define NV_RIC_GIORNO 86400L
#define NV_RIC_N 4096
#define NV_RIC_FILA 32
#define NV_RIC_SESSIONE 60         /* images looked at again per session; the others wait for the next one */
#define NV_RIC_OROLOGIO 1700000000L /* below this the TV has not set its clock yet */

typedef struct { uint32_t h, quando; } RicData;
static RicData ricDatas[NV_RIC_N];
static int ricN, ricSujo, ricFeitos;
static char *ricFila[NV_RIC_FILA];
static int ricFilaN;
static char ricEmCurso[NV_TEX_URL_MAX];
static pthread_mutex_t ricMtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ricCond = PTHREAD_COND_INITIALIZER;
static pthread_once_t ricOnce = PTHREAD_ONCE_INIT;

// How long the art of this address stays good, in seconds; 0 = it never changes (TMDB names files by content).
// The big catalogues keep one picture per title and rarely replace it; everything else is an addon's or a
// provider's, and those are the ones redrawn under the same address.
static long ricValidade(const char *url) {
  static const char *const lenti[] = { "metahub.space/", "nuvio.invalid/", "trakt.tv/", "fanart.tv/",
                                       "thetvdb.com/", "mzstatic.com/", "anilist.co/" };
  const char *host = strstr(url, "://"), *fim;
  size_t i;
  if (!host) return 0;
  host += 3;
  fim = strchr(host, '/');
  if (!fim) return 0;
  if (!strncmp(host, "image.tmdb.org/", 15)) return 0;
  for (i = 0; i < sizeof lenti / sizeof *lenti; i++) {
    size_t n = strlen(lenti[i]);
    if ((size_t)(fim + 1 - host) >= n && !strncmp(fim + 1 - n, lenti[i], n) &&
        (fim + 1 - n == host || fim[-(long)n] == '.')) return 30 * NV_RIC_GIORNO;
  }
  return 3 * NV_RIC_GIORNO;
}
static uint32_t ricChave(const char *dst) {
  const char *p = strrchr(dst, '/');
  uint32_t h = 2166136261u;
  for (p = p ? p + 1 : dst; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  return h;
}
/* Caller holds ricMtx. A full table gives up its oldest date. */
static RicData *ricAchar(uint32_t h, int criar) {
  int i, velho = 0;
  for (i = 0; i < ricN; i++) {
    if (ricDatas[i].h == h) return &ricDatas[i];
    if (ricDatas[i].quando < ricDatas[velho].quando) velho = i;
  }
  if (!criar) return NULL;
  if (ricN < NV_RIC_N) velho = ricN++;
  ricDatas[velho].h = h; ricDatas[velho].quando = 0;
  return &ricDatas[velho];
}
static void ricArquivo(char *dst, size_t tam) { snprintf(dst, tam, "%s/.arte-datas", dirCache); }
static void ricCarregar(void) {
  char cam[600];
  FILE *f;
  RicData d;
  ricArquivo(cam, sizeof cam);
  f = fopen(cam, "rb");
  if (!f) return;
  while (ricN < NV_RIC_N && fread(&d, sizeof d, 1, f) == 1) ricDatas[ricN++] = d;
  fclose(f);
}
static void ricSalvar(void) {
  char cam[600], tmp[620];
  RicData *copia;
  int n, ok;
  FILE *f;
  pthread_mutex_lock(&ricMtx);
  n = ricSujo ? ricN : 0;
  copia = n ? (RicData *)malloc((size_t)n * sizeof *copia) : NULL;
  if (copia) { memcpy(copia, ricDatas, (size_t)n * sizeof *copia); ricSujo = 0; }
  pthread_mutex_unlock(&ricMtx);
  if (!copia) return;
  ricArquivo(cam, sizeof cam);
  snprintf(tmp, sizeof tmp, "%s.parcial", cam);
  f = fopen(tmp, "wb");
  ok = f && fwrite(copia, sizeof *copia, (size_t)n, f) == (size_t)n;
  if (f && fclose(f) != 0) ok = 0;
  if (!ok || rename(tmp, cam) != 0) remove(tmp);
  free(copia);
}
static void ricData(const char *dst, long quando) {
  pthread_mutex_lock(&ricMtx);
  ricAchar(ricChave(dst), 1)->quando = (uint32_t)quando;
  ricSujo = 1;
  pthread_cond_signal(&ricCond);
  pthread_mutex_unlock(&ricMtx);
}
/* Same bytes as the saved file? -1 if the file is gone (pruned, or the cache was emptied). */
static int ricUguale(const char *dst, const unsigned char *b, long n) {
  unsigned char bloco[8192];
  long lidos = 0;
  size_t k;
  FILE *f = fopen(dst, "rb");
  if (!f) return -1;
  while ((k = fread(bloco, 1, sizeof bloco, f)) > 0) {
    if (lidos + (long)k > n || memcmp(bloco, b + lidos, k)) { fclose(f); return 0; }
    lidos += (long)k;
  }
  fclose(f);
  return lidos == n;
}
/* A body cut halfway can still count as a success (see baixarImagem) and would take the place of a good file: the
 * end of the picture has to be there. */
static int ricInteira(const unsigned char *b, long n) {
  long i;
  if (b[0] == 'R')
    return ((long)b[4] | (long)b[5] << 8 | (long)b[6] << 16 | (long)(b[7] & 0x7f) << 24) <= n - 8;
  if (b[0] == 'G') return 1;
  for (i = n - 2; i >= 4 && i > n - 4096; i--)
    if (b[0] == 0xFF ? b[i] == 0xFF && b[i + 1] == 0xD9 : i + 4 <= n && !memcmp(b + i, "IEND", 4)) return 1;
  return 0;
}
static void ricUno(const char *url) {
  char dst[600];
  long n = 0;
  int uguale;
  unsigned char *b;
  nomeDeCache(url, dst, sizeof dst);
  if (access(dst, F_OK) != 0) return;
  b = (unsigned char *)baixarImagem(url, &n, &ricTraccia);
  if (b && !ricInteira(b, n)) { free(b); b = NULL; }
  if (!b) {   /* the old one stays; again tomorrow */
    ricData(dst, (long)time(NULL) - ricValidade(url) + NV_RIC_GIORNO);
    return;
  }
  uguale = ricUguale(dst, b, n);
  if (uguale == 0) {
    char buf[160];
    int ok = gravarArquivo(dst, ".nova", b, n);
    printf("[tex] arte ricontrollata, nuova%s: %s\n", ok ? "" : " (non salvata)", urlLog(url, buf, sizeof buf));
    fflush(stdout);
  }
  free(b);
  if (uguale >= 0) ricData(dst, (long)time(NULL));
}
static void *fioRicontrollo(void *arg) {
  int i;
  (void)arg;
  // No nice of its own: it takes locks the drawing takes too (poster provider, art sources), and a worker stopped with
  // one in hand would hold the frame. It stays with the other workers (android.c); the pause is what keeps it light.
  // The dates given meanwhile are written down along the way: a session shorter than the wait would lose them, and
  // files of unknown age would be given a new one every time and never come due.
  for (i = 0; i < 4; i++) { SDL_Delay((NV_RIC_ATTESA_MS + 3) / 4); ricSalvar(); }
  for (;;) {
    char *url = NULL;
    pthread_mutex_lock(&ricMtx);
    while (!ricSujo && !(ricFilaN && ricFeitos < NV_RIC_SESSIONE)) pthread_cond_wait(&ricCond, &ricMtx);
    if (ricFilaN && ricFeitos < NV_RIC_SESSIONE && rodando && !pressaoPlayLigada) {
      url = ricFila[0];
      memmove(ricFila, ricFila + 1, (size_t)--ricFilaN * sizeof *ricFila);
      snprintf(ricEmCurso, sizeof ricEmCurso, "%s", url);
      ricFeitos++;
    }
    pthread_mutex_unlock(&ricMtx);
    if (url) {
      ricUno(url);
      free(url);
      pthread_mutex_lock(&ricMtx); ricEmCurso[0] = 0; pthread_mutex_unlock(&ricMtx);
    }
    ricSalvar();
    SDL_Delay(NV_RIC_PAUSA_MS);
  }
  return NULL;
}
static void ricIniciar(void) {
  pthread_t t;
  pthread_mutex_lock(&ricMtx);
  ricCarregar();
  pthread_mutex_unlock(&ricMtx);
  if (pthread_create(&t, NULL, fioRicontrollo, NULL) == 0) pthread_detach(t);
}
/* The saved file of `url` has just been used. Memory only, no I/O: it runs on the network and decode threads. */
static void ricVisto(const char *url, const char *dst) {
  const long validade = ricValidade(url), agora = (long)time(NULL);
  RicData *d;
  int i;
  if (!validade || agora < NV_RIC_OROLOGIO) return;
  pthread_once(&ricOnce, ricIniciar);
  pthread_mutex_lock(&ricMtx);
  d = ricAchar(ricChave(dst), 1);
  if (!d->quando || (long)d->quando > agora + NV_RIC_GIORNO) {
    // Saved before this table existed, or dated by a clock that was ahead: the age is unknown. A date spread over the whole period by the name, so
    // that an art cache of thousands does not come due on the same day.
    d->quando = (uint32_t)(agora - (long)(d->h % (uint32_t)validade));
    ricSujo = 1;
    pthread_cond_signal(&ricCond);
  } else if (agora - (long)d->quando >= validade && ricFilaN < NV_RIC_FILA && strcmp(ricEmCurso, url)) {
    for (i = 0; i < ricFilaN && strcmp(ricFila[i], url); i++) {}
    if (i == ricFilaN && (ricFila[ricFilaN] = strdup(url)) != NULL) {
      ricFilaN++;
      pthread_cond_signal(&ricCond);
    }
  }
  pthread_mutex_unlock(&ricMtx);
}
/* `url` has just come from the network. */
static void ricBaixado(const char *url, const char *dst) {
  const long agora = (long)time(NULL);
  if (!ricValidade(url) || agora < NV_RIC_OROLOGIO) return;
  pthread_once(&ricOnce, ricIniciar);
  ricData(dst, agora);
}
