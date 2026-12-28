// Casa (2026-12-28): THE SUBTITLES BESIDE THE SOURCES PANEL (player.c, legendasui.c, imgsub_gl.c): with the panel in they
// stand in the middle of the 1152 columns left, same size and same height, wrapped inside them; back in the middle after.
//   bash tests/legendapainel.sh [folder]
#include "../src/streams.h"
static float pn;
#define stream_folha_painel() pn
#include "../src/faixas.h"
#define faixas_legenda_overlay() 1
#include "../src/player.c"
#include "idioma.h"
#include <SDL2/SDL_image.h>
#undef assert

enum { LW = 1920, LH = 1080 };
static int falhas;
#define assert(x) do { if (!(x)) { falhas++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
static GLuint fbo, fboTex;
static unsigned char px[LW * LH * 4];
typedef struct { int x0, x1, y0, y1; } Caixa;       // of the bright pixels, y from the top
static Caixa desenha(const char *nome) {
  Caixa c = { LW, -1, LH, -1 };
  for (int i = 0; i < 3; i++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro();
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro(); desenharLegendaExterna();
  }
  glFinish(); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) if (px[((size_t)(LH - 1 - y) * LW + (size_t)x) * 4] > 90) {
    if (x < c.x0) c.x0 = x;
    if (x > c.x1) c.x1 = x;
    if (y < c.y0) c.y0 = y;
    if (y > c.y1) c.y1 = y;
  }
  printf("%-22s x %4d..%4d (centro %.1f)  y %4d..%4d\n", nome, c.x0, c.x1, (c.x0 + c.x1) * .5f, c.y0, c.y1);
  if (getenv("SAIDA")) {
    char f[600]; SDL_Surface *s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
    for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++)
      memcpy((unsigned char *)s->pixels + y * s->pitch + x * 3, px + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4, 3);
    snprintf(f, sizeof f, "%s/%s.png", getenv("SAIDA"), nome); IMG_SavePNG(s, f); SDL_FreeSurface(s);
  }
  return c;
}
static float centro(Caixa c) { return (c.x0 + c.x1) * .5f; }
static void figura(int x, int w) {                    // a picture subtitle, as the player hands it over on Android
  PgsQuadro q; memset(&q, 0, sizeof q);
  q.tela_w = LW; q.tela_h = LH; q.n = 1;
  q.obj[0].x = x; q.obj[0].y = 900; q.obj[0].w = w; q.obj[0].h = 100;
  q.obj[0].rgba = malloc((size_t)w * 100 * 4); memset(q.obj[0].rgba, 255, (size_t)w * 100 * 4);
  imgsub_vivo_por(&q);
}
#define CORTA "1\n00:00:00,000 --> 00:10:00,000\nBreve.\n"
#define LONGA "1\n00:00:00,000 --> 00:10:00,000\nQuesta e una battuta molto lunga che sullo schermo intero sta su una riga sola, accanto no.\n"

int main(void) {
  Caixa a, b;
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
#ifdef GL_ES_VERSION_2_0
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *w = SDL_CreateWindow("leg", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext gl = SDL_GL_CreateContext(w);
  if (!w || !gl) { printf("FAIL: no window\n"); return 1; }
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  player_dir(getenv("NUVIO_DADOS")); prefsLer();
  entrada = 1.0f; posSeg = 5.0f; legEstilo.fundo = 0; legEstilo.borda = 0;

  // Text drawn by the app: a short one keeps its size, only its place changes.
  legenda_definir_corpo(CORTA);
  pn = 0; a = desenha("corta-0"); assert(fabsf(centro(a) - 960) < 3);
  pn = .5f; b = desenha("corta-mezza"); assert(fabsf(centro(b) - 768) < 3);
  pn = 1; b = desenha("corta-1"); assert(fabsf(centro(b) - 576) < 3 && b.x1 - b.x0 == a.x1 - a.x0 && b.y0 == a.y0 && b.y1 == a.y1);
  // A long one wraps inside the space left, growing upwards.
  legenda_definir_corpo(LONGA);
  pn = 0; a = desenha("lunga-0"); assert(a.x1 - a.x0 > 1104);
  pn = 1; b = desenha("lunga-1"); assert(b.x0 >= 20 && b.x1 <= 1132 && fabsf(centro(b) - 576) < 3 && b.y0 < a.y0 && abs(b.y1 - a.y1) <= 14);
  // The bar of the player is not on the screen behind the panel: the line does not stay up there.
  visivel = 1; b = desenha("lunga-con-barra"); assert(b.y1 > 940);
  pn = 0; a = desenha("lunga-barra-0"); assert(a.y1 < 800);
  visivel = 0; a = desenha("lunga-dopo"); assert(fabsf(centro(a) - 960) < 3);

  // Pictures: same size when they fit, narrower from the bottom when they do not, never off the space.
  legenda_desligar();
  figura(660, 600); pn = 0; a = desenha("figura-0"); assert(a.x0 == 660 && a.x1 == 1259 && a.y0 == 900 && a.y1 == 999);
  pn = 1; b = desenha("figura-1"); assert(abs(b.x0 - 276) <= 1 && b.x1 - b.x0 == a.x1 - a.x0 && b.y0 == 900 && b.y1 == 999);
  figura(260, 1400); b = desenha("figura-larga"); assert(abs(b.x0 - 24) <= 1 && abs(b.x1 - 1127) <= 1 && abs(b.y1 - 999) <= 1 && b.y0 > 915);
  figura(20, 300); b = desenha("figura-sinistra"); assert(abs(b.x0 - 24) <= 1 && b.x1 - b.x0 == 299);
  pn = 0; b = desenha("figura-sinistra-0"); assert(b.x0 == 20);
  imgsub_vivo_limpar();

  printf(falhas ? "legendapainel: %d errori\n" : "legendapainel: OK\n", falhas);
  fflush(stdout); _Exit(falhas != 0);
}
