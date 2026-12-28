// B65: art saved on disk is looked at again after some days, in the background, without anyone waiting for it.
#include "nvtmp.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL2/SDL.h>
static _Atomic long adesso = 1800000000L;
static long tempoTeste(void) { return atomic_load(&adesso); }
static char *redeTeste(const char *url, int timeout, long *n);
#define NV_RIC_ATTESA_MS 1
#define NV_RIC_PAUSA_MS 5
#define rede_baixar_bin redeTeste
#define time(x) ((time_t)tempoTeste())
#include "../src/tex_cache.c"
#undef time
#undef rede_baixar_bin

static _Atomic int scaricate, senzaRete, versione = 1, aMeta;
static char *redeTeste(const char *url, int timeout, long *n) {
  unsigned char *b;
  (void)url; (void)timeout;
  atomic_fetch_add(&scaricate, 1);
  if (atomic_load(&senzaRete)) return NULL;
  b = calloc(1, 2048);
  b[0] = 0xff; b[1] = 0xd8; b[100] = (unsigned char)atomic_load(&versione);
  if (!atomic_load(&aMeta)) { b[2046] = 0xff; b[2047] = 0xd9; }   // the end of the picture
  *n = 2048;
  return (char *)b;
}
static int versioneSuDisco(const char *url) {
  char dst[600]; int v = -1; FILE *f;
  nomeDeCache(url, dst, sizeof dst);
  if ((f = fopen(dst, "rb")) != NULL) { fseek(f, 100, SEEK_SET); v = fgetc(f); fclose(f); }
  return v;
}
static long inodeDi(const char *url) {
  char dst[600]; struct stat st;
  nomeDeCache(url, dst, sizeof dst);
  return stat(dst, &st) ? -1 : (long)st.st_ino;
}
static void crea(const char *url, int v) {
  char dst[600]; unsigned char b[2048] = { 0xff, 0xd8 }; FILE *f;
  nomeDeCache(url, dst, sizeof dst);
  b[100] = (unsigned char)v;
  f = fopen(dst, "wb"); assert(f && fwrite(b, sizeof b, 1, f) == 1); assert(!fclose(f));
}
// The drawing asks for the art: always the saved file, at once, never the network.
static void usa(const char *url) {
  char dst[600]; int rete = -1;
  assert(garantirLocal(url, dst, sizeof dst, &rete, NULL) == 1 && rete == 0);
}
static int inCoda(void) { int n; pthread_mutex_lock(&ricMtx); n = ricFilaN + (ricEmCurso[0] != 0); pthread_mutex_unlock(&ricMtx); return n; }
static void aspetta(int quante) {
  int i;
  for (i = 0; i < 1000 && (atomic_load(&scaricate) < quante || inCoda()); i++) SDL_Delay(5);
  SDL_Delay(60);
  if (atomic_load(&scaricate) != quante) printf("downloads %d, wanted %d\n", atomic_load(&scaricate), quante);
  assert(atomic_load(&scaricate) == quante);
}
static uint32_t dataDi(const char *url) {
  char dst[600]; RicData *d; uint32_t q;
  nomeDeCache(url, dst, sizeof dst);
  pthread_mutex_lock(&ricMtx); d = ricAchar(ricChave(dst), 0); q = d ? d->quando : 0; pthread_mutex_unlock(&ricMtx);
  return q;
}

