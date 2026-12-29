// #409: on the source error card "Abrir Fontes" dismisses the error and asks for the sheet.
// Casa (2026-12-27): the Back key and the card's "Back" button both leave the player; they used to open the sheet too.
#include "player.h"
#include "catalogo.h"
#include "ajustes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// Ponte Android fora do escopo deste teste de teclas (nao abre video).
int video_tocar_retomada(const char *u, double s, double p) { (void)u; (void)s; (void)p; return 0; }
int video_retomada_inicial_estado(void) { return -1; }
int video_superficie_estavel(void) { return 1; }
void video_retida(int on) { (void)on; }
int video_legenda_fonte(const char *n, const char *r, const char *b) { (void)n; (void)r; (void)b; return 1; }
void video_definir_duracao_prevista(double s) { (void)s; }
int video_precarregar(const char *u, const char *h, double s, double p, int b, int m, unsigned t, const char *a, int k) {
  (void)u; (void)h; (void)s; (void)p; (void)b; (void)m; (void)t; (void)a; (void)k; return 0;
}
int video_precarregar_proximo(const char *u, const char *h, double s, double p, int b, int m, unsigned t, const char *a, int k) {
  return video_precarregar(u, h, s, p, b, m, t, a, k);
}
int video_precarregar_estado(unsigned t) { (void)t; return 0; }
void video_precarregar_cancelar(unsigned t) { (void)t; }
void video_precarregar_adotar(unsigned t) { (void)t; }
int video_quadro_visto(void) { return 0; }
void extplayer_uma_vez(int ask) { (void)ask; }   // Casa (2026-12-28)
int extplayer_tentar(const char *u, const char *t, int a, void (*in)(const char *), void (*sai)(void)) {
  (void)u; (void)t; (void)a; (void)in; (void)sai; return 0;
}
int teclach_existe(void) { return 1; }
void faixas_reiniciar_preparada(void) {}
static int falhas;
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; player_evento(&e);
}
static void caso(SDL_Keycode k, int botao) {
  player_abrir(0, NULL);
  player_erro_fonte_motivo("A fonte não respondeu a tempo.", NULL);
  if (botao) tecla(SDLK_RIGHT);
  tecla(k);
  int sai = botao || k != SDLK_RETURN, quer = player_quer_sair(), fontes = player_pediu_fontes();
  int ok = sai ? quer && !fontes : fontes && !quer && !player_fonte_falhou();
  printf("%s erro409: %s %d %s\n", ok ? "PASS" : "FAIL", botao ? "botao" : "tecla", k, sai ? "sai do player" : "abre as fontes");
  falhas += !ok;
  player_encerrar();
}
int main(void) {
  CatItem c = {0};
  SDL_Init(SDL_INIT_TIMER);
  ajustes_dir(getenv("NUVIO_DADOS"));
  strcpy(c.imdb, "fixture409"); strcpy(c.tipo, "movie"); strcpy(c.titulo, "Fixture");
  cat_definir(&c, 1);
  caso(SDLK_AC_BACK, 0); caso(SDLK_ESCAPE, 0); caso(SDLK_BACKSPACE, 0); caso(SDLK_DELETE, 0);
  caso(SDLK_RETURN, 1); caso(SDLK_RETURN, 0);
  return falhas ? 1 : 0;
}
