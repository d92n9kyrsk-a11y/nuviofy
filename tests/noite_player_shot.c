// Casa (2026-12-27): G665, the night mode row in the player's Audio sheet. Keys, the shared setting, the cases where it
// cannot work and, in the 31 languages, that no text is cut. Derived from tests/cacheboost_shot.c.
//   bash tests/noite_player_shot.sh <dir>
#include "catalogo.h"
#include "nvtmp.h"
#include "player.h"
#include "ajustes.h"
#include "faixas.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "episodios.h"
#include "streams.h"
#include "plrilha.h"
#include "video.h"
#include "addons.h"
#include "legenda.h"
#include "legenda2.h"
#include "legendasui.h"
#include "linguas.h"
#include "cacheboost.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static GLuint fbo, fboTex;
static int LW = 1920, LH = 1080;
static const char *saida;
static unsigned char quadro[1920 * 1080 * 4];   // RGBA: the only format OpenGL ES always reads

static void ler(void) {
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, quadro);
}
static void salvar(const char *id) {
  SDL_Surface *s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  char nome[700];
  int x, y;
  ler();
  for (y = 0; y < LH; y++)
    for (x = 0; x < LW; x++)
      memcpy((unsigned char *)s->pixels + y * s->pitch + x * 3, quadro + ((size_t)(LH - 1 - y) * LW + x) * 4, 3);
  snprintf(nome, sizeof nome, "%s/%s.bmp", saida, id);
  assert(SDL_SaveBMP(s, nome) == 0);
  SDL_FreeSurface(s);
  fprintf(stderr, "captura: %s\n", nome);
}
static Uint32 relogio = 100000;
static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    player_atualizar(1.f / 60, relogio);
    episodios_atualizar(1.f / 60);
    stream_folha_atualizar(1.f / 60, relogio); faixas_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
    episodios_desenhar();
    stream_folha_desenhar(relogio);
    faixas_desenhar(relogio);
    plrilha_desenhar(relogio);
    SDL_Delay(1);
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k; faixas_evento(&ev);
  quadros(3);
}


static void faixa(VideoFaixa *f, int numero, const char *rot, const char *idioma) {
  memset(f, 0, sizeof *f);
  f->numero = numero; f->ordinalMkv = -1;
  snprintf(f->rotulo, sizeof f->rotulo, "%s", rot);
  snprintf(f->idioma, sizeof f->idioma, "%s", idioma);
}
static void estado(void) {
  VideoSimulacao v;
  memset(&v, 0, sizeof v);
  v.largura = 3840; v.altura = 2160; v.pronto = 1; v.pos = 12.0; v.duracao = 3360.0;
  v.nAudio = 3;
  faixa(&v.audio[0], 1, "Ingl\xc3\xaas  \xc2\xb7  E-AC3 \xc2\xb7 5.1", "en");
  faixa(&v.audio[1], 2, "Portugu\xc3\xaas  \xc2\xb7  AAC \xc2\xb7 2.0", "pt");
  faixa(&v.audio[2], 3, "Espa\xc3\xb1ol  \xc2\xb7  AC3 \xc2\xb7 5.1", "es");
  v.nLeg = 0; v.legAtual = -1;
  video_simular(&v);
  player_shot_estado(relogio, 12.0f, 3360.0f, 1, 0, 0, 0);
  player_shot_esconder();
}
extern int nv_teste_noite_estado, nv_teste_noite_cortes;
static int lingua = 8;   // Italian
int __wrap_ajustes_idioma(void) { return lingua; }

