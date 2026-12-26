// Casa (2026-12-22): return from another app (src/retornoapp.c). Real module, with the disk and the
// active profile replaced by memory, plus the time faked through the line reader.
#include "retornoapp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int falhas;
#define CHECK(c) do { if (!(c)) { printf("FALHA %s:%d %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

// ---- stubs: dados.h and perfis.h ----
static char disco[256];
static int temDisco, perfil = 1;
int dados_gravar(const char *nome, const char *c) {
  if (strcmp(nome, RETORNO_ARQ)) return 0;
  snprintf(disco, sizeof disco, "%s", c); temDisco = 1; return 1;
}
char *dados_ler(const char *nome) {
  if (strcmp(nome, RETORNO_ARQ) || !temDisco) return NULL;
  char *v = malloc(strlen(disco) + 1); strcpy(v, disco); return v;
}
int dados_apagar(const char *nome) { if (strcmp(nome, RETORNO_ARQ)) return 0; temDisco = 0; return 1; }
int perfis_ativo(void) { return perfil; }

// ---- the title on screen ----
static const char *emCena = "tt17491088";
static int emCenaSerie = 1;
static int titulo(char *imdb, unsigned tam, int *serie) {
  if (!emCena) return 0;
  snprintf(imdb, tam, "%s", emCena); *serie = emCenaSerie; return 1;
}

int main(void) {
  RetornoApp r, l;
  DeepLink d;
  char linha[160];
  long agora = (long)time(NULL);

  // Pure format and read.
  memset(&r, 0, sizeof r);
  r.quando = 1000; r.perfil = 2; r.serie = 1; strcpy(r.imdb, "tt0944947"); strcpy(r.servico, "Netflix\nX");
  CHECK(retorno_formatar(linha, sizeof linha, &r));
  CHECK(!strchr(linha, '\n') || strchr(linha, '\n') == linha + strlen(linha) - 1);   // one line only
  CHECK(retorno_ler_linha(linha, 1000 + 60, &l));
  CHECK(l.perfil == 2 && l.serie == 1 && !strcmp(l.imdb, "tt0944947") && !strcmp(l.servico, "Netflix X"));
  CHECK(retorno_ler_linha(linha, 1000 + RETORNO_VALIDADE_S, &l));
  CHECK(!retorno_ler_linha(linha, 1000 + RETORNO_VALIDADE_S + 1, &l));   // too old
  CHECK(!retorno_ler_linha(linha, 999, &l));                               // clock went back
  CHECK(!retorno_ler_linha("2 1000 1 0 tt1 x\n", 1001, &l));
  CHECK(!retorno_ler_linha("1 1000 1 0 603 x\n", 1001, &l));               // not an IMDb id
  CHECK(!retorno_ler_linha("1 1000 0 0 tt0944947 x\n", 1001, &l));         // no profile
  CHECK(!retorno_ler_linha("lixo", 1001, &l) && !retorno_ler_linha("", 1001, &l));
  strcpy(r.imdb, "tt12;rm"); CHECK(!retorno_formatar(linha, sizeof linha, &r));
  strcpy(r.imdb, "tt0944947"); r.servico[0] = 0;
  CHECK(retorno_formatar(linha, sizeof linha, &r) && retorno_ler_linha(linha, 1001, &l));

  // No provider or no title on screen: no mark.
  retorno_marcar("Netflix", NULL); CHECK(!temDisco);
  retorno_registrar(titulo);
  emCena = NULL; retorno_marcar("Netflix", NULL); CHECK(!temDisco);
  emCena = "tt17491088";

  // 1. The process survives Netflix: the return erases the mark, the next start opens nothing.
  retorno_marcar("Netflix", NULL); CHECK(temDisco);
  retorno_voltou(); CHECK(!temDisco);
  retorno_arranque(); CHECK(!retorno_pegar(1, &d));

  // 2. Android kills it: the next start reopens the page once, for the same profile.
  retorno_marcar("Netflix", NULL); CHECK(temDisco);
  retorno_arranque(); CHECK(!temDisco);            // read and erased at startup
  CHECK(retorno_pegar(1, &d));
  CHECK(d.tipo == DL_TITULO && d.serie == 1 && !strcmp(d.imdb, "tt17491088") && !d.tmdb);
  CHECK(!retorno_pegar(1, &d));                     // once only
  retorno_arranque(); CHECK(!retorno_pegar(1, &d)); // nor at the start after that

  // 3. Another profile chosen: dropped, not kept for later.
  perfil = 1; emCenaSerie = 0; emCena = "tt1375666";
  retorno_marcar("Prime Video", NULL);
  retorno_arranque();
  CHECK(!retorno_pegar(5, &d));
  CHECK(!retorno_pegar(1, &d));

  // 4. A movie mark comes back as a movie.
  perfil = 3; retorno_marcar(NULL, NULL); retorno_arranque(); perfil = 1;
  CHECK(retorno_pegar(3, &d) && d.serie == 0 && !strcmp(d.imdb, "tt1375666"));

  // 6. The sheet's title wins over the page: same title keeps the page type, an episode id says series,
  //    a different movie title stays a movie; with nothing anywhere, no mark.
  emCena = "tt17491088"; emCenaSerie = 1;
  retorno_marcar("Netflix", "tt17491088"); retorno_arranque();
  CHECK(retorno_pegar(1, &d) && d.serie == 1 && !strcmp(d.imdb, "tt17491088"));
  retorno_marcar("Netflix", "tt0944947:2:3"); retorno_arranque();
  CHECK(retorno_pegar(1, &d) && d.serie == 1 && !strcmp(d.imdb, "tt0944947"));
  retorno_marcar("Netflix", "tt1375666"); retorno_arranque();
  CHECK(retorno_pegar(1, &d) && d.serie == 0 && !strcmp(d.imdb, "tt1375666"));
  emCena = NULL; retorno_marcar("Netflix", ""); CHECK(!temDisco);
  retorno_marcar("Netflix", "603"); CHECK(!temDisco);   // not an IMDb id: nothing written
  emCena = "tt17491088";

  // 5. Mark older than the limit: ignored and erased.
  snprintf(disco, sizeof disco, "1 %ld 1 1 tt17491088 Netflix\n", agora - RETORNO_VALIDADE_S - 5); temDisco = 1;
  retorno_arranque(); CHECK(!temDisco && !retorno_pegar(1, &d));

  if (falhas) { printf("retornoapp: %d falhas\n", falhas); return 1; }
  printf("retornoapp: ok\n");
  return 0;
}
