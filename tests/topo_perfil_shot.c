// Casa (2026-12-27): R85, the clock with the date and the profile circle on the right, at the height of the top bar, and
// the menu under the circle. The Home of homelayouts_shot.c, whose main stops here right after the catalogue is ready.
// Usage: tests/topo_perfil_shot.sh <folder>
#include "catalogo.h"
#include "menu.h"
#include "ilha.h"
#include "perfis.h"
#include <SDL2/SDL.h>
static void topoFotos(const char *saida);
static void topoDesenhar(Uint32 agora);
#define main main_home
#define cat_definir_tudo(a, b, c, d) (cat_definir_tudo(a, b, c, d), topoFotos(saida))
#define menu_desenhar(t) topoDesenhar(t)
#include "homelayouts_shot.c"
#undef main
#undef cat_definir_tudo
#undef menu_desenhar

extern void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);

static void topoDesenhar(Uint32 agora) {   // the order of app.c
  menu_desenhar(agora);
  ilha_relogio_visivel(ajustes_relogio_ligado());
  ilha_posicionar(1);
  ilha_coberta(0);
  ilha_desenhar(agora);
}
static void teclaMenu(SDL_Keycode k, int n) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; menu_evento(&e);
  e.type = SDL_KEYUP; menu_evento(&e);
  quadros(n, NULL);
}
static void foto(const char *saida, const char *nome) {
  char b[800];
  snprintf(b, sizeof b, "%s-%s.bmp", saida, nome);
  quadros(20, NULL); quadros(1, b);
  printf("[shot] %s: menu aberto %d\n", nome, menu_aberto());
}
static void topoFotos(const char *saida) {
  static const char *const NOMI[] = { "Marco", "Anna", "Bambini", "Ospite" };
  static const int PIN[] = { 0, 1, 0, 0 };
  static const char *const AJ[] = { "menuTopoLocal 1\nrelogioDataLocal 1", "menuTopoLocal 1\nrelogioDataLocal 0" };
  static const char *const N[2][2] = { { "opera-senza-data", "nuviofy-senza-data" }, { "opera-data", "nuviofy-data" } };
  int d, l, i;
  setenv("NV_MENU", "1", 1);
  menu_iniciar();
  perfis_teste_definir(NOMI, PIN, 4, 1);
  // TOPO_SO=1: only the last home, for a short turn
  for (d = 0; d < 2; d++) for (l = 0; l < 2; l++) {
    if (getenv("TOPO_SO") && !(d && l)) continue;
    setenv("NV_AJ", AJ[d], 1);
    ajusta(l ? 4 : 5, 1);
    foto(saida, N[d][l]);
  }
  menu_abrir(); quadros(10, NULL);
  for (i = 0; i < 12; i++) teclaMenu(SDLK_RIGHT, 2);   // stops on the circle, the last one
  foto(saida, "foco-profilo");
  teclaMenu(SDLK_RETURN, 10); foto(saida, "menu-profilo");
  teclaMenu(SDLK_DOWN, 10); foto(saida, "menu-secondo");
  teclaMenu(SDLK_ESCAPE, 10); foto(saida, "menu-chiuso");
  exit(0);
}
int main(int argc, char **argv) { return main_home(argc, argv); }
