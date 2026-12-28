// THE KEYS OF THE SEARCH KEYBOARD ARE THE SAME LETTER IN EVERY LANGUAGE (27/12/2026).
// The letters went through the translations and "J" is also the "played" column of the sports table: in Italian the key showed
// "G", in most other languages "P". Here the real keyboard is drawn in every language, in its three pages (Latin, Cyrillic,
// accents and signs), and each letter key is compared pixel by pixel with the one drawn in the app's source language.
//   bash tests/busca_tasti.sh [folder for the captures]
#include <assert.h>
#include <stdio.h>
#include "../src/busca.c"
#include "idiomacod.h"
#include "dados.h"
#include <SDL2/SDL_image.h>

static unsigned char agoraPix[1920 * 1080 * 4], base[1920 * 1080 * 4];

static void lingua(const char *dir, int lg) {
  char arq[700];
  FILE *f;
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dir);
  f = fopen(arq, "w"); assert(f);
  fprintf(f, "idioma %d\n", lg);
  fclose(f);
  ajustes_dir(dir);   // reads the file; ajustes_iniciar does not
  ajustes_iniciar();
  assert(ajustes_idioma() == lg);
}
static void disegna(unsigned char *pix) {
  int giro = 0;
  do {   // until no line of text is waiting for its turn
    txt_novo_quadro();
    txt_pendentes = 0;
    gfx_novo_quadro();
    glClearColor(0.05f, 0.05f, 0.06f, 1); glClear(GL_COLOR_BUFFER_BIT);
    TXT_INI(); desenhaTeclado(); TXT_FIM();
  } while (txt_pendentes && ++giro < 40);
  assert(!txt_pendentes);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
}
static int diverso(GfxRect t, float k) {
  int x0 = (int)(t.x * k), x1 = (int)((t.x + t.w) * k), y0 = (int)(t.y * k), y1 = (int)((t.y + t.h) * k), n = 0;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) {
      long o = ((long)(1079 - y) * 1920 + x) * 4;
      for (int c = 0; c < 3; c++) if (abs(agoraPix[o + c] - base[o + c]) > 8) { n++; break; }
    }
  return n;
}
static void foto(const char *pasta, const char *nome) {
  char arq[700];
  SDL_Surface *s;
  if (!pasta || !*pasta) return;
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < 1080; y++) {
    unsigned char *d = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(d, agoraPix + (long)(1079 - y) * 1920 * 4, 1920 * 4);
    for (int x = 0; x < 1920; x++) d[x * 4 + 3] = 255;
  }
  snprintf(arq, sizeof arq, "%s/%s.png", pasta, nome);
  IMG_SavePNG(s, arq);
  SDL_FreeSurface(s);
}

