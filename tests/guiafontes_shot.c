// Casa (2026-12-22): the sources guide with no visible window (FBO, as in tests/novidades20_shot.c): first the rules per
// key, then the captures to compare with the approved preview. No network and no account are needed.
//   NUVIO_SHOT_IDIOMA=<n> language (default Italian), NUVIO_SHOT_VIDRO=0 without glass, GF_SO=<text> only some captures.
// Output: <output>-<id>.png.
#include "guiafontes.h"
#include "nvtmp.h"
#include "ajustes.h"
#include "dados.h"
#include "gfx.h"
#include "idiomacod.h"
#include "layout.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GLuint fbo, fboTex;

static void ajustesDeTeste(int idioma, int vidro) {
  char caminho[700];
  FILE *f;
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dados_dir());
  f = fopen(caminho, "w");
  assert(f);
  fprintf(f, "idioma %d\nselected_theme 2\nanimacoes 0\nvidroLocal %d\n", idioma, vidro ? 0 : 1);
  fclose(f);
  ajustes_dir(dados_dir());
}
static int evento(Uint32 tipo, SDL_Keycode k, int rep) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = tipo;
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)rep;
  return guiafontes_evento(&e);
}
static void tecla(SDL_Keycode k) { assert(evento(SDL_KEYDOWN, k, 0)); assert(evento(SDL_KEYUP, k, 0)); }
static void passar(float s) { for (; s > 0.0f; s -= 1.0f / 30.0f) guiafontes_atualizar(1.0f / 30.0f, SDL_GetTicks()); }

static void regras(void) {
  int i, antes;
  assert(!guiafontes_aberto() && !evento(SDL_KEYDOWN, SDLK_RETURN, 0));
  guiafontes_abrir(GF_IDIOMA);
  assert(guiafontes_aberto() && guiafontes_passo() == GF_IDIOMA && guiafontes_zona() == 1 && guiafontes_foco() == 0);
  assert(evento(SDL_KEYUP, SDLK_RETURN, 0));             // the release of the key that opened it
  // Language: Right through the buttons reaches the list, OK chooses and comes back to "Next".
  tecla(SDLK_RIGHT); assert(guiafontes_zona() == 1 && guiafontes_foco() == 1);
  tecla(SDLK_RIGHT); assert(guiafontes_zona() == 0);
  antes = ajustes_guia_audio();
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  assert(guiafontes_zona() == 1 && guiafontes_foco() == 0 && ajustes_guia_audio() != antes);
  // Service: with no key the focus is on the list; under the last one come the buttons. Holding OK does nothing.
  evento(SDL_KEYDOWN, SDLK_RETURN, 1); assert(guiafontes_passo() == GF_IDIOMA);
  tecla(SDLK_RETURN); assert(guiafontes_passo() == GF_SERVICO && guiafontes_zona() == 0 && guiafontes_foco() == 0);
  assert(!guiafontes_tem_servico() && guiafontes_painel() == GF_QR);
  for (i = 0; i < 4; i++) tecla(SDLK_DOWN);
  assert(guiafontes_zona() == 1 && guiafontes_foco() == 0);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); assert(guiafontes_foco() == 1);
  // Add-on: without an account it says so, with one way on.
  tecla(SDLK_RETURN); assert(guiafontes_passo() == GF_ADDON && guiafontes_painel() == GF_SEM_CONTA);
  tecla(SDLK_RIGHT); assert(guiafontes_foco() == 0);
  // Test: nothing to ask, so the first button leads to the add-on step; Back goes one step at a time.
  tecla(SDLK_RETURN); assert(guiafontes_passo() == GF_TESTE);
  passar(1.5f);
  tecla(SDLK_RETURN); assert(guiafontes_passo() == GF_ADDON);
  tecla(SDLK_ESCAPE); assert(guiafontes_passo() == GF_SERVICO);
  tecla(SDLK_ESCAPE); assert(guiafontes_passo() == GF_IDIOMA);
  // Back on the first step closes; the rest of that key does not reach the screen underneath, the next one does.
  assert(evento(SDL_KEYDOWN, SDLK_ESCAPE, 0) && !guiafontes_aberto());
  assert(evento(SDL_KEYDOWN, SDLK_ESCAPE, 1) && evento(SDL_KEYUP, SDLK_ESCAPE, 0));
  assert(!evento(SDL_KEYDOWN, SDLK_ESCAPE, 0));
  // From a later step (the rows of the Settings entry).
  guiafontes_abrir(GF_ADDON); assert(guiafontes_passo() == GF_ADDON);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); assert(!guiafontes_aberto());
  passar(1.0f); assert(!guiafontes_visivel());
  puts("PASS: regras do guia das fontes");
}

static void quadro(float dt) {
  SDL_PumpEvents();
  txt_novo_quadro();
  tex_novo_quadro();
  tex_bombear(8);
  gfx_novo_quadro();
  guiafontes_atualizar(dt, SDL_GetTicks());
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, 1920, 1080);
  glClearColor(0.04f, 0.043f, 0.055f, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  guiafontes_desenhar(SDL_GetTicks());
  glFinish();
}

