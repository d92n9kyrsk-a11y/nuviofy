// Casa (2026-12-27): the pause sheet is composed once, when it rises, on the REAL src/pausao.c. The title starts with its
// name only; meta, ratings, synopsis and cast land with the sheet up: nothing on it may move. The next pause shows them.
// NV_PAUSAO_SOURCE compiles it against another pausao.c: with the one before this change checks 1 and 3 fail.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "badges.h"
#include "catalogo.h"
#include "extras.h"
#include "gfx.h"
#include "plrui.h"
#include "tex_cache.h"
#include "text.h"

static float vTopo, vElenco;
static int fxNota;
static void fx_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  if (!strcmp(s, "Elenco")) vElenco = y; else vTopo = y;
  plrui_kicker(s, x, y, r, g, b, a);
}
static int fx_resumo(const char *id, ExResumo *r) {
  (void)id; memset(r, 0, sizeof *r);
  r->cru[EX_TMDB] = fxNota; r->pronto = fxNota > 0;
  return fxNota > 0;
}
static void fx_pedir(void) {}
static int fx_um(void) { return 1; }
static int fx_zero(void) { return 0; }
static int fx_nota(int f) { return f == EX_TMDB; }
static unsigned fx_espera(void) { return 1000u; }
#define plrui_kicker fx_kicker
#define extras_resumo_obter fx_resumo
#define extras_resumo_pedir(...) fx_pedir()
#define ajustes_pausa_overlay fx_um
#define ajustes_pausa_notas fx_um
#define ajustes_pausa_elenco fx_um
#define ajustes_pausa_comentarios fx_zero
#define ajustes_nota_titulo fx_nota
#define ajustes_pausa_espera_ms fx_espera
#ifndef NV_PAUSAO_SOURCE
#define NV_PAUSAO_SOURCE "../src/pausao.c"
#endif
#include NV_PAUSAO_SOURCE

static int falhas;
#define OK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); falhas++; } printf(__VA_ARGS__); putchar('\n'); } while (0)
static Uint32 relogio = 100000;
static GLuint fbo, fboTex;
static PausaoCena cena = { .pos = 1200, .dur = 9000, .fr = 1, .fg = 1, .fb = 1 };
static void quadro(int pausado) {
  relogio += 16;
  txt_novo_quadro(); tex_novo_quadro();
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
  glClearColor(0.08f, 0.09f, 0.12f, 1); glClear(GL_COLOR_BUFFER_BIT);
  vTopo = vElenco = -1.0f;
  pausao_atualizar(0.016f, relogio, pausado, 0, "tt9999905", 0, 0, "", "");
  pausao_desenhar(relogio, &cena);
}
static void chega(int tudo) {
  CatItem c; memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt9999905"); snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Prova");
  fxNota = 0;
  if (tudo) {
    snprintf(c.meta, sizeof c.meta, "2026 \xc2\xb7 2h 37min");
    snprintf(c.sinopse, sizeof c.sinopse, "%s", "Una restauratrice eredita una casa dove ogni specchio conserva un ricordo che nessuno dovrebbe avere, e "
             "quando l'ultimo abitante scompare deve decidere che cosa vale di piu, la verita o la famiglia.");
    for (int i = 0; i < 6; i++) snprintf(c.elenco[i].nome, sizeof c.elenco[i].nome, "Persona %d", i);
    c.nElenco = 6; fxNota = 790;
  }
  cat_definir(&c, 1);
}
static void sali(void) {
  for (int i = 0; i < 40; i++) quadro(0);
  for (int i = 0; i < 160; i++) quadro(1);
  assert(pausao_visivel());
}

int main(void) {
  SDL_Window *w;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  w = SDL_CreateWindow("pausa_ferma", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  assert(SDL_GL_CreateContext(w)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();

  for (int comandos = 0; comandos < 2; comandos++) {
    const char *q = comandos ? "with the controls" : "full screen";
    float y0, m = 0.0f, pieno;
    cena.barraY = comandos ? 900.0f : 0.0f; cena.vaoCentro = comandos ? 260.0f : 0.0f; cena.raioCentro = comandos ? 60.0f : 0.0f;
    chega(0); sali(); y0 = vTopo;
    chega(1);
    for (int i = 0; i < 120; i++) { quadro(1); m = fmaxf(m, fabsf(vTopo - y0)); }
    OK(y0 > 0 && m < 0.5f, "1 %s: what lands with the sheet up does not move it (%.1f px)", q, m);
    sali(); pieno = vTopo;
    OK(pieno < y0 - 100.0f && vElenco > pieno, "2 %s: the next pause has it all (%.0f px taller, cast at %.0f)", q, y0 - pieno, vElenco);
    m = 0.0f;
    { CatItem *c = (CatItem *)cat_item(0); c->sinopse[0] = 0; c->meta[0] = 0; }
    fxNota = 0;
    for (int i = 0; i < 60; i++) { quadro(1); m = fmaxf(m, fabsf(vTopo - pieno)); }
    OK(m < 0.5f, "3 %s: data refreshed under the sheet does not move it either (%.1f px)", q, m);
  }
  puts(falhas ? "pausa_ferma: FAIL" : "pausa_ferma: ok");
  return falhas ? 1 : 0;
}
