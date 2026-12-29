// Casa (2026-12-29): a subtitle that stays on screen must not make the app present 60 frames a second over the film.
// Real drawing (GLES) of the video hole, the black bars and two lines of text; the swap rule is main.c's own block.
#include "gfx.h"
#include "text.h"
#include "gl_compat.h"
#include "player_pacing.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PROP_VALUE_MAX 92
static int aperto = 1, furoSeguidos;
#define player_aberto() aperto
static int __system_property_get(const char *n, char *v) { (void)n; v[0] = 0; return 0; }
static int scambio(void) {
  int playerUi = player_ui_frame(player_aberto(), gfx_n_rect - gfx_barras_rect, gfx_n_outros - gfx_barras_outros);
#include "blocco.inc"
  return !semTroca;
}
static unsigned char ora[1920 * 1080 * 4], visto[1920 * 1080 * 4];
static int errori;
// What the TV would show must always be what was drawn. Returns how many of the frames were presented.
static int fotogrammi(int n, const char *testo, int barre, int sfuma, int gira, const char *che) {
  int s = 0;
  for (int i = 0; i < n; i++) {
    float h = barre ? 804.0f : 1080.0f;
    txt_novo_quadro(); gfx_novo_quadro();
    glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
    if (barre) { int r0 = gfx_n_rect, o0 = gfx_n_outros;
      gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0, 0, 0, 1);
      gfx_barras_rect += gfx_n_rect - r0; gfx_barras_outros += gfx_n_outros - o0; }
    gfx_furo((GfxRect){ 0, (1080 - h) / 2, 1920, h });
    if (testo) {
      TxtLinha l = txt_linha(TXT_LEG_120, testo, 255, 255, 255, 255);
      float a = sfuma ? (float)(i + 1) / n : 1.0f;
      gfx_cor((GfxRect){ 960 - l.w * .5f - 18, 900, l.w + 36, l.h + 12 }, .16f, 0, 0, 0, .5f * a);
      txt_desenhar_alpha(l, 960 - l.w * .5f, 906, a);
    }
    if (gira) gfx_arco((GfxRect){ 900, 480, 120, 120 }, .1f, i / 60.0f, .3f, 1, 1, 1, 1);
    glFinish(); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, ora);
    if (scambio()) { s++; memcpy(visto, ora, sizeof ora); }
    // A fade may trail by less than 2 levels of 255 (the sum is exact, so in practice it never does).
    if (memcmp(visto, ora, sizeof ora)) { errori++; if (errori < 5) printf("FAIL: %s, frame %d: the screen is out of date\n", che, i); }
  }
  printf("%-34s %3d presented of %d\n", che, s, n);
  return s;
}
int main(void) {
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *w = SDL_CreateWindow("x", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  if (!w || !SDL_GL_CreateContext(w)) { printf("no GL: %s\n", SDL_GetError()); return 2; }
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  int nuda = fotogrammi(120, NULL, 1, 0, 0, "bare film");
  int ferma = fotogrammi(180, "I am the one who knocks.", 1, 0, 0, "a line that stays, 3 s");
  int nuova = fotogrammi(60, "Say my name.", 1, 0, 0, "the next line, same place");
  int dopo = fotogrammi(60, NULL, 1, 0, 0, "line gone");
  int piena = fotogrammi(60, "Full screen, no bars", 0, 0, 0, "without bars");
  int sfuma = fotogrammi(30, "Say my name.", 0, 1, 0, "a line fading in");
  int gira = fotogrammi(30, NULL, 0, 0, 1, "spinner");
  if (nuda > 12 || ferma > 14 || nuova < 4 || nuova > 8 || dopo < 4 || piena > 8 || sfuma != 30 || gira != 30) errori++, printf("FAIL: count\n");
  if (!errori) puts("PASS: a still subtitle is presented once, then twice a second; what changes is always presented");
  return errori != 0;
}
