// Casa (2026-12-27): G609, "one single wait, a skeleton of the final size, nothing shows up afterwards", on the REAL player
// controls.
//
// Draws the controls of player.c while a source is opening, with a fake clock and a stream that says its length, picture and
// audio one after the other, and writes down what the controls put on screen. NV_PLAYER_SOURCE compiles it against another
// player.c: with the one before this change the numbered checks fail.
//   NUVIO_ATTESA_FOTO=<dir> also saves the frames (BMP) for a look by eye.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "badges.h"
#include "catalogo.h"
#include "gfx.h"
#include "pausao.h"
#include "plrilha.h"
#include "plrui.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"

static int fxPos = PLR_POS_ABAIXO, fxEstilo = PLR_FMT_MARCAS;
static int fx_pos(void) { return fxPos; }
static int fx_estilo(void) { return fxEstilo; }

// What the last frame drew.
static char ultima[128], vTotal[32];
static float vCorrido, vTitulo, vMarca;
static int vSagomas;
static TxtLinha fx_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  snprintf(ultima, sizeof ultima, "%s", s ? s : "");
  return txt_linha(e, s, r, g, b, a);
}
static TxtLinha fx_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  snprintf(ultima, sizeof ultima, "%s", s ? s : "");
  return txt_linha_corta(e, s, r, g, b, a, w);
}
// Casa (2026-12-28): the title is drawn as it is, never through the translations: without this twin its position was never read.
static TxtLinha fx_corta_crua(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  snprintf(ultima, sizeof ultima, "%s", s ? s : "");
  return txt_linha_corta_crua(e, s, r, g, b, a, w);
}
static TxtLinha fx_linha_crua(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  snprintf(ultima, sizeof ultima, "%s", s ? s : "");
  return txt_linha_crua(e, s, r, g, b, a);
}
static void fx_alpha(TxtLinha l, float x, float y, float a) {
  if (a > 0.05f && !strncmp(ultima, "/ ", 2)) snprintf(vTotal, sizeof vTotal, "%s", ultima + 2);   // the old way of writing it
  if (!strcmp(ultima, "Prova")) vTitulo = y;
  txt_desenhar_alpha(l, x, y, a);
}
static float fx_fixo(TxtEstilo e, const char *s, float x, float y, int r, int g, int b, float a) {
  if (a > 0.05f && !strcmp(s, "20:00")) vCorrido = x;
  return plrui_tempo_fixo(e, s, x, y, r, g, b, a);
}
static float fx_total(TxtEstilo e, const char *s, float x, float y, float a) {
  if (a > 0.05f) snprintf(vTotal, sizeof vTotal, "%s", s);
  return plrui_total_fixo(e, s, x, y, a);
}
static void fx_marca(FormatoMarca f, float x, float y, float h, float r, float g, float b, float a) {
  if (f == FMT_HDR10) vMarca = a;
  marca_formato(f, x, y, h, r, g, b, a);
}
static void fx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  if (a > 0.05f) vSagomas++;
  gfx_esqueleto(r, raio, cr, cg, cb, a);
}
// The bar, "ends at" and the pause sheet, which had the made-up length too.
static float vFrac, vPausaDur;
static double vFalta;
static void fx_barra(float x, float y, float w, float frac, float buf, int modo, const float *caps, int n, float a) {
  vFrac = frac;
  plrui_barra(x, y, w, frac, buf, modo, caps, n, a);
}
static void fx_relogio(float a, double falta) { vFalta = falta; plrilha_relogio(a, falta); }
static void fx_pausao(Uint32 agora, const PausaoCena *c) { vPausaDur = c ? c->dur : -1.0f; (void)agora; }
#define plrui_barra fx_barra
#define plrilha_relogio fx_relogio
#define pausao_desenhar fx_pausao
#define ajustes_plr_formato_pos fx_pos
#define ajustes_plr_formato fx_estilo
#define txt_linha fx_linha
#define txt_linha_corta fx_corta
#define txt_linha_corta_crua fx_corta_crua
#define txt_linha_crua fx_linha_crua
#define txt_desenhar_alpha fx_alpha
#define plrui_tempo_fixo fx_fixo
#define plrui_total_fixo fx_total
#define marca_formato fx_marca
#define gfx_esqueleto fx_esqueleto
#ifndef NV_PLAYER_SOURCE
#define NV_PLAYER_SOURCE "../src/player.c"
#endif
#include NV_PLAYER_SOURCE
#undef txt_linha
#undef txt_desenhar_alpha

static int falhas;
#define OK(c, ...) do { if (c) printf("ok    "); else { printf("FAIL  "); falhas++; } printf(__VA_ARGS__); putchar('\n'); } while (0)

static GLuint fbo, fboTex;
static Uint32 relogio = 100000;
static CatItem ficha;
static VideoSimulacao sim;