// The bottom row, in the layer that is on: every word whole at 24 px with at least the air under which the page cuts it, and the row as long as the letters.
static int rigaSotto(int lg, int pag, int dillo) {
  const int n = KB_COLUNAS[kbFil];
  const GfxRect u = retanguloTecla(kbFil, n - 1), p = retanguloTecla(kbFil, 0), z = retanguloTecla(0, BU_KB_COLS - 1);
  int male = 0;
  if (fabsf(u.x + u.w - z.x - z.w) > 0.5f || fabsf(p.x - retanguloTecla(0, 0).x) > 0.5f) {
    printf("FAIL language %d, page %d: the bottom row ends at %.1f instead of %.1f\n", lg, pag, u.x + u.w, z.x + z.w); male++; }
  if (dillo) printf("language %d, page %d, %d signs:", lg, pag, fundoSinais);
  for (int c = 0; c < n; c++) {
    char g[64];
    const GfxRect t = retanguloTecla(kbFil, c);
    buMaiusc(g, sizeof g, teclaFundo(c));
    const float w = fundoSinal(c) ? BU_FUNDO_SINAL : (float)txt_largura_crua(BU_FUNDO_EST, g);
    if (dillo) printf("  %s %.0f/%.0f", fundoSinal(c) ? "(sign)" : g, w, t.w);
    if (w > t.w - BU_FUNDO_MIN) { printf("\nFAIL language %d, page %d, key %s is too narrow: %.0f in %.0f\n", lg, pag, g, w, t.w); male++; }
    if (c && fabsf(t.x - retanguloTecla(kbFil, c - 1).x - retanguloTecla(kbFil, c - 1).w - BU_TECLA_GAP * buKbFit()) > 0.5f) { printf("\nFAIL language %d: gap before %s\n", lg, g); male++; }
  }
  if (dillo) printf("\n");
  return male;
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *pasta = argc > 1 ? argv[1] : "";
  int falhas = 0, provati = 0, trappole = 0;
  GLuint fbo, tex;
  if (!dir || !*dir || SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)) return 2;
  IMG_Init(IMG_INIT_PNG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  { SDL_Window *w = SDL_CreateWindow("busca_tasti", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!w || !SDL_GL_CreateContext(w)) { printf("no GL: %s\n", SDL_GetError()); return 2; } }
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  tex_iniciar(32);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir);
  ajustes_dir(dir);
  lingua(dir, IDIOMA_PT);
  busca_iniciar();
  // Casa (2026-12-28): the first frames of the panel are not yet the settled ones (every key differed from the third
  // drawing on, letters and all): they are drawn before the one the others are compared with.
  for (int lg = 0; lg < 6; lg++) { lingua(dir, lg); disegna(agoraPix); }
  for (int pag = 0; pag < 4; pag++) {   // 3 = Latin with the key that switches to Cyrillic: five keys in the bottom row
    pagSim = pag == 2; layoutCir = pag == 1; kbTemLayout = pag > 0;
    kbCarregar(pagSim ? SIMBOLOS : layoutCir ? LAYOUT_CIRILICO : teclado_alfabeto());
    kbFil = (kbN + BU_KB_COLS - 1) / BU_KB_COLS;
    for (int r = 0; r < kbFil; r++) KB_COLUNAS[r] = r == kbFil - 1 ? kbN - (kbFil - 1) * BU_KB_COLS : BU_KB_COLS;
    KB_COLUNAS[kbFil] = kbTemLayout && !pagSim ? 5 : 4;
    for (int lg = 0; lg < IDIOMA_N; lg++) {
      float k;
      lingua(dir, lg);
      disegna(lg == IDIOMA_PT ? base : agoraPix);
      TXT_INI(); k = gfx_escala_tela_txt();
      for (int i = 0; i < kbN; i++) {
        GfxRect t = retanguloTecla(i / BU_KB_COLS, i % BU_KB_COLS);
        char su[16], suPt[16];
        idioma_maiusc_em(lg, su, sizeof su, kbTeclas[i]);
        idioma_maiusc_em(IDIOMA_PT, suPt, sizeof suPt, kbTeclas[i]);
        // How many keys the old path (txt_linha) would have drawn as something else, in this case or in capitals.
        if (strcmp(i18n(su), su) || strcmp(i18n(kbTeclas[i]), kbTeclas[i])) trappole++;
        provati++;
        if (lg == IDIOMA_PT || strcmp(su, suPt)) continue;   // the Turkish i has its own capital
        { int n = diverso(t, k);
          if (n) { printf("FAIL language %d, page %d, key %s: %d pixels differ\n", lg, pag, kbTeclas[i], n); falhas++; } }
      }
      falhas += rigaSotto(lg, pag, 1);
      TXT_FIM();
      if (lg == IDIOMA_IT || lg == IDIOMA_NL || lg == IDIOMA_RU || lg == IDIOMA_EL) {
        char nome[40]; snprintf(nome, sizeof nome, "tasti-%s-%d", lg == IDIOMA_IT ? "it" : lg == IDIOMA_NL ? "nl" : lg == IDIOMA_EL ? "el" : "ru", pag); foto(pasta, nome); }
      // Casa (2026-12-28): the same row at the other text sizes.
      { static const float ESC[6] = { .85f, .9f, 1.0f, 1.1f, 1.2f, 1.3f };
        const float era = gfx_escala_txt();
        for (int e = 0; e < 6; e++) {
          int male;
          gfx_escala_txt_definir(ESC[e]);
          TXT_INI(); medirFundo(); male = rigaSotto(lg, pag, 0); TXT_FIM();
          if (male) printf("  (at text size %.2f)\n", ESC[e]);
          falhas += male;
        }
        gfx_escala_txt_definir(era); }
    }
  }
  printf("%s busca_tasti: %d keys drawn in %d languages, %d wrong; %d would be changed by the translations\n",
         falhas ? "FAIL" : "PASS", provati, IDIOMA_N, falhas, trappole);
  return falhas || !trappole;   // no trap at all = the check is no longer looking at anything
}
