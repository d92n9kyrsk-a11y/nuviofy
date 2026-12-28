// Casa (2026-12-26): the programs of the glass kept on disk (gfx_lg.inc lgProgramaDe). Run twice by lg_disco.sh with the
// same NUVIO_LG_PROG: the picture must be the same whether they were built or read. argv: expected read, expected built, picture.
#include "../src/gfx.c"
#include <assert.h>
static Uint32 relogio = 5000;
Uint32 SDL_GetTicks(void) { return relogio; }
int main(int c, char **v) {
  static unsigned char p[1920 * 1080 * 4]; SDL_Window *w; int i, q; FILE *f;
  assert(c == 4); setvbuf(stdout, NULL, _IONBF, 0);
  SDL_Init(SDL_INIT_VIDEO);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  w = SDL_CreateWindow("d", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(w && SDL_GL_CreateContext(w));
  { GLint n = 0; glGetIntegerv(0x87FE, &n); printf("binary formats: %d\n", n); assert(n > 0); }
  assert(gfx_iniciar());
  for (q = 0; q < 12; q++) {
    relogio += 17; gfx_novo_quadro(); glClearColor(.07f, .075f, .08f, 1); glClear(GL_COLOR_BUFFER_BIT);
    for (i = 0; i < 12; i++) gfx_cor((GfxRect){ 40 + 150 * i, 20 + 6 * i, 110, 260 }, .1f, .2f + .06f * i, .4f, .9f - .07f * i, 1);
    gfx_chrome((GfxRect){ 260, 44, 900, 64 }, .5f, 1); gfx_vidro_material_cartao((GfxRect){ 60, 180, 260, 60 }, .5f, 1);
    if (q == 6) assert(lgCtrlPronto() && lgBolhaPronto() && lgFusaoPronto() && lgPerlaPronto() && lgMixPronto() && lgCachePronto());
    glFinish(); SDL_GL_SwapWindow(w);
  }
  relogio += 17; assert(glGetError() == GL_NO_ERROR);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p);
  f = fopen(v[3], "wb"); assert(f && fwrite(p, sizeof p, 1, f) == 1); fclose(f);
  printf("read %u, built %u\n", (unsigned)lgProgLidos, (unsigned)lgProgFeitos);
  if (atoi(v[1]) >= 0) assert((int)lgProgLidos == atoi(v[1]) && (int)lgProgFeitos == atoi(v[2]));
  printf("TOTAL %u\n", (unsigned)(lgProgLidos + lgProgFeitos));
  return 0;
}
