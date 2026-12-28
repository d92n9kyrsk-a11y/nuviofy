// THE PREVIEW OF EVERY SETTING, ONE PICTURE PER VALUE (Casa, 2026-12-26).
// A preview is only useful when it looks different for each value: this draws the scene of every row with every value
// (up to 6), at the same instants, and measures how much of the picture changes. Rows that score 0 explain nothing.
//   ajustes_cenas <folder>            one PNG strip per row (values side by side) + indice.tsv
//   SO=K1,K2 ajustes_cenas <folder> filme   the details panel over time: filme.mp4, 640 x 930, 30 fps, straight into ffmpeg
//   ajustes_cenas <folder> misura   every text of the screen against its room, in all the languages: misura.tsv
//   PAGINAS=K1,K2 LINGUAS=it,de ajustes_cenas <folder> telas   the whole screen at every text size
//   ajustes_cenas <folder> stati    the rows while they are being changed: no red, nothing that moves (tests/ajustes_stati.sh)
// Built by tests/ajustes_cenas.sh, with the Android branches on (see ajustes_elenco.c).
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <assert.h>
#include <sys/stat.h>
#define NV_ANDROID 1
#define __ANDROID__ 1
#include "../src/ajustes.c"
#include "badges.h"

enum { CW = 640, CH = 360, MAXV = 6, NT = 3 };
static SDL_Window *janela;
static const char *const NOMES[] = {
#include "ajustes_elenco_nomes.h"
};

static void quadro(void) {
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
  glClearColor(0.03f, 0.03f, 0.035f, 1); glClear(GL_COLOR_BUFFER_BIT);
}
static void lerDe(unsigned char *pix, int x0, int y0, int w, int h) {
  int y; unsigned char *b = malloc((size_t)w * h * 4);
  glReadPixels(x0, 1080 - y0 - h, w, h, GL_RGBA, GL_UNSIGNED_BYTE, b);
  for (y = 0; y < h; y++) memcpy(pix + (size_t)y * w * 4, b + (size_t)(h - 1 - y) * w * 4, (size_t)w * 4);
  free(b);
}
static void ler(unsigned char *pix, int w, int h) { lerDe(pix, 0, 0, w, h); }
// SO=NAME,NAME in the environment: only those rows (without AJ_).
static int quero(int op) {
  const char *s = getenv("SO"), *n = NOMES[op] + 3; size_t l = strlen(n);
  if (!s || !s[0]) return 1;
  for (; s; s = strchr(s, ',') ? strchr(s, ',') + 1 : NULL) if (!strncmp(s, n, l) && (s[l] == ',' || !s[l])) return 1;
  return 0;
}
// Share of pixels whose luma moved by more than 8 of 255.
static float muda(const unsigned char *a, const unsigned char *b) {
  int i, n = 0;
  for (i = 0; i < CW * CH; i++) {
    int d = abs(a[i*4] - b[i*4]) + abs(a[i*4+1] - b[i*4+1]) + abs(a[i*4+2] - b[i*4+2]);
    if (d > 24) n++;
  }
  return 100.0f * (float)n / (CW * CH);
}
static int valoresDe(int op, int *v) {
  const Opcao *o = &OPCOES[op];
  int i, n = ajDemoValores(op, uxValorAtual(op), v);   // the values the panel really shows, the saved one first
  if (n > 1) return n;
  n = 0;
  if (o->tipo == OP_ESCOLHA) for (i = 0; i < nValores(op) && n < MAXV; i++) v[n++] = ajOrdemValor(op, i);
  else if (o->tipo == OP_NUMERO) { v[n++] = o->min; if (valorPadrao[op] != o->min && valorPadrao[op] != o->max) v[n++] = valorPadrao[op]; v[n++] = o->max; }
  else v[n++] = 0;
  return n;
}
static void grade(const char *dir) {
  static unsigned char pix[MAXV][NT][CW * CH * 4];
  float T[NT] = { 1.3f, 2.9f, 4.6f };
  char nome[600]; FILE *ix; int i, k = 0;
  if (getenv("TEMPO")) T[1] = (float)atof(getenv("TEMPO"));   // the moment of the saved still: 0.3 is the scene before it moves
  snprintf(nome, sizeof nome, "%s/indice.tsv", dir); ix = fopen(nome, "w"); assert(ix);
  for (i = 0; i < AJ_N_TELA; i++) {
    int op = TELA[i].op, v[MAXV], n, a, b, t, q, salvo; float menor = 100, anda = 0;
    if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(op) || !quero(op)) continue;
    n = valoresDe(op, v); salvo = valor[op];
    for (a = 0; a < n; a++) for (t = 0; t < NT; t++) {
      ajMovReiniciar();
      for (q = 0; q < 120; q++) {   // until every picture is there: a still taken while one loads shows a grey card
        int antes = ajCenaFaltas; quadro(); ajcTesteT = T[t]; ajDemoCena(op, (float)v[a], T[t], 0, 0, CW); SDL_GL_SwapWindow(janela);
        if (ajCenaFaltas == antes && q > 1) break;
        SDL_Delay(5);
      }
      for (q = 0; q < 4; q++) { quadro(); ajcTesteT = T[t]; ajDemoCena(op, (float)v[a], T[t], 0, 0, CW); if (q == 3) ler(pix[a][t], CW, CH); SDL_GL_SwapWindow(janela); }
    }
    ajcTesteT = -1; valor[op] = salvo;
    for (a = 0; a < n; a++) {
      for (b = a + 1; b < n; b++) { float d = 0; for (t = 0; t < NT; t++) d = fmaxf(d, muda(pix[a][t], pix[b][t])); if (d < menor) menor = d; }
      for (t = 1; t < NT; t++) anda = fmaxf(anda, muda(pix[a][0], pix[a][t]));
    }
    { SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, CW * n, CH, 32, SDL_PIXELFORMAT_RGBA32); int y;
      for (a = 0; a < n; a++) for (y = 0; y < CH; y++) memcpy((char *)s->pixels + y * s->pitch + a * CW * 4, pix[a][1] + y * CW * 4, CW * 4);
      snprintf(nome, sizeof nome, "%s/%03d-%s.png", dir, k, NOMES[op] + 3); IMG_SavePNG(s, nome); SDL_FreeSurface(s); }
    fprintf(ix, "%d\t%s\t%d\t%.2f\t%.2f\t%s\n", k++, NOMES[op] + 3, n, n > 1 ? menor : -1.0f, anda, i18n(rotuloOpcao(op)));
    fflush(ix);
  }
  fclose(ix);
}

