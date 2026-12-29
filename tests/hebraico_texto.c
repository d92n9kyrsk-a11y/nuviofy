// Casa (2026-12-22): #27, Hebrew in every text path with no tofu, with the embedded fonts only
// (NUVIO_SEM_RESERVA_DE_SISTEMA=1). No GL: only the font choice and the glyphs of the line are asked.
#include "text.h"
#include "gfx.h"
#include "idioma.h"
#include "legfontes.h"
#include "marco.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

// Drawing is never asked here: the pieces of the app text.c links to answer with neutral values.
int perftv_enabled, perftv_uploads, perftv_blur, perftv_glass;
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *legfontes_caminho(int slot) { (void)slot; return ""; }
unsigned legfontes_revisao(void) { return 0; }
void marco(const char *nome) { (void)nome; }
float gfx_px_por_unidade(void) { return 1; }
float gfx_escala_ui(void) { return 1; }
float gfx_escala(void) { return 1; }
int gfx_tinta_sob_lente;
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
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

static void linha(TxtEstilo e, const char *s, const char *fonte) {
  char v[2048];
  int nc = 0;
  int falta = txt_visual_da_linha(TXT_FAMILIA_MONTSERRAT, e, s, v, sizeof v, &nc);
  const char *f = txt_fonte_da_linha(TXT_FAMILIA_MONTSERRAT, e, s);
  printf("%s -> %s, missing %d\n", s, f ? f : "(none)", falta);
  CHECK(falta == 0);
  CHECK(f && strstr(f, fonte));
}

// Casa (2026-12-23): B45 (Sapir28). A subtitle line in visual order must keep its final punctuation on the
// LEFT (the end of a right-to-left sentence), also when the line starts with a dash or a Latin word.
static void legenda(const char *s, const char *esq, const char *dir) {
  char l[512], v[2048];
  int nc = 0;
  size_t nv, nd = strlen(dir);
  txt_bidi_legenda(TXT_FAMILIA_MONTSERRAT, TXT_DET_SIN, s, l, sizeof l);
  txt_visual_da_linha(TXT_FAMILIA_MONTSERRAT, TXT_DET_SIN, l, v, sizeof v, &nc);
  nv = strlen(v);
  printf("subtitle %s -> %s\n", s, v);
  CHECK(strncmp(v, esq, strlen(esq)) == 0);
  CHECK(nv >= nd && strcmp(v + nv - nd, dir) == 0);
  CHECK(!strstr(v, "\xe2\x80\x8f"));
}

int main(void) {
  if (SDL_Init(SDL_INIT_TIMER) != 0 || !txt_iniciar("deploy/app", 1)) { puts("no init"); return 1; }
  txt_definir_fonte_interface(TXT_FAMILIA_MONTSERRAT);
  linha(TXT_DET_META, "שלום עולם", "NotoSansHebrew");
  linha(TXT_DET_SIN, "הכתר, עונה 2 (2017) - \"סוף\"!", "NotoSansHebrew");      // digits and punctuation
  linha(TXT_DET_SIN, "John Wick: פרק 4", "NotoSansHebrew");                    // mixed with Latin
  linha(TXT_DET_META, "שָׁלוֹם", "NotoSansHebrew");                                 // with points
  linha(TXT_DET_META, "مرحبا بالعالم", "NotoSansArabic");                        // Arabic keeps its own font
  linha(TXT_DET_META, "John Wick (2014)", "principal");
  legenda("אכלת היום?", "?", "א");
  legenda("אני הולך הביתה.", ".", "א");
  legenda("כן, אבל לא עכשיו,", ",", "כ");
  legenda("אולי מחר...", "...", "א");
  legenda("איזה יופי!", "!", "א");
  legenda("יש לי 3 ילדים", "ם", "י");
  legenda("ראיתי את Netflix אתמול.", ".", "ר");
  legenda("- מה קרה?", "?", "-");
  legenda("- Hi, מה שלומך?", "?", "-");
  legenda("OK, אז נתראה.", ".", "OK");
  legenda("(צוחק) באמת?", "?", ")");
  { char l[64];   // Latin stays byte-identical
    CHECK(txt_bidi_legenda(TXT_FAMILIA_MONTSERRAT, TXT_DET_SIN, "Hello, world.", l, sizeof l) == 0 && !strcmp(l, "Hello, world.")); }
  if (falhas) { printf("hebraico_texto: %d failure(s)\n", falhas); return 1; }
  puts("hebraico_texto: PASS");
  return 0;
}
