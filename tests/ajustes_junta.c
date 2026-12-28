// THE ROWS THAT GATHER OLD SETTINGS (Casa, 2026-12-26, ajustes_junta.inc): nobody may lose what they had chosen.
//  - on a new TV each row reads its default, the one written in OPCOES[];
//  - every mix of the old settings reads as a valid value, and opening the row or choosing that same value leaves the
//    old settings untouched;
//  - every value chosen there is read back, and nothing new is written on disk.
#define NV_ANDROID 1
#define __ANDROID__ 1
#include "../src/ajustes.c"
#include <assert.h>
#undef main   // SDL.h renames main when __ANDROID__ is set: the real test was never run, an empty stand-in took its place

int main(int argc, char **argv) {
  char dir[] = "/tmp/nuvio-aj-junta-XXXXXX", *t;
  int i, k, m, v;
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir); ajustes_dir(dir);
  for (i = 0; i < JT_N; i++) {
    const AjJunta *j = &JUNTA[i];
    assert(CHAVE[j->op][0] == '-' && ajustes_escopo(j->op) == 0 && ajLinhaDe(j->m[0]) == j->op);
    for (k = 0; k < j->n; k++) assert(CHAVE[j->m[k]][0] != '-' && valor[j->m[k]] == valorPadrao[j->m[k]]);
    if (j->lista) continue;
    if (ajJuntaValor(j->op) != valorPadrao[j->op]) printf("default of %s: %d, members say %d\n", CHAVE[j->op], valorPadrao[j->op], ajJuntaValor(j->op));
    assert(ajJuntaValor(j->op) == valorPadrao[j->op]);
    // Every mix: at most 2 x 2 x 2 here, or 2 x 9 for the place of the second subtitle.
    for (m = 0; m < 18; m++) {
      int antes[4], x = m;
      for (k = 0; k < j->n; k++) { int n = nValores(j->m[k]) ? nValores(j->m[k]) : 9; antes[k] = x % n; x /= n; }
      if (x) continue;
      for (k = 0; k < j->n; k++) valor[j->m[k]] = antes[k];
      v = ajJuntaValor(j->op);
      assert(v >= 0 && v < nValores(j->op));
      assert(ajJuntaDefinir(j->op, v));
      for (k = 0; k < j->n; k++) assert(valor[j->m[k]] == antes[k]);
    }
    for (v = 0; v < nValores(j->op); v++) { assert(ajJuntaDefinir(j->op, v)); assert(ajJuntaValor(j->op) == v && valor[j->op] == v); }
  }
  assert(gravar());
  t = dados_ler("ajustes.txt"); assert(t && !strstr(t, "\n-"));
  // What was saved by the versions before the reorder is still what is read.
  assert(strstr(t, CHAVE[AJ_DET_SO_CINEMETA]) && strstr(t, CHAVE[AJ_LEG2_POSICAO]) && strstr(t, CHAVE[AJ_FONTE_AQUECER]) && strstr(t, CHAVE[AJ_HERO_ANO]));
  free(t);
  puts("ajustes_junta: ok");
  return 0;
}
