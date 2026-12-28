// Casa (22/12/2026): the glass and its movements for the tests that link a screen without gfx.c. Everything is weak, so a
// test that has its own version (or the real one) keeps it. Nothing is drawn and nothing moves: an open window or menu is
// already in its place with full opacity, a closed one is gone, and the answers of the glass say "off" (0), so the screen
// takes the path it has with "Interface de vidro" turned off. Add this file to the test's compile line.
#include "../src/gfx.h"
#include "../src/plrui.h"
#include "../src/detmais.h"
#include "../src/pausavidro.h"
#include <math.h>
#include <stddef.h>
#define FRACA __attribute__((weak))

static float janela(GfxJanela *j, int aberta, float *a) {
  if (j) { j->aberta = aberta; j->viva = aberta; }
  if (a) *a = aberta ? 1.0f : 0.0f;
  return aberta ? 1.0f : 0.0f;
}
FRACA float gfx_janela_ini(GfxJanela *j, GfxRect r, int aberta, float *a) { (void)r; return janela(j, aberta, a); }
FRACA float gfx_submenu_ini(GfxJanela *j, float ox, float oy, int aberta, float *a) { (void)ox; (void)oy; return janela(j, aberta, a); }
FRACA float gfx_aviso_ini(GfxJanela *j, GfxRect r, int aberta, float *a) { (void)r; return janela(j, aberta, a); }
FRACA float gfx_busca_ini(GfxJanela *j, GfxRect r, int aberta, float *a) { (void)r; return janela(j, aberta, a); }
FRACA void  gfx_janela_fim(float ini) { (void)ini; }
FRACA void  gfx_janela_veu(GfxJanela *j, int aberta) { (void)j; (void)aberta; }

FRACA float gfx_lg_transita(GfxTransita *g, float alvo, int revela) { (void)revela; g->v = g->de = g->alvo = alvo; g->on = 1; return alvo; }
FRACA void  gfx_lg_transita_ja(GfxTransita *g, float alvo) { g->v = g->de = g->alvo = alvo; g->on = 1; }
FRACA float gfx_lg_revela(GfxRevela *g, int aberta) { g->p = aberta ? 1.0f : 0.0f; return g->p; }

FRACA int gfx_menu_vidro(GfxMenuVidro *m, GfxRect comando, float raioComando, GfxRect menu, float raioMenu, int aberta) {
  (void)raioComando;
  m->conteudo = aberta ? 1.0f : 0.0f; m->rotulo = aberta ? 0.0f : 1.0f; m->fosco = m->conteudo;
  m->raio = raioMenu; m->zoom = 1.0f; m->gatilho = comando.h; m->r = m->menu = menu;
  m->aberta = m->viva = aberta;
  return aberta;
}
FRACA void gfx_menu_vidro_corpo(const GfxMenuVidro *m, float a) { (void)m; (void)a; }
FRACA void gfx_menu_vidro_face(const GfxMenuVidro *m, float a) { (void)m; (void)a; }
FRACA int  gfx_menu_vidro_dentro(const GfxMenuVidro *m) { (void)m; return 0; }
FRACA void gfx_menu_vidro_linha(const GfxMenuVidro *m, GfxRect l) { (void)m; (void)l; }
FRACA void gfx_menu_vidro_fora(const GfxMenuVidro *m, int ini) { (void)m; (void)ini; }

FRACA int  gfx_lg_ok(void) { return 0; }
FRACA int  gfx_lg_glisse(void) { return 0; }   // Casa (2026-12-22): the iOS look of the glass: off, like the glass
FRACA int  gfx_lg_estilo(int e) { (void)e; return 0; }
FRACA float gfx_lg_foco_peso(float k) { (void)k; return 1.0f; }   // Casa (2026-12-22): one focus at a time: nothing to weigh
FRACA float gfx_lg_foco_sob_janela(int coberta) { (void)coberta; return 1.0f; }
FRACA int  gfx_lg_cursor(int id, GfxRect t, float frac, float origem, float buf, int seguro, const float cor[3], float a, GfxRect *p) {
  (void)id; (void)t; (void)frac; (void)origem; (void)buf; (void)seguro; (void)cor; (void)a; (void)p; return 0; }
FRACA GfxRect gfx_lg_grupo_corpo(int id, GfxRect r, int foco) { (void)id; (void)foco; return r; }
FRACA void plrui_vidro_liquido_grupo(int id, GfxRect r, GfxRect corpo, float raioPx, float luzX, float a) {
  (void)id; (void)r; (void)corpo; (void)raioPx; (void)luzX; (void)a; }

FRACA void gfx_vidro_botao_foco(GfxRect r, float raio, float foco, float a) { (void)r; (void)raio; (void)foco; (void)a; }
FRACA int  gfx_vidro_grupo(int id, int fase) { (void)id; (void)fase; return 0; }   // Casa (2026-12-22): the row is drawn once
FRACA float gfx_vidro_lente_tira(int id, int tem, GfxRect aba, float raio, float ax, float ay, float fraco, float a, GfxRect *onde) { (void)id; (void)tem; (void)aba; (void)raio; (void)ax; (void)ay; (void)fraco; (void)a; (void)onde; return 0.0f; }
FRACA void gfx_vidro_lente_linhas(int id, int tem, GfxRect linha, float raio, float ax, float ay, float a) { (void)id; (void)tem; (void)linha; (void)raio; (void)ax; (void)ay; (void)a; }
FRACA void gfx_vidro_botao_foco_cor(GfxRect r, float raio, float foco, const float cor[3], float a) { (void)r; (void)raio; (void)foco; (void)cor; (void)a; }
FRACA int  gfx_vidro_conteudo_ini(GfxRect r) { (void)r; return 0; }
FRACA void gfx_vidro_conteudo_fim(int ini) { (void)ini; }
FRACA int  gfx_vidro_ha_video(GfxRect r) { (void)r; return 0; }
FRACA void gfx_vidro_material_popup(GfxRect r, float raio, float gatilhoH, float a) { (void)r; (void)raio; (void)gatilhoH; (void)a; }
FRACA void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) { (void)r; (void)raio; (void)fundo; (void)a; }
FRACA int  gfx_vidro_tinta(float foco) { return foco >= 0.5f ? 20 : 235; }
FRACA void pausavidro_desenhar(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }

FRACA void gfx_sem_recorte(void) {}
FRACA void gfx_recorte_dentro(GfxRect r, int antes[5]) { (void)r; for (int i = 0; i < 5; i++) antes[i] = 0; }
FRACA void gfx_recorte_volta(const int antes[5]) { (void)antes; }
FRACA float detmais_gatilho(void) { return 1.0f; }   // the "..." button is there: its menu is closed
// The notice that takes the clock's place (R62) asks these two: the option is off and there is no bar.
FRACA int ajustes_avisos_relogio(void) { return 0; }
FRACA int menu_topo_direita(float *xd) { (void)xd; return 0; }
FRACA int menu_topo_perfil(float *x) { (void)x; return 0; }   // Casa (2026-12-27): R85
FRACA float menu_topo_altura(void) { return 60.0f; }
FRACA int ajustes_relogio_data(void) { return 0; }
FRACA float ilha_altura(void) { return 60.0f; }
