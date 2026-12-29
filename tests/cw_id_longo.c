// Casa (2026-12-29): a film from an add-on with its own long id ("hdhub:o-senhor-dos-aneis-as-duas-torres") was in Continue watching until
// the app closed, then it was gone: progresso.txt was written whole and read back with 23 characters for the id, no spaces.
// Real progresso.c; the "disk" is in memory. `mesmaObra` comes from descoberta.c (cw_id_longo.sh).
#include "progresso.h"
#include "catalogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cw_id_longo_obra.inc"

static char *arqs[4]; static char nomes[4][32];
static int slot(const char *n, int criar) {
  int i;
  for (i = 0; i < 4; i++) if (nomes[i][0] && !strcmp(nomes[i], n)) return i;
  for (i = 0; criar && i < 4; i++) if (!nomes[i][0]) { snprintf(nomes[i], sizeof nomes[i], "%s", n); return i; }
  return -1;
}
char *dados_ler(const char *n) { int i = slot(n, 0); return i >= 0 && arqs[i] ? strdup(arqs[i]) : NULL; }
int dados_gravar(const char *n, const char *c) { int i = slot(n, 1); free(arqs[i]); arqs[i] = strdup(c); return 1; }
int dados_apagar(const char *n) { int i = slot(n, 0); if (i >= 0) { free(arqs[i]); arqs[i] = NULL; } return 1; }
int perfis_ativo(void) { return 1; }
static long long agora = 1757000000000LL;
static long long relogio(void) { return agora; }

static int erros;
static void vale(int ok, const char *o_que) { if (!ok) { erros++; printf("FALHA: %s\n", o_que); } }

int main(void) {
  static const char *const IDS[] = {
    "tt0111161", "tmdb:123456", "kitsu:41370",
    "hdhub:o-senhor-dos-aneis-as-duas-torres", "hdhub:o-senhor-dos-aneis-o-retorno-do-rei",
    "pengu:0123456789abcdef01234567", "addon:film with spaces" };
  enum { N = sizeof IDS / sizeof *IDS };
  ProgRegistro v[PROG_MAX], r;
  char chave[48], msg[160];
  int i;
  prog_definir_relogio(relogio);
  for (i = 0; i < N; i++) { agora += 1000; vale(prog_gravar_local(IDS[i], 0, 0, 1200, 7200, 1), "gravar"); }
  agora += 1000;
  vale(prog_gravar_local("addon:uma-serie-com-nome-bem-longo", 2, 5, 600, 2400, 1), "gravar o episodio");
  vale(prog_ler(v, PROG_MAX) == N + 1, "todos na sessao");

  // The app closes and opens again.
  prog_invalidar();
  for (i = 0; i < N; i++) {
    prog_chave(chave, sizeof chave, IDS[i], 0, 0);
    snprintf(msg, sizeof msg, "depois de reabrir falta %s", IDS[i]);
    vale(prog_por_chave(chave, &r) && !strcmp(r.contentId, IDS[i]) && r.posSeg == 1200 && r.durSeg == 7200 && r.tocou == 1, msg);
  }
  prog_chave(chave, sizeof chave, "addon:uma-serie-com-nome-bem-longo", 2, 5);
  vale(prog_por_chave(chave, &r) && r.temporada == 2 && r.episodio == 5 && !strcmp(r.tipo, "series"), "depois de reabrir falta o episodio");
  // Another film is watched: the file is rewritten, and nobody is lost for good.
  agora += 1000;
  prog_gravar_local("tt0000001", 0, 0, 1200, 7200, 1);
  prog_invalidar();
  vale(prog_ler(v, PROG_MAX) == N + 2, "a gravacao seguinte apagou os que nao foram lidos");

  // Taking one out does not take out the other that starts with the same 23 characters, and it stays out after reopening.
  prog_ocultar_continuar(IDS[3]);
  prog_marcar_removido(IDS[3]);
  prog_invalidar();
  vale(prog_oculto_vence(IDS[3], agora - 1) && prog_removido_vence(IDS[3], agora - 1), "o tirado voltou");
  vale(!prog_oculto_vence(IDS[4], agora - 1), "ocultar um escondeu o outro");
  vale(!prog_removido_vence(IDS[4], agora - 1), "remover um escondeu o outro");
  // Watched again here: it comes back.
  agora += 1000;
  prog_gravar_local(IDS[3], 0, 0, 1500, 7200, 1);
  vale(!prog_oculto_vence(IDS[3], 0) && !prog_removido_vence(IDS[3], 0), "assistido de novo e nao voltou");

  // The row joins the sources by work: two films are not one.
  { static CatItem a, b;
    snprintf(a.imdb, sizeof a.imdb, "%s", IDS[3]); snprintf(b.imdb, sizeof b.imdb, "%s", IDS[4]);
    vale(!mesmaObra(&a, &b) && mesmaObra(&a, &a), "dois filmes viraram um na uniao das fontes"); }

  // A file already on the disk, written by the versions before, brings its films back.
  prog_esquecer_tudo();
  { char *t; prog_gravar_local("tt0111161", 0, 0, 60, 7200, -1); t = dados_ler("progresso.txt");
    vale(t && strchr(t, '\n'), "cabecalho"); if (t) strchr(t, '\n')[1] = 0;
    { char m[600]; snprintf(m, sizeof m, "%s1\t%s\t%s\tmovie\t0\t0\t1200\t7200\t1757000000000\t1\t1\n", t ? t : "", IDS[3], IDS[3]);
      dados_gravar("progresso.txt", m); }
    free(t); prog_invalidar();
    vale(prog_por_chave(IDS[3], &r), "arquivo de antes"); }

  if (erros) { printf("cw_id_longo: %d falha(s)\n", erros); return 1; }
  puts("cw_id_longo: PASS (o filme de id longo continua na fileira depois de fechar o app)");
  return 0;
}