// The details panel as on the TV: label, scene, name and help, 30 frames a second, all the values of each setting.
static void filme(const char *dir) {
  enum { FW = 640, FH = 930 };
  static unsigned char pix[FW * FH * 4];
  int i, f; char nome[600]; FILE *fp; const char *s = getenv("SO");
  // A pipe, not a file of 7 GB: written to disk, runs of it came back as zeros (black bands in the video).
  snprintf(nome, sizeof nome, "ffmpeg -v error -y -f rawvideo -pix_fmt rgba -s 640x930 -r 30 -i - -c:v libx264 -crf 20 -pix_fmt yuv420p -movflags +faststart '%s/filme.mp4'", dir);
  fp = popen(nome, "w"); assert(fp);
  focoIndice = 0; nuvRepor = 0; nuvGuia = 0; nuvTema = 0;
  for (; s; s = strchr(s, ',') ? strchr(s, ',') + 1 : NULL) {   // in the order asked for
    int op = -1, v[DM_MAX], n, dur;
    for (i = 0; i < AJ_N; i++) { size_t l = strlen(NOMES[i] + 3); if (!strncmp(s, NOMES[i] + 3, l) && (s[l] == ',' || !s[l])) op = i; }
    if (op < 0) { printf("[filme] unknown: %s\n", s); continue; }
    focoOp = op; n = ajDemoValores(op, uxValorAtual(op), v); dur = (int)((n > 1 ? n + !ehInterruptor(op) : 1) * DM_PASSO * 30) + 6;
    for (f = -40; f < dur; f++) {   // the first ones only load the pictures
      quadro(); ajCenaTrocaAtualizar(f < 0 ? 0.0f : 1.0f / 30);
      gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.055f, 0.058f, 0.068f, 1);
      nuvDesenharPrevia(uxSecaoDe(op));
      if (f >= 0) { lerDe(pix, (int)(NUV_PRV_X + NUV_PRV_W * 0.5f) - FW / 2, (int)NUV_PAN_Y, FW, FH); fwrite(pix, 1, sizeof pix, fp); }
      SDL_GL_SwapWindow(janela);
    }
    printf("[filme] %s: %d values, %d frames\n", NOMES[op], n, dur);
  }
  assert(pclose(fp) == 0);
}

#include "ajustes_misura.inc"
#include "ajustes_stati.inc"

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : ".";
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, getenv("GL3") ? 3 : 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  janela = SDL_CreateWindow("cenas", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela && SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art"); badges_carregar("deploy/app/art");
  ajustes_iniciar();
  valor[AJ_IDIOMA] = IDIOMA_IT + 1; valor[AJ_ANIM] = 0;
  if (getenv("LAYOUT")) valor[AJ_HOME_LAYOUT] = atoi(getenv("LAYOUT"));
  // Casa (2026-12-27): the rows that exist only while a style is in use (ajPalcoEmUso, ajMuralEmUso) are part of the tour.
  fil_registrar("org.test_movie_palco", "Row", "Test", "movie", 10); assert(fil_definir_tipo("org.test_movie_palco", FIL_TIPO_PALCO));
  valor[AJ_COLECAO_EXIBICAO] = VT_LAY_MURAL;
  assert(ajOpcaoDisponivel(AJ_PALCO_FUNDO) && ajOpcaoDisponivel(AJ_MURAL_TITULOS));
  montarTela();
  if (argc > 2 && !strcmp(argv[2], "filme")) { filme(dir); return 0; }
  if (argc > 2 && !strcmp(argv[2], "misura")) { misuraJanela(dir); misura(dir); return 0; }
  if (argc > 2 && !strcmp(argv[2], "stati")) return statiRighe(dir);
  if (argc > 2 && !strcmp(argv[2], "telas")) { misuraTelas(dir); return 0; }
  grade(dir);
  return 0;
}
