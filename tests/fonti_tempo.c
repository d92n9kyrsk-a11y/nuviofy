// Casa (2026-12-28): WHAT ONE FRAME OF THE LIST OF SOURCES COSTS, the old sheet against the new page (a tester of 2.1.7
// saw it stutter on a TCL C8L). Only the public calls of streams.h, so the same file builds on the tree of 2.1.7.
//   CPU: the time of this thread for update + draw, with the GL draws skipped (here the GPU is a program, on the TV it is not).
//   Counts: lines of text drawn from scratch, pictures sent to the GPU, rectangles, screens of pixels. They do not depend on
//   the machine. "pixel ms" is the same frame really drawn by software: good only to compare the two pages with each other.
// What is behind the sheet is not here: 2.1.7 also draws the whole title page under it at every frame, the new one does not.
#include "streams.h"
#include "ajustes.h"
#include "badges.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "dados.h"
#include "linguas.h"
#include "catalogo.h"
#include "idioma.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { LW = 1920, LH = 1080, MAX = 600 };
static int salta = 1;
void __real_glDrawArrays(GLenum m, GLint a, GLsizei n);
void __wrap_glDrawArrays(GLenum m, GLint a, GLsizei n) { if (!salta) __real_glDrawArrays(m, a, n); }
void __real_glDrawElements(GLenum m, GLsizei n, GLenum t, const void *p);
void __wrap_glDrawElements(GLenum m, GLsizei n, GLenum t, const void *p) { if (!salta) __real_glDrawElements(m, n, t, p); }

// Where the time of a frame goes: the library that measures and draws the letters, and the fonts opened on the way.
static double agoraMs(clockid_t c) { struct timespec t; clock_gettime(c, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
enum { P_MISURA, P_LETTERE, P_FONT, P_FORMA, P_N };
static double pMs[P_N];
static int pN[P_N];
#define PASSA(tipo, dove, nome, par, arg) tipo __real_##nome par; tipo __wrap_##nome par { \
  const double a = agoraMs(CLOCK_THREAD_CPUTIME_ID); tipo r = __real_##nome arg; pMs[dove] += agoraMs(CLOCK_THREAD_CPUTIME_ID) - a; pN[dove]++; return r; }
PASSA(int, P_MISURA, TTF_SizeUTF8, (TTF_Font *f, const char *t, int *w, int *h), (f, t, w, h))
PASSA(SDL_Surface *, P_LETTERE, TTF_RenderUTF8_Blended, (TTF_Font *f, const char *t, SDL_Color c), (f, t, c))
PASSA(TTF_Font *, P_FONT, TTF_OpenFont, (const char *p, int n), (p, n))
PASSA(TTF_Font *, P_FONT, TTF_OpenFontRW, (SDL_RWops *w, int l, int n), (w, l, n))
void __real_glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum y, const void *p);
void __wrap_glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum y, const void *p) {
  const double a = agoraMs(CLOCK_THREAD_CPUTIME_ID); __real_glTexImage2D(t, l, i, w, h, b, f, y, p); pMs[P_FORMA] += agoraMs(CLOCK_THREAD_CPUTIME_ID) - a; pN[P_FORMA]++; }

static GLuint fbo;
static Uint32 relogio = 100000;
static double cpu[MAX], tela[MAX];
static int testo[MAX], arte[MAX], desenhos[MAX], nq;
static void quadro(void) {
  relogio += 16;
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
  gfx_novo_quadro();
  txt_rasterizadas = 0; tex_upl_n = 0;
  const double a = agoraMs(salta ? CLOCK_THREAD_CPUTIME_ID : CLOCK_MONOTONIC);
  stream_folha_atualizar(1.f / 60, relogio);
  stream_folha_desenhar(relogio);
  if (!salta) glFinish();
  if (nq < MAX) {
    cpu[nq] = agoraMs(salta ? CLOCK_THREAD_CPUTIME_ID : CLOCK_MONOTONIC) - a;
    tela[nq] = gfx_fill_gpu; testo[nq] = txt_rasterizadas; arte[nq] = tex_upl_n; desenhos[nq++] = gfx_n_rect + gfx_n_outros;
  }
}
static int cmp(const void *a, const void *b) { const double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static void conta(const char *nome, int fonti) {
  double s = 0, f = 0, fm = 0; long t = 0, u = 0, d = 0; int tm = 0;
  for (int i = 0; i < nq; i++) { s += cpu[i]; f += tela[i]; if (tela[i] > fm) fm = tela[i]; t += testo[i]; u += arte[i]; d += desenhos[i]; if (testo[i] > tm) tm = testo[i]; }
  qsort(cpu, (size_t)nq, sizeof *cpu, cmp);
  if (nq) printf("%-10s %4d sources %-8s %3d frames  ms mean %6.2f p95 %6.2f max %6.2f  text %4ld (max %2d)  uploads %3ld  draws %5.1f  screens %5.2f (max %5.2f)\n",
                 salta ? "cpu" : "pixel", fonti, nome, nq, s / nq, cpu[(nq * 95) / 100 < nq ? (nq * 95) / 100 : nq - 1], cpu[nq - 1], t, tm, u, (double)d / nq, f / nq, fm);
  printf("%-10s      of which: measures %d (%.1f ms), letters %d (%.1f ms), fonts opened %d (%.1f ms), textures %d (%.1f ms)\n", salta ? "cpu" : "pixel",
         pN[P_MISURA], pMs[P_MISURA], pN[P_LETTERE], pMs[P_LETTERE], pN[P_FONT], pMs[P_FONT], pN[P_FORMA], pMs[P_FORMA]);
  memset(pMs, 0, sizeof pMs); memset(pN, 0, sizeof pN);
  nq = 0;
}
static void tasto(Uint32 tipo, SDL_Keycode k, int rep) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k; e.key.repeat = (Uint8)rep;
  stream_folha_evento(&e);
}
static void giri(int q) { while (q-- > 0) quadro(); }
static void scorri(SDL_Keycode k, int passi, int ogni) { for (int i = 0; i < passi; i++) { tasto(SDL_KEYDOWN, k, i > 0); giri(ogni); } tasto(SDL_KEYUP, k, 0); }

