// The network goes silent (Mi Box, 28/12/2026, 15 s without any answer): art already saved must not wait for it.
#include "nvtmp.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
static char *redeTeste(const char *url, int timeout, long *n);
#define rede_baixar_bin redeTeste
#ifndef NV_TEX_FILE
#define NV_TEX_FILE "../src/tex_cache.c"
#endif
#include NV_TEX_FILE
#undef rede_baixar_bin

static _Atomic int silenzio = 1, chiamate, daDecode;
static SDL_threadID decodeId[2];
static unsigned char png[4096]; static long nPng;

static char *redeTeste(const char *url, int timeout, long *n) {
  SDL_threadID io = SDL_ThreadID(); char *b;
  (void)url; (void)timeout;
  atomic_fetch_add(&chiamate, 1);
  if (io == decodeId[0] || io == decodeId[1]) atomic_fetch_add(&daDecode, 1);
  while (atomic_load(&silenzio)) SDL_Delay(5);
  b = malloc((size_t)nPng); assert(b); memcpy(b, png, (size_t)nPng); *n = nPng;
  return b;
}
static void salva(const char *url) {
  char dst[600]; FILE *f;
  nomeDeCache(url, dst, sizeof dst);
  f = fopen(dst, "wb"); assert(f && fwrite(png, (size_t)nPng, 1, f) == 1); assert(!fclose(f));
}
static int stato(const char *url) {
  int e = -1;
  SDL_LockMutex(mtx);
  for (int i = 0; i < nMax; i++) if (!strcmp(itens[i].caminho, url)) e = itens[i].estado;
  SDL_UnlockMutex(mtx);
  return e;
}
// The Home asks for the same art at every frame.
static int decodificata(const char *url, int ms) {
  Uint32 t0 = SDL_GetTicks();
  while (SDL_GetTicks() - t0 < (Uint32)ms) {
    (void)tex_obter(url);
    if (stato(url) == DECODIFICADO) return 1;
    SDL_Delay(5);
  }
  return 0;
}

int main(int argc, char **argv) {
  static const char SPARITA[] = "https://posters.example/gone.png", DOPO[] = "https://posters.example/after.png",
                    TETTO[] = "https://posters.example/ceiling.png";
  char dir[NVT_MAX], p[700], url[200]; FILE *f; SDL_Thread *t[3]; SDL_Surface *s;
  const char *solo = argc > 1 ? argv[1] : "";
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  nvt_set(dir, sizeof dir, "/nuvio-reteferma-XXXXXX"); assert(mkdtemp(dir));
  snprintf(p, sizeof p, "%s/.limpo-143", dir); f = fopen(p, "w"); assert(f); fclose(f);
  snprintf(p, sizeof p, "%s/source.png", dir);
  s = SDL_CreateRGBSurfaceWithFormat(0, 16, 24, 32, SDL_PIXELFORMAT_ABGR8888); assert(s);
  srand(7);   // noise: the cache refuses files of 512 bytes or less
  for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w * 4; x++)
    ((Uint8 *)s->pixels)[y * s->pitch + x] = (Uint8)(x % 4 == 3 ? 255 : rand());
  assert(!IMG_SavePNG(s, p)); SDL_FreeSurface(s);
  f = fopen(p, "rb"); assert(f); nPng = (long)fread(png, 1, sizeof png, f); fclose(f); remove(p);
  assert(nPng > 512 && nPng < (long)sizeof png);

  tex_cache_dir(dir);
  mtx = SDL_CreateMutex(); cond = SDL_CreateCond(); condDec = SDL_CreateCond(); condLivre = SDL_CreateCond();
  assert(mtx && cond && condDec && condLivre);
  nMax = 24;   // ceiling of 8 in flight, as on the TV
  orcamento = 48L * 1048576;
  salva(SPARITA); salva(DOPO); salva(TETTO);
  cachearte_nativo_indice_construir();
  { char dst[600]; nomeDeCache(SPARITA, dst, sizeof dst); assert(!remove(dst)); }   // deleted behind the index
  rodando = 1;
  t[0] = SDL_CreateThread(threadRede, "net", (void *)(intptr_t)0);
  t[1] = SDL_CreateThread(threadDecode, "dec1", NULL);
  t[2] = SDL_CreateThread(threadDecode, "dec2", NULL);
  assert(t[0] && t[1] && t[2]);
  decodeId[0] = SDL_GetThreadID(t[1]); decodeId[1] = SDL_GetThreadID(t[2]);

  if (strcmp(solo, "tetto")) {
    // In the index but no longer on disk: the network is asked by the network thread, and the decode goes on.
    (void)tex_obter(SPARITA);
    for (int i = 0; i < 400 && !atomic_load(&chiamate); i++) SDL_Delay(5);
    assert(atomic_load(&chiamate) == 1);
    assert(!atomic_load(&daDecode));
    assert(decodificata(DOPO, 2000));
    SDL_LockMutex(mtx); assert(decodeReservado == 0); SDL_UnlockMutex(mtx);
    puts("ok  a file gone from the disk does not stop the decode");
  }
  // The ceiling is full of requests that wait for the network: the saved one still goes through.
  for (int i = 0; i < 8; i++) { snprintf(url, sizeof url, "https://posters.example/net/%d.png", i); (void)tex_obter(url); }
  SDL_LockMutex(mtx); assert(emVoo() == 8); SDL_UnlockMutex(mtx);
  assert(decodificata(TETTO, 2000));
  // An unsaved one still waits outside: the ceiling of the network did not grow.
  (void)tex_obter("https://posters.example/net/extra.png");
  assert(stato("https://posters.example/net/extra.png") == -1);
  puts("ok  saved art passes a ceiling full of network requests");

  // The network is back: whatever was waiting arrives, the lost file too.
  atomic_store(&silenzio, 0);
  if (strcmp(solo, "tetto")) assert(decodificata(SPARITA, 5000));
  assert(decodificata("https://posters.example/net/0.png", 5000));
  assert(!atomic_load(&daDecode));
  SDL_LockMutex(mtx); rodando = 0; SDL_CondBroadcast(cond); SDL_CondBroadcast(condDec); SDL_CondBroadcast(condLivre);
  SDL_UnlockMutex(mtx);
  for (int i = 0; i < 3; i++) SDL_WaitThread(t[i], NULL);
  assert(decodeReservado == 0);
  puts("tex_rete_ferma: ok");
  return 0;
}
