// Casa (2026-12-23): the text cache counted in bytes, with a ceiling (TXT_TETO_MB in src/text.c).
// No GL context: the five GL calls text.c makes for a line are answered here, which is what lets the test count
// the textures that are alive and catch a lost or doubly deleted one.
#include "text.h"
#include "gfx.h"
#include "idioma.h"
#include "legfontes.h"
#include "marco.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

int perftv_enabled, perftv_uploads, perftv_blur, perftv_glass;
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *legfontes_caminho(int slot) { (void)slot; return ""; }
unsigned legfontes_revisao(void) { return 0; }
void marco(const char *nome) { (void)nome; }
float gfx_px_por_unidade(void) { return 1; }
float gfx_escala_ui(void) { return 1; }
float gfx_escala(void) { return 1; }
int  gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc) { (void)m; (void)x0; (void)y0; (void)esc; }
void gfx_mini_terminar(void) { }
int  gfx_mini_ativo(void) { return 0; }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
void gfx_tex_esquecer(GLuint tex) { (void)tex; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio,
              float cr, float cg, float cb, float a) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)px; (void)py; (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
}

static int falhas;
#define CHECK(c) do { if (!(c)) { if (falhas < 20) printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

// The GL of the test: names are never reused, so a second delete of the same name is seen.
#define NOMES 200000
static long bytesDe[NOMES];
static unsigned char estadoDe[NOMES];   // 0 never made, 1 alive, 2 deleted
static GLuint proximo = 1, ligada;
static long vivasBytes;
static int vivas, apagadasDuasVezes;
void glGenTextures(GLsizei n, GLuint *t) { for (int i = 0; i < n; i++) t[i] = proximo < NOMES ? proximo++ : 0; }
void glBindTexture(GLenum alvo, GLuint t) { (void)alvo; ligada = t; }
void glTexParameteri(GLenum alvo, GLenum nome, GLint v) { (void)alvo; (void)nome; (void)v; }
// gl_compat.h wraps this call in a counting inline; the wrapper ends in the real name, which is the one below.
#undef glTexImage2D
void glTexImage2D(GLenum alvo, GLint nivel, GLint fmtInt, GLsizei w, GLsizei h, GLint borda, GLenum fmt,
                  GLenum tipo, const void *px) {
  (void)alvo; (void)nivel; (void)fmtInt; (void)borda; (void)fmt; (void)tipo; (void)px;
  if (!ligada || ligada >= NOMES) return;
  if (estadoDe[ligada] == 1) { vivasBytes -= bytesDe[ligada]; vivas--; }
  estadoDe[ligada] = 1; bytesDe[ligada] = (long)w * h * 4;
  vivasBytes += bytesDe[ligada]; vivas++;
}
void glDeleteTextures(GLsizei n, const GLuint *t) {
  for (int i = 0; i < n; i++) {
    GLuint x = t[i];
    if (!x || x >= NOMES) continue;
    if (estadoDe[x] != 1) { apagadasDuasVezes++; continue; }
    estadoDe[x] = 2; vivasBytes -= bytesDe[x]; vivas--;
  }
}

#define TETO (24L * 1024L * 1024L)
static void contas(void) {
  int l = -1; long b = -1;
  txt_cache_estado(&l, &b);
  CHECK(l == vivas);
  CHECK(b == vivasBytes);
  CHECK(apagadasDuasVezes == 0);
}
// A long line, different for each n: about 100 characters, so a few hundred KB at the synopsis size.
static const char *frase(int n, char *buf, size_t tam) {
  snprintf(buf, tam, "Line %05d of the stream: the quick brown fox jumps over the lazy dog and keeps running far away %05d", n, n * 7);
  return buf;
}
// Asks for a line until it is rasterized (the per-frame budget may return an empty one first).
static TxtLinha pedir(TxtEstilo e, const char *s) {
  TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
  for (int k = 0; k < 50 && !l.tex; k++) { txt_novo_quadro(); l = txt_linha(e, s, 255, 255, 255, 255); }
  return l;
}

