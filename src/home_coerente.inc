// Casa (2026-12-27): THE COHERENT HOME (owner, 27/12: "Mi piacciono tutti"). Included by home.c, before anything that measures
// the highlight. One geometry and one clock for Nuviofy (carousel), Opera and Essential: the three layouts differ only in the
// COVER (focus on the highlight); from the first row down they are the same screen. Two choices, free of each other:
//   the highlight (ajustes_hero_scorri): it stays and tells the title in focus, or it leaves with the first row and the rows take the screen (hcPrima);
//   the poster in focus (ajustes_cartaz_foco): it grows, it opens to its 16:9 picture (the trailer plays there), or it gains a
//   panel with rating and plot, and then the highlight keeps logo and picture only.
// Every number here is in REAL px of 1920x1080, passed through ANC() where it is drawn.
#define HC_X          NV_R_MARGEM_X
#define HC_Y          124.0f
#define HC_SOBE       60.0f     // no top bar: everything rises by this much
#define HC_W          1728.0f
#define HC_NUV_W      1632.0f   // Nuviofy's cover, so that the next card shows at the side
#define HC_H_CAPA     764.0f
#define HC_H          346.0f
#define HC_RAIO       NV_R_RAIO_PAINEL
#define HC_PAD        56.0f     // from the card's left edge to its text
#define HC_GAP        24.0f     // between two highlight cards, and between the posters
#define HC_LINHA_CAPA 936.0f    // y of the focused row's title: on the cover, under the low highlight, without the highlight
#define HC_LINHA      506.0f
#define HC_LINHA_SO   136.0f
#define HC_TITULO     68.0f     // from the row's title down to its cards
#define HC_VAO        42.0f     // from the cards down to the next title
#define HC_MS         360.0f    // Casa (2026-12-29): it was 520, see NV_MOLA2_SCROLL
#define HC_CURVA      3.2f
#define HC_PAINEL_W   528.0f    // AJ_FOCO_CONTA: the panel beside the poster
#define HC_PAINEL_COR 0.094f, 0.071f, 0.063f   // #181210
#define HC_NERO       0.0f, 0.0f, 0.0f

static int focoHero;            // defined below
static int homeRetratoTelefone(void);
static int heroCompactoTelefone(void);

static int hcPrima(void) { return ajustes_hero_scorri() == AJ_SCORRI_PRIMA; }
static int hcFoco(void) { return ajustes_cartaz_foco(); }   // AJ_FOCO_*: what the card in focus does
static int hcEssencial(void) { return ajustes_home_layout() == HOME_LAYOUT_DINAMICA; }
// Casa (2026-12-29): the cover is the whole screen: always on Essential, on Opera when asked (AJ_OPERA_CHEIA). Only the cover:
// from the first row down nothing changes.
static int hcTela(void) { return hcEssencial() || ajustes_opera_cheia(); }
static int hcAtiva(void) { return ajustes_hero_coerente() && !homeRetratoTelefone() && !heroCompactoTelefone(); }
// Essential takes this home's rows, sizes and keys from Nuviofy, and leaves its own (homeDin) for the phone and the highlight off.
static int homeNuv(void) { return ajustes_home_nuviofy() || hcAtiva(); }
static int homeDin(void) { return hcEssencial() && !hcAtiva(); }
static float hcSobe(void) { return ajustes_nuv_sem_barra() ? HC_SOBE : 0.0f; }
// The same, for a row at `cv`: a whole-screen cover is as tall with the bar or without, so on it the first row does not rise.
static float hcSobeFila(float cv) { return hcSobe() * (hcTela() ? 1.0f - cv : 1.0f); }

// THE CLOCK (hcPasso, home_coerente_passo.inc). What is on screen is photographed when the destination changes, and everything
// (card, rows, copy) runs from there on the same HC_MS, so a quick key never queues a movement nor jumps.
typedef struct {
  float cv;   // 1 cover, 0 low highlight
  float yF;   // y of the FOCUSED row's title, layout px: the anchor, so rows arriving above it never move it
  float ha;   // light of the highlight
  float nu;   // 1 = logo and picture only (the card tells the rest)
} HcEst;
static HcEst hcDe, hcVal = { 1, 0, 1, 0 };
static float hcY0;                               // y of the first row's title, layout px
static float hcT = 1.0f;
static int   hcId = -1, hcPronto;
static unsigned homeMonta, hcMonta;             // one more every time the list of rows changes (sincronizarFileiras); the last one seen here
static float hcFilDe[MAX_FIL], hcFil[MAX_FIL];   // light of each row

static float hcMix(float a, float b, float t) { return a + (b - a) * t; }
static float hcCurva(float t) { return t >= 1.0f ? 1.0f : 1.0f - powf(1.0f - t, HC_CURVA); }
// How far the highlight has left the screen with the first row (hcPrima: one block, so they never overlap). Real px, <= 0.
static float hcFuga(void) {
  float d;
  if (!hcPrima() || !hcPronto) return 0.0f;
  d = hcY0 * gfx_escala_tela_txt() - (hcMix(HC_LINHA, HC_LINHA_CAPA, hcVal.cv) - hcSobeFila(hcVal.cv));
  return d < 0.0f ? d : 0.0f;
}
// The highlight's card in real px. On the cover it is the layout's own; low it is the same for all.
static GfxRect hcRet(void) {
  const float cv = hcVal.cv, y = HC_Y - hcSobe();
  GfxRect a = { HC_X, y, HC_W, HC_H }, b = { HC_X, y, ajustes_home_opera() ? HC_W : HC_NUV_W, HC_H_CAPA };
  if (hcTela()) b = (GfxRect){ 0, 0, 1920, 1080 };
  return (GfxRect){ hcMix(a.x, b.x, cv), hcMix(a.y, b.y, cv) + hcFuga(), hcMix(a.w, b.w, cv), hcMix(a.h, b.h, cv) };
}
