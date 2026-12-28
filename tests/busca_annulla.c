// Casa (2026-12-27): B66, a new search word must not wait for the requests of the previous one.
// The real workers of descoberta.c on several threads; only the network is fake, and it honours the
// cancel flag the way rede.c does (looked at every so often, not at once).
//
//   bash tests/busca_annulla.sh
#include <assert.h>
#include <time.h>
#include <unistd.h>
#include "../src/rede.h"
#define main detalhe_fixture_main
#include "detalheanime.c"
#undef main

// Defined in busca_annulla_rede.c: here descoberta.c already has its weak one, in the same unit.
extern _Thread_local volatile int *meuCancela;

static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static int emVoo, maxEmVoo, pedidosNuvio;
static int fermoMs = 3000;        // how long a stuck request lasts when nobody cancels it
static int passoMs = 200;         // how often the "network" looks at the flag
static const char *fermo;         // the requests carrying this text get stuck
static int surdo;                 // 1 = ignores the flag (the Android fallback cannot be cut)

static double ora(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
static void rede(const char *url) {
  int ms = fermo && strstr(url, fermo) ? fermoMs : 60, k;
  pthread_mutex_lock(&tr);
  if (++emVoo > maxEmVoo) maxEmVoo = emVoo;
  if (strstr(url, "catalog.nuvio.tv")) pedidosNuvio++;
  pthread_mutex_unlock(&tr);
  for (k = 0; k < ms && (surdo || !meuCancela || !*meuCancela); k += passoMs)
    usleep((useconds_t)(ms - k < passoMs ? ms - k : passoMs) * 1000);
  pthread_mutex_lock(&tr); emVoo--; pthread_mutex_unlock(&tr);
}
static void preparar(int addons) {
  int k;
  static const char *OLD = "{\"metas\":[{\"id\":\"tt1\",\"type\":\"movie\",\"name\":\"old du\",\"poster\":\"https://p/1.jpg\"}]}";
  static const char *DUNE = "{\"metas\":[{\"id\":\"tt2\",\"type\":\"movie\",\"name\":\"new dune\",\"poster\":\"https://p/2.jpg\"}]}";
  nRotas = 0; pedidoMetaHook = rede;
  nPedidos = 64;   // the fixture's list of addresses is full: several threads write to it here
  rota("search=dune", DUNE); rota("search=old", OLD);
  metaprov_zerar_pausa();
  desc_alvos_busca_zerar();
  for (k = 0; k < addons; k++) {
    char b[64];
    snprintf(b, sizeof b, "https://addon%d.test", k);
    desc_alvo_busca(b, "movie", "c", "F", b + 8);
    desc_alvo_busca(b, "series", "c", "S", b + 8);
  }
  pthread_mutex_lock(&tr); maxEmVoo = emVoo; pedidosNuvio = 0; pthread_mutex_unlock(&tr);
}
static int respostas(const char *t) {
  int i, n = 0;
  for (i = 0; i < desc_busca_n_alvos(); i++) n += desc_busca_alvo_n(i, t) > 0;
  return n;
}
static double esperar(const char *t, int n, int teto) {
  double t0 = ora();
  while (respostas(t) < n && ora() - t0 < teto) usleep(5000);
  return ora() - t0;
}
// Waits until n requests are in flight, so the test does not depend on how fast the machine is.
static void inVolo(int n) {
  double t0 = ora();
  int v;
  do { usleep(2000);
    pthread_mutex_lock(&tr); v = emVoo; pthread_mutex_unlock(&tr);
  } while (v < n && ora() - t0 < 5000);
  assert(v == n);
}
static void acabar(void) {
  double t0 = ora();
  int v;
  do { usleep(5000);
    pthread_mutex_lock(&buscaTrava); v = fiosVivos + fiosVelhos; pthread_mutex_unlock(&buscaTrava);
  } while (v && ora() - t0 < 20000);
  assert(!fiosVivos && !fiosVelhos && !desc_buscando());
  for (v = 0; v < BUSCA_FIOS_TOTAL; v++) assert(!buscaFios[v].emUso && !buscaFios[v].cancela);
}

int main(void) {
  CatItem it;
  double ms;
  int i, k;

  // 1. One dead add-on, one word: the seven other catalogs do not queue behind it.
  preparar(4); fermo = "addon0"; desc_buscar("dune");
  ms = esperar("dune", 8, 8000);
  printf("one dead add-on: healthy catalogs in %.0f ms\n", ms);
  assert(ms < 1200);
  desc_buscar(""); acabar();

  // 2. The previous word is stuck EVERYWHERE; the new one answers without waiting for it.
  preparar(4); fermo = "search=old"; desc_buscar("old"); inVolo(6);
  fermo = "none"; ms = ora(); desc_buscar("dune");
  esperar("dune", 10, 8000); ms = ora() - ms;
  printf("new word after a stuck one: all in %.0f ms\n", ms);
  assert(ms < 1200);
  // Nothing of the old word is ever shown, not even once its workers are back.
  acabar();
  assert(respostas("old") == 0 && respostas("dune") == 10);
  for (i = 0; i < desc_busca_n_alvos(); i++) {
    assert(desc_busca_alvo_item(i, 0, &it)); assert(!strcmp(it.titulo, "new dune"));
  }

  // 3. A dropped Nuvio request is not a Nuvio failure: the catalog is not put on pause.
  preparar(0); fermo = "catalog.nuvio.tv"; desc_buscar("old"); inVolo(2);
  fermo = "none"; desc_buscar("dune"); esperar("dune", 2, 8000); acabar();
  assert(metaprov_nuvio_primeiro("tt1"));
  assert(pedidosNuvio == 4);
  puts("a dropped request does not pause the Nuvio catalog");

  // 4. Many words in a row on a network that cannot be cut: never more than the ceiling, the search still
  // says it is searching, and the last word gets all its answers.
  preparar(7); surdo = 1; fermo = "search=old"; fermoMs = 700;
  for (k = 0; k < 8; k++) {
    char t[24];
    snprintf(t, sizeof t, "old%d", k); desc_buscar(t); usleep(20000);
    assert(desc_buscando());
  }
  fermo = "none"; desc_buscar("dune"); assert(desc_buscando());
  ms = esperar("dune", 16, 8000); acabar();
  printf("9 words in a row: %d requests at most, last word complete in %.0f ms\n", maxEmVoo, ms);
  assert(respostas("dune") == 16 && maxEmVoo <= BUSCA_FIOS_TOTAL && maxEmVoo > BUSCA_FIOS);
  surdo = 0; fermoMs = 3000;

  // 5. Profile or add-on list changed in the middle: the workers leave and publish nothing.
  preparar(4); fermo = "search=old"; desc_buscar("old"); inVolo(6);
  ms = ora(); desc_alvos_busca_zerar(); assert(!desc_buscando()); acabar(); ms = ora() - ms;
  printf("list changed: workers gone in %.0f ms\n", ms);
  assert(ms < 1000 && respostas("old") == 0);
  desc_buscar("old"); usleep(50000); assert(desc_buscando());   // the same word is asked again
  desc_buscar(""); acabar();
  puts("ok busca_annulla");
  return 0;
}