int main(int argc, char **argv) {
  char p[700], *b = calloc(1, 1 << 20);
  Stream *veri = NULL, *l;
  CatItem c;
  FILE *f;
  int q;
  (void)argc;
  setvbuf(stdout, NULL, _IOLBF, 0);
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)) return 2;
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *w = SDL_CreateWindow("tempo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  if (!w || !SDL_GL_CreateContext(w)) return 2;
  GLuint tex;
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  tex_iniciar(64); gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art"); dados_iniciar("deploy/app/art");
  snprintf(p, sizeof p, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  f = fopen(p, "w"); if (!f) return 2;
  fprintf(f, "idioma %d\n%s", IDIOMA_IT, getenv("AJUSTES") ? getenv("AJUSTES") : ""); fclose(f);   // the rest as a new install has it
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  ling_local_audio("it"); stream_definir_tela(1, 0);
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Un titolo di prova"); snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg");
  cat_definir(&c, 1);
#ifdef NUOVA
  stream_folha_nova(1);
#endif
  stream_fit_duracao("tt0816692", 10140, SF_DUR_METADATA);
  f = fopen(argv[1], "rb"); if (!f || !fread(b, 1, (1 << 20) - 1, f)) return 2;
  fclose(f);
  q = stream_extrair(b, "Fonte", &veri); if (q < 30) return 2;
  l = calloc(400, sizeof *l);
  for (salta = 1; salta >= (getenv("SOLO_CPU") ? 1 : 0); salta--)
    for (int giro = 0; giro < 2; giro++) {
      const int n = giro ? 300 : q;
      for (int i = 0; i < n; i++) {
        l[i] = veri[i % q];
        if (!l[i].url[0]) snprintf(l[i].url, sizeof l[i].url, "https://exemplo.invalido/%d.mkv", i);
        if (i >= q) {                                   // other files, not copies of the first ones
          snprintf(l[i].arquivo, sizeof l[i].arquivo, "Un.Titolo.%d.1080p.WEB.DL.x265-G%d.mkv", i, i);
          l[i].tamanhoMB += i * 37; l[i].tamanhoBytes = (uint64_t)l[i].tamanhoMB << 20;
          if (l[i].infoHash[0]) snprintf(l[i].infoHash, sizeof l[i].infoHash, "%040d", i);
        }
      }
      stream_definir_alvo("tt0816692"); stream_definir_lista(l, n);
      stream_folha_nome("Un titolo di prova"); stream_folha_item(0);
      nq = 0;
      stream_folha_abrir(); giri(salta ? 40 : 6); conta("open", n);
      if (salta) { giri(60); nq = 0; giri(60); conta("still", n); }
      scorri(SDLK_DOWN, salta ? 60 : 4, salta ? 6 : 3); conta("scroll", n);
      if (salta) { scorri(SDLK_UP, 90, 5); conta("back up", n); }
      { int e = -1;                                     // OK on a row: until the page is gone
        scorri(SDLK_DOWN, 3, 2); giri(20); nq = 0;
        tasto(SDL_KEYDOWN, SDLK_RETURN, 0); giri(2); tasto(SDL_KEYUP, SDLK_RETURN, 0); giri(salta ? 30 : 2);
        printf("  chosen: %d, open: %d\n", stream_folha_escolheu(&e) ? e : -1, stream_folha_aberta()); conta("OK", n); }
      for (int k = 0; k < 4 && stream_folha_aberta(); k++) { tasto(SDL_KEYDOWN, SDLK_ESCAPE, 0); tasto(SDL_KEYUP, SDLK_ESCAPE, 0); giri(salta ? 30 : 2); }
      nq = 0;
    }
  return 0;
}