static void gravar(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  int y;
  assert(pix);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (y = 0; y < 1080; y++) {
    int x;
    unsigned char *d = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(d, pix + (1079 - y) * 1920 * 4, 1920 * 4);
    for (x = 0; x < 1920; x++) d[x * 4 + 3] = 255;
  }
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", nome);
}

int main(int argc, char **argv) {
  static const struct { const char *id; int passo, painel, erro, total, resp, ach, abr; const char *teclas; } Q[] = {
    { "1-lingua", GF_IDIOMA, GF_QR, 0, 0, 0, 0, 0, "" },
    { "1-lingua-lista", GF_IDIOMA, GF_QR, 0, 0, 0, 0, 0, "RRD" },
    { "2-servizio", GF_SERVICO, GF_QR, 0, 0, 0, 0, 0, "" },
    { "2-servizio-rifiutata", GF_SERVICO, GF_QR, 1, 0, 0, 0, 0, "" },
    { "2-servizio-controllo", GF_SERVICO, GF_CONFERE, 0, 0, 0, 0, 0, "" },
    { "2-servizio-ok", GF_SERVICO, GF_OK, 0, 0, 0, 0, 0, "" },
    { "2-servizio-avviso", GF_SERVICO, GF_AVISO, 0, 0, 0, 0, 0, "" },
    { "3-addon", GF_ADDON, GF_QR, 0, 0, 0, 0, 0, "" },
    { "3-addon-errore", GF_ADDON, GF_QR, 2, 0, 0, 0, 0, "" },
    { "3-addon-ok", GF_ADDON, GF_OK, 0, 0, 0, 0, 0, "" },
    { "3-addon-senza-fonti", GF_ADDON, GF_AVISO, 0, 0, 0, 0, 0, "" },
    { "3-addon-senza-account", GF_ADDON, GF_SEM_CONTA, 0, 0, 0, 0, 0, "" },
    { "4-prova-corre", GF_TESTE, GF_QR, 0, -1, 0, 0, 0, "" },
    { "4-prova-ok", GF_TESTE, GF_OK, 0, 1, 1, 48, 45, "" },
    { "4-prova-senza-addon", GF_TESTE, GF_QR, 0, 0, 0, 0, 0, "" },
    { "4-prova-muto", GF_TESTE, GF_QR, 0, 1, 0, 0, 0, "" },
    { "4-prova-vuoto", GF_TESTE, GF_QR, 0, 1, 1, 0, 0, "" },
    { "4-prova-senza-servizio", GF_TESTE, GF_QR, 0, 1, 1, 48, 0, "" },
    { "4-prova-chiuse", GF_TESTE, GF_OK, 0, 2, 2, 48, 0, "" },
  };
  const char *saida = argc > 1 ? argv[1] : nvt("/nuvio-guiafontes");
  const char *dir = getenv("NUVIO_DADOS"), *so = getenv("GF_SO"), *li = getenv("NUVIO_SHOT_IDIOMA"), *vi = getenv("NUVIO_SHOT_VIDRO");
  SDL_Window *w;
  SDL_GLContext gl;
  int i, k;
  if (!dir || !dir[0]) return 2;
  dados_iniciar(dir);
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  w = SDL_CreateWindow("guiafontes-shot", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  gl = SDL_GL_CreateContext(w);
  assert(gl);
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(160);
  gfx_tex_esquecer(0);
  gfx_icones_dir("deploy/app/art");
  ajustesDeTeste(li ? atoi(li) : IDIOMA_IT, vi ? atoi(vi) : 1);
  regras();
  for (i = 0; i < (int)(sizeof Q / sizeof *Q); i++) {
    char nome[800];
    const char *t;
    if (so && !strstr(Q[i].id, so)) continue;
    guiafontes_abrir(GF_IDIOMA);
    guiafontes_teste_por(Q[i].passo, Q[i].painel, Q[i].erro, Q[i].total, Q[i].resp, Q[i].ach, Q[i].abr);
    for (t = Q[i].teclas; *t; t++) tecla(*t == 'R' ? SDLK_RIGHT : SDLK_DOWN);
    for (k = 0; k < 90; k++) { quadro(1.0f / 30.0f); SDL_Delay(3); }
    snprintf(nome, sizeof nome, "%s-%s.png", saida, Q[i].id);
    gravar(nome);
    guiafontes_teste_por(GF_IDIOMA, GF_QR, 0, 0, 0, 0, 0);
    tecla(SDLK_ESCAPE);
    for (k = 0; k < 20; k++) quadro(1.0f / 30.0f);
  }
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(w);
  IMG_Quit();
  SDL_Quit();
  puts("PASS: capturas do guia das fontes gravadas.");
  return 0;
}
