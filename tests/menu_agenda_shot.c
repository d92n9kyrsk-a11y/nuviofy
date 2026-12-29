// Casa (2026-12-29): pictures of the top bar with every entry on, Calendar included and lit. See topo_perfil_shot.c.
// Usage: tests/menu_agenda_shot.sh <folder>
#include "catalogo.h"
#include "menu.h"
#include "ilha.h"
#include <SDL2/SDL.h>
static void barraFotos(const char *saida);
static void barraDesenhar(Uint32 agora);
#define main main_home
#define cat_definir_tudo(a, b, c, d) (cat_definir_tudo(a, b, c, d), barraFotos(saida))
#define menu_desenhar(t) barraDesenhar(t)
#include "homelayouts_shot.c"
#undef main
#undef cat_definir_tudo
#undef menu_desenhar

static void barraDesenhar(Uint32 agora) {   // the order of app.c
  menu_desenhar(agora);
  ilha_relogio_visivel(ajustes_relogio_ligado());
  ilha_posicionar(1); ilha_coberta(0); ilha_desenhar(agora);
}
static void barraFotos(const char *saida) {
  static const struct { int home, lingua; const char *nome; } F[] = {
    { 5, 8, "opera-it" }, { 6, 8, "newflix-it" }, { 4, 8, "nuviofy-it" }, { 5, 6, "opera-de" }, { 6, 6, "newflix-de" } };
  char b[800];
  setenv("NV_MENU", "1", 1);
  menu_iniciar();
  for (int i = 0; i < 5; i++) {
    snprintf(b, sizeof b, "barraTopoLocal 0\nmenuAgendaCasaLocal 0\nmenuSportLocal 0\nmenuGuiaLocal 0\nmenuExplorarLocal 0\nmenuFilmesLocal 0\n"
             "menuSeriesLocal 0\nmenuBibliotecaLocal 0\nidioma %d", F[i].lingua);
    setenv("NV_AJ", b, 1);
    ajusta(F[i].home, 1);
    menu_fechar(); quadros(10, NULL);
    menu_definir_destino(MENU_INICIO); menu_abrir();
    for (int k = menu_topo_posicao(MENU_INICIO); k < menu_topo_posicao(MENU_AGENDA); k++) {
      SDL_Event e; memset(&e, 0, sizeof e);
      e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT; menu_evento(&e); e.type = SDL_KEYUP; menu_evento(&e);
    }
    snprintf(b, sizeof b, "%s-%s.bmp", saida, F[i].nome);
    quadros(60, NULL); quadros(1, b);
  }
  exit(0);
}
int main(int argc, char **argv) { return main_home(argc, argv); }
