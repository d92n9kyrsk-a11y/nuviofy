// Christmas opening (src/natal.c): rules of the period and of the settings, then the real drawing on a software GLES2.
//   natal <pack> [folder] : with a folder it writes one PPM per listed frame (over a mid blue), to compare by eye.
#include "natal.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int VW = 1920, VH = 1080;
static uint8_t *px;
static void ler(void) { glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, VW, VH, GL_RGBA, GL_UNSIGNED_BYTE, px); assert(glGetError() == 0); }
static const uint8_t *em(int x, int y) { return px + 4 * ((size_t)(VH - 1 - y) * VW + x); }
static void ppm(const char *dir, const char *nome) {
  char f[500]; FILE *g; int x, y, k;
  if (!dir) return;
  snprintf(f, sizeof f, "%s/%s.ppm", dir, nome); g = fopen(f, "wb"); assert(g);
  fprintf(g, "P6\n%d %d\n255\n", VW, VH);
  for (y = 0; y < VH; y++) for (x = 0; x < VW; x++) {
    static const int fundo[3] = { 40, 70, 120 }; const uint8_t *p = em(x, y);
    for (k = 0; k < 3; k++) { int v = p[k] + fundo[k] * (255 - p[3]) / 255; fputc(v > 255 ? 255 : v, g); }
  }
  fclose(g);
}