int main(void) {
  char buf[256];
  if (SDL_Init(SDL_INIT_TIMER) != 0 || !txt_iniciar("deploy/app", 1)) { puts("no init"); return 1; }
  txt_definir_fonte_interface(TXT_FAMILIA_MONTSERRAT);

  // 1. A SCREEN drawn every frame while a stream of other lines passes: the screen's lines keep their texture
  //    (never evicted, never rasterized twice), the account follows the textures, and the cache settles under
  //    the ceiling once the stream is over.
  enum { TELA = 40, FLUXO = 900 };
  static char telaTxt[TELA][64];
  GLuint telaTex[TELA];
  for (int i = 0; i < TELA; i++) {
    snprintf(telaTxt[i], sizeof telaTxt[i], "On-screen label number %d", i);
    telaTex[i] = pedir(TXT_DET_META, telaTxt[i]).tex;
    CHECK(telaTex[i] != 0);
  }
  contas();
  long pico = 0;
  for (int n = 0; n < FLUXO; ) {
    txt_novo_quadro();
    for (int i = 0; i < TELA; i++) CHECK(txt_linha(TXT_DET_META, telaTxt[i], 255, 255, 255, 255).tex == telaTex[i]);
    for (int k = 0; k < 6 && n < FLUXO; k++)
      if (txt_linha(TXT_DET_SIN, frase(n, buf, sizeof buf), 255, 255, 255, 255).tex) n++; else break;
    contas();
    if (vivasBytes > pico) pico = vivasBytes;
  }
  printf("stream: %d textures alive, %.1f MB (peak %.1f MB), %d names used\n", vivas, vivasBytes / 1048576.0,
         pico / 1048576.0, (int)proximo - 1);
  CHECK(pico > TETO / 2);          // the stream is big enough to reach the ceiling at all
  CHECK(vivasBytes <= TETO);
  CHECK(pico <= TETO + 2 * 1024 * 1024);   // never far above: only the lines of the last two frames may exceed it

  // 2. NOTHING NEW, NOTHING RASTERIZED: the same screen for some frames costs no new texture.
  { GLuint antes = proximo;
    for (int q = 0; q < 10; q++) {
      txt_novo_quadro();
      for (int i = 0; i < TELA; i++) CHECK(txt_linha(TXT_DET_META, telaTxt[i], 255, 255, 255, 255).tex == telaTex[i]);
    }
    CHECK(proximo == antes);
    contas(); }

  // 3. A LINE STILL IN THE CACHE IS FOUND after all those evictions (the holes are tombstones, the chains hold):
  //    the most recent lines of the stream come back with no new texture.
  { GLuint antes = proximo;
    txt_novo_quadro();
    for (int n = FLUXO - 1; n >= FLUXO - 12; n--)
      CHECK(txt_linha(TXT_DET_SIN, frase(n, buf, sizeof buf), 255, 255, 255, 255).tex != 0);
    CHECK(proximo == antes);
    contas(); }

  // 4. A SCREEN BIGGER THAN THE CEILING stays whole: every line of it is drawn each frame, so none is a candidate,
  //    the cache stays above the ceiling and no line is rasterized again from frame to frame.
  txt_aliviar();
  contas();
  CHECK(vivas == 0 && vivasBytes == 0);
  { enum { GRANDE = 400 };
    static GLuint tex[GRANDE];
    int prontas = 0;
    for (int q = 0; q < 400 && prontas < GRANDE; q++) {
      txt_novo_quadro();
      prontas = 0;
      for (int i = 0; i < GRANDE; i++) {
        GLuint t = txt_linha(TXT_DET_SIN, frase(5000 + i, buf, sizeof buf), 255, 255, 255, 255).tex;
        if (tex[i] && t) CHECK(t == tex[i]);   // once it exists it is never made again
        if (t) { tex[i] = t; prontas++; }
      }
      contas();
    }
    CHECK(prontas == GRANDE);
    printf("big screen: %d lines, %.1f MB held (ceiling 24 MB)\n", vivas, vivasBytes / 1048576.0);
    CHECK(vivas == GRANDE);
    { GLuint antes = proximo;
      for (int q = 0; q < 5; q++) {
        txt_novo_quadro();
        for (int i = 0; i < GRANDE; i++)
          CHECK(txt_linha(TXT_DET_SIN, frase(5000 + i, buf, sizeof buf), 255, 255, 255, 255).tex == tex[i]);
      }
      CHECK(proximo == antes); }
    // The screen goes away: the next new lines bring the cache back under the ceiling.
    txt_novo_quadro(); txt_novo_quadro(); txt_novo_quadro();
    CHECK(pedir(TXT_DET_META, "One small line after the big screen").tex != 0);
    contas();
    CHECK(vivasBytes <= TETO); }

  // 5. THE FULL CLEAR leaves nothing behind.
  txt_aliviar();
  contas();
  CHECK(vivas == 0 && vivasBytes == 0);

  if (falhas) { printf("texto_cache_teto: %d failure(s)\n", falhas); return 1; }
  puts("texto_cache_teto: PASS");
  return 0;
}
