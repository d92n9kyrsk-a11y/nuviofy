// #162: itens escondidos nos Ajustes somem da barra lateral e as setas pulam
// por cima deles. Guia e Agenda desligados pelo ajustes.txt, como o arranque le.
#include "ajustes.h"
#include "nvtmp.h"
#include "menu.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <unistd.h>

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  SDL_memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  menu_evento(&e);
}

// Casa (2026-12-24): rewritten for the Nuviofy side panel. The old rail this test walked left the app on 18/12 (a stored
// homeLayoutLocal 0/1/3 reads as Nuviofy). Panel order: Discover, TV guide, Sport, Home, Movies, Shows, Search, Library, Settings.
static void assenta(void) { for (int i = 0; i < 200; i++) menu_atualizar(0.016f, 0); }

// Opens the panel on `de`, moves `n` rows (negative = up) and confirms: the destination chosen.
static int anda(int de, int n) {
  menu_fechar(); assenta();
  menu_definir_destino(de);
  menu_abrir_lateral();
  assert(menu_lateral_aberto());
  for (; n > 0; n--) tecla(SDLK_DOWN);
  for (; n < 0; n++) tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  { SDL_Event e; SDL_memset(&e, 0, sizeof e);      // Search only chooses when OK is released (held = Spotlight)
    e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_RETURN; menu_evento(&e); }
  assert(!menu_aberto());
  return menu_destino();
}

static void escreve(const char *dir, const char *caminho, const char *linhas) {
  FILE *f = fopen(caminho, "w"); assert(f);
  fputs(linhas, f); fclose(f);
  ajustes_dir(dir);
}

int main(void) {
  char dir[NVT_MAX], caminho[700]; nvt_set(dir, sizeof dir, "/nuvio-menu-ocultos-XXXXXX");
  FILE *f;
  assert(mkdtemp(dir));
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
  escreve(dir, caminho, "homeLayoutLocal 4\nmenuGuiaLocal 1\nmenuAgendaLocal 1\n");
  assert(ajustes_home_nuviofy());
  assert(ajustes_menu_explorar() && !ajustes_menu_guia());
  assert(!ajustes_menu_agenda() && ajustes_menu_perfil());
  assert(ajustes_menu_filmes() && ajustes_menu_series() && ajustes_menu_biblioteca());

  menu_iniciar();
  assert(anda(MENU_INICIO, 0) == MENU_INICIO);
  assert(anda(MENU_INICIO, -1) == MENU_EXPLORAR);     // skips Sport and the TV guide
  assert(anda(MENU_INICIO, 1) == MENU_FILMES);
  assert(anda(MENU_INICIO, 2) == MENU_SERIES);
  assert(anda(MENU_INICIO, 3) == MENU_BUSCAR);
  assert(anda(MENU_INICIO, 4) == MENU_BIBLIOTECA);
  assert(anda(MENU_INICIO, 5) == MENU_AJUSTES);
  // Opened from a page that is hidden, or that the panel never shows, the highlight falls on Home.
  assert(anda(MENU_GUIA, 0) == MENU_INICIO);
  assert(anda(MENU_AGENDA, 0) == MENU_INICIO);
  // Right only gives the focus back: nothing is chosen.
  menu_escolheu(); assenta(); menu_definir_destino(MENU_INICIO);
  menu_abrir_lateral(); tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
  assert(!menu_aberto() && menu_destino() == MENU_INICIO && !menu_escolheu());

  // Casa (2026-12-24): Reddit RedVladimir, Movies, TV Shows and Library have their own switches too.
  escreve(dir, caminho, "homeLayoutLocal 4\nmenuGuiaLocal 1\nmenuAgendaLocal 1\nmenuFilmesLocal 1\nmenuSeriesLocal 1\nmenuBibliotecaLocal 1\n"
        "playerBotoesLocal 5 8 0\n");
  assert(!ajustes_menu_filmes() && !ajustes_menu_series() && !ajustes_menu_biblioteca());
  assert(anda(MENU_INICIO, 1) == MENU_BUSCAR);
  assert(anda(MENU_INICIO, 2) == MENU_AJUSTES);
  assert(anda(MENU_BIBLIOTECA, 0) == MENU_INICIO);

  // Casa (2026-12-24): R76, the player's buttons: cast first, Next episode second, the ones an older line does not know
  // at the end; Next episode (bit 0) and Subtitles (bit 2) hidden. A broken line leaves the factory order.
  assert(ajustes_plr_botao(0) == PLRB_ELENCO && ajustes_plr_botao(1) == PLRB_PROXIMO && ajustes_plr_botao(2) == PLRB_INICIO);
  assert(ajustes_plr_botao(PLRB_N - 1) == PLRB_EPISODIOS && ajustes_plr_botao(PLRB_N) == -1 && ajustes_plr_botao(-1) == -1);
  assert(!ajustes_plr_botao_visivel(PLRB_PROXIMO) && !ajustes_plr_botao_visivel(PLRB_LEGENDAS) && ajustes_plr_botao_visivel(PLRB_ELENCO));
  f = fopen(caminho, "w"); assert(f);
  fputs("homeLayoutLocal 4\nplayerBotoesLocal 1 3 3 1\n", f);
  fclose(f);
  ajustes_dir(dir);
  for (int i = 0; i < PLRB_N; i++) assert(ajustes_plr_botao(i) == i && ajustes_plr_botao_visivel(i));

  unlink(caminho);
  { char t[700]; snprintf(t, sizeof t, "%s/ajustes.tmp", dir); unlink(t);
    snprintf(t, sizeof t, "%s/envio-151.txt", dir); unlink(t); }
  rmdir(dir);
  puts("menu_ocultos: ok");
  return 0;
}
