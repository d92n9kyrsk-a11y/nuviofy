// Casa (2026-12-28): a wide glass of the Bubble (Crystal, Smoked, Opal) is drawn in five pieces, the edge program on
// the bands and a short one in its flat middle (gfx_lg_cristal.inc, lgCrMeio). It must be the very same picture as the
// edge program over the whole of it: same page drawn both ways and compared px by px. Run by tests/vidro_meio.sh.
#include "../src/gl_compat.h"
static int cortes;   // the pieces drawn: each is a glScissor
#define glScissor(x, y, w, h) (cortes++, glScissor(x, y, w, h))
#include "../src/gfx.c"
#include <SDL2/SDL_ttf.h>
#include <assert.h>
static Uint32 relogio = 5000;
Uint32 SDL_GetTicks(void) { return relogio; }
static SDL_Window *win;
static unsigned char a1[1920 * 1080 * 4], a2[1920 * 1080 * 4];
static GLuint arte;
static int falhas;
typedef struct { const char *nome; GfxRect r; float raio, a; int tipo, corte, video, meio; } Caso;
static void cena(const Caso *c, int corta) {
  int i;
  gfx_novo_quadro();
  glClearColor(0.07f, 0.075f, 0.08f, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_tex_aspect_atual = 1920.0f / 1080.0f;
  gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, arte, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 1);
  for (i = 0; i < 11; i++) gfx_cor((GfxRect){ 40 + 170 * i, 80 + 60 * i, 130, 220 }, 0.1f, 0.1f + 0.08f * i, 0.8f - 0.06f * i, 0.3f, 1);
  if (c->video) gfx_furo((GfxRect){ 0, 0, 1920, 1080 });
  if (corta) { glEnable(GL_SCISSOR_TEST); glScissor(301, 207, 1111, 503); }
  if (c->tipo) gfx_vidro_material(c->r, c->raio / c->r.h, 1, c->a);
  else gfx_vidro_material_cartao(c->r, c->raio / c->r.h, c->a);
  if (corta) {
    GLint s[4]; glGetIntegerv(GL_SCISSOR_BOX, s);
    if (!glIsEnabled(GL_SCISSOR_TEST) || s[0] != 301 || s[1] != 207 || s[2] != 1111 || s[3] != 503) { printf("FAIL %s: the page's scissor is not put back\n", c->nome); falhas++; }
    glDisable(GL_SCISSOR_TEST);
  } else if (glIsEnabled(GL_SCISSOR_TEST)) { printf("FAIL %s: a scissor left on\n", c->nome); falhas++; glDisable(GL_SCISSOR_TEST); }
}
static void quadros(const Caso *c, int n) { while (n--) { relogio += 17; cena(c, c->corte); glFinish(); SDL_GL_SwapWindow(win); } }
static void foto(unsigned char *p) { glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p); }
// The edge program over the whole glass: the short one held back, as a driver that refuses it would.
static void inteiro(int st, int liga) {
  static GLuint guard;
  if (liga) { guard = lgCrProg[st][2].prog; lgCrProg[st][2].prog = 0; lgCrProg[st][2].falhou = 1; }
  else { lgCrProg[st][2].prog = guard; lgCrProg[st][2].falhou = 0; }
}
int main(void) {
  static const Caso CASOS[] = {
    { "episode board", { 92, 420, 1736, 560 }, 40, 1.0f, 0, 0, 0, 1 },
    { "board half faded", { 92, 420, 1736, 560 }, 40, 0.43f, 0, 0, 0, 1 },
    { "board on odd px", { 92.4f, 419.7f, 1735.3f, 561.5f }, 37, 1.0f, 0, 0, 0, 1 },
    { "board cut by a list", { 92, 300, 1736, 560 }, 40, 1.0f, 0, 1, 0, 1 },
    { "board off the bottom", { 92, 760, 1736, 560 }, 40, 1.0f, 0, 0, 0, 1 },
    { "board off the left", { -500, 200, 1736, 560 }, 40, 1.0f, 0, 0, 0, 1 },
    { "round corners", { 300, 200, 1100, 640 }, 220, 1.0f, 0, 0, 0, 1 },
    { "square corners", { 300, 200, 1100, 640 }, 3, 1.0f, 0, 0, 0, 1 },
    { "window", { 500, 200, 900, 700 }, 44, 1.0f, 1, 0, 0, 1 },
    { "board over the video", { 92, 420, 1736, 560 }, 40, 1.0f, 0, 0, 1, 1 },
    { "window over the video", { 500, 200, 900, 700 }, 44, 1.0f, 1, 0, 1, 1 },
    { "small card", { 500, 400, 300, 90 }, 24, 1.0f, 0, 0, 0, 0 },
  };
  unsigned char p[64 * 36 * 4];
  unsigned k;
  int i, st;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); assert(TTF_Init() == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  win = SDL_CreateWindow("meio", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
  assert(win && SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0); setvbuf(stdout, NULL, _IONBF, 0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar()); uTelaW = 1920; uTelaH = 1080;
  dados_iniciar(getenv("NUVIO_DADOS"));
  { char c[800]; FILE *a; snprintf(c, sizeof c, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    a = fopen(c, "w"); fprintf(a, "vidroLocal 0\nvidroEstiloLocal 1\nvidroFoscoLocal 2\n"); fclose(a); ajustes_dir(getenv("NUVIO_DADOS")); }
  for (i = 0; i < 64 * 36; i++) { p[i * 4] = (i % 64) * 4; p[i * 4 + 1] = 200 - (i / 64) * 5; p[i * 4 + 2] = (i * 37) % 251; p[i * 4 + 3] = 255; }
  glGenTextures(1, &arte); glBindTexture(GL_TEXTURE_2D, arte);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 36, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); gfx_tex_esquecer(0);
  quadros(&CASOS[0], 60);
  st = lgCr();
  if (!st || !lgCrProg[st][2].prog) { printf("FAIL the Bubble's new glass (%d) and its middle program are not there\n", st); return 1; }
  printf("glass %d\n", st);
  for (k = 0; k < sizeof CASOS / sizeof *CASOS; k++) {
    const Caso *c = &CASOS[k];
    int maior = 0, mx = 0, my = 0, x, y, dif;
    long n = 0;
    quadros(c, 40);
    // The clock stands still for the pair: the page is the same to the last uniform.
    cortes = 0; cena(c, c->corte); foto(a1); dif = cortes;
    cortes = 0; inteiro(st, 1); cena(c, c->corte); foto(a2); inteiro(st, 0); dif = dif > cortes;
    for (y = 0; y < 1080; y++) for (x = 0; x < 1920; x++) for (i = 0; i < 4; i++) {
      const int d = abs(a1[(y * 1920 + x) * 4 + i] - a2[(y * 1920 + x) * 4 + i]);
      n += d > 0; if (d > maior) { maior = d; mx = x; my = 1079 - y; }
    }
    if (dif != (c->meio != 0)) { printf("FAIL %s: %s in pieces\n", c->nome, dif ? "drawn" : "not drawn"); falhas++; }
    printf("%s %s: greatest difference %d at %d,%d, %ld channels\n", maior <= 1 ? "ok" : "FAIL", c->nome, maior, mx, my, n);
    if (maior > 1) falhas++;
  }
  printf("%s\n", falhas ? "FAILED" : "all good");
  return falhas != 0;
}