int main(int c, char **v) {
  static const int fotos[] = { 20, 40, 80, 90, 100, 120, 150, 200, 254, 330, 0 };
  EGLint nc, at[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE };
  EGLint pb[] = { EGL_WIDTH, 1920, EGL_HEIGHT, 1080, EGL_NONE }, ca[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
  EGLDisplay d; EGLConfig cf; EGLSurface s; FILE *g; uint8_t *pk, *q, *fermo; size_t n;
  int i, k, w, h, fw, fh, dado = -9, nd = 0; const char *dir = c > 2 ? v[2] : NULL; char nome[40];
  double dec = 0, pior = 0, t0;

  assert(natal_periodo(12, 8) && natal_periodo(12, 31) && natal_periodo(1, 1) && natal_periodo(1, 6));
  assert(!natal_periodo(12, 7) && !natal_periodo(1, 7) && !natal_periodo(6, 15) && !natal_periodo(11, 30));
  assert(natal_quer(NULL, 12, 25) && natal_quer("idioma 1\n", 12, 25) && !natal_quer(NULL, 2, 1));
  assert(!natal_quer("idioma 1\naberturaNatalLocal 1\n", 12, 25) && natal_quer("aberturaNatalLocal 0\n", 12, 25));
  assert(!natal_quer("aberturaAppLocal 2\n", 12, 25) && natal_quer("aberturaAppLocal 1\n", 12, 25));
  assert(!natal_quer("animacoes 1\n", 12, 25) && natal_quer("animacoes 2\n", 12, 25));
  assert(natal_quer("xaberturaNatalLocal 1\naberturaNatalLocalB 1\n", 12, 25));

  g = fopen(v[1], "rb"); assert(g); fseek(g, 0, SEEK_END); n = (size_t)ftell(g); rewind(g);
  pk = malloc(n); k = fread(pk, 1, n, g) == n; assert(k); fclose(g);
  assert(!natal_pack(pk, 8) && !natal_pack(pk, 4000) && !natal_pack((const uint8_t *)"NTL1aaaaaaaaaaaaaaaaaaaa", 24));
  k = natal_pack(pk, n); assert(k);

  d = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
  k = eglInitialize(d, NULL, NULL) && eglChooseConfig(d, at, &cf, 1, &nc) && nc == 1; assert(k);
  eglBindAPI(EGL_OPENGL_ES_API);
  s = eglCreatePbufferSurface(d, cf, pb);
  k = eglMakeCurrent(d, s, s, eglCreateContext(d, cf, EGL_NO_CONTEXT, ca)); assert(k);
  px = malloc(1920u * 1080u * 4u); q = malloc(2048u * 2048u * 4u);
  k = natal_gl_iniciar(); assert(k);

  // before the first step: the plain background of the app, opaque
  natal_desenhar(VW, VH, -1, 1); ler();
  assert(em(5, 5)[0] == 14 && em(5, 5)[1] == 15 && em(5, 5)[2] == 18 && em(960, 540)[3] == 255);

  k = natal_medida(-1, &fw, &fh); assert(k); fermo = malloc((size_t)fw * fh * 4);
  k = natal_decodificar(-1, fermo, fw * 4); assert(k);
  for (i = 0; !natal_dar_fermo(fermo, fw * 4, 96); i++) assert(i < 40);
  for (i = 0; i < 400; i++) {
    int f;
    natal_passo(); f = natal_quadro_atual(); assert(f == (i < 174 ? i : 174));
    if (natal_medida(f, &w, &h) && f != dado) {
      t0 = ms(); k = natal_decodificar(f, q, w * 4); t0 = ms() - t0; assert(k); dec += t0; nd++; if (t0 > pior) pior = t0;
      natal_dar_quadro(f, q, w * 4); dado = f;
    }
    for (k = 0; fotos[k] && fotos[k] != i; k++) ;
    if (fotos[k]) {
      natal_desenhar(VW, VH, -1, 1); ler(); snprintf(nome, sizeof nome, "q%04d", i); ppm(dir, nome);
      for (k = 0; k < VW * VH; k += 97) assert(px[k * 4 + 3] == 255);       // never see-through before the exit
      if (i == 254) {   // red of the hat, blue of the mark, white of the play
        const uint8_t *a = em(880, 290), *b = em(835, 470), *p = em(938, 447);
        assert(a[0] > 180 && a[1] < 130); assert(b[2] > 200 && b[0] < 120); assert(p[0] > 220 && p[2] > 220);
      }
    }
  }
  printf("[natal] decodifica %d quadri, media %.2f ms, peggiore %.2f ms\n", nd, dec / nd, pior);

  // exit through the play: the hole opens, the app shows through, nothing is left at the end
  for (i = 0; i <= 10; i++) {
    natal_desenhar(VW, VH, i / 10.0f, 1); ler(); snprintf(nome, sizeof nome, "saida%02d", i); ppm(dir, nome);
    if (i == 0) assert(em(938, 447)[0] == 255 && em(100, 100)[3] == 255);
    if (i == 4) assert(em(938, 447)[3] == 0 && em(5, 5)[3] == 255);
    if (i >= 9) for (k = 0; k < VW * VH; k += 97) assert(px[k * 4 + 3] == 0 && px[k * 4] == 0);
  }
  for (i = 0; i <= 10; i += 5) {
    natal_desenhar(VW, VH, i / 10.0f, 0); ler(); snprintf(nome, sizeof nome, "sfuma%02d", i); ppm(dir, nome);
    assert(abs(em(5, 5)[3] - 255 * (10 - i) / 10) < 3 && abs(em(1900, 1000)[3] - 255 * (10 - i) / 10) < 3);
  }
  // a surface that is not 16:9: same picture, centred, and the hole still reaches the corners
  VW = 1280; VH = 1000;
  natal_desenhar(VW, VH, -1, 1); ler(); ppm(dir, "stretta"); assert(em(3, 3)[0] == 14 && em(3, 3)[3] == 255);
  natal_desenhar(VW, VH, .4f, 1); ler(); ppm(dir, "stretta-saida"); assert(em(625, 438)[3] == 0 && em(3, 3)[3] == 255);
  natal_desenhar(VW, VH, .95f, 1); ler(); assert(em(3, 3)[3] == 0 && em(1277, 997)[3] == 0);
  natal_gl_fim(); assert(glGetError() == 0 && !natal_medida(100, &w, &h));
  puts("ok: natal");
  return 0;
}
