// Casa (2026-12-29): GitHub #41. The folders of a collection row follow "Poster size" (Small/Medium/Large) as the posters of the
// rows around them do: the same poster in the three layouts, squares as tall as it, landscapes in its proportion.
#define NV_PERFIL_SESSAO_FORTE
#define main homepos_main
#include "homepos.c"
#undef main

// What ajustes_perfil_restaurar touches besides the values: nothing the measures read.
int iptv_contas(void) { return 0; }
const char *ling_opcao_codigo(int i) { (void)i; return ""; }
void ling_local_audio(const char *c) { (void)c; }
void ling_local_audio2(const char *c) { (void)c; }
void ling_local_legenda(const char *c) { (void)c; }
void ling_local_legenda2(const char *c) { (void)c; }
int nf_na_posicao_ord(int o, int p) { (void)o; return p; }
void sync_marcar_ajustes_pendentes_perfil(int p) { (void)p; }
void ajlog_mudou(const char *c, int de, int para, const char *q, int o) { (void)c; (void)de; (void)para; (void)q; (void)o; }
void legenda2_atualizar_offset_manual(void) {}
void fonteregra_perfil_restaurar(int p) { (void)p; }
void gfx_escala_ui_definir(float s) { (void)s; }
void gfx_escala_txt_definir(float s) { (void)s; }

static int falhas;
static void confere(const char *onde, const char *o, float ha, float quer) {
  if (fabsf(ha - quer) < 0.5f) return;
  printf("FALHOU %s: %s %.0f, quer %.0f\n", onde, o, ha, quer); falhas++;
}
static void fila(Fileira *f, TipoFileira t, int forma) {
  memset(f, 0, sizeof *f);
  f->tipo = t; f->n = 6; f->escala = 1.0f; f->fator = 1.0f; f->estiloCol = FILEIRA_CATALOGOS; f->forma = forma;
}
int main(void) {
  static const int LAY[3] = { HOME_LAYOUT_NUVIOFY, HOME_LAYOUT_OPERA, HOME_LAYOUT_DINAMICA };
  static const char *const NOME[3] = { "Nuviofy", "Opera", "Essential" };
  int l, t, tit, hero;
  for (l = 0; l < 3; l++) for (hero = 0; hero < 2; hero++) for (tit = 0; tit < 3; tit += 2) {
    float antes = 0.0f, largaAntes = 0.0f;
    for (t = 0; t < 3; t++) {
      char aj[256], onde[96];
      snprintf(aj, sizeof aj, "homeLayoutLocal %d\ncartazTamLocal %d\ntitulosCartazLocal %d\nheroEstiloLocal %d\n", LAY[l], t, tit, hero);
      dados_gravar("ajustes-p1.txt", aj);
      ajustes_perfil_restaurar(1);
      assert(ajustes_cartaz_tamanho() == t);
      nFileiras = 5;
      fila(&fileiras[0], FILEIRA_NORMAL, 0);
      fila(&fileiras[1], FILEIRA_CATALOGOS, COL_FORMA_POSTER);
      fila(&fileiras[2], FILEIRA_CATALOGOS, COL_FORMA_QUADRADO);
      fila(&fileiras[3], FILEIRA_CATALOGOS, COL_FORMA_PAISAGEM);
      fila(&fileiras[4], FILEIRA_CATALOGOS, 0); fileiras[4].estiloCol = FILEIRA_POSTER;
      snprintf(onde, sizeof onde, "%s%s, size %d, titles %d", NOME[l], hcAtiva() ? " (coherent)" : "", t, tit);
      printf("%-42s poster %.0fx%.0f  folder %.0fx%.0f  square %.0f  landscape %.0fx%.0f\n", onde, larguraFil(0), alturaFil(0),
             larguraFil(1), alturaFil(1), larguraFil(2), larguraFil(3), alturaFil(3));
      confere(onde, "folder width", larguraFil(1), larguraFil(0));
      confere(onde, "folder height", alturaFil(1), alturaFil(0));
      confere(onde, "square side", larguraFil(2), alturaFil(0));
      confere(onde, "square height", alturaFil(2), alturaFil(0));
      confere(onde, "folder dressed as poster", alturaFil(4), alturaFil(0));
      if (homeNuv() && (larguraFil(1) <= antes || larguraFil(3) <= largaAntes)) { printf("FALHOU %s: does not grow with the setting\n", onde); falhas++; }
      antes = larguraFil(1); largaAntes = larguraFil(3);
    }
  }
  puts(falhas ? "home_colecao_tamanho: FALHOU" : "home_colecao_tamanho: ok");
  return falhas != 0;
}
