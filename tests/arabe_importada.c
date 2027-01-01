// Casa (2026-12-28): 7ax4 added IBM Plex Sans Arabic for the subtitles and "it doesn't work". An Arabic line must
// be drawn with the font the user added, and stay joined when that font has no presentation forms.
// No GL: rasterLinha gives the pixels before the upload.
#include "../src/text.c"

static const char *importada;
static unsigned revisao = 1;
int perftv_enabled, perftv_uploads, perftv_blur, perftv_glass;
int ajustes_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *legfontes_caminho(int slot) { (void)slot; return importada; }
unsigned legfontes_revisao(void) { return revisao; }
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

static const SDL_Color BRANCO = { 255, 255, 255, 255 };
static unsigned long long pixels(SDL_Surface *s) {
  unsigned long long h = 1469598103934665603ull;
  if (!s) return 0;
  for (int y = 0; y < s->h; y++)
    for (int x = 0; x < s->w; x++) { h ^= ((Uint8 *)s->pixels + y * s->pitch)[x * 4 + 3]; h *= 1099511628211ull; }
  return h ^ ((unsigned long long)s->w << 32) ^ (unsigned)s->h;
}
static unsigned long long daApp(TxtFamilia fam, const char *s, int enf) {
  SDL_Surface *sf = rasterLinha(TXT_LEG_120, s, BRANCO, fam, enf);
  unsigned long long h = pixels(sf);
  CHECK(sf && sf->w > 0);
  if (sf) { int w = larguraLinha(TXT_LEG_120, s, fam, enf); CHECK(abs(w - sf->w) <= 1); }   // measured = drawn
  SDL_FreeSurface(sf);
  return h;
}
// The same line drawn straight from the file, without the app's choices.
static unsigned long long doArquivo(const char *arq, const char *s) {
  char v[1600];
  TTF_Font *f = TTF_OpenFont(arq, (int)(corpoAtual(TXT_LEG_120) * ESC_T + 0.5f));
  CHECK(f != NULL);
  if (!f) return 0;
  bidi_visual_utf8(s, v, sizeof v);
  SDL_Surface *sf = TTF_RenderUTF8_Blended(f, v, BRANCO);
  unsigned long long h = pixels(sf);
  SDL_FreeSurface(sf); TTF_CloseFont(f);
  return h;
}
#if NV_TTF_HARFBUZZ
// The same line shaped by HarfBuzz itself: logical text, RTL + Arab script.
// This is what a GSUB-only imported font (Cairo) must come out as; with
// SDL_ttf's LTR/UNKNOWN defaults it came out isolated and reversed.
static unsigned long long doArquivoHb(const char *arq, const char *s) {
  TTF_Font *f = TTF_OpenFont(arq, (int)(corpoAtual(TXT_LEG_120) * ESC_T + 0.5f));
  CHECK(f != NULL);
  if (!f) return 0;
  CHECK(TTF_SetFontDirection(f, TTF_DIRECTION_RTL) == 0);
  CHECK(TTF_SetFontScriptName(f, "Arab") == 0);
  SDL_Surface *sf = TTF_RenderUTF8_Blended(f, s, BRANCO);
  unsigned long long h = pixels(sf);
  SDL_FreeSurface(sf); TTF_CloseFont(f);
  return h;
}
#endif

int main(int argc, char **argv) {
  const char *linhas[] = { "مرحبا بالعالم", "كيانو ريفز في فيلم جديد", "لا، شكراً!", "أين أنت؟" };
  if (argc != 3 || SDL_Init(SDL_INIT_TIMER) || !txt_iniciar("deploy/app", 1)) { puts("no init"); return 1; }
  for (unsigned i = 0; i < sizeof linhas / sizeof *linhas; i++) {
    const char *s = linhas[i];
    importada = NULL; revisao++;
    const unsigned long long padrao = daApp(TXT_FAMILIA_INTER, s, 0);
    // 1. A font with presentation forms: the line is drawn with it, in the three slots.
    importada = argv[1]; revisao++;
    const unsigned long long certo = doArquivo(argv[1], s);
    CHECK(certo != padrao);
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, 0) == certo);
    CHECK(daApp(TXT_FAMILIA_IMPORTADA2, s, 0) == certo);
    CHECK(daApp(TXT_FAMILIA_IMPORTADA_UI, s, 0) == certo);
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, TXT_ENF_NEGRITO) != padrao);
    // The bundled families keep their real Bold (#205, #335).
    CHECK(daApp(TXT_FAMILIA_INTER, s, 0) == padrao);
    // 2. A font that joins only through GSUB: without HarfBuzz the bundled
    // font, joined as before; with it (Android) the font itself, shaped
    // RTL/Arab, in the subtitle and interface slots. A font with no Arabic
    // always leaves the line to the bundled one.
    importada = argv[2]; revisao++;
#if NV_TTF_HARFBUZZ
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, 0) == doArquivoHb(argv[2], s));
    CHECK(daApp(TXT_FAMILIA_IMPORTADA_UI, s, 0) == doArquivoHb(argv[2], s));
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, 0) != padrao);
#else
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, 0) == padrao);
#endif
    importada = "deploy/app/fonts/JetBrainsSans-Regular.ttf"; revisao++;
    CHECK(daApp(TXT_FAMILIA_IMPORTADA1, s, 0) == padrao);
  }
  // 3. The bundled IBM Plex Sans Arabic: drawn with its own Regular, and with its own Bold when bold is on.
  importada = NULL; revisao++;
  for (unsigned i = 0; i < sizeof linhas / sizeof *linhas; i++) {
    const char *s = linhas[i];
    const unsigned long long normal = daApp(TXT_FAMILIA_PLEX_ARABE, s, 0), negrito = daApp(TXT_FAMILIA_PLEX_ARABE, s, TXT_ENF_NEGRITO);
    CHECK(normal == doArquivo("deploy/app/fonts/IBMPlexSansArabic-Regular.ttf", s));
    CHECK(negrito == doArquivo("deploy/app/fonts/IBMPlexSansArabic-Bold.ttf", s));
    CHECK(normal != negrito && normal != daApp(TXT_FAMILIA_INTER, s, 0));
  }
  // Mixed with Latin (daApp also checks measured = drawn), and a line with letters Plex lacks goes to Inter whole.
  CHECK(daApp(TXT_FAMILIA_PLEX_ARABE, "فيلم Matrix 2", 0) != daApp(TXT_FAMILIA_INTER, "فيلم Matrix 2", 0));
  CHECK(daApp(TXT_FAMILIA_PLEX_ARABE, "فيلم Matrix 2", TXT_ENF_NEGRITO) != daApp(TXT_FAMILIA_INTER, "فيلم Matrix 2", TXT_ENF_NEGRITO));
  CHECK(daApp(TXT_FAMILIA_PLEX_ARABE, "Zażółć gęślą", 0) == daApp(TXT_FAMILIA_INTER, "Zażółć gęślą", 0));
  // Latin in the added font does not change path.
  importada = argv[1]; revisao++;
  CHECK(daApp(TXT_FAMILIA_IMPORTADA1, "123 456", 0) == doArquivo(argv[1], "123 456"));
  puts(falhas ? "FALHOU" : "arabe_importada ok");
  return falhas != 0;
}
