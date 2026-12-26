// Casa (2026-12-22): the page under a kept Liquid Glass is known from what was drawn there (gfx_lg.inc lgFirma), so a
// page at rest takes no copy of the frame, and a page that changes is still seen by the glass. Every check that a glass
// is up to date compares the screen with the same frame drawn again with no glass kept.
#include "../src/gfx.c"
#include "../src/text.h"
#include <SDL2/SDL_ttf.h>
#include <assert.h>
static Uint32 relogio = 5000;
Uint32 SDL_GetTicks(void) { return relogio; }
static SDL_Window *win;
static int falhas;
static unsigned char a1[1920 * 1080 * 4], a2[1920 * 1080 * 4];
static struct { float cor, fora, desl, jan, sob; int cinco, semBarra; GLuint tex; } S;
static GLuint textura(int c) {
  GLuint t; unsigned char p[4 * 4 * 4]; int i;
  for (i = 0; i < 16; i++) { p[i * 4] = c; p[i * 4 + 1] = i * 16; p[i * 4 + 2] = 255 - c; p[i * 4 + 3] = 255; }
  glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, p); gfx_tex_esquecer(0); return t;
}
static void cena(void) {
  int i;
  gfx_novo_quadro(); glClearColor(0.07f, 0.075f, 0.08f, 1); glClear(GL_COLOR_BUFFER_BIT);
  for (i = 0; i < 12; i++) gfx_cor((GfxRect){ 40 + 150 * i, 20 + 6 * i, 110, 260 }, 0.1f, 0.2f + 0.06f * i, S.cor, 0.9f - 0.07f * i, 1);
  gfx_cor((GfxRect){ 300 + S.desl, 60, 200, 30 }, 0.5f, 1, 1, 1, 1);
  if (S.tex) gfx_rect((GfxRect){ 900, 30, 160, 90 }, S.tex, GFX_TEXTURA, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_cor((GfxRect){ 200, 900, 300, 120 }, 0.1f, S.fora, 0.4f, 0.4f, 1);   // under no glass
  if (S.cinco) { for (i = 0; i < 5; i++) gfx_vidro_material_cartao((GfxRect){ 60 + 200 * i, 180, 160, 60 }, 0.5f, 1); }
  else if (!S.semBarra) gfx_chrome((GfxRect){ 260, 44, 900, 64 }, 0.5f, 1);
  if (S.jan > 0) for (i = 0; i < 40; i++) {   // a page with posters and their titles behind the window
    const float x = 420 + 170 * (i % 8), y = 300 + 160 * (i / 8);
    gfx_cor((GfxRect){ x, y, 150, 120 }, 0.1f, 0.15f + 0.1f * (i % 7), 0.8f - 0.12f * (i % 5), 0.3f + 0.2f * (i % 3), 1);
    gfx_cor((GfxRect){ x, y + 128, 90, 3 }, 0, 1, 1, 1, 1); gfx_cor((GfxRect){ x + 20, y + 134, 60, 3 }, 0, 1, 1, 1, 1);
  }
  if (S.jan > 0) { gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0, 0, 0, 0.4f); gfx_vidro_material((GfxRect){ 500, 300, 700, S.jan }, 40 / S.jan, 1, 1); }
  if (S.sob > 0) gfx_cor((GfxRect){ 560, 60, 80, 20 }, 0.5f, S.sob, 0, 0, 1);   // over the bar, inside it
}
static void quadros(int n) { while (n--) { relogio += 17; cena(); glFinish(); SDL_GL_SwapWindow(win); } }
static void foto(unsigned char *p) { glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p); }
// The greatest difference between the screen now and the same page with every glass drawn from nothing.
static unsigned redes(void) { unsigned n = 0; int i; for (i = 0; i < LG_CACHE_N; i++) n += lgCache[i].ver; return n; }   // glass drawn, ever
static void grava(const char *nome, const unsigned char *p);
static int certo(const char *nome, int limite) {
  int i, x, y, m = 0, mx = 0, my = 0, orc = lgOrcamento; double soma = 0; static unsigned n1;
  relogio += 17; cena(); foto(a1);
  for (i = 0; i < LG_CACHE_N; i++) lgCache[i].chave = lgCache[i].forma = 77u + n1++, lgCache[i].usado -= 9u, lgCache[i].nasc = 0;
  lgOrcamento = 9000000; relogio += 17; cena(); foto(a2); lgOrcamento = orc;
  for (y = 0; y < 1080; y++) for (x = 0; x < 1920; x++) for (i = 0; i < 3; i++) {
    int d = abs(a1[(y * 1920 + x) * 4 + i] - a2[(y * 1920 + x) * 4 + i]);
    soma += d; if (d > m) { m = d; mx = x; my = 1079 - y; }
  }
  printf("%s %s: greatest difference %d at %d,%d, sum %.0f\n", m <= limite ? "ok" : "FAIL", nome, m, mx, my, soma);
  if (m > limite) { char c[80]; static int n; falhas++; n++; snprintf(c, sizeof c, "falha%d-kept", n); grava(c, a1); snprintf(c, sizeof c, "falha%d-new", n); grava(c, a2); }
  quadros(20);
  return m;
}
#define CONFERE(c, ...) do { int ok_ = (c); printf("%s ", ok_ ? "ok" : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (!ok_) falhas++; } while (0)
static void grava(const char *nome, const unsigned char *p) {
  char c[300]; FILE *f; const char *d = getenv("FIRMA_FOTOS");
  if (!d) return;
  if (!p) { foto(a1); p = a1; }
  snprintf(c, sizeof c, "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s 1920x1080 -i - -vf vflip %s/%s.png", d, nome);
  f = popen(c, "w"); fwrite(p, 1, sizeof a1, f); pclose(f);
}
int main(void) {
  unsigned c, r, i, q;
  int segura;   // Casa (2026-12-23): the hold (on unless 2048 is in NUVIO_LG_MODO, gfx_lg.inc lgModo)
  // Casa (2026-12-24): the Bubble (lg-bolha.txt 1, gfx_lg.inc lgBolha) keeps no glass at all: it is painted every frame
  // without reading the page, so a page that changes has nothing to draw again. The checks that count glasses drawn
  // again ask for none there; every comparison of the screen with a frame drawn afresh still holds.
  int bolha;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); assert(TTF_Init() == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  win = SDL_CreateWindow("firma", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS);
  assert(win && SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0); setvbuf(stdout, NULL, _IONBF, 0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar()); uTelaW = 1920; uTelaH = 1080;
  dados_iniciar(getenv("NUVIO_DADOS"));
  { char p[800]; FILE *a; snprintf(p, sizeof p, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    a = fopen(p, "w"); fprintf(a, "vidroLocal 0\nvidroFoscoLocal 0\n"); fclose(a); ajustes_dir(getenv("NUVIO_DADOS")); }
  S.cor = 0.3f; S.fora = 0.2f;
  quadros(40);
  CONFERE(lgLigado() && gfx_lg_vidros, "the glass is on");
  segura = (lgModo() & 2048) == 0;   // Casa (2026-12-23): on by default now, 2048 turns it off
  bolha = lgGlisse() && lgBolha() == 1;

  c = gfx_lg_copias; r = redes(); quadros(200);
  CONFERE(gfx_lg_copias - c <= 3, "a page at rest: %u copies in 200 frames", gfx_lg_copias - c);
  CONFERE(redes() == r, "and no glass drawn again (%u)", redes() - r);
  certo("the bar at rest", 2);

  c = gfx_lg_copias;
  for (i = 0; i < 60; i++) { S.fora = 0.2f + i * 0.01f; quadros(1); }
  CONFERE(gfx_lg_copias - c <= 2, "a change under no glass: %u copies in 60 frames", gfx_lg_copias - c);
  c = gfx_lg_copias;
  for (i = 0; i < 60; i++) { S.sob = 0.2f + i * 0.01f; quadros(1); }
  CONFERE(gfx_lg_copias - c <= 2, "a change over the glass: %u copies in 60 frames", gfx_lg_copias - c);
  S.sob = 0;

  r = redes(); S.cor = 0.9f;
  for (q = 1; q <= 12 && redes() == r; q++) quadros(1);
  // Casa (2026-12-23): held, it waits for the page to have been still for LG_QUIETO ms (6 frames here) before asking.
  if (bolha) CONFERE(redes() == r, "a page that changes at once: the Bubble has no kept glass to draw again (%u)", redes() - r);
  else
  CONFERE(redes() != r && q <= (segura ? 10 : 8), "a page that changes at once: seen after %u frames", q - 1);
  quadros(20); certo("the page after the change", 2);

  c = gfx_lg_copias; r = redes();
  for (i = 0; i < 60; i++) { S.desl = i * 8.0f; quadros(1); }
  if (bolha) {
    CONFERE(redes() == r, "a page that keeps changing: the Bubble draws no kept glass again (%u)", redes() - r);
    CONFERE(gfx_lg_copias == c, "with %u copies", gfx_lg_copias - c);
  } else
  if (segura) {   // Casa (2026-12-23): the held bar is brought up to date every lgSeguraMax ms, and nothing else is done
    CONFERE(redes() - r >= 1 && redes() - r <= 3, "a page that keeps changing: the held bar drawn again %u times in 60 frames", redes() - r);
    CONFERE(gfx_lg_copias - c <= 4, "with %u copies", gfx_lg_copias - c);
  } else {
  CONFERE(redes() - r >= 20, "a page that keeps changing: drawn again %u times in 60 frames", redes() - r);
  CONFERE(gfx_lg_copias - c <= redes() - r + 14, "with %u copies", gfx_lg_copias - c);
  }
  quadros(20); certo("when it stops", 2);

  // The bar gone for a while and back over another page: never the page it had.
  { static unsigned char p[1920 * 1080 * 4]; int d = 0; long n = 0;
    S.semBarra = 1; S.cor = 0.1f; quadros(20); S.semBarra = 0; relogio += 17; cena(); foto(p); glFinish(); quadros(30); foto(a1);
    for (i = (1080 - 104) * 1920 * 4; i < (1080 - 50) * 1920 * 4; i++) { int e = abs(p[i] - a1[i]); if (e > d) d = e; n += e > 40; }
    CONFERE(n < 4000, "the bar back over another page: right on its first frame (%ld channels off by more than 40, worst %d)", n, d); }
  certo("and at rest", 2);

  S.tex = textura(40); quadros(30); certo("a texture", 2);
  { GLuint t = S.tex; gfx_tex_esquecer(t); glDeleteTextures(1, &t); S.tex = textura(230);
    printf("   the name came back: %s\n", S.tex == t ? "yes" : "no"); }
  quadros(30); certo("another picture under the same name", 2);
  { unsigned char p[4 * 4 * 4]; memset(p, 200, sizeof p); glBindTexture(GL_TEXTURE_2D, S.tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 4, 4, GL_RGBA, GL_UNSIGNED_BYTE, p); gfx_tex_esquecer(0); gfx_vidro_sujar(); }
  quadros(30); certo("a texture sent again in place", 2);

  S.cinco = 1; quadros(60);
  { unsigned pior = 0;
    for (i = 0; i < 40; i++) { S.cor = 0.9f - i * 0.02f; r = redes(); quadros(1); if (redes() - r > pior) pior = redes() - r; }
    CONFERE(pior <= LG_POR_QUADRO, "five glasses over a page that changes: at most %u drawn again in a frame", pior); }
  quadros(40); certo("the five of them after it", 2);
  S.cinco = 0;

  for (i = 0; i < 25; i++) { S.jan = 200 + i * 20; quadros(1); }
  S.jan = 700; quadros(3); grava("janela-movimento", NULL); quadros(40);
  c = gfx_lg_copias; quadros(100);
  CONFERE(gfx_lg_copias - c <= 2, "a window at rest over its veil: %u copies in 100 frames", gfx_lg_copias - c);
  grava("janela-repouso", NULL);
  for (i = 0; i < LG_CACHE_N; i++) if (lgCache[i].tex && lgCache[i].usado == gfx_quadro_n && lgCache[i].devH > 600)
    printf("   the window: %d x %d px, inside drawn at %.2f\n", lgCache[i].devW, lgCache[i].devH, lgCache[i].kd);
  certo("the window at rest against full size", 6);
  { int o = lgOrcamento; for (i = 0; i < LG_CACHE_N; i++) lgCache[i].chave = lgCache[i].forma = 7777777u + i, lgCache[i].usado -= 9u; lgOrcamento = 9000000; quadros(1); grava("janela-inteira", NULL); lgOrcamento = o; }
  { GLenum e = glGetError(); CONFERE(!e, "GL error %x", e); }
  printf(falhas ? "%d FAILED\n" : "all right\n", falhas);
  return falhas != 0;
}
