// Casa (2026-12-27): "ends at" on the player's clock pill, at the body the sofa can read (src/plrilha.c, EST_FIM).
// Every language, 24 h and 12 h clock, with the smallest and the largest interface (plrilha_fim.sh): the text is never under 29 real px, the pill stays on
// the screen, the row never overflows a panel's header, and the minute that changes does not move the pill.
//   prova <size 0-2> <first language> <last>: a few languages per process, the text of all of them does not fit in 512 MB.
//   NUVIO_FIM_VER=1 prints the widths.
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdlib.h>
#include "ajustes.h"
static int fxIdioma, fx12h;
int fx_idioma(void) { return fxIdioma; }   // idioma.c is compiled with it (plrilha_fim.sh)
static int fx_12h(void) { return fx12h; }
#define ajustes_relogio_12h fx_12h
#include "../src/plrilha.c"
#include "idiomacod.h"
#include "idiomaauto.h"
#include "tex_cache.h"

static int falhas, casos;
#define OK(c, ...) do { casos++; if (!(c)) { falhas++; printf("FAIL  "); printf(__VA_ARGS__); putchar('\n'); } } while (0)

static Uint32 relogio = 1000;
// The glass springs read the real clock: here every clock is the frame's, so 50 ms a frame is what they see too.
Uint32 SDL_GetTicks(void) { return relogio; }
static void corpoVazio(GfxRect r, float a, void *u) { (void)r; (void)a; (void)u; }
// Draws until everything is settled. w = 0: the pill alone; otherwise a panel that wide, with the title of the Control Centre or none.
static void assentar(float w, const char *txt) {
  plrilha_largar(corpoVazio);
  for (int i = 0; i < 30; i++) {
    relogio += 50;
    txt_novo_quadro(); tex_novo_quadro();
    plrilha_relogio(1.0f, 3600.0 + 48 * 60);
    if (w > 0.0f) {
      PlrIlhaPedido p;
      memset(&p, 0, sizeof p);
      p.w = w; p.h = 400.0f; p.corpo = corpoVazio;
      if (txt) { p.texto = txt; p.insetEsq = 20.0f; p.tituloLeve = 1; p.aberta = 1; }
      plrilha_pedir(&p);
    }
    plrilha_desenhar(relogio);
    glFinish();   // nothing is ever shown: without it the driver keeps every frame's work, up to all the memory
  }
}

int main(int argc, char **argv) {
  static const float TAM[3] = { 0.85f, 1.0f, 1.3f };
  static const float PAINEL[3] = { 960.0f, 820.0f, 492.0f };   // tracks, episodes, Control Centre
  const int ver = getenv("NUVIO_FIM_VER") != NULL;
  const int s = argc > 3 ? atoi(argv[1]) : 0, de = argc > 3 ? atoi(argv[2]) : 0;
  const int ate = argc > 3 && atoi(argv[3]) < IDIOMA_N - 1 ? atoi(argv[3]) : IDIOMA_N - 1;
  GLuint fbo, tex;
  SDL_Window *w;
  struct tm t0 = { .tm_year = 126, .tm_mon = 11, .tm_mday = 27, .tm_hour = 20, .tm_min = 48, .tm_isdst = -1 };   // ends at 22:36
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  w = SDL_CreateWindow("plrilha_fim", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  assert(SDL_GL_CreateContext(w)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  plrilha_titulo("The Diplomat");

  assert(s >= 0 && s < 3 && de >= 0 && de <= ate);
  {
    gfx_escala_ui_definir(TAM[s]);
    for (fxIdioma = de; fxIdioma <= ate; fxIdioma++) for (fx12h = 0; fx12h < 2; fx12h++) {
      const char *l = idiomaauto_codigo(fxIdioma);
      const float tela = 1920.0f / gfx_escala_ui();
      GfxRect r = { 0 };
      Linha L;
      float w0, max = 0.0f;
      horaFixa = mktime(&t0);
      assentar(0.0f, NULL);
      OK(plrilha_rect(&r) && r.x >= X_ESQ && r.x + r.w <= tela - X_ESQ + 0.5f, "%s %.2f: pill from %.0f to %.0f on a screen of %.0f", l, TAM[s], r.x, r.x + r.w, tela);
      { float e = gfx_escala_entrar();
        montar(&lin, &L, 1.0f);
        const int alt = txt_linha(TXT_R_PAINEL, "22:36", 255, 255, 255, 255).h;
        OK(L.temFim && alt > 0 && L.fim.h >= alt && L.hora.h >= alt, "%s %.2f: text %d and %d high, the panel body is %d", l, TAM[s], L.fim.h, L.hora.h, alt);
        gfx_escala_sair(e); }
      OK(L.w + 48.0f <= r.w + 1.0f, "%s %.2f: row of %.0f in a pill of %.0f", l, TAM[s], L.w, r.w);
      if (ver && s == 0) printf("%s %s pill %.0f real px", l, fx12h ? "12h" : "24h", r.w * TAM[s]);
      // The digits are proportional: another minute, the same pill.
      w0 = r.w;
      for (int m = 1; m <= 11; m += 10) { horaFixa = mktime(&t0) + m * 60; assentar(0.0f, NULL); plrilha_rect(&r); max = fmaxf(max, fabsf(r.w - w0)); }
      OK(max < 0.5f, "%s %.2f: the minute moves the pill by %.1f px", l, TAM[s], max);
      for (int vel = 100; vel <= 150; vel += 50) for (int k = vel == 100 ? 0 : 1; k < 3; k++) {   // the speed only makes the row longer: the widest panel is safe
        const char *txt = k == 2 ? i18n("Central de controle") : NULL;
        const int comum = vel == 100 && !fx12h && (fxIdioma == IDIOMA_IT || fxIdioma == IDIOMA_EN);
        plrilha_velocidade(vel);
        assentar(PAINEL[k], txt);
        { float e = gfx_escala_entrar(), lw = montar(&ult, &L, fimA);
          OK(temUlt && lw <= PAINEL[k] - (k == 2 ? 20.0f + 28.0f : 56.0f) + 1.0f, "%s %.2f %s %dx: row of %.0f in a header of %.0f", l, TAM[s], fx12h ? "12h" : "24h", vel, lw, PAINEL[k]);
          OK(k == 2 || PAINEL[k] - lw - 80.0f >= TIT_MIN, "%s %.2f %s %dx: %.0f left for the film's title in %.0f", l, TAM[s], fx12h ? "12h" : "24h", vel, PAINEL[k] - lw - 80.0f, PAINEL[k]);
          OK(!comum || k == 2 || fimA > 0.99f, "%s %.2f: \"ends at\" is gone from the header of %.0f", l, TAM[s], PAINEL[k]);
          if (ver && s == 0 && vel == 100) printf(" | %.0f: %s", PAINEL[k], fimA > 0.5f ? "whole" : "hour alone");
          gfx_escala_sair(e); }
      }
      plrilha_velocidade(100);
      if (ver && s == 0) putchar('\n');
    }
  }
  printf("plrilha_fim %.2f, languages %d-%d: %s (%d checks, %d failed)\n", TAM[s], de, ate, falhas ? "FAIL" : "ok", casos, falhas);
  return falhas ? 1 : 0;
}