int main(int argc, char **argv) {
  int l, c;
  saida = argc > 1 ? argv[1] : nvt("/nv-noite-player-shot");
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else   // like the TV: the shaders are written for OpenGL ES
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *w = SDL_CreateWindow("Nuvio: night mode", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  SDL_GLContext gl = SDL_GL_CreateContext(w); assert(gl); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(caminho, "w"); assert(f);
    fprintf(f, "idioma 0\nselected_theme 2\nfonteInterface 3\n");   // Montserrat: the owner's TV
    fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();
  if (getenv("NUVIO_SHOT_VIDRO")) ajustes_definir_vidro(1);
  { struct tm lt; time_t t = time(NULL);
    localtime_r(&t, &lt); lt.tm_hour = 20; lt.tm_min = 19; lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt)); }
  { CatItem c; memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "movie");
    snprintf(c.titulo, sizeof c.titulo, "A Noite dos Espelhos");
    snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg");
    cat_definir(&c, 1); }
  cacheboost_simular_suporte(1);
  player_abrir(0, NULL);
  player_erro_fonte(); player_limpar_erro_fonte();
  player_shot_video(1);
  estado(); quadros(20);


  // 1. Up from the track: speed, night mode, volume. Off by default.
  faixas_abrir_em(0); estado(); quadros(40);
  assert(ajustes_audio_noite() == 0);
  tecla(SDLK_UP); tecla(SDLK_UP);
  estado(); quadros(20); salvar("notte-spenta");
  // 2. Left at the bottom stays off, right goes up one level at a time and stops at the last. It is the Settings value.
  tecla(SDLK_LEFT); assert(ajustes_audio_noite() == 0);
  tecla(SDLK_RIGHT); assert(ajustes_audio_noite() == 1);
  tecla(SDLK_RIGHT); assert(ajustes_audio_noite() == 2);
  estado(); quadros(20); salvar("notte-media");
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); assert(ajustes_audio_noite() == 3);
  { char p[700], b[64]; FILE *f; int achou = 0;
    snprintf(p, sizeof p, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(p, "r"); assert(f);
    while (fgets(b, sizeof b, f)) if (strstr(b, "oite") && strstr(b, " 3")) achou = 1;
    fclose(f); assert(achou); }
  // 3. Volume above, speed below: the arrows of the other rows still work.
  tecla(SDLK_UP); tecla(SDLK_RIGHT); assert(cacheboost_volume() == 110);
  tecla(SDLK_LEFT); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
  assert(video_velocidade_atual() == 125);
  tecla(SDLK_LEFT); tecla(SDLK_UP);
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); assert(ajustes_audio_noite() == 0);
  // 4. Dolby or DTS going to the receiver: said before, and after turning it on.
  cacheboost_ganho_relato(CB_GANHO_PASSTHROUGH);
  estado(); quadros(20); salvar("notte-dolby-prima");
  tecla(SDLK_RIGHT); cacheboost_ganho_relato(CB_GANHO_PCM);
  estado(); quadros(20); salvar("notte-dolby-dopo");
  // 5. It cannot work: dimmed, the keys do not land there, the setting does not change.
  nv_teste_noite_estado = 2;
  tecla(SDLK_RIGHT); assert(ajustes_audio_noite() == 1);
  tecla(SDLK_RIGHT); assert(ajustes_audio_noite() == 1);
  estado(); quadros(20); salvar("notte-mpv");
  nv_teste_noite_estado = 0;
  // 6. Interface at 150%: the four rows and one track stay inside the screen (looked at in the picture).
  ajustes_definir_audio_noite(2);
  faixas_abrir_em(0); tecla(SDLK_UP); tecla(SDLK_UP);
  gfx_escala_ui_definir(1.5f);
  estado(); quadros(40); salvar("notte-150");
  gfx_escala_ui_definir(1.0f);
  // 7. Every language, every line under the name: nothing cut.
  for (l = 0; l < 31; l++) for (c = 0; c < 5; c++) {
    int antes = nv_teste_noite_cortes;
    lingua = l; nv_teste_noite_estado = c > 2 ? c - 2 : 0;
    ajustes_definir_audio_noite(0);
    cacheboost_ganho_relato(c == 1 ? CB_GANHO_PASSTHROUGH : CB_GANHO_PCM);
    if (c == 2) {
      cacheboost_ganho_relato(CB_GANHO_PASSTHROUGH);
      faixas_abrir_em(0); tecla(SDLK_UP); tecla(SDLK_RIGHT);
      assert(ajustes_audio_noite() == 1);
    }
    quadros(1);
    if (nv_teste_noite_cortes > antes) fprintf(stderr, "  language %d case %d\n", l, c);
  }
  fprintf(stderr, "cuts: %d\n", nv_teste_noite_cortes);
  assert(!nv_teste_noite_cortes);
  puts("noite_player_shot: ok");
  return 0;
}
