// Casa (2026-12-29): the hour of the player, smaller and fainter (Settings, Player controls: relogioTamLocal, relogioOpacLocal;
// src/plrilha.c). The real player with a still picture for the film. It checks that the small pill hangs from the same corner
// at 0.7, that it does not change size when the controls come, and that a panel born from it opens whole.
//   bash tests/relogio_tamanho.sh [folder]   (NUVIO_SHOT_ARTE = the picture, NUVIO_SHOT_IDIOMA = the language)
#include "catalogo.h"
#include "player.h"
#include "ajustes.h"
#include "faixas.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "episodios.h"
#include "streams.h"
#include "plrilha.h"
#include "central.h"
#include "video.h"
#include "badges.h"
#include "idioma.h"
#include "nvtmp.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GLuint fbo, fboTex;
enum { LW = 1920, LH = 1080 };
static const char *saida;
static unsigned char quadro[LW * LH * 4];
static Uint32 relogio = 100000;

static void salvar(const char *id) {
  if (!saida) return;
  SDL_Surface *s = SDL_CreateRGBSurface(0, LW, LH, 32, 0xff, 0xff00, 0xff0000, 0);
  char nome[700];
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, quadro);
  for (int y = 0; y < LH; y++)
    memcpy((unsigned char *)s->pixels + y * s->pitch, quadro + (size_t)(LH - 1 - y) * LW * 4, (size_t)LW * 4);
  snprintf(nome, sizeof nome, "%s/%s.png", saida, id);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
  printf("captura: %s\n", nome);
}

static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    player_atualizar(1.f / 60, relogio);
    central_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0.025f, 0.025f, 0.03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    player_desenhar(relogio);
    central_desenhar(relogio);
    plrilha_desenhar(relogio);
  }
}
int main(int argc, char **argv) {
  const char *li = getenv("NUVIO_SHOT_IDIOMA");
  saida = argc > 1 ? argv[1] : NULL;
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *w = SDL_CreateWindow("relogio", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  SDL_GLContext gl = SDL_GL_CreateContext(w); assert(gl); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(caminho, "w"); assert(f);
    // Montserrat: the owner's TV font (Inter is only the Mac default).
    fprintf(f, "idioma %d\n", li && *li ? atoi(li) : 8);
    fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();


  {
    struct tm lt; time_t t = time(NULL);
    VideoSimulacao vs;
    CatItem c;
    localtime_r(&t, &lt); lt.tm_hour = 20; lt.tm_min = 19; lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt));
    memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "series");
    snprintf(c.titulo, sizeof c.titulo, "Silo");
    snprintf(c.backdrop, sizeof c.backdrop, getenv("NUVIO_SHOT_ARTE") ? getenv("NUVIO_SHOT_ARTE") : "deploy/app/art/19.jpg");
    cat_definir(&c, 1);
    player_abrir(0, NULL);
    player_shot_video(1);
    memset(&vs, 0, sizeof vs);
    vs.largura = 3840; vs.altura = 2160; vs.pronto = 1; vs.pos = 12.0; vs.duracao = 3360.0;
    video_simular(&vs);
    player_shot_estado(relogio, 12.0f, 3360.0f, 1, 0, 0, 0);
    player_shot_esconder();
    quadros(10);
  }

  { GfxRect r0, r1, r2, r;
    #define V(k, v) ajustes_shot_valor(k, v)
    #define ESC_() do { player_shot_esconder(); quadros(40); SDL_Delay(400); quadros(10); SDL_Delay(400); quadros(10); } while (0)
    V("relogioPlayerLocal", 0);
    ESC_(); plrilha_rect(&r0); salvar("1-normale");
    V("relogioTamLocal", 1); ESC_(); plrilha_rect(&r1); salvar("2-piccolo");
    V("relogioOpacLocal", 1); ESC_(); plrilha_rect(&r2); salvar("3-piccolo-75");
    V("relogioOpacLocal", 2); ESC_(); salvar("4-piccolo-50");
    V("relogioTamLocal", 0); V("relogioOpacLocal", 1); ESC_(); salvar("5-normale-75");
    V("relogioTamLocal", 1);
    player_shot_estado(relogio, 1200.0f, 3360.0f, 1, 0, 0, 0); quadros(12); plrilha_rect(&r); salvar("6-comandi");
    printf("normal %.1f %.1f %.1f %.1f | small %.1f %.1f %.1f %.1f | with controls %.1f %.1f %.1f %.1f\n", r0.x, r0.y, r0.w, r0.h, r1.x, r1.y, r1.w, r1.h, r.x, r.y, r.w, r.h);
    assert(fabsf(r1.w - 0.7f * r0.w) < 0.6f && fabsf(r1.h - 0.7f * r0.h) < 0.6f && fabsf(r1.x + r1.w - r0.x - r0.w) < 0.6f && fabsf(r1.y - r0.y) < 0.1f);
    assert(fabsf(r.w - r1.w) < 0.6f && fabsf(r.x - r1.x) < 0.6f);
    central_abrir(); quadros(60); SDL_Delay(500); quadros(60); SDL_Delay(500); quadros(30); plrilha_rect(&r); salvar("7-pannello");
    printf("panel %.1f %.1f %.1f %.1f\n", r.x, r.y, r.w, r.h); assert(fabsf(r.x + r.w - r0.x - r0.w) < 0.6f && r.w > 400.0f); }
  puts("relogio_tam: ok");
  return 0;
}
