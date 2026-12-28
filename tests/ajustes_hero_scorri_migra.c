// Casa (2026-12-27): the two rows of the coherent home after the update.
// "Locandina selezionata" (cartazFocoLocal) starts from "Expand poster" (focusedPosterBackdropExpandEnabled): on, or on Opera whatever it
// says, the poster opens to 16:9; off, it only grows. "Hero mentre scorri" (heroFileirasLocal) took the place of "Hero sopra le file" (operaFaixaLocal, Opera only) and "Hero in un
// riquadro fisso" (heroQuadroLocal, Nuviofy only). Whoever had switched the first off on the Opera home keeps rows only; the
// framed banner told the title from above, as the new default does. The new key always wins, in either order of the file.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static int leva(const char *dir, const char *linhas) {
  char p[1200]; FILE *f;
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  f = fopen(p, "w"); assert(f); fputs(linhas, f); fclose(f);
  for (int i = 0; i < AJ_N; i++) valor[i] = valorPadrao[i];   // as at start-up: the read only touches what the file names
  ajustes_dir(dir);
  return valor[AJ_HERO_SCORRI];
}
int main(void) {
  char dir[1024], l[240];
  snprintf(dir, sizeof dir, "%s/nuvio-heroscorri-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  assert(sizeof V_HERO_SCORRI / sizeof *V_HERO_SCORRI == AJ_SCORRI_N && OPCOES[AJ_HERO_SCORRI].n == AJ_SCORRI_N);
  assert(!strcmp(CHAVE[AJ_HERO_SCORRI], "heroFileirasLocal") && somenteDesteAparelho(AJ_HERO_SCORRI));
  assert(sizeof V_CARTAZ_FOCO / sizeof *V_CARTAZ_FOCO == AJ_FOCO_N && OPCOES[AJ_CARTAZ_FOCO].n == AJ_FOCO_N);
  assert(!strcmp(CHAVE[AJ_CARTAZ_FOCO], "cartazFocoLocal") && somenteDesteAparelho(AJ_CARTAZ_FOCO) && valorPadrao[AJ_CARTAZ_FOCO] == AJ_FOCO_LARGA);
  assert(valorPadrao[AJ_HERO_SCORRI] == AJ_SCORRI_HERO);
  ajustes_dir(dir); assert(valor[AJ_HERO_SCORRI] == AJ_SCORRI_HERO && valor[AJ_CARTAZ_FOCO] == AJ_FOCO_LARGA);   // no file at all
  for (int lay = 0; lay < 6; lay++) for (int faixa = 0; faixa < 2; faixa++) for (int quadro = 0; quadro < 2; quadro++) {
    int vem = lay == HOME_LAYOUT_OPERA && faixa ? AJ_SCORRI_PRIMA : AJ_SCORRI_HERO;   // V_LIGA: 1 is off
    snprintf(l, sizeof l, "homeLayoutLocal %d\noperaFaixaLocal %d\nheroQuadroLocal %d\n", lay, faixa, quadro);
    assert(leva(dir, l) == vem);
    snprintf(l, sizeof l, "operaFaixaLocal %d\nheroQuadroLocal %d\nhomeLayoutLocal %d\n", faixa, quadro, lay);
    assert(leva(dir, l) == vem);
    assert(gravar()); valor[AJ_HERO_SCORRI] = 1; ajustes_dir(dir); assert(valor[AJ_HERO_SCORRI] == vem);   // it is saved, once and for all
    for (int v = 0; v < AJ_SCORRI_N; v++) {
      snprintf(l, sizeof l, "homeLayoutLocal %d\noperaFaixaLocal %d\nheroFileirasLocal %d\n", lay, faixa, v); assert(leva(dir, l) == v);
      snprintf(l, sizeof l, "heroFileirasLocal %d\noperaFaixaLocal %d\nhomeLayoutLocal %d\n", v, faixa, lay); assert(leva(dir, l) == v);
    }
  }
  snprintf(l, sizeof l, "homeLayoutLocal %d\nheroFileirasLocal 9\n", HOME_LAYOUT_OPERA); assert(leva(dir, l) == AJ_SCORRI_HERO);
  // The three tied choices never left the owner's TV: their key is not read, and that TV starts from the defaults too.
  for (int v = 0; v < 3; v++) {
    snprintf(l, sizeof l, "homeLayoutLocal %d\noperaFaixaLocal 0\nfocusedPosterBackdropExpandEnabled 0\nheroScorriLocal %d\n", HOME_LAYOUT_OPERA, v);
    assert(leva(dir, l) == AJ_SCORRI_HERO && valor[AJ_CARTAZ_FOCO] == AJ_FOCO_LARGA);
  }
  for (int lay = 0; lay < 6; lay++) for (int exp = 0; exp < 2; exp++) {
    leva(dir, (snprintf(l, sizeof l, "homeLayoutLocal %d\nfocusedPosterBackdropExpandEnabled %d\n", lay, exp), l));
    const int vem = exp && valor[AJ_HOME_LAYOUT] != HOME_LAYOUT_OPERA ? AJ_FOCO_CRESCE : AJ_FOCO_LARGA;   // V_LIGA: 1 is off
    assert(valor[AJ_CARTAZ_FOCO] == vem);
    leva(dir, (snprintf(l, sizeof l, "focusedPosterBackdropExpandEnabled %d\nhomeLayoutLocal %d\n", exp, lay), l)); assert(valor[AJ_CARTAZ_FOCO] == vem);
    assert(gravar()); valor[AJ_CARTAZ_FOCO] = AJ_FOCO_CONTA; ajustes_dir(dir); assert(valor[AJ_CARTAZ_FOCO] == vem);
    for (int v = 0; v < AJ_FOCO_N; v++) {
      leva(dir, (snprintf(l, sizeof l, "homeLayoutLocal %d\nfocusedPosterBackdropExpandEnabled %d\ncartazFocoLocal %d\n", lay, exp, v), l)); assert(valor[AJ_CARTAZ_FOCO] == v);
      leva(dir, (snprintf(l, sizeof l, "cartazFocoLocal %d\nfocusedPosterBackdropExpandEnabled %d\nhomeLayoutLocal %d\n", v, exp, lay), l)); assert(valor[AJ_CARTAZ_FOCO] == v);
    }
  }
  // Each profile keeps its own copy: one written before the new key moves on its own, when the profile comes in and when it is
  // edited from another one. A copy that has the new key keeps it.
  assert(dePerfil(AJ_HERO_SCORRI) && dePerfil(AJ_OPERA_FAIXA) && dePerfil(AJ_HOME_LAYOUT));
  for (int faixa = 0; faixa < 2; faixa++) for (int nova = -1; nova < AJ_SCORRI_N; nova++) {
    const int vem = nova >= 0 ? nova : faixa ? AJ_SCORRI_PRIMA : AJ_SCORRI_HERO;
    snprintf(l, sizeof l, "homeLayoutLocal %d\noperaFaixaLocal %d\n", HOME_LAYOUT_OPERA, faixa);
    if (nova >= 0) snprintf(l + strlen(l), sizeof l - strlen(l), "heroFileirasLocal %d\n", nova);
    assert(dados_gravar("ajustes-p2.txt", l));
    leva(dir, "homeLayoutLocal 4\nheroFileirasLocal 1\n");   // the profile that is leaving
    assert(ajustes_edicao_iniciar(2)); assert(valor[AJ_HERO_SCORRI] == vem); ajustes_edicao_encerrar();
    assert(valor[AJ_HERO_SCORRI] == AJ_SCORRI_PRIMA);
    assert(dados_gravar("ajustes-p2.txt", l));
    ajustes_perfil_padrao(); assert(ajustes_perfil_restaurar(2)); assert(valor[AJ_HERO_SCORRI] == vem);
  }
  assert(dePerfil(AJ_CARTAZ_FOCO) && dePerfil(AJ_EXPANDIR));
  for (int lay = HOME_LAYOUT_NUVIOFY; lay <= HOME_LAYOUT_OPERA; lay++) for (int exp = 0; exp < 2; exp++) for (int nova = -1; nova < AJ_FOCO_N; nova++) {
    const int vem = nova >= 0 ? nova : exp && lay != HOME_LAYOUT_OPERA ? AJ_FOCO_CRESCE : AJ_FOCO_LARGA;
    snprintf(l, sizeof l, "homeLayoutLocal %d\nfocusedPosterBackdropExpandEnabled %d\n", lay, exp);
    if (nova >= 0) snprintf(l + strlen(l), sizeof l - strlen(l), "cartazFocoLocal %d\n", nova);
    assert(dados_gravar("ajustes-p2.txt", l));
    leva(dir, "homeLayoutLocal 4\ncartazFocoLocal 2\n");
    assert(ajustes_edicao_iniciar(2)); assert(valor[AJ_CARTAZ_FOCO] == vem); ajustes_edicao_encerrar();
    assert(valor[AJ_CARTAZ_FOCO] == AJ_FOCO_CONTA);
    assert(dados_gravar("ajustes-p2.txt", l));
    ajustes_perfil_padrao(); assert(ajustes_perfil_restaurar(2)); assert(valor[AJ_CARTAZ_FOCO] == vem);
  }
  // Where the rows count: the three homes with the highlight on (on Nuviofy, only its own card style).
  for (int lay = 0; lay < 6; lay++) for (int stile = 0; stile < OPCOES[AJ_HERO_ESTILO].n; stile++) for (int via = 0; via < 2; via++) {
    snprintf(l, sizeof l, "homeLayoutLocal %d\n", lay); leva(dir, l);
    valor[AJ_HERO_ESTILO] = stile; valor[AJ_HERO] = via;
    const int l0 = valor[AJ_HOME_LAYOUT];   // the layouts no longer offered are read as Nuviofy
    int casa = l0 == HOME_LAYOUT_OPERA || l0 == HOME_LAYOUT_DINAMICA || (l0 == HOME_LAYOUT_NUVIOFY && stile == valorPadrao[AJ_HERO_ESTILO]);
    assert(ajustes_hero_coerente() == (casa && !via) && inativa(AJ_HERO_SCORRI) == !(casa && !via) &&
           inativa(AJ_CARTAZ_FOCO) == !(casa && !via));
    if (!ajustes_hero_coerente()) continue;
    // A row that does not count here is greyed and names the one that decides, never itself.
    for (int f = 0; f < AJ_FOCO_N; f++) {
      valor[AJ_CARTAZ_FOCO] = f;
      assert(inativa(AJ_EXPANDIR) && uxRequisito(AJ_EXPANDIR) == AJ_CARTAZ_FOCO);
      assert(inativa(AJ_EXPANDIR_ZOOM) == (f != AJ_FOCO_LARGA) && uxRequisito(AJ_EXPANDIR_ZOOM) == AJ_CARTAZ_FOCO);
      assert(inativa(AJ_EXPANDIR_ATRASO) == (l0 == HOME_LAYOUT_OPERA || f == AJ_FOCO_CRESCE));
      assert(uxRequisito(AJ_EXPANDIR_ATRASO) == (l0 == HOME_LAYOUT_OPERA && f != AJ_FOCO_CRESCE ? AJ_HOME_LAYOUT : AJ_CARTAZ_FOCO));
    }
  }
  puts("ajustes_hero_scorri_migra ok");
  return 0;
}
