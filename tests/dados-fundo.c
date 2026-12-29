// Casa (2026-12-29): the background writer (dados_gravar_fundo) used on the way out of the player: the caller never waits
// for the disk, the newest content wins, a read sees what is still queued, a deleted file stays deleted, and
// dados_esperar_fundo leaves everything on disk. A slow rename stands for the TV's flash.
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static int renames;
static int renomeLento(const char *a, const char *b);
#define rename renomeLento
#define NV_DADOS_FUNDO_TESTE 1
#include "../src/dados.c"
#undef rename
static int renomeLento(const char *a, const char *b) { usleep(60000); __atomic_add_fetch(&renames, 1, __ATOMIC_SEQ_CST); return rename(a, b); }

static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void eIgual(const char *nome, const char *quer) {
  char *t = dados_ler(nome);
  if (!quer) assert(!t); else { assert(t && !strcmp(t, quer)); }
  free(t);
}
static int noDisco(const char *nome, const char *quer) {
  char cam[700], b[64] = ""; FILE *f;
  snprintf(cam, sizeof cam, "%s/%s", dados_dir(), nome);
  if (!(f = fopen(cam, "r"))) return quer == NULL;
  b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f);
  return quer && !strcmp(b, quer);
}

int main(void) {
  char t[32]; int i; double t0;
  dados_iniciar(".");
  // The caller does not wait, and a read right after sees the new content.
  t0 = ms();
  assert(dados_gravar_fundo("progresso.txt", "a"));
  assert(dados_gravar_fundo("fontevolta.txt", "b"));
  eIgual("progresso.txt", "a"); eIgual("fontevolta.txt", "b");
  assert(ms() - t0 < 30);
  dados_esperar_fundo();
  assert(noDisco("progresso.txt", "a") && noDisco("fontevolta.txt", "b"));
  // Many versions of one file: few writes, the last one stays.
  renames = 0;
  for (i = 0; i < 100; i++) { snprintf(t, sizeof t, "v%d", i); assert(dados_gravar_fundo("progresso.txt", t)); eIgual("progresso.txt", t); }
  dados_esperar_fundo();
  assert(noDisco("progresso.txt", "v99") && renames <= 3);
  // Deleted while queued, and while being written: it does not come back.
  dados_gravar_fundo("x.txt", "1"); dados_gravar_fundo("fontevolta.txt", "2"); dados_apagar("fontevolta.txt");
  usleep(20000); dados_apagar("x.txt");
  dados_esperar_fundo();
  assert(noDisco("x.txt", NULL) && noDisco("fontevolta.txt", NULL));
  eIgual("x.txt", NULL);
  // Written again after the deletion.
  dados_gravar_fundo("x.txt", "3"); dados_apagar("x.txt"); dados_gravar_fundo("x.txt", "4"); eIgual("x.txt", "4");
  // More names than the queue holds: none is lost.
  for (i = 0; i < 14; i++) { char n[32]; snprintf(n, sizeof n, "n%d.txt", i); snprintf(t, sizeof t, "%d", i); assert(dados_gravar_fundo(n, t)); }
  dados_esperar_fundo();
  for (i = 0; i < 14; i++) { char n[32]; snprintf(n, sizeof n, "n%d.txt", i); snprintf(t, sizeof t, "%d", i); assert(noDisco(n, t)); }
  assert(noDisco("x.txt", "4"));
  puts("dados-fundo: ok");
  return 0;
}
