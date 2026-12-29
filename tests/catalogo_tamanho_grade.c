// The Grid's half of tests/catalogo_tamanho.c: src/vertudo.c included, because the table of cells is static.
#include "../src/vertudo.c"
#include <assert.h>
void catalogo_tamanho_por(int tam, int escala, int fixa);
int catalogo_tamanho_grade(void) {
  static ColFolder pasta;
  static const int ATE[4] = { 7, 5, 4, 3 };
  // With the fixed rail and the text at 120 % or more only three columns are left for both of the large sizes.
  for (int col = 0; col < 2; col++) for (int fixa = 0; fixa < 2; fixa++) for (int esc = 0; esc < 6; esc++) {
    float antes = 0.0f;
    collection = col ? &pasta : NULL;
    for (int tam = 0; tam < 4; tam++) {
      catalogo_tamanho_por(tam, esc, fixa);
      lay = VT_LAY_GRADE; timeline = 0; celFinta = 1; montarCelulas(30); celFinta = 0;
      int cols = 0;
      while (cols < 30 && celLin[cols] == 0) cols++;
      float w = celW[0], h = celH[0], px = w * gfx_escala_txt(), dir = celX[cols - 1] + w;
      printf("collection %d rail %d text %.2f size %d: %d x %.0f px, right %.0f of %.0f\n", col, fixa, gfx_escala_txt(), tam, cols, px, dir, vtFim() - vtInicio());
      assert(cols <= ATE[tam] && (px > antes + 8.0f || (tam == 3 && fixa && esc >= 4 && px >= antes)) && fabsf(h - w * 1.5f) < 0.1f);
      assert(dir <= vtFim() - vtInicio() + 0.1f);
      assert(VT_TOPO + h <= NV_TELA_H);
      for (int i = 0; i < 30; i++) assert(celLin[i] == i / cols && celCol[i] == i % cols && fabsf(celW[i] - w) < 0.01f);
      assert(tetoScrollFoco(celY[cols], h) == celY[cols]);   // second row: exactly where the first one was
      if (!fixa && esc == 2) assert(fabsf(px - (float[]){ 169.1f, 248, 317, 432 }[tam]) < 0.5f);
      antes = px;
      // The end of the list stops on a whole row, and shows the last one whole.
      { float fim = VT_TOPO + celFim + VT_GAP_Y - NV_TELA_H + 120.0f, passo = celY[cols], fila = fimEmFila(fmaxf(0.0f, fim)), alvo = fminf(celY[29], fila);
        assert(fabsf(alvo / passo - roundf(alvo / passo)) < 0.001f && VT_TOPO + celY[29] + h - alvo <= NV_TELA_H);
        assert(fimEmFila(0.0f) == 0.0f); }
      lay = VT_LAY_FILEIRAS; filN = 3; filQtd[0] = filQtd[1] = filQtd[2] = 10; montarCelulas(30);
      { float fim = VT_TOPO + celFim + VT_GAP_Y - NV_TELA_H + 120.0f, passo = filY[1], alvo = fminf(celY[29] - VT_FIL_CAB, fimEmFila(fmaxf(0.0f, fim)));
        assert(fabsf(alvo / passo - roundf(alvo / passo)) < 0.001f && VT_TOPO + celY[29] + celH[29] - alvo <= NV_TELA_H); }
      assert(VT_TOPO + VT_FIL_CAB + celH[0] + VT_FIL_RODAPE <= NV_TELA_H + 0.1f && celW[0] <= w + 0.1f);
    }
  }
  catalogo_tamanho_por(3, 2, 0);
#define N(u, w, v) assert(!strcmp(posterNitido(u, w), v))
#define TM "https://image.tmdb.org/t/p/"
#define MH "https://images.metahub.space/poster/"
  N(TM "w342/a.jpg", 432, TM "w500/a.jpg"); N(TM "w342/a.jpg", 317, TM "w342/a.jpg"); N(TM "w185/a.jpg", 317, TM "w342/a.jpg");
  N(TM "w500/a.jpg", 432, TM "w500/a.jpg"); N(TM "w780/a.jpg", 432, TM "w780/a.jpg"); N(TM "original/a.jpg", 432, TM "original/a.jpg");
  N(TM "w185/a.jpg", 248, TM "w185/a.jpg"); N(MH "small/tt1/img", 317, MH "medium/tt1/img"); N(MH "small/tt1/img", 248, MH "small/tt1/img");
  N(MH "medium/tt1/img", 432, MH "medium/tt1/img"); N("https://x.test/w342/a.jpg", 432, "https://x.test/w342/a.jpg"); N("", 432, "");
  return 0;
}