int main(void) {
  static const char A[] = "https://posters.example/tt1.jpg", M[] = "https://images.metahub.space/poster/medium/tt1/img",
                    T[] = "https://image.tmdb.org/t/p/w500/abc.jpg", N[] = "https://posters.example/new.jpg";
  char dir[NVT_MAX], p[700], url[200];
  long ino; int i, dovute = 0; FILE *f;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  nvt_set(dir, sizeof dir, "/nuvio-ricontrollo-XXXXXX"); assert(mkdtemp(dir));
  snprintf(p, sizeof p, "%s/.limpo-143", dir); f = fopen(p, "w"); assert(f); fclose(f);
  tex_cache_dir(dir);
  rodando = 1;

  // How long each address is good for.
  assert(ricValidade(T) == 0 && ricValidade("/local/file.png") == 0);
  assert(ricValidade(M) == 30 * NV_RIC_GIORNO && ricValidade("https://nuvio.invalid/arte/tmdb/w1280/tt1") == 30 * NV_RIC_GIORNO);
  assert(ricValidade(A) == 3 * NV_RIC_GIORNO && ricValidade("https://notmetahub.space/a.jpg") == 3 * NV_RIC_GIORNO);
  assert(ricValidade("https://posters.example/metahub.space/a.jpg") == 3 * NV_RIC_GIORNO);

  // The clock of the TV is not set yet: nothing is dated.
  crea(A, 1); crea(M, 1); crea(T, 1);
  atomic_store(&adesso, 1000); usa(A); assert(!dataDi(A));
  atomic_store(&adesso, 1800000000L);

  // Files saved before this version: an age inside the period, none due at once.
  usa(A); usa(M); usa(T);
  assert(dataDi(A) > 1800000000L - 3 * NV_RIC_GIORNO && dataDi(A) <= 1800000000L && !dataDi(T));
  for (i = 0; i < 300; i++) {
    snprintf(url, sizeof url, "https://posters.example/old/%d.jpg", i);
    crea(url, 1); usa(url);
    dovute += 1800000000L + NV_RIC_GIORNO - (long)dataDi(url) >= 3 * NV_RIC_GIORNO;
  }
  aspetta(0);
  printf("old files due on the first day: %d of 300\n", dovute);
  assert(dovute > 50 && dovute < 150);

  // Three days later the poster has been redrawn: the saved one is used at once, the new one replaces it.
  atomic_store(&versione, 2);
  atomic_fetch_add(&adesso, 3 * NV_RIC_GIORNO);
  usa(A); usa(A); usa(M); usa(T);
  aspetta(1);
  assert(versioneSuDisco(A) == 2 && versioneSuDisco(M) == 1 && versioneSuDisco(T) == 1);
  assert(dataDi(A) == (uint32_t)atomic_load(&adesso));
  usa(A); aspetta(1);

  // Nothing new: the file is not written again.
  ino = inodeDi(A);
  atomic_fetch_add(&adesso, 3 * NV_RIC_GIORNO);
  usa(A); aspetta(2);
  assert(inodeDi(A) == ino && dataDi(A) == (uint32_t)atomic_load(&adesso));

  // No network: the old one stays, and it is not asked again before tomorrow.
  atomic_store(&senzaRete, 1); atomic_store(&versione, 3);
  atomic_fetch_add(&adesso, 3 * NV_RIC_GIORNO);
  usa(A); aspetta(3); usa(A); aspetta(3);
  assert(versioneSuDisco(A) == 2);
  atomic_store(&senzaRete, 0);
  atomic_fetch_add(&adesso, NV_RIC_GIORNO);

  // The body arrives cut halfway: the good file stays.
  atomic_store(&aMeta, 1); atomic_store(&scaricate, 0);
  usa(A); aspetta(1); assert(versioneSuDisco(A) == 2);
  atomic_store(&aMeta, 0); atomic_store(&scaricate, 3);
  atomic_fetch_add(&adesso, NV_RIC_GIORNO);

  // A video is open: it waits for the end of it.
  tex_pressao_reproducao(1);
  usa(A); SDL_Delay(200); assert(atomic_load(&scaricate) == 3 && versioneSuDisco(A) == 2);
  tex_pressao_reproducao(0);
  aspetta(4); assert(versioneSuDisco(A) == 3);

  // The cache emptied while an address waits: it is not brought back.
  atomic_fetch_add(&adesso, 3 * NV_RIC_GIORNO);
  tex_pressao_reproducao(1); usa(A);
  { char dst[600]; nomeDeCache(A, dst, sizeof dst); assert(!remove(dst)); }
  tex_pressao_reproducao(0); aspetta(4);
  assert(versioneSuDisco(A) == -1);

  // Downloaded now: dated now.
  { char dst[600]; int rete = 0; assert(garantirLocal(N, dst, sizeof dst, &rete, NULL) == 1 && rete == 1); }
  aspetta(5); assert(dataDi(N) == (uint32_t)atomic_load(&adesso));

  // The poster of a provider (RPDB, Pictorium...): a second look that fails must not make the provider look broken,
  // or the saved poster would give way to the plain one.
  { static PosterProvCfg c; PosterProvStat st; char u[PP_URL_MAX]; const char *carta;
    c.prov = PP_MODELO;
    snprintf(c.modelo, sizeof c.modelo, "https://provider.example/{imdb}.jpg");
    posterprov_configurar(&c);
    assert(posterprov_montar_url(&c, "tt0000001", 0, "movie", u, sizeof u) && posterprov_e_provedor(u));
    crea(u, 1); usa(u);
    atomic_fetch_add(&adesso, 4 * NV_RIC_GIORNO);
    atomic_store(&senzaRete, 1); usa(u); aspetta(6); atomic_store(&senzaRete, 0);
    posterprov_stat(&st); assert(!st.seguidas && !st.falhas && versioneSuDisco(u) == 1);
    carta = posterprov_card("tt0000001", 0, "movie", "https://plain.example/1.jpg");
    assert(!strcmp(carta, u));
    memset(&c, 0, sizeof c); posterprov_configurar(&c); }

  // The way the network thread takes on the TV: saved = looked at again, downloaded = dated.
  { static const char U[] = "https://posters.example/used.jpg", G[] = "https://posters.example/got.jpg";
    char dst[600]; int rete = -1;
    mtx = SDL_CreateMutex(); cond = SDL_CreateCond(); condDec = SDL_CreateCond(); condLivre = SDL_CreateCond();
    assert(mtx && cond && condDec && condLivre);
    nMax = 1; orcamento = 48L * 1048576; itens[0].estado = PENDENTE; itens[0].limite = 704;
    crea(U, 1);
    snprintf(itens[0].caminho, sizeof itens[0].caminho, "%s", U);
    assert(baixarParaItem(0, U, dst, sizeof dst, &rete, NULL) == 1 && rete == 0 && dataDi(U));
    snprintf(itens[0].caminho, sizeof itens[0].caminho, "%s", G);
    assert(baixarParaItem(0, G, dst, sizeof dst, &rete, NULL) == 1 && rete == 1);
    assert(dataDi(G) == (uint32_t)atomic_load(&adesso)); }

  // Dated by a clock that was ahead: the date is given again, not waited for.
  { const uint32_t avanti = (uint32_t)(atomic_load(&adesso) + 400 * NV_RIC_GIORNO);
    char dst[600]; nomeDeCache(N, dst, sizeof dst);
    ricData(dst, (long)avanti); usa(N); assert(dataDi(N) <= (uint32_t)atomic_load(&adesso)); }
  SDL_Delay(100);

  // The dates survive a restart.
  { uint32_t prima = dataDi(N);
    pthread_mutex_lock(&ricMtx); ricN = 0; ricCarregar(); pthread_mutex_unlock(&ricMtx);
    assert(prima && dataDi(N) == prima && ricN > 300); }

  // No more than NV_RIC_SESSIONE in one session, however many are due.
  atomic_fetch_add(&adesso, 10 * NV_RIC_GIORNO);
  for (int giro = 0; giro < 12; giro++) {
    for (i = 0; i < 300; i++) { snprintf(url, sizeof url, "https://posters.example/old/%d.jpg", i); usa(url); }
    SDL_Delay(200);
  }
  printf("looked at in the session: %d, downloads %d\n", ricFeitos, atomic_load(&scaricate));
  assert(ricFeitos == NV_RIC_SESSIONE);

  // A full table gives up the oldest date and keeps answering.
  pthread_mutex_lock(&ricMtx);
  for (i = 0; i < NV_RIC_N + 50; i++) ricAchar(0x90000000u + (uint32_t)i, 1)->quando = 1900000000u + (uint32_t)i;
  assert(ricN == NV_RIC_N && ricAchar(0x90000000u + NV_RIC_N + 49, 0));
  pthread_mutex_unlock(&ricMtx);
  puts("tex_ricontrollo: ok");
  return 0;
}
