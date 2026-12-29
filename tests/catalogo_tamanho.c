// Casa (2026-12-29): the poster size inside catalogues (Reddit Sapir28), "catalogoTamLocal".
// 1) Settings: large for everyone, whoever had "more titles per row" on keeps Small, a size already chosen is kept, in the
//    TV's file and in each profile's copy.
// 2) The Grid and the Rows on every text size, with and without the fixed rail: never under the detail panel, a poster always whole
//    on the screen, each size larger than the one before, no more columns than the text of the row says.
// 3) The large posters ask for a file that covers them; the others keep their address.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
int catalogo_tamanho_grade(void);
static int leva(const char *dir, const char *linhas) {
  char p[1200]; FILE *f;
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  f = fopen(p, "w"); assert(f); fputs(linhas, f); fclose(f);
  for (int i = 0; i < AJ_N; i++) valor[i] = valorPadrao[i];
  ajustes_dir(dir);
  return valor[AJ_CATALOGO_TAM];
}
void catalogo_tamanho_por(int tam, int escala, int fixa) {
  valor[AJ_CATALOGO_TAM] = tam; valor[AJ_ESCALA_TEXTO] = escala;
  valor[AJ_HOME_LAYOUT] = fixa ? HOME_LAYOUT_MODERNA : HOME_LAYOUT_OPERA; valor[AJ_MENU_TOPO] = fixa ? 0 : valorPadrao[AJ_MENU_TOPO];
  valor[AJ_RAIL] = fixa; valor[AJ_RAIL_MODERNA] = fixa;
  gfx_escala_txt_definir(ajustes_escala_texto());
}
int main(void) {
  char dir[1024], l[200];
  snprintf(dir, sizeof dir, "%s/nuvio-catalogotam-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  assert(!strcmp(CHAVE[AJ_CATALOGO_TAM], "catalogoTamLocal") && somenteDesteAparelho(AJ_CATALOGO_TAM) && dePerfil(AJ_CATALOGO_TAM));
  assert(sizeof V_CATALOGO_TAM / sizeof *V_CATALOGO_TAM == 4 && OPCOES[AJ_CATALOGO_TAM].n == 4);
  assert(leva(dir, "vidroLocal 0\n") == 2);
  for (int antigo = 0; antigo < 2; antigo++) {
    const int vem = antigo ? 2 : 0;   // V_LIGA: 0 is on
    snprintf(l, sizeof l, "gradeDensaLocal %d\n", antigo); assert(leva(dir, l) == vem);
    assert(gravar()); valor[AJ_CATALOGO_TAM] = 3; ajustes_dir(dir); assert(valor[AJ_CATALOGO_TAM] == vem);
    for (int v = 0; v < 4; v++) {
      snprintf(l, sizeof l, "gradeDensaLocal %d\ncatalogoTamLocal %d\n", antigo, v); assert(leva(dir, l) == v);
      snprintf(l, sizeof l, "catalogoTamLocal %d\ngradeDensaLocal %d\n", v, antigo); assert(leva(dir, l) == v);
    }
    for (int nova = -1; nova < 4; nova++) {
      snprintf(l, sizeof l, "gradeDensaLocal %d\n", antigo);
      if (nova >= 0) snprintf(l + strlen(l), sizeof l - strlen(l), "catalogoTamLocal %d\n", nova);
      assert(dados_gravar("ajustes-p2.txt", l));
      leva(dir, "catalogoTamLocal 1\n");
      ajustes_perfil_padrao(); assert(ajustes_perfil_restaurar(2)); assert(valor[AJ_CATALOGO_TAM] == (nova >= 0 ? nova : vem));
    }
  }
  assert(leva(dir, "catalogoTamLocal 9\n") >= 0 && ajustes_catalogo_tamanho() <= 3);
  for (int v = 0; v < 4; v++) { valor[AJ_CATALOGO_TAM] = v; assert(ajustes_catalogo_tamanho() == v); }
  assert(!catalogo_tamanho_grade());
  puts("catalogo_tamanho ok");
  return 0;
}
