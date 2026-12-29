// Casa (2026-12-26): B56. The phone's pill with menu and Search (menu.c, telDesenhar): where it is, when it is there, what
// a finger on it does, and that TV mode never draws it. The real menu.c, ponteiro.c and layout.c; everything else is a stub.
#include "../src/menu.c"
#include <assert.h>
#include <stdio.h>

static int lay = HOME_LAYOUT_MODERNA, nuviofy = 1, semBarra, desenhos, icones, abriu;
static float ex, ey, ew, eh, escalaAgora = 1.0f;
int gfx_vidro_camada;
float gfx_opacidade_grupo = 1.0f;
float gfx_escala(void) { return escalaAgora; }
void gfx_escala_sair(float e) { escalaAgora = e; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
static int retrato(void) { return layout_modo_mobile() && NV_LAYOUT_REAL_H > NV_LAYOUT_REAL_W; }
int ajustes_home_layout(void) { return lay; }
int ajustes_home_nuviofy(void) { return nuviofy; }
int ajustes_barra_essencial(void) { return 0; }   // Casa (2026-12-29)
int ajustes_barra_casa(void) { return nuviofy; }
int ajustes_barra_opera(void) { return ajustes_home_opera(); }
int ajustes_menu_topo(void) { return nuviofy && !semBarra && lay != HOME_LAYOUT_DINAMICA && !retrato(); }
int ajustes_nuv_sem_barra(void) { return nuviofy && semBarra && lay != HOME_LAYOUT_DINAMICA && !retrato(); }
int ajustes_rail_recolhida(void) { return retrato() || ajustes_nuv_sem_barra(); }
void gfx_chrome(GfxRect r, float raio, float a) {
  float e = gfx_escala();
  (void)raio; (void)a;
  desenhos++; ex = r.x * e; ey = r.y * e; ew = r.w * e; eh = r.h * e;
}
void gfx_icone(GfxRect r, const char *nome, float a, float b, float c, float d) {
  float e = gfx_escala();
  (void)a; (void)b; (void)c; (void)d; (void)nome;
  icones++;
  assert(r.x * e >= ex && (r.x + r.w) * e <= ex + ew && r.y * e >= ey && (r.y + r.h) * e <= ey + eh);
}
static void borda(void) { abriu++; menu_abrir_base(); }
static int okLivre;
static void nada(const SDL_Event *e) { (void)e; assert(okLivre && "the pill must not send keys"); }

static void quadro(int naHome, int livre) {
  desenhos = icones = 0;
  ponteiro_quadro(SDL_GetTicks());
  if (livre) ponteiro_borda_esquerda(120.0f, borda);
  menu_telefone_home(naHome);
  gfx_escala_sair(NV_MENU_ESCALA); telDesenhar(); gfx_escala_sair(1.0f);
  ponteiro_desenhar();
}
static void toque(float x, float y) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_FINGERDOWN; e.tfinger.touchId = 1; e.tfinger.fingerId = 1;
  e.tfinger.x = x / NV_LAYOUT_REAL_W; e.tfinger.y = y / NV_LAYOUT_REAL_H;
  ponteiro_evento(&e, nada);
  e.type = SDL_FINGERUP;
  ponteiro_evento(&e, nada);
}
int main(void) {
  ponteiro_iniciar();
  // TV: nothing, whatever the layout, and even if app.c says "Home".
  layout_tela_definir(1920, 1080); layout_modo_definir(0);
  for (int i = 0; i < 2; i++) for (semBarra = 0; semBarra < 2; semBarra++) { nuviofy = i; quadro(1, 1); assert(!desenhos && !icones); }
  nuviofy = 1; semBarra = 0;
  // Phone held upright, 1080x2400.
  layout_tela_definir(1080, 2400); layout_modo_definir(1);
  okLivre = 1; toque(500, 1500); okLivre = 0;   // the first finger wakes the touch device up
  quadro(1, 1);
  assert(desenhos == 1 && icones == 2);
  { float d = 0; assert(menu_telefone_direita(&d) && d >= ex + ew - 0.5f && d <= ex + ew + 0.5f); }
  assert(ex >= 32 && ey >= 24 && ex + ew < 300 && ey + eh <= 132);
  quadro(1, 1);
  toque(ex + ew * 0.75f, ey + eh * 0.5f);
  assert(!abriu && !menu_aberto() && menu_destino() == MENU_BUSCAR && menu_mudou_destino());
  menu_definir_destino(MENU_INICIO); (void)menu_escolheu();
  quadro(1, 1);
  toque(ex + ew * 0.25f, ey + eh * 0.5f);
  assert(abriu == 1 && menu_aberto() && menu_destino() == MENU_INICIO);
  menu_fechar();
  // Something over the Home (no edge swipe registered): drawn, but it takes no touch.
  quadro(1, 0); quadro(1, 0);
  assert(desenhos == 1);
  okLivre = 1; toque(ex + ew * 0.75f, ey + eh * 0.5f); okLivre = 0;   // no target at all: a plain OK, as before
  assert(menu_destino() == MENU_INICIO && !menu_aberto());
  // Other pages, and the Dinamica layout (its own pill).
  quadro(0, 1); assert(!desenhos);
  lay = HOME_LAYOUT_DINAMICA; quadro(1, 1); assert(!desenhos); lay = HOME_LAYOUT_MODERNA;
  // On its side: the top bar is there; without it, the pill.
  layout_tela_definir(2400, 1080);
  quadro(1, 1); assert(!desenhos);
  semBarra = 1; quadro(1, 1); assert(desenhos == 1); semBarra = 0;
  puts("telefone_pilula: ok");
  return 0;
}
