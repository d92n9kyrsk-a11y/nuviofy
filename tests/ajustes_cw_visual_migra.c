// Casa (2026-12-27): G610. After the update nobody is left on a shape that is gone: on the Nuviofy home Pills, Episode,
// Panel and the old default (Zoom) become Glass, Opera stays; on the Opera home Zoom and Opera stay, the other three become
// Glass. The new keys always win, in either order of the file.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static int leva(const char *dir, const char *linhas, int op) {
  char p[1200]; FILE *f;
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  f = fopen(p, "w"); assert(f); fputs(linhas, f); fclose(f);
  valor[op] = valorPadrao[op];   // as at start-up: the read only touches what the file names
  ajustes_dir(dir);
  return valor[op];
}
// The old key alone, over every number it could hold, and the new key in both orders of the file.
static void chave(const char *dir, int op, const char *velha, const char *nova, int zoom, int fora) {
  char l[160];
  assert(!strcmp(CHAVE[op], nova) && somenteDesteAparelho(op) && OPCOES[op].n == AJ_CW_VISUAL_N);
  for (int v = -1; v <= 9; v++) {
    snprintf(l, sizeof l, "%s %d\n", velha, v);
    assert(leva(dir, l, op) == (v < 0 || v > 4 ? fora : v == 4 ? AJ_CW_VISUAL_OPERA : v == 3 ? zoom : AJ_CW_VISUAL_VIDRO));
  }
  for (int v = 0; v < AJ_CW_VISUAL_N; v++) for (int a = 0; a <= 4; a++) {
    snprintf(l, sizeof l, "%s %d\n%s %d\n", velha, a, nova, v); assert(leva(dir, l, op) == v);
    snprintf(l, sizeof l, "%s %d\n%s %d\n", nova, v, velha, a); assert(leva(dir, l, op) == v);
    valor[op] = v; assert(gravar()); ajustes_dir(dir); assert(valor[op] == v);
  }
}
// "Wide" left the list: its number is still read and still goes back to the account, but here it is Card. Poster stays 2.
static void estilo(const char *dir) {
  static const char *BLOB = "{\"features\":{\"layout_settings\":{\"continue_watching_card_style\":{\"type\":\"string\",\"value\":\"%s\"}}}}";
  static const char *W[] = { "card", "wide", "poster" };
  const int op = AJ_CW_ESTILO;
  int v[DM_MAX], x; char l[256], *b;
  assert(OPCOES[op].n == 3 && nValores(op) == 2 && ajOrdemValor(op, 0) == 0 && ajOrdemValor(op, 1) == 2);
  for (x = 0; x < 3; x++) {
    snprintf(l, sizeof l, "%s %d\n", CHAVE[op], x);
    assert(leva(dir, l, op) == x);
    conferirPadroes(); assert(valor[op] == x);
    assert(ajustes_cw_estilo() == (x == 2 ? 2 : 0) && uxValorAtual(op) == ajustes_cw_estilo());
    assert(!strcmp(V_CW[x], x == 2 ? "P\xc3\xb4ster" : "Card"));
    assert(passoAdiante(op, 1) == (x == 2 ? 0 : 2) && passoAdiante(op, -1) == (x == 2 ? 0 : 2));
    assert(ajDemoValores(op, uxValorAtual(op), v) == 2 && v[0] == uxValorAtual(op) && v[1] == 2 - v[0]);
    valor[op] = 0;
    snprintf(l, sizeof l, BLOB, W[x]); ajustes_aplicar_blob(l); assert(valor[op] == x);
    snprintf(l, sizeof l, BLOB, W[(x + 1) % 3]); b = NULL;   // a base with another word: the one sent up is still the account's
    assert(ajustes_mesclar_blob(l, &b) > 0 && b);
    snprintf(l, sizeof l, "\"value\":\"%s\"", W[x]); assert(strstr(b, l)); free(b);
  }
}
// A profile that is not in use: its copy (ajustes-p2.txt) still has the old key when it comes in, or when it is edited from
// another one. `qui` is what the profile in use has, always another value: it must neither leak in nor change.
static void copia(int op, const char *linhas, int vem) {
  const int qui = (vem + 1) % nValores(op);
  int n = 0;
  char l[160], *t;
  assert(dePerfil(op));
  snprintf(l, sizeof l, "%s %d\n", CHAVE[op], qui);
  assert(leva(getenv("NUVIO_DADOS"), l, op) == qui);
  assert(dados_gravar("ajustes-p2.txt", linhas));
  assert(ajustes_edicao_iniciar(2)); assert(valor[op] == vem); ajustes_edicao_encerrar();
  assert(valor[op] == qui);
  snprintf(l, sizeof l, "\n%s %d\n", CHAVE[op], vem);   // closing the edit writes the copy, with the new key
  t = dados_ler("ajustes-p2.txt"); assert(t);
  for (char *q = t; (q = strstr(q, l)); q++) n++;
  assert(n == 1 && !strstr(t, "cwVisualLocal2 ") && !strstr(t, "cwFormaOperaLocal ") && !strstr(t, "notaEpisodio ")); free(t);
  assert(dados_gravar("ajustes-p2.txt", linhas));   // and by switching to it, from the old copy again
  ajustes_perfil_padrao(); assert(ajustes_perfil_restaurar(2)); assert(valor[op] == vem);
}
// The same from the account: the backup of a TV written by an older version, this TV's own (after a reinstall) or another's.
// What was changed here and not sent up yet wins over this TV's own backup.
static void backup(int op, const char *campos, int vem) {
  const int qui = (vem + 1) % nValores(op);
  char l[400];
  for (int alheio = 0; alheio < 2; alheio++) for (int tocado = 0; tocado < 2; tocado++) {
    const char *id = alheio ? "outra" : dados_aparelho_id();
    memset(ajTocado, 0, sizeof ajTocado); ajTocado[op] = tocado;
    valor[op] = qui;
    snprintf(l, sizeof l, "{\"c_devices_v1\":{\"%s\":{\"values\":{%s}}}}", id, campos);
    ajustesDeviceAplicarDe(l, id, alheio);
    assert(valor[op] == (tocado && !alheio ? qui : vem));
  }
  memset(ajTocado, 0, sizeof ajTocado);
}
static void copias(void) {
  static const struct { int op; const char *velha, *nova; int de[5]; } C[] = {
    { AJ_CW_VISUAL, "cwVisualLocal2", "cwVisualLocal3",
      { AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_OPERA } },
    { AJ_CW_FORMA_OPERA, "cwFormaOperaLocal", "cwFormaOperaLocal2",
      { AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_ZOOM, AJ_CW_VISUAL_OPERA } },
    { AJ_NT_EP, "notaEpisodio", "notaEpisodioFonte", { 0, 2, 1, 1, 2 } },   // as the title line, TMDB, off
  };
  char l[160];
  for (int c = 0; c < 3; c++) for (int a = 0; a < 5; a++) {
    snprintf(l, sizeof l, "%s %d\n", C[c].velha, a); copia(C[c].op, l, C[c].de[a]);
    snprintf(l, sizeof l, "\"c_%s\":%d", C[c].velha, a); backup(C[c].op, l, C[c].de[a]);
    for (int v = 0; v < nValores(C[c].op); v++) {   // the new key wins, in either order
      snprintf(l, sizeof l, "%s %d\n%s %d\n", C[c].velha, a, C[c].nova, v); copia(C[c].op, l, v);
      snprintf(l, sizeof l, "%s %d\n%s %d\n", C[c].nova, v, C[c].velha, a); copia(C[c].op, l, v);
      snprintf(l, sizeof l, "\"c_%s\":%d,\"c_%s\":%d", C[c].velha, a, C[c].nova, v); backup(C[c].op, l, v);
    }
  }
  for (int a = 0; a < 4; a++) {   // the same key, two choices fewer: only 1 is off
    snprintf(l, sizeof l, "reacaoCreditosLocal %d\n", a); copia(AJ_REACAO_CREDITOS, l, a == 1);
    snprintf(l, sizeof l, "\"c_reacaoCreditosLocal\":%d", a); backup(AJ_REACAO_CREDITOS, l, a == 1);
  }
  // "Highlight above the rows" off on Opera: only on the first row. The Home travels in the account's part of the blob, and this
  // TV may be on another one when it arrives.
  for (int faixa = 0; faixa < 2; faixa++) for (int nova = 0; nova < 2; nova++) for (int conta = 0; conta < 2; conta++)
    for (int qui = 0; qui < 2; qui++) for (int tocado = 0; tocado < 2; tocado++) {
      const int vem = nova ? 1 - (conta && faixa) : conta && faixa ? AJ_SCORRI_PRIMA : AJ_SCORRI_HERO, prima = (vem + 1) % AJ_SCORRI_N;
      char b[400];
      memset(ajTocado, 0, sizeof ajTocado); ajTocado[AJ_HERO_SCORRI] = tocado;
      valor[AJ_HOME_LAYOUT] = qui ? HOME_LAYOUT_OPERA : HOME_LAYOUT_NUVIOFY; valor[AJ_HERO_SCORRI] = prima;
      l[0] = 0; if (nova) snprintf(l, sizeof l, ",\"c_heroFileirasLocal\":%d", vem);
      snprintf(b, sizeof b, "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_operaFaixaLocal\":%d%s}}},\"c_settings_v1\":{\"values\":{\"c_homeLayoutLocal\":%d}}}",
               dados_aparelho_id(), faixa, l, conta ? HOME_LAYOUT_OPERA : HOME_LAYOUT_NUVIOFY);
      ajustesExtrasAplicar(b, b);
      assert(ajustes_home_opera() == conta);
      assert(valor[AJ_HERO_SCORRI] == (tocado ? prima : vem));
    }
  // "Poster in focus" from a backup that never heard of it: the account's "Expand poster" decides, except on Opera.
  for (int exp = 0; exp < 2; exp++) for (int nova = -1; nova < AJ_FOCO_N; nova++) for (int opera = 0; opera < 2; opera++)
    for (int tocado = 0; tocado < 2; tocado++) {
      const int vem = nova >= 0 ? nova : exp && !opera ? AJ_FOCO_CRESCE : AJ_FOCO_LARGA, prima = (vem + 1) % AJ_FOCO_N;
      char b[400];
      memset(ajTocado, 0, sizeof ajTocado); ajTocado[AJ_CARTAZ_FOCO] = tocado; valor[AJ_CARTAZ_FOCO] = prima;
      l[0] = 0; if (nova >= 0) snprintf(l, sizeof l, ",\"c_cartazFocoLocal\":%d", nova);
      snprintf(b, sizeof b, "{\"c_devices_v1\":{\"%s\":{\"values\":{\"c_operaFaixaLocal\":0%s}}},\"c_settings_v1\":{\"values\":{\"c_homeLayoutLocal\":%d,"
               "\"c_focusedPosterBackdropExpandEnabled\":%d}}}", dados_aparelho_id(), l, opera ? HOME_LAYOUT_OPERA : HOME_LAYOUT_NUVIOFY, exp);
      ajustesExtrasAplicar(b, b);
      assert(valor[AJ_EXPANDIR] == exp && valor[AJ_CARTAZ_FOCO] == (tocado ? prima : vem));
    }
  memset(ajTocado, 0, sizeof ajTocado);
  // Changed on the older version and not sent up yet: noted under the old name, still this TV's.
  assert(perfis_ativo() > 0);
  snprintf(l, sizeof l, "ajustes-tocados-p%d.txt", perfis_ativo());
  assert(dados_gravar(l, "cwVisualLocal2\ncwFormaOperaLocal\nnotaEpisodio\noperaFaixaLocal\n"));
  ajTocadoDe = 0; ajTocadoLer();
  assert(ajTocado[AJ_CW_VISUAL] && ajTocado[AJ_CW_FORMA_OPERA] && ajTocado[AJ_NT_EP] && ajTocado[AJ_HERO_SCORRI] && !ajTocado[AJ_HOME_LAYOUT]);
  dados_apagar(l); memset(ajTocado, 0, sizeof ajTocado);
}
int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-cwvisual-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); setenv("NUVIO_DEVICE_ID", "tv-prova", 1); dados_iniciar(dir);   // no network card in the container, so no id of its own
  assert(sizeof V_CW_VISUAL / sizeof *V_CW_VISUAL == AJ_CW_VISUAL_N);
  assert(!strcmp(V_CW_VISUAL[AJ_CW_VISUAL_VIDRO], "Vidro") && !strcmp(V_CW_VISUAL[AJ_CW_VISUAL_LADO], "Lado a lado") &&
         !strcmp(V_CW_VISUAL[AJ_CW_VISUAL_GRANDE], "Grande") && !strcmp(V_CW_VISUAL[AJ_CW_VISUAL_ZOOM], "Zoom") &&
         !strcmp(V_CW_VISUAL[AJ_CW_VISUAL_OPERA], "Opera"));
  assert(valorPadrao[AJ_CW_VISUAL] == AJ_CW_VISUAL_VIDRO && valorPadrao[AJ_CW_FORMA_OPERA] == AJ_CW_VISUAL_OPERA);
  ajustes_dir(dir); assert(valor[AJ_CW_VISUAL] == AJ_CW_VISUAL_VIDRO && valor[AJ_CW_FORMA_OPERA] == AJ_CW_VISUAL_OPERA);   // no file at all
  assert(leva(dir, "retomarAgoraLocal2 1\n", AJ_CW_VISUAL) == AJ_CW_VISUAL_VIDRO && valor[AJ_CW_FORMA_OPERA] == AJ_CW_VISUAL_OPERA);   // neither key
  chave(dir, AJ_CW_VISUAL, "cwVisualLocal2", "cwVisualLocal3", AJ_CW_VISUAL_VIDRO, AJ_CW_VISUAL_VIDRO);
  chave(dir, AJ_CW_FORMA_OPERA, "cwFormaOperaLocal", "cwFormaOperaLocal2", AJ_CW_VISUAL_ZOOM, AJ_CW_VISUAL_OPERA);
  estilo(dir);
  copias();
  puts("ajustes_cw_visual_migra ok");
  return 0;
}