static void foto(const char *id) {
  const char *dir = getenv("NUVIO_ATTESA_FOTO");
  char nome[512];
  SDL_Surface *s;
  if (!dir || !*dir) return;
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < 1080; y++)
    glReadPixels(0, 1079 - y, 1920, 1, GL_RGBA, GL_UNSIGNED_BYTE, (unsigned char *)s->pixels + y * s->pitch);
  snprintf(nome, sizeof nome, "%s/%s.bmp", dir, id);
  SDL_SaveBMP(s, nome);
  SDL_FreeSurface(s);
}
static void quadro(Uint32 passo) {
  relogio += passo;
  txt_novo_quadro(); tex_novo_quadro();
  vTotal[0] = 0; vCorrido = vTitulo = vMarca = -1.0f; vSagomas = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
  glClearColor(0.08f, 0.09f, 0.12f, 1); glClear(GL_COLOR_BUFFER_BIT);
  desenharOsd(relogio, 1.0f, 1.0f, &ficha);
}
// The controls up at 20:00 while the source opens: no length, no picture, no tracks.
static void abrir(const char *meta) {
  memset(&ficha, 0, sizeof ficha);
  snprintf(ficha.imdb, sizeof ficha.imdb, "tt9999904");
  snprintf(ficha.tipo, sizeof ficha.tipo, "movie");
  snprintf(ficha.titulo, sizeof ficha.titulo, "Prova");
  snprintf(ficha.meta, sizeof ficha.meta, "%s", meta);
  cat_definir(&ficha, 1);
  memset(&sim, 0, sizeof sim); video_simular(&sim);
  player_abrir(0, NULL);
  player_limpar_erro_fonte();
  relogio += 5000;
  player_shot_estado(relogio, 1200.0f, 0.0f, 1, 0, 0, 0);
  player_shot_video(1);
  assert(!duracaoReal);
}
static int fxAltura = 2160;   // 1606: a 2.39 film, with a black band under the picture
static void imagem(const char *hdr) {
  sim.largura = 3840; sim.altura = fxAltura; snprintf(sim.hdr, sizeof sim.hdr, "%s", hdr);
  video_simular(&sim);
}
static void duracao(float s) { duracaoSeg = s; duracaoReal = 1; }   // what player_atualizar does with video_duracao()

