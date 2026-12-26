// The first-time queue (novidadesfila.h): a new install, an update from 1.7.x, and the second opening.
// Casa (2026-12-22): the old cards are gone; what is left to check is the answer and the marks it writes.
//   novidades_fila nova|atualizou|segunda   (NUVIO_DADOS = data folder, see the .sh)
#include "novidadesfila.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int existe(const char *a) { char *s = dados_ler(a); int ok = s != NULL; free(s); return ok; }

static void todasGravadas(void) {
  int i;
  for (i = 0; i < novidadesfila_n(); i++) assert(existe(novidadesfila_arquivo(i)));
}

int main(int argc, char **argv) {
  const char *modo = argc > 1 ? argv[1] : "";
  const char *dir = getenv("NUVIO_DADOS");
  int i;
  assert(dir && dir[0]);
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  if (!strcmp(modo, "nova")) {
    for (i = 0; i < novidadesfila_n(); i++) assert(!existe(novidadesfila_arquivo(i)));
    assert(novidadesfila_preparar() == NF_NOVA);
    todasGravadas();
    puts("PASS: new install, every old mark written");
  } else if (!strcmp(modo, "atualizou")) {
    assert(dados_gravar("novidades-170-ui.txt", "1\n"));   // saw only the 1.7 card: the worst case
    assert(novidadesfila_preparar() == NF_ATUALIZOU);
    todasGravadas();
    puts("PASS: update from 1.7.x, the missing marks written");
  } else if (!strcmp(modo, "segunda")) {
    assert(dados_gravar(NF_ARQ_180, "1\n"));
    assert(novidadesfila_preparar() == NF_NADA);
    puts("PASS: second opening, nothing to do");
  } else return 2;
  return 0;
}
