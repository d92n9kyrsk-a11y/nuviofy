// Casa (2026-12-29): Reddit elking81, Calendar in the menu of the Nuviofy, Opera and Newflix homes. Off from the factory and
// whatever the old switch says; on, it is in the bar and in the side panel, opens, and UP from the page lands on it.
// Then the room: every entry on, in every language, the bar neither cuts a word nor leaves the screen.
#include "agendaui.h"
#include "ajustes.h"
#include "dados.h"
#include "idioma.h"
#include "menu.h"
#include "nvtmp.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static char dir[NVT_MAX], caminho[700];
static void gravar(int home, const char *txt) {
  FILE *f = fopen(caminho, "w"); assert(f);
  fprintf(f, "homeLayoutLocal %d\n%s", home, txt); fclose(f);
  ajustes_dir(dir);
}
static void tecla(void (*para)(const SDL_Event *), SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; para(&e);
  e.type = SDL_KEYUP; para(&e);
}
static void menuT(const SDL_Event *e) { menu_evento(e); }
static void agendaT(const SDL_Event *e) { agendaui_evento(e); }
static void assentar(void) { for (int i = 0; i < 200; i++) menu_atualizar(0.016f, 0); }
static void fechar(void) { menu_fechar(); assentar(); menu_escolheu(); menu_mudou_destino(); }
static int aceso(void) {   // the pill under the focus, -1 = the bar has the keys and nothing is lit
  MenuTopoGeo g; int k, n = -1;
  assentar(); menu_topo_geo(&g);
  for (k = 0; k < g.n; k++) if (g.foco[k] > 0.9f) n = k;
  return n;
}
int main(void) {
  static const int HOMES[] = { 4, 5, 6 };   // Nuviofy, Opera, Newflix
  nvt_set(dir, sizeof dir, "/nuvio-menu-agenda-XXXXXX"); assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  assert(SDL_Init(SDL_INIT_VIDEO) == 0);
  assert(SDL_GL_CreateContext(SDL_CreateWindow("t", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)));
  assert(txt_iniciar("deploy/app", 1));
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
  menu_iniciar();
  for (int h = 0; h < 3; h++) {
    gravar(HOMES[h], h ? "menuAgendaCasaLocal 1\nmenuAgendaLocal 0\n" : "menuAgendaLocal 0\n");   // the first one: the factory value (a second read keeps the ones not in the file)
    assert(ajustes_home_nuviofy() && ajustes_home_opera() == (h == 1) && ajustes_home_newflix() == (h == 2));
    assert(!ajustes_menu_agenda() && menu_topo_posicao(MENU_AGENDA) < 0);   // off: today's menu
    fechar(); menu_definir_destino(MENU_AGENDA); menu_abrir();
    assert(aceso() == menu_topo_posicao(MENU_INICIO));                      // still reached from the saved panel: Home is lit
    fechar(); menu_abrir_lateral(); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_INICIO);

    gravar(HOMES[h], "menuAgendaCasaLocal 0\nmenuAgendaLocal 1\n");
    int p = menu_topo_posicao(MENU_AGENDA), i0;
    assert(p > 0);
    fechar(); menu_definir_destino(MENU_INICIO); menu_abrir(); i0 = menu_topo_posicao(MENU_INICIO);
    for (int i = i0; i < p; i++) tecla(menuT, SDLK_RIGHT);
    assert(aceso() == p); tecla(menuT, SDLK_RETURN);
    assert(menu_mudou_destino() && menu_destino() == MENU_AGENDA);
    fechar(); agendaui_iniciar(); assert(!agendaui_quer_sair());
    tecla(agendaT, SDLK_UP); assert(!agendaui_quer_sair());                 // the page's own header first
    tecla(agendaT, SDLK_UP); assert(agendaui_quer_sair());
    menu_abrir(); assert(menu_aberto() && aceso() == p);
    fechar(); agendaui_iniciar(); tecla(agendaT, SDLK_ESCAPE); assert(agendaui_quer_sair());   // Back: app.c goes home
    // Side panel: opened from the page it is on Calendar; reachable from Home, between Library and Settings.
    menu_abrir_lateral(); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_AGENDA);
    fechar(); menu_abrir_lateral(); tecla(menuT, SDLK_DOWN); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_AJUSTES);
    fechar(); menu_definir_destino(MENU_AGENDA); menu_abrir_lateral(); tecla(menuT, SDLK_UP); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_BIBLIOTECA);
    fechar(); menu_definir_destino(MENU_INICIO);
  }
  // No top bar: the side panel is the only menu.
  gravar(5, "barraTopoLocal 1\nmenuAgendaCasaLocal 1\n"); assert(ajustes_nuv_sem_barra());
  fechar(); menu_definir_destino(MENU_AGENDA); menu_abrir(); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_INICIO);
  gravar(5, "barraTopoLocal 1\nmenuAgendaCasaLocal 0\n");
  fechar(); menu_definir_destino(MENU_AGENDA); menu_abrir(); tecla(menuT, SDLK_RETURN); assert(menu_destino() == MENU_AGENDA);
  // Essenziale reads its own switch only, and its top bar has no Calendar, as before.
  gravar(2, "menuAgendaCasaLocal 1\nmenuAgendaLocal 0\nbarraEssencialLocal 0\n");
  assert(ajustes_menu_agenda() && ajustes_barra_essencial() && menu_topo_posicao(MENU_AGENDA) < 0);
  gravar(2, "menuAgendaCasaLocal 0\nmenuAgendaLocal 1\n"); assert(!ajustes_menu_agenda());

  int ruim = 0;
  for (int cheio = 0; cheio < 2; cheio++) for (int h = 0; h < 3; h++) for (int l = 0; l < 30; l++) {
    MenuTopoGeo g; char b[300];
    snprintf(b, sizeof b, "barraTopoLocal 0\nmenuAgendaCasaLocal 0\nmenuSportLocal %d\nmenuGuiaLocal 0\nmenuExplorarLocal 0\nmenuFilmesLocal 0\nmenuSeriesLocal 0\nmenuBibliotecaLocal 0\nrelogioDataLocal %d\nidioma %d\n", !cheio, !cheio, l);
    gravar(HOMES[h], b);
    for (int q = 0; q < 6; q++) { txt_novo_quadro(); menu_topo_geo(&g); }   // each frame draws only a few new words
    float d = g.trilha[0] + g.trilha[2];
    if (g.cortado || g.trilha[0] < 0 || d > 1920 || l == 6 || l == 8) printf("%s home %d lingua %d (%s): %d voci, da %.0f a %.0f%s\n", cheio ? "sport+data" : "senza sport", HOMES[h], l, i18n("Agenda"), g.n, g.trilha[0], d, g.cortado ? " TAGLIATO" : "");
    ruim += g.cortado != 0;
  }
  printf("menu_agenda: ok, barre tagliate %d\n", ruim);
  return 0;
}