int main(void) {
  SDL_Window *w;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  w = SDL_CreateWindow("player_attesa", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  assert(SDL_GL_CreateContext(w)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();

  for (int sabida = 0; sabida < 2; sabida++) {
    const char *q = sabida ? "length in the catalog" : "no length in the catalog";
    char visto[32] = "";
    int trocas = 0;
    float x0, xMax = 0.0f, y0, yMax = 0.0f;
    abrir(sabida ? "2026 \xc2\xb7 2h 37min \xc2\xb7 Avventura" : "2026 \xc2\xb7 Avventura");
    for (int i = 0; i < 40; i++) {   // text is rasterized a few lines per frame: let it settle before measuring
      if (i == 20) duracao(9437.0f);
      if (i == 24) imagem("");
      quadro(50);
      if (i == 19) foto(sabida ? "attesa-catalogo" : "attesa-ignota");
      if (i == 5) { x0 = vCorrido; y0 = vTitulo; }
      if (i > 5) { xMax = fmaxf(xMax, fabsf(vCorrido - x0)); yMax = fmaxf(yMax, fabsf(vTitulo - y0)); }
      if (vTotal[0] && strcmp(vTotal, visto)) { trocas++; snprintf(visto, sizeof visto, "%s", vTotal); }
    }
    foto(sabida ? "arrivo-catalogo" : "arrivo-ignota");
    OK(trocas == 1 && !strcmp(visto, "2:37:17"), "1 %s: one length on screen, the real one (%d, last %s)", q, trocas, visto);
    OK(xMax < 0.5f, "2 %s: the running time does not move (%.1f px)", q, xMax);
    OK(yMax < 0.5f, "3 %s: the title does not move when the format row lands (%.1f px)", q, yMax);
  }
  // 4. The source never answers: past the ceiling no made-up length, and nothing keeps pulsing.
  abrir("2026 \xc2\xb7 Avventura");
  { int inventada = 0;
    for (int i = 0; i < 80; i++) { quadro(50); if (vTotal[0]) inventada++; }
    // Casa (2026-12-27): and when it answers after all, the title is still where it was (it came down at 3 s, then up).
    { const float y0 = vTitulo; float m = 0.0f;
      abrir("2026 \xc2\xb7 Avventura");
      for (int i = 0; i < 110; i++) {
        if (i == 80) { duracao(9437.0f); imagem("HDR10"); }
        quadro(50); if (i > 5) m = fmaxf(m, fabsf(vTitulo - y0));
      }
      OK(m < 0.5f && vMarca > 0.85f, "4b answered after the ceiling: the row takes its place, the title does not move (%.1f px)", m);
      abrir("2026 \xc2\xb7 Avventura"); for (int i = 0; i < 80; i++) quadro(50); }
    OK(!inventada && vCorrido >= 0.0f && !vSagomas, "4 no answer: no made-up length (%d frames showed one), no skeleton left (%d)", inventada, vSagomas); }
  // 10. Nor does the made-up length move the bar, the "ends at" and the pause sheet; the catalog's may, and then the real one.
  desenharPausao(relogio);
  OK(vFrac == 0.0f && vFalta < 0.0 && vPausaDur == 0.0f, "10 no answer: bar at %.2f, \"ends at\" %.0f, pause sheet %.0f", vFrac, vFalta, vPausaDur);
  abrir("2026 \xc2\xb7 2h 37min"); quadro(16); desenharPausao(relogio);
  OK(fabsf(vPausaDur - 9420.0f) < 1.0f && fabsf(vFrac - 1200.0f / 9420.0f) < 0.001f && fabs(vFalta - 8220.0) < 1.0, "10 catalog: %.0f s in all three", vPausaDur);
  duracao(9437.0f); quadro(16); desenharPausao(relogio);
  OK(vPausaDur == 9437.0f && fabs(vFalta - 8237.0) < 1.0, "10 real length: %.0f s", vPausaDur);
  // 11. A search before the real length is known: the thumb stays on the catalog's scale.
  abrir("2026 \xc2\xb7 2h 37min"); quadro(16); saltar(1, 0); posVis = posSeg; quadro(16);   // posVis: the glide of player_atualizar, which does not run here
  OK(scrubbing && posSeg > 1200.0f && fabsf(vFrac - posSeg / 9420.0f) < 0.001f, "11 search: %.0f s, bar at %.3f", posSeg, vFrac);
  cancelarSalto();
  // 5. HDR recognised with the row already up: its mark fades in, the others stay.
  for (fxPos = PLR_POS_ABAIXO; fxPos <= PLR_POS_CANTO; fxPos++) {
    abrir("2026 \xc2\xb7 2h 37min"); duracao(9437.0f); imagem("");
    for (int i = 0; i < 30; i++) quadro(50);
    imagem("HDR10"); quadro(16);
    { const float primeiro = vMarca;
      for (int i = 0; i < 20; i++) quadro(30);
      OK(primeiro < 0.3f && vMarca > 0.85f, "5 position %d: a late mark fades in (%.2f, then %.2f)", fxPos, primeiro, vMarca); }
  }
  fxPos = PLR_POS_ABAIXO;
  // 6. Everything known from the start: no skeleton at all.
  abrir("2026 \xc2\xb7 2h 37min"); duracao(9437.0f); imagem("");
  { int s = 0; for (int i = 0; i < 10; i++) { quadro(16); s += vSagomas; }
    OK(!s && !strcmp(vTotal, "2:37:17"), "6 all known: no skeleton (%d)", s); }
  // 7. The invisible warm-up drawing does not start the wait.
  abrir("2026 \xc2\xb7 2h 37min");
  aquecendo = 1; quadro(16); aquecendo = 0; relogio += 10000; duracao(9437.0f); imagem(""); quadro(16);
  OK(!vSagomas && !strcmp(vTotal, "2:37:17"), "7 after the warm-up the controls come up whole");
  // 8. Answered while the controls were hidden: they come back whole, no skeleton for a moment.
  abrir("2026 \xc2\xb7 2h 37min");
  { int s; for (int i = 0; i < 4; i++) quadro(16);
    s = vSagomas; duracao(9437.0f); imagem(""); relogio += 2000; quadro(16);
    OK(s > 0 && !vSagomas && !strcmp(vTotal, "2:37:17"), "8 answered while hidden: whole when they come back (%d, then %d)", s, vSagomas); }
  // 9. A wide film: its band lets the whole block down, and the block glides there instead of jumping.
  abrir("2026 \xc2\xb7 2h 37min"); duracao(9437.0f);
  for (int i = 0; i < 20; i++) quadro(50);
  { float antes = vTitulo, y0 = vTitulo, passo = 0.0f;
    fxAltura = 1606; imagem("");
    for (int i = 0; i < 40; i++) { quadro(16); passo = fmaxf(passo, fabsf(vTitulo - antes)); antes = vTitulo; }
    OK(antes - y0 > 8.0f && passo < 4.0f, "9 wide film: the controls glide down %.0f px, never more than %.0f in a frame", antes - y0, passo);
    fxAltura = 2160; }
  puts(falhas ? "player_attesa: FAIL" : "player_attesa: ok");
  return falhas ? 1 : 0;
}
