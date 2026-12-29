// Reddit, S4S3350Z: the first line of the held-OK menu of a poster plays the title, with the word of the page's button.
#include "../src/ctxmenu.c"
#include <assert.h>

static int falhas;
static void quer(const char *caso, int cond) {
  printf("%s %s\n", cond ? "ok    " : "FAILED", caso);
  if (!cond) falhas++;
}
static int linha(int acao) { for (int i = 0; i < nOps; i++) if (ops[i].acao == acao) return i; return -1; }
static void abre(const char *tipo, int pct) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.imdb, sizeof c.imdb, "tt0000201");
  snprintf(c.titulo, sizeof c.titulo, "Titolo di prova");
  c.progresso = pct;
  cat_definir_tudo(&c, 1, NULL, 0);
  ctx_abrir(0);
  montar();
}
int main(void) {
  int como = -1;
  abre("movie", 0);
  quer("film: Play is the first line", linha(OP_TOCAR) == 0 && !strcmp(ops[0].rot, "Reproduzir"));
  quer("the page and the trailer are still there", linha(OP_DETALHES) == 1 && linha(OP_TRAILER) > 1);
  quer("and the one in focus", foco == 0);
  aplicar();
  quer("it asks app.c to play this title", ctx_pediu_titulo(&como) == 0 && como == 3);
  quer("once", ctx_pediu_titulo(&como) < 0);
  abre("movie", 40);
  quer("film left half way: Resume", linha(OP_TOCAR) == 0 && !strcmp(ops[0].rot, "Retomar"));
  abre("movie", 100);
  quer("film watched: Play again", linha(OP_TOCAR) == 0 && !strcmp(ops[0].rot, "Reproduzir"));
  abre("series", 0);
  quer("series: Play is the first line", linha(OP_TOCAR) == 0);
  abre("channel", 0);
  quer("not a film nor a series: no Play", linha(OP_TOCAR) < 0);
  quer("every line fits", nOps < CTX_MAX);
  printf(falhas ? "ctxmenu_tocar: %d FAILED\n" : "ctxmenu_tocar: PASS\n", falhas);
  return falhas ? 1 : 0;
}
