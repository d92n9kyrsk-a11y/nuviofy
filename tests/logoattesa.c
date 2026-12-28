// Casa (2026-12-27): G609, the one wait for a title's logo (src/logoattesa.h) and its book of places (src/logotitulo.c),
// with a fake clock, a fake texture cache and a fake pen. What must never happen: the written name on screen while the
// logo is on its way (the "text that appears late, as if written on the spot" the owner reported).
#include "../src/logotitulo.h"
#include "../src/tex_cache.h"
#include "../src/gfx.h"
#include "../src/artehero.h"
#include <SDL.h>
#include <stdio.h>
#include <string.h>

static Uint32 relogio = 1000;
static int temTex, falha;
static float nomeVisto, logoVisto;      // the most opaque drawing of this frame
static const char *urlDe = "https://x/logo.png";
extern int anim_politica_reduzida;
Uint32 SDLCALL SDL_GetTicks(void) { return relogio; }
float gfx_tex_aspect_atual;
GLuint tex_obter_logo_larg_qualquer(const char *u, float w) { (void)w; return u && temTex ? 7 : 0; }
float tex_aspecto(const char *u) { return u && temTex ? 2.5f : 0.0f; }
int tex_falhou(const char *u) { return u && falha; }
int tex_marca_escura(const char *u) { (void)u; return 0; }
const char *artehero_logo_sessao_larg(const CatItem *ci, float w) { (void)ci; (void)w; return urlDe; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  TxtLinha l; (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)w;
  memset(&l, 0, sizeof l); l.w = 100; l.h = 30; return l; }
// Casa (2026-12-28): titles and names are drawn by the _crua twins (text.h).
TxtLinha txt_linha_corta_crua(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; if (a > nomeVisto) nomeVisto = a; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float a1, float a2, float a3, float a4, float cr, float cg, float cb, float a) {
  (void)r; (void)t; (void)m; (void)a1; (void)a2; (void)a3; (void)a4; (void)cr; (void)cg; (void)cb; if (a > logoVisto) logoVisto = a; }

static int erros;
#define OK(c, ...) do { if (!(c)) { erros++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static CatItem item;
static void quadro(float larg) {
  nomeVisto = logoVisto = 0.0f;
  logotitulo_desenhar(&item, item.titulo, TXT_TITULO2, 0, 0, larg, 90.0f, 0.0f, 1.0f);
}
static void novo(const char *id) {
  memset(&item, 0, sizeof item);
  snprintf(item.imdb, sizeof item.imdb, "%s", id); snprintf(item.titulo, sizeof item.titulo, "Title %s", id);
  temTex = falha = 0; urlDe = "https://x/logo.png"; relogio += 5000;
}
// Runs `ms` at 60 frames a second and returns the most name / the least name+logo seen.
static float maxNome, minTot;
static void corre(Uint32 ms, float larg) {
  Uint32 fim = relogio + ms;
  maxNome = 0.0f; minTot = 9.0f;
  while ((Sint32)(fim - relogio) > 0) {
    relogio += 16; quadro(larg);
    if (nomeVisto > maxNome) maxNome = nomeVisto;
    if (nomeVisto + logoVisto < minTot) minTot = nomeVisto + logoVisto;
  }
}
int main(void) {
  // 1. The logo is on disk and lands three frames later: not one frame of written name, then a fade.
  novo("tt1"); quadro(400); OK(nomeVisto == 0.0f, "the name is written while the logo loads (%.2f)", nomeVisto);
  corre(48, 400); OK(maxNome == 0.0f, "the name is written while the logo loads (%.2f)", maxNome);
  temTex = 1; relogio += 16; quadro(400); OK(logoVisto < 0.2f && nomeVisto == 0.0f, "logo pops in at %.2f", logoVisto);
  corre(110, 400); OK(logoVisto > 0.3f && logoVisto < 1.0f, "no fade: %.2f", logoVisto);
  corre(200, 400); OK(logoVisto == 1.0f && maxNome == 0.0f, "logo not settled: %.2f", logoVisto);
  // 2. A logo already in memory is there at the first frame.
  novo("tt2"); temTex = 1; quadro(400); OK(logoVisto == 1.0f && nomeVisto == 0.0f, "a ready logo fades (%.2f)", logoVisto);
  // 3. No logo: the name is there at the first frame, whole.
  novo("tt3"); urlDe = NULL; quadro(400); OK(nomeVisto == 1.0f, "no logo, name at %.2f", nomeVisto);
  // 4. The url lands after the name is on screen: the name stays until the logo is ready, then the two cross-fade.
  urlDe = "https://x/late.png"; corre(300, 400); OK(minTot == 1.0f, "the name left before the logo came (%.2f)", minTot);
  temTex = 1; corre(300, 400); OK(minTot > 0.99f && logoVisto == 1.0f && nomeVisto == 0.0f, "hole in the cross-fade (%.2f)", minTot);
  // 5. A failure writes the name, and the cache's retries do not hide it again.
  novo("tt5"); quadro(400); falha = 1; corre(300, 400); OK(nomeVisto == 1.0f, "failed logo, name at %.2f", nomeVisto);
  falha = 0; corre(3000, 400); OK(minTot == 1.0f, "the name blinked on a retry (%.2f)", minTot);
  // 6. A stuck network: never more than two seconds without a title, and the name fades in.
  novo("tt6"); quadro(400); corre(1900, 400); OK(maxNome == 0.0f, "name before the limit");
  corre(140, 400); OK(nomeVisto > 0.0f && nomeVisto < 1.0f, "the name pops in at %.2f", nomeVisto);
  corre(300, 400); OK(nomeVisto == 1.0f, "no title at all after the limit (%.2f)", nomeVisto);
  // 7. Two places with the same title in one frame do not share the fade.
  novo("tt7"); quadro(400); temTex = 1; relogio += 16; quadro(300); OK(logoVisto == 1.0f, "second place fades (%.2f)", logoVisto);
  quadro(400); OK(logoVisto < 0.2f, "first place lost its fade (%.2f)", logoVisto);
  // 8. More places than the book holds, all alive: none ever shows the name.
  novo("tt8"); for (int f = 0; f < 3; f++) { relogio += 16;
    for (int i = 0; i < 90; i++) { snprintf(item.imdb, sizeof item.imdb, "tt9%03d", i); quadro(400); OK(nomeVisto == 0.0f, "place %d wrote the name", i); } }
  // 9. Reduced animations: no fades, still no name while waiting.
  anim_politica_reduzida = 1; novo("tt10"); quadro(400); OK(nomeVisto == 0.0f, "reduced: name while waiting");
  temTex = 1; relogio += 16; quadro(400); OK(logoVisto == 1.0f, "reduced: logo at %.2f", logoVisto);
  printf(erros ? "logoattesa: %d FAILED\n" : "logoattesa: OK\n", erros);
  return erros != 0;
}
