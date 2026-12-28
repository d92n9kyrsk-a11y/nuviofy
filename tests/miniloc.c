// Casa (2026-12-27): rules of the thumbnails made by the TV: only plain SDR files up to 1080p, only while scrubbing,
// one request at a time with the current point first, and the file is left alone after three failures.
#include "../src/miniloc.h"
#include <SDL.h>
#undef glTexImage2D      // counted by gl_compat.h; here the real names are the fakes below
#undef glTexSubImage2D
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char *url = "https://exemplo/filme.mkv", *hdr = "none";
static int larg = 1920, alt = 1080, dv, pronto = 1, limitada;
static unsigned bufferando;
static double dur = 3600.0;
const char *video_url_atual(void) { return url; }
const char *video_cabecalhos(void) { return ""; }
const char *video_hdr(void) { return hdr; }
int video_largura(void) { return larg; }
int video_altura(void) { return alt; }
int video_dv_ativo(void) { return dv; }
int video_ativo(void) { return 1; }
int video_pronto(void) { return pronto; }
double video_duracao(void) { return dur; }
unsigned video_bufferando_ms(void) { return bufferando; }
int xtream_url_limitada(const char *u) { (void)u; return limitada; }

static int texVivas; static GLuint texProx = 1;
static void genT(GLsizei n, GLuint *t) { (void)n; *t = texProx++; texVivas++; }
static void delT(GLsizei n, const GLuint *t) { (void)n; (void)t; texVivas--; }
void glGenTextures(GLsizei n, GLuint *t) { genT(n, t); }
void glDeleteTextures(GLsizei n, const GLuint *t) { delT(n, t); }
void glBindTexture(GLenum a, GLuint b) { (void)a; (void)b; }
void glPixelStorei(GLenum a, GLint b) { (void)a; (void)b; }
void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint d, GLenum e, GLenum f, const void *p) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; assert(w == 320 && h == 180 && p);
}
int perftv_enabled, perftv_uploads;
void gfx_tex_esquecer(GLuint t) { (void)t; }

static int nPed, ger, balde, paradas, fechadas, ponteOk = 1; static long long pos;
int miniloc_ponte_pedir(const char *u, const char *c, int g, int b, long long p) {
  assert(!strcmp(u, url)); (void)c; nPed++; ger = g; balde = b; pos = p; return ponteOk;
}
void miniloc_ponte_parar(int fechar) { if (fechar) fechadas++; else paradas++; }

static unsigned char px[320 * 180 * 2];
static GLuint t[3]; static double cue[3];
static int q(double p, int pedir, int n) { assert(miniloc_serve()); return miniloc_quadros(p, dur, pedir, n, t, cue); }

int main(void) {
  int i, n0;
  // Files that must never be touched.
  assert(!miniloc_arquivo("https://x/a.m3u8") && !miniloc_arquivo("http://127.0.0.1:1/s") && !miniloc_arquivo("file:///a") && !miniloc_arquivo(NULL));
  assert(miniloc_serve());
  larg = 3840; alt = 2160; assert(!miniloc_serve()); larg = 1920; alt = 1080;
  hdr = "HDR10"; assert(!miniloc_serve()); hdr = "none";
  dv = 1; assert(!miniloc_serve()); dv = 0;
  larg = 0; assert(!miniloc_serve()); larg = 1920;
  limitada = 1; assert(!miniloc_serve()); limitada = 0;
  pronto = 0; assert(!miniloc_serve()); pronto = 1;
  dur = 30; assert(!miniloc_serve()); dur = 3600;
  // Nothing is asked for without a scrub, nor while the film fills its buffer.
  assert(!q(605, 0, 3) && nPed == 0 && cue[0] == 590 && cue[1] == 600 && cue[2] == 610);
  bufferando = 10; q(605, 1, 3); assert(nPed == 0); bufferando = 0;
  // The current point first, one at a time; the neighbours only once the cursor rests.
  q(605, 1, 3); assert(nPed == 1 && balde == 60 && pos == 605000);
  q(605, 1, 3); assert(nPed == 1);
  miniloc_pronto(ger, 60, 0, px);
  assert(q(605, 1, 3) && t[1] && !t[0] && !t[2] && !miniloc_quadro_velho() && nPed == 1);
  SDL_Delay(320);
  q(605, 1, 3); assert(nPed == 2 && balde == 61); miniloc_pronto(ger, 61, 0, px);
  q(605, 1, 3); assert(nPed == 3 && balde == 59 && t[2]); miniloc_pronto(ger, 59, 0, px);
  q(605, 1, 3); assert(nPed == 3 && t[0] && t[1] && t[2]);
  // Far away: the last picture stays, marked as old, until the right one arrives.
  assert(q(1805, 1, 1) && miniloc_quadro_velho() && cue[0] == 1800 && nPed == 4);
  // End of the scrub: the answer is "cancelled", which is no failure and can be asked for again.
  miniloc_ocioso(); assert(paradas == 1);
  miniloc_pronto(ger, 180, 2, NULL);
  q(1805, 0, 1); assert(nPed == 4); q(1805, 1, 1); assert(nPed == 5 && balde == 180);
  // A point without a picture is not asked for twice.
  miniloc_pronto(ger, 180, 1, NULL); q(1805, 1, 1); q(1805, 1, 1); assert(nPed == 5 && miniloc_serve());
  // Edges of the film.
  q(3, 1, 3); assert(cue[0] < 0 && cue[1] == 0 && cue[2] == 10 && balde == 0); miniloc_pronto(ger, 0, 0, px);
  q(3600, 1, 3); assert(cue[1] == 3590 && cue[2] < 0 && pos == 3595000); miniloc_pronto(ger, 359, 0, px);
  // Many points: the textures stay under the ceiling.
  for (i = 0; i < 200; i++) { q(i * 10 + 5, 1, 1); if (balde == i) miniloc_pronto(ger, i, 0, px); q(i * 10 + 5, 1, 1); assert(t[0]); }
  assert(texVivas <= 48);
  // Another file: nothing stays, and the late answer of the old one is thrown away.
  q(3005, 1, 1); { int g = ger, b = balde; url = "https://exemplo/outro.mkv";
    assert(!q(3005, 0, 1) && t[0] == 0); n0 = nPed; miniloc_pronto(g, b, 0, px); assert(!q(3005, 0, 1)); }
  q(3005, 1, 1); assert(nPed == n0 + 1);
  // Three failures in a row, or a file the decoder refuses: the bar goes back to the time alone.
  miniloc_pronto(ger, 300, 1, NULL); q(105, 1, 1); miniloc_pronto(ger, 10, 1, NULL); q(205, 1, 1); assert(miniloc_serve());
  miniloc_pronto(ger, 20, 1, NULL); assert(!miniloc_serve());
  url = "https://exemplo/tres.mkv"; q(5, 1, 1); miniloc_pronto(ger, 0, 3, NULL); assert(!miniloc_serve());
  url = "https://exemplo/quatro.mkv"; ponteOk = 0; q(5, 1, 1); assert(!miniloc_serve()); ponteOk = 1;
  // Closing gives everything back; a request still running cannot come back to life.
  url = "https://exemplo/cinco.mkv"; q(5, 1, 1); i = ger; miniloc_fechar(); assert(texVivas == 0 && fechadas == 1);
  miniloc_pronto(i, 0, 0, px); miniloc_fechar(); assert(fechadas == 1);
  assert(!q(5, 0, 1)); miniloc_fechar();
  puts("miniloc: PASS");
  return 0;
}
