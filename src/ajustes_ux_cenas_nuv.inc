// THE FAITHFUL MINIATURE (Casa, 2026-12-26): the previews of what one sees every day (the home, the glass, the player,
// the subtitles) drawn with the measures of the real screens (layout.h) and the art shipped with the app, instead of
// blocks. The owner had approved it on 14/12 ("the miniature is drawn like the home") and asked for it on 26/12: "so that
// one understands what the setting really does". What a scene shows comes from the SAME getters the screens read
// (ajustes_hero_*, ajustes_expandir_*...): inside a demonstration they answer for the value on screen
// (ajustes_ux_demo.inc), so a preview cannot promise something the setting does not do.
//
// The camera (mnCam) maps the 1920 x 1080 screen to the panel; a detail (a line of text, a corner) is seen closer.
// One loop lasts MN_PER seconds and ends where it began, so the scene never jumps.
#define MN_PER 3.6f

typedef struct { float k, ox, oy, a; } MnCam;
static MnCam M;
typedef struct { int arte; const char *titulo, *ano, *dur, *voto, *gen; int serie; float r, g, b; } MnTit;
static const MnTit MNT[] = {   // the pictures are the ones in deploy/app/art
  {  3, "One Battle After Another", "2025", "2h 42m", "91%", "Ação",             0, 0.200f, 0.090f, 0.035f },
  { 33, "The Day of the Jackal",    "2024", "50m",    "86%", "Suspense",          1, 0.200f, 0.030f, 0.030f },
  { 13, "Project Hail Mary",        "2026", "2h 36m", "93%", "Ficção científica", 0, 0.050f, 0.080f, 0.150f },
  { 15, "3 Body Problem",           "2024", "56m",    "78%", "Mistério",          1, 0.050f, 0.080f, 0.150f },
  { 26, "Off the Grid",             "2025", "1h 39m", "64%", "Ação",             0, 0.030f, 0.105f, 0.095f },
  { 21, "Lost",                     "2004", "45m",    "86%", "Mistério",          1, 0.040f, 0.095f, 0.110f },   // Casa (2026-12-27): the first one of the second row (AJ_HERO_SCORRI)
};
#define MN_NT ((int)(sizeof MNT / sizeof *MNT))
static const int MN_R1[8] = { 33, 3, 13, 15, 26, 0, 34, 12 };
static const int MN_R2[8] = { 21, 9, 36, 29, 5, 10, 2, 28 };
static const char MN_TRAMA[] = "Um pai procura a filha que desapareceu durante a noite. Cada pista leva mais longe, e alguém não quer que ele chegue lá.";

static int mnTitDe(int arte) {
  int i;
  for (i = 0; i < MN_NT; i++) if (MNT[i].arte == arte) return i;
  return 0;
}

// --- camera and pieces ----------------------------------------------------------------
static void mnCam(float cx, float cy, float z) {
  float vw = 1920.0f / z, vh = 1080.0f / z, x0 = cx - vw * 0.5f, y0 = cy - vh * 0.5f;
  x0 = x0 < 0 ? 0 : x0 > 1920.0f - vw ? 1920.0f - vw : x0;
  y0 = y0 < 0 ? 0 : y0 > 1080.0f - vh ? 1080.0f - vh : y0;
  M.k = C.w / 1920.0f * z; M.ox = C.x - x0 * M.k; M.oy = C.y - y0 * M.k; M.a = C.a;
}
static float mnX(float v) { return M.ox + v * M.k; }
static float mnY(float v) { return M.oy + v * M.k; }
static GfxRect mnR(float x, float y, float w, float h) { return (GfxRect){ mnX(x), mnY(y), w * M.k, h * M.k }; }
static int mnFora(GfxRect q) { return q.w < 0.5f || q.h < 0.5f || q.x > C.x + C.w || q.y > C.y + C.h || q.x + q.w < C.x || q.y + q.h < C.y; }
static float mnRaio(GfxRect q, float raio) {
  float rp = raio * M.k, m = (q.w < q.h ? q.w : q.h) * 0.5f;
  return (rp > m ? m : rp) / q.h;
}
static void mnCor(float x, float y, float w, float h, float raio, float r, float g, float b, float a) {
  GfxRect q = mnR(x, y, w, h);
  if (a > 0.003f && !mnFora(q)) gfx_cor(q, mnRaio(q, raio), r, g, b, a * M.a);
}
static void mnAnel(float x, float y, float w, float h, float raio, float folga, float esp, float r, float g, float b, float a) {
  GfxRect q = mnR(x, y, w, h);
  float e = esp * M.k;
  if (a > 0.003f && !mnFora(q)) gfx_anel_fora(q, mnRaio(q, raio), folga * M.k, e < 1.3f ? 1.3f : e, r, g, b, a * M.a);
}
static void mnFio(float x, float y, float w, float h, float raio, float a) {   // a hairline on the edge itself
  GfxRect q = mnR(x, y, w, h);
  float e = 2.0f * M.k;
  if (a > 0.003f && !mnFora(q)) gfx_anel(q, mnRaio(q, raio), e < 1.0f ? 1.0f : e, 1, 1, 1, a * M.a);
}
// Casa (2026-12-26): ajImg stretches (GFX_ARTE takes the picture whole): right for a frame of the picture's own shape,
// wrong for a hero that closes into a band or a poster that opens wide, where the app crops. Those go through the card
// with cover forced, at full light and with neither gloss (its band sent far away, uPar.x) nor edge. mnSobe above 1
// climbs the crop towards the faces, as home.c does for the poster blown up into the open card (1.6).
static float mnSobe = 1.0f;
static void mnImg(int tipo, int n, float x, float y, float w, float h, float raio, float a) {
  GfxRect q = mnR(x, y, w, h);
  const char *c;
  float asp, ra, borda = gfx_borda_foco_atual, cobre = gfx_card_forcar_cover_atual, aspAnt = gfx_tex_aspect_atual;
  GLuint t;
  if (a <= 0.003f || mnFora(q)) return;
  c = ajArte(tipo, n);
  asp = c && c[0] ? tex_aspecto(c) : 0;
  ra = asp > 0.05f && q.h > 0 ? q.w / q.h / asp : 1;
  t = ra < 0.985f || ra > 1.015f ? tex_obter_larg(c, fmaxf(q.w, q.h * 1.78f)) : 0;
  if (!t) { ajImg(c, q, mnRaio(q, raio) * q.h, a * M.a); return; }
  gfx_borda_foco_atual = 0; gfx_card_forcar_cover_atual = mnSobe; gfx_tex_aspect_atual = asp;
  gfx_rect(q, t, GFX_CARD, 1, 50, 0, mnRaio(q, raio), 1, 1, 1, a * M.a);
  gfx_borda_foco_atual = borda; gfx_card_forcar_cover_atual = cobre; gfx_tex_aspect_atual = aspAnt;
}
static void mnVeu(float x, float y, float w, float h, float raio, float frac, float a) {   // dark foot of a card
  GfxRect q = mnR(x, y, w, h);
  if (a > 0.003f && !mnFora(q)) gfx_veu_base(q, mnRaio(q, raio), frac, a * M.a);
}
static void mnSombraLado(float x, float y, float w, float h, float raio, float a) {   // and the dark side the text lies on
  GfxRect q = mnR(x, y, w, h);
  if (a > 0.003f && !mnFora(q)) gfx_luz_canto(q, mnRaio(q, raio), -q.w * 0.06f, q.h * 0.72f, q.w * 0.62f, 0, 0, 0, a * M.a);
}
static void mnIcone(const char *nome, float cx, float cy, float d, float r, float g, float b, float a) {
  GfxRect q = mnR(cx - d * 0.5f, cy - d * 0.5f, d, d);
  if (a > 0.003f && !mnFora(q)) gfx_icone(q, nome, r, g, b, a * M.a);
}
// The logo, whole, standing on yBase; returns its height (0 while it loads).
static float mnLogo(int n, float x, float yBase, float maxW, float maxH, float a) {
  const char *c = ajArte(AJA_LOGO, n);
  GLuint t = tex_obter_larg(c, maxW * M.k);
  float asp, w, h;
  GfxRect q;
  if (!t) { if (!tex_falhou(c)) ajCenaFaltas++; return 0; }
  asp = tex_aspecto(c); if (asp <= 0) asp = 3;
  w = maxW; h = w / asp;
  if (h > maxH) { h = maxH; w = h * asp; }
  q = mnR(x, yBase - h, w, h);
  if (a > 0.003f && !mnFora(q)) {
    gfx_tex_aspect_atual = asp;
    gfx_rect(q, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a * M.a);
    gfx_tex_aspect_atual = 0;
  }
  return h;
}
// Text at any size: the nearest style, scaled to the exact size.
static float mnEscala(float px, int forte, TxtEstilo *e) {
  int corpo = 0;
  *e = ajEstiloPxS(px * M.k, forte);
  if ((int)*e < 0) return 0;
  txt_estilo_medidas(*e, &corpo, NULL);
  return corpo > 0 ? px * M.k / (float)corpo : 1.0f;
}
static float mnLarg(const char *s, float px, int forte) {
  TxtEstilo e;
  float f = mnEscala(px, forte, &e);
  return f > 0 ? (float)txt_largura(e, i18n(s)) * f / M.k : 0;
}
static float mnTxtRGB(const char *s, float px, int forte, float x, float y, float maxW, int r, int g, int b, float a) {
  TxtEstilo e;
  float f = mnEscala(px, forte, &e), Y = mnY(y);
  TxtLinha l;
  if (f <= 0 || !s || !s[0]) return 0;
  if (a <= 0.003f || Y > C.y + C.h || Y + px * 1.3f * M.k < C.y || mnX(x) > C.x + C.w) return mnLarg(s, px, forte);
  l = maxW > 0 ? txt_linha_corta(e, i18n(s), r, g, b, 255, maxW * M.k / f) : txt_linha(e, i18n(s), r, g, b, 255);
  l.w = (int)lroundf((float)l.w * f); l.h = (int)lroundf((float)l.h * f); l.pw = l.ph = 0;
  txt_desenhar_alpha(l, mnX(x), Y + (px * 1.2f * M.k - (float)l.h) * 0.5f, a * M.a);
  return (float)l.w / M.k;
}
static float mnTxt(const char *s, float px, int forte, float x, float y, float a) { return mnTxtRGB(s, px, forte, x, y, 0, 245, 245, 247, a); }
// A paragraph of at most `max` lines (the breaks are kept: they only change with the text, the size or the width).
static float mnBloco(const char *s, float px, float x, float y, float w, float lh, int max, float a) {
  static struct { const char *s; TxtEstilo e; int w, n, ini[8], fim[8]; } mem[4];
  static int prox;
  TxtEstilo e;
  float f = mnEscala(px, 0, &e);
  int i, j, lw;
  const char *t = i18n(s);
  if (f <= 0) return 0;
  lw = (int)(w * M.k / f);
  for (i = 0; i < 4; i++) if (mem[i].s == t && mem[i].e == e && mem[i].w == lw) break;
  if (i == 4) {
    int p = 0, len = (int)strlen(t);
    i = prox; prox = (prox + 1) % 4;
    mem[i].s = t; mem[i].e = e; mem[i].w = lw; mem[i].n = 0;
    while (p < len && mem[i].n < 8) {
      int ult = p, q = p;
      char b[300];
      while (q < len) {
        int z = q; while (z < len && t[z] != ' ') z++;
        if (z - p >= (int)sizeof b) break;
        memcpy(b, t + p, (size_t)(z - p)); b[z - p] = 0;
        if (ult > p && txt_largura(e, b) > lw) break;
        ult = z; q = z < len ? z + 1 : z;
      }
      mem[i].ini[mem[i].n] = p; mem[i].fim[mem[i].n++] = ult;
      p = ult; while (p < len && t[p] == ' ') p++;
    }
  }
  for (j = 0; j < mem[i].n && j < max; j++) {
    char b[310];
    int n = mem[i].fim[j] - mem[i].ini[j];
    if (n > 300) n = 300;
    memcpy(b, t + mem[i].ini[j], (size_t)n); b[n] = 0;
    if (j == max - 1 && j < mem[i].n - 1) strcat(b, "…");
    mnTxt(b, px, 0, x, y + (float)j * lh, a);
  }
  return (float)(mem[i].n < max ? mem[i].n : max) * lh;
}

// --- time -----------------------------------------------------------------------------
static float mnSuave(float k) { k = k < 0 ? 0 : k > 1 ? 1 : k; return k * k * (3.0f - 2.0f * k); }
static float mnLerp(float a, float b, float k) { return a + (b - a) * k; }
static float mnFase(void) { return C.red ? 1.9f : fmodf(C.t, MN_PER); }   // still scenes stop where the change shows
static float mnVai(float ini, float fim) { return mnSuave((mnFase() - ini) / (fim - ini)); }
static float mnIdaVolta(void) { return mnVai(0.6f, 1.2f) * (1.0f - mnVai(2.8f, 3.4f)); }   // goes, stays, comes back
static float mnPassos(void) { return mnVai(0.5f, 0.9f) + mnVai(1.5f, 1.9f) - 2.0f * mnVai(2.8f, 3.3f); }   // 0, 1, 2, 0
// What the scene is about: the value of the demonstration, or the saved one.
static float mnV(int op) { return demoDe(op) ? demoVal : (float)uxValorAtual(op); }
static int mnVi(int op) { return (int)lroundf(mnV(op)); }
static int mnLiga(int op) { return mnVi(op) == 0; }
// The outline on what changes: it comes in and goes away once per loop. Casa (2026-12-27): in the accent, no more fixed red.
static void mnMarca(float x, float y, float w, float h, float raio) {
  float a = C.red ? 1.0f : mnVai(0.25f, 0.55f) * (1.0f - mnVai(2.3f, 2.9f));
  if (w < 1 || h < 1) return;
  mnAnel(x, y, w, h, raio, 2, 5, C.ar, C.ag, C.ab, a);
}

// --- the home ---------------------------------------------------------------------------
typedef struct {
  int opera, est, hero, barra;
  int ess;                      // Essential: the cover fills the screen, a pill at the top left instead of the bar
  int scorri;                   // AJ_SCORRI_*: what the highlight does on the rows (coherent home only)
  int cf;                       // AJ_FOCO_*: what the poster in focus does (idem)
  float rol;                    // 0 = on the highlight, 1 = down on the rows
  int t0, t1; float mix;        // the title of the highlight and the one it is changing to
  int desliza;                  // the change is a slide, not a fade
  float foco;                   // the focus on the row, -1 = on the highlight
  int cw;                       // the shape of Continue watching on the first row, -1 = posters
  const char *fila1, *fila2;
  int cheia;                    // Casa (2026-12-29): the cover is the whole screen: Essential, and Opera when asked
  int marca;                    // the option whose piece of the highlight gets the outline
  float expande;                // how far the focused poster has opened (0..1)
  float riga;                   // coherent home: 0 = the focus is on the first row, 1 = on the second
} MnH;
static struct { float x, y, w, h; } mnPeca;   // where that piece came out

static void mnEstado(MnH *h) {
  memset(h, 0, sizeof *h);
  h->ess = ajustes_home_layout() == HOME_LAYOUT_DINAMICA;   // Casa (2026-12-27): Nuviofy's rows, its own cover and pill
  h->opera = ajustes_home_opera() || (!ajustes_home_nuviofy() && !h->ess);
  h->est = h->opera || h->ess ? 0 : ajustes_hero_estilo();
  h->cheia = h->ess || ajustes_opera_cheia();
  h->hero = ajustes_hero_ligado(); h->scorri = ajustes_hero_scorri(); h->cf = ajustes_cartaz_foco();
  h->barra = h->ess || !ajustes_nuv_sem_barra();
  h->foco = -1; h->cw = -1; h->expande = 1; h->marca = -1;
  h->fila1 = "Continuar assistindo"; h->fila2 = "Em alta";
}
// Casa (2026-12-27): THE COHERENT HOME (home_coerente.inc, same numbers): one cover, one low highlight, one kind of row, on
// Nuviofy with its first hero style and on Opera. The other three styles and the highlight off keep their own drawing.
static int mnCoe(const MnH *h) { return h->hero && (h->opera || h->est == 0); }
static float mnSobeBarra(const MnH *h) { return h->barra ? 0 : 60; }
// y of the title of the row in focus (at rest).
static float mnLinha(const MnH *h) {
  if (!h->hero) return h->barra ? 132 : 60;
  if (mnCoe(h)) return mnLerp(mnLerp(936, 506, h->rol), 136, h->scorri == AJ_SCORRI_PRIMA ? h->riga : 0) - mnSobeBarra(h) * (h->cheia ? h->rol : 1);
  return h->est == 3 ? mnLerp(790, 540, h->rol) : 620;
}
static float mnTitoloAlt(const MnH *h) { return mnCoe(h) ? 68 : 48; }   // from the title of a row to its cards
static void mnFundo(const MnH *h) {
  const MnTit *a = &MNT[h->t0], *b = &MNT[h->t1];
  float r = 0.050f, g = 0.050f, bl = 0.053f;
  if (ajustes_amoled()) r = g = bl = 0;
  else if (ajustes_fundo_nuv() && mnVi(AJ_FUNDO_NUV) == 0) { r = mnLerp(a->r, b->r, h->mix); g = mnLerp(a->g, b->g, h->mix); bl = mnLerp(a->b, b->b, h->mix); }
  mnCor(0, 0, 1920, 1080, 0, r, g, bl, 1);
}
// Casa (2026-12-27): R85. As tall as the bar, its right end on x1, with the day under the hour when the choice is on.
static GfxRect mnRelogio(float x1, float y, float h, float a) {
  static const struct tm DIA = { .tm_mday = 27, .tm_mon = 11, .tm_wday = 0 };
  const char *s = ajustes_relogio_12h() ? "9:07 PM" : "21:07";
  char dia[48];
  float d = 0, wh = mnLarg(s, 28, 1), w;
  if (ajustes_relogio_data()) { data_tela(dia, sizeof dia, &DIA); d = mnLarg(dia, 24, 0); }
  w = fmaxf(wh, d) + 48;
  mnCor(x1 - w, y, w, h, h * 0.5f, 0.10f, 0.105f, 0.12f, 0.92f * a);
  if (ajustes_vidro_contorno()) mnFio(x1 - w, y, w, h, h * 0.5f, 0.24f * a);
  mnTxt(s, 28, 1, x1 - (w + wh) * 0.5f, y + h * 0.5f - (d > 0 ? 33 : 17), a);
  if (d > 0) mnTxt(dia, 24, 0, x1 - (w + d) * 0.5f, y + h * 0.5f + 1, 0.85f * a);
  return (GfxRect){ x1 - w, y, w, h };
}
static GfxRect mnHora;   // where the clock of this scene stands, in the scene's own 1920x1080
// Casa (2026-12-27): Essential's own sign of the section, in screen px (menu.c, the closed pill at NV_MENU_ESCALA).
static void mnPilulaMenu(void) {
  float w = mnLarg("Início", 23, 0) + 82;
  mnTxt("\xE2\x80\xB9", 30, 1, 40, 48, 0.9f);
  mnCor(59, 40, w, 54, 27, 0.10f, 0.105f, 0.12f, 0.90f);
  if (ajustes_vidro_contorno()) mnFio(59, 40, w, 54, 27, 0.24f);
  mnCor(65, 46, 42, 42, 21, 1, 1, 1, 0.22f);
  mnIcone("menu_home", 86, 67, 22, 1, 1, 1, 0.97f);
  mnTxt("Início", 23, 0, 119, 54, 1);
  if (ajustes_relogio_ligado()) mnHora = mnRelogio(1855, 37, 60, 1);
}
static void mnBarra(const MnH *h, float a) {
  static const char *const V[5] = { "Explorar", "Filmes", "Séries", "TV", "Biblioteca" };
  float y = h->opera || h->ess ? 25 : 22, x = 541, w = 838, cx;
  int i;
  if (h->ess && !ajustes_barra_essencial()) { mnPilulaMenu(); return; }
  if (a < 0.01f) return;
  y -= (1 - a) * 110;
  mnCor(x, y, w, 74, 37, 0.10f, 0.105f, 0.12f, 0.90f * a);
  if (ajustes_vidro_contorno()) mnFio(x, y, w, 74, 37, 0.24f * a);
  mnIcone("aj_search", x + 36, y + 37, 26, 1, 1, 1, 0.85f * a);
  mnCor(x + 68, y + 8, 118, 58, 29, 0.36f, 0.365f, 0.38f, a);
  mnTxt("Início", 25, 1, x + 68 + (118 - mnLarg("Início", 25, 1)) * 0.5f, y + 22, a);
  cx = x + 208;
  for (i = 0; i < 5; i++) {
    float vao = 548, soma = 0; int j;
    for (j = 0; j < 5; j++) soma += mnLarg(V[j], 25, 0);
    mnTxt(V[i], 25, 0, cx, y + 22, 0.72f * a);
    cx += mnLarg(V[i], 25, 0) + fmaxf(10.0f, (vao - soma) / 4.0f);
  }
  mnIcone("aj_settings-2", x + w - 36, y + 37, 26, 1, 1, 1, 0.85f * a);
  // Casa (2026-12-27): R85, the profile in the right corner, the clock beside it, both as tall as the bar.
  mnCor(1855 - 74, y, 74, 74, 37, 0.36f, 0.62f, 0.74f, a);
  mnIcone("aj_user-round", 1855 - 37, y + 37, 40, 1, 1, 1, 0.95f * a);
  if (ajustes_relogio_ligado()) mnHora = mnRelogio(1855 - 74 - 16, y, 74, a);
}
// The facts in one line, [thumb 86%] · year · genre · length, as herometa and hcDadosPartes write them.
static int mnDatiSo;   // 1 only the vote, 2 only the facts: the panel of the card has them on two lines
static void mnDati(const MnH *h, const MnTit *T, float x, float y, float px, float a) {
  const char *v[3] = { ajustes_hero_ano() ? T->ano : NULL, ajustes_hero_genero() ? T->gen : NULL, ajustes_hero_duracao() ? T->dur : NULL };
  static const int ops[3] = { AJ_HERO_ANO, AJ_HERO_GENERO, AJ_HERO_DURACAO };
  float cx = x;
  int i, prim = 1;
  if (a < 0.004f) return;
  if (ajustes_hero_notas() && mnDatiSo != 2) {
    mnIcone("pl_thumbs-up", cx + px * 0.55f, y + px * 0.6f, px * 1.1f, NV_R_VERDE, a);
    cx += px * 1.45f;
    cx += mnTxtRGB(T->voto, px, 1, cx, y, 0, 46, 208, 122, a);
    if (h->marca == AJ_HERO_NOTAS) { mnPeca.x = x - 12; mnPeca.y = y - 8; mnPeca.w = cx - x + 24; mnPeca.h = px * 1.25f + 16; }
    prim = 0;
  }
  for (i = 0; i < 3 && mnDatiSo != 1; i++) if (v[i]) {
    float x0;
    if (!prim) { cx += px * 0.48f; cx += mnTxt("\xc2\xb7", px, 0, cx, y, 0.95f * a) + px * 0.48f; }
    x0 = cx; prim = 0;
    cx += mnTxt(v[i], px, 0, cx, y, 0.95f * a);
    if (h->marca == ops[i]) { mnPeca.x = x0 - 12; mnPeca.y = y - 8; mnPeca.w = cx - x0 + 24; mnPeca.h = px * 1.25f + 16; }
  }
}
// The text of the highlight, piled up from the bottom like the real one: a piece that is off leaves no hole.
static void mnInfo(const MnH *h, int t, float x, float base, float larg, float solto, float a) {
  const MnTit *T = &MNT[t];
  float eI = ajustes_hero_escala_info(), eL = ajustes_hero_escala_logo(), y = base, lh, k;
  int gr = ajustes_hero_sinopse_grande();
  if (a < 0.004f) return;
  if (solto > 0.01f) {   // button and plot leave when the card gets low
    float bw = mnLarg("Detalhes", 25, 1) + 58;
    y -= 66;
    mnCor(x, y, bw, 66, 33, 0.95f, 0.95f, 0.94f, solto * a);
    mnTxtRGB("Detalhes", 25, 1, x + 29, y + 18, 0, 20, 20, 24, solto * a);
    y -= 26;
    if (ajustes_hero_sinopse()) {
      float px = gr ? 32 : 24;
      lh = px * 1.45f;
      k = 3 * lh;
      mnBloco(MN_TRAMA, px, x, y - k, larg, lh, 3, 0.92f * solto * a);
      if (h->marca == AJ_HERO_SINOPSE || h->marca == AJ_HERO_SINOPSE_TAM) { mnPeca.x = x - 12; mnPeca.y = y - k - 8; mnPeca.w = larg + 24; mnPeca.h = k + 12; }
      y -= k + 18;
    }
  }
  y = mnLerp(base, y, solto);
  y -= 27 * eI * 1.25f;
  mnDati(h, T, x, y, 27 * eI, a);
  mnLogo(T->arte, x, y - 26, 620, 104.0f * eL * mnLerp(0.72f, 1.0f, solto), a);
}
// The same on the coherent home (hcTexto): every line has its place in the card `y`, on the cover and low.
static void mnInfoCoe(const MnH *h, int t, float x, float y, float a) {
  const MnTit *T = &MNT[t];
  const float cv = 1 - h->rol, nu = h->cf == AJ_FOCO_CONTA ? h->rol * (h->cw < 0 ? 1 : h->riga) : 0, e = ajustes_hero_escala_logo();
  const float st = ajustes_hero_sinopse() ? 0 : mnLerp(48, 88, cv), aB = 1 - mnSuave(h->rol * 1.6f);
  const float bh = mnLerp(mnLerp(120, 190, nu), 170 * e, cv), bw = fminf(mnLerp(mnLerp(480, 720, nu), 460, cv) * e, mnLerp(790, 1584, cv));
  const float by = y + mnLerp(mnLerp(34, 78, nu), 474 - 170 * e, cv) + st * (1 - nu);
  float lh, d;
  if (a < 0.004f) return;
  lh = mnLogo(T->arte, x, 0, bw, bh, 0);
  mnLogo(T->arte, x, by + bh - (bh - lh) * 0.5f * (1 - cv), bw, bh, a);
  mnDati(h, T, x, y + mnLerp(176, 500, cv) + st, NV_R_TXT_CORPO, a * (1 - nu));
  if (ajustes_hero_sinopse()) {
    d = y + mnLerp(224, 548, cv);
    mnBloco(MN_TRAMA, NV_R_TXT_CORPO, x, d, 790, 40, 2, 0.88f * a * (1 - nu));
    if (h->marca == AJ_HERO_SINOPSE) { mnPeca.x = x - 14; mnPeca.y = d - 8; mnPeca.w = 818; mnPeca.h = 92; }
  }
  if (aB > 0.01f) {
    float b1 = mnLarg("Retomar", NV_R_TXT_CORPO, 1) + 72, b2 = mnLarg("Detalhes", NV_R_TXT_CORPO, 1) + 72;
    d = y + mnLerp(330, h->cheia ? 654 : 644, cv);
    mnCor(x, d, b1, 72, 36, 1, 1, 1, aB * a);
    mnTxtRGB("Retomar", NV_R_TXT_CORPO, 1, x + 36, d + 18, 0, 20, 20, 24, aB * a);
    mnCor(x + b1 + 16, d, b2, 72, 36, NV_R_CAPSULA, NV_R_CAPSULA_A * aB * a);
    mnTxt("Detalhes", NV_R_TXT_CORPO, 1, x + b1 + 52, d + 18, aB * a);
  }
}
static void mnArte(const MnH *h, float x, float y, float w, float ht, float raio, float a) {
  if (h->mix > 0.002f && h->desliza) {   // one card pushes the other out
    GfxRect q = mnR(x, y, w, ht);
    int antes[5];
    float d = (w + 24) * h->mix;
    gfx_recorte_dentro(q, antes);
    mnImg(AJA_FUNDO, MNT[h->t0].arte, x - d, y, w, ht, raio, a);
    mnImg(AJA_FUNDO, MNT[h->t1].arte, x - d + w + 24, y, w, ht, raio, a);
    gfx_recorte_volta(antes);
    return;
  }
  if (h->mix < 0.998f) mnImg(AJA_FUNDO, MNT[h->t0].arte, x, y, w, ht, raio, a);
  if (h->mix > 0.002f) mnImg(AJA_FUNDO, MNT[h->t1].arte, x, y, w, ht, raio, a * h->mix);
}
static void mnInfoPar(const MnH *h, float x, float base, float larg, float solto) {
  if (h->mix < 0.998f) mnInfo(h, h->t0, x, base, larg, solto, 1 - mnSuave(h->mix * 2));
  if (h->mix > 0.002f) mnInfo(h, h->t1, x, base, larg, solto, mnSuave(h->mix * 2 - 1));
}
// Draws the highlight and returns the y the rows start from.
static float mnHeroFaz(const MnH *h);
static float mnFilaAlta(const MnH *h, int cw);
static float mnHero(const MnH *h) {   // the crop window at 30% of the way down, where home.c keeps it (vitAncora): the faces stay in
  float y;
  mnSobe = 1.4f; y = mnHeroFaz(h); mnSobe = 1.0f;
  return y;
}
static float mnHeroFaz(const MnH *h) {
  float solto = 1 - mnSuave(h->rol * 1.6f);
  if (!h->hero) return mnLinha(h);
  if (mnCoe(h)) {   // with AJ_SCORRI_PRIMA the low card leaves upwards with the first row
    float ht = mnLerp(764, 346, h->rol), w = mnLerp(h->opera ? 1728 : 1632, 1728, h->rol), cv = 1 - h->rol;
    float y = 124 - mnSobeBarra(h) - (h->scorri == AJ_SCORRI_PRIMA ? h->riga * mnFilaAlta(h, h->cw) : 0);
    if (y + ht < 0) return mnLinha(h);
    if (h->cheia) {   // hcRet, hcRaio, hcX and hcY of the whole-screen cover
      float q = NV_R_RAIO_PAINEL * h->rol, x = mnLerp(0, 96, h->rol), xt = mnLerp(96, 152, h->rol), yt = y + mnLerp(0, 162 - 124, cv);
      y = mnLerp(0, y, h->rol); w = mnLerp(1920, 1728, h->rol); ht = mnLerp(1080, 346, h->rol);
      mnArte(h, x, y, w, ht, q, 1);
      mnVeu(x, y, w, ht, q, 0.75f, 0.70f * cv); mnSombraLado(x, y, w, ht, q, mnLerp(0.85f, 0.62f, cv));
      if (h->mix < 0.998f) mnInfoCoe(h, h->t0, xt, yt, 1 - mnSuave(h->mix * 2));
      if (h->mix > 0.002f) mnInfoCoe(h, h->t1, xt, yt, mnSuave(h->mix * 2 - 1));
      return mnLinha(h);
    }
    if (!h->opera && cv > 0.01f) {
      mnImg(AJA_FUNDO, 21, 96 - 24 - w, y, w, ht, NV_R_RAIO_PAINEL, cv);
      mnImg(AJA_FUNDO, 9, 96 + 24 + w, y, w, ht, NV_R_RAIO_PAINEL, cv);
    }
    mnArte(h, 96, y, w, ht, NV_R_RAIO_PAINEL, 1);
    mnVeu(96, y, w, ht, NV_R_RAIO_PAINEL, 0.75f, 0.70f * cv); mnSombraLado(96, y, w, ht, NV_R_RAIO_PAINEL, mnLerp(0.85f, 0.62f, cv));
    if (h->mix < 0.998f) mnInfoCoe(h, h->t0, 152, y, 1 - mnSuave(h->mix * 2));
    if (h->mix > 0.002f) mnInfoCoe(h, h->t1, 152, y, mnSuave(h->mix * 2 - 1));
    return mnLinha(h);
  }
  { // the three full-width ones: the art fades into the background of the page
    float ht = h->est == 3 ? 1080 : 640, topo = h->est == 3 ? -mnLerp(0, 190, h->rol) : 0, fila = mnLinha(h);
    const MnTit *a = &MNT[h->t0];
    float r = 0.05f, g = 0.05f, b = 0.053f;
    if (ajustes_amoled()) r = g = b = 0;
    else if (mnVi(AJ_FUNDO_NUV) == 0) { r = a->r; g = a->g; b = a->b; }
    mnArte(h, 0, topo, 1920, ht, 0, 1);
    { int i;   // the veil in the colour of the page, in steps
      for (i = 0; i < 12; i++) mnCor(0, topo + ht * (0.52f + 0.04f * i), 1920, ht * 0.48f - ht * 0.04f * i + 2, 0, r, g, b, h->est == 3 ? 0.10f : 0.20f); }
    mnSombraLado(0, topo, 1920, ht, 0, 0.70f);
    if (h->est == 2) {
      int i;
      static const char *const NN[5] = { "01", "02", "03", "04", "05" };
      mnInfoPar(h, 104, 400, 660, 0);
      for (i = 0; i < 5; i++) {
        float x = 104 + 347 * i, on = h->mix > 0.5f ? h->t1 == i : h->t0 == i;
        mnCor(x, 436, 323, 5, 2.5f, 1, 1, 1, 0.28f);
        if (on > 0) mnCor(x, 436, 323, 5, 2.5f, 1, 1, 1, 0.95f);
        mnTxt(NN[i], 26, 1, x, 452, on > 0 ? 1 : 0.6f);
        mnTxtRGB(MNT[i].titulo, 26, on > 0, x + 44, 452, 276, 245, 245, 247, on > 0 ? 1 : 0.6f);
      }
    } else mnInfoPar(h, 104, h->est == 3 ? fila - 44 : 566, 660, h->est == 3 ? solto : 1);
    return fila;
  }
}

// --- the rows ---------------------------------------------------------------------------
static float mnFilaX0(const MnH *h) { return mnCoe(h) ? 96 : h->opera ? 65 : 104; }
static void mnCartazMedida(const MnH *h, float *w, float *ht) {
  static const float O[3] = { 0.8f, 1.0f, 1.4f }, K[3] = { 200, 240, 280 }, N[3][2] = { { 180, 270 }, { 230, 345 }, { 300, 450 } };
  int t = ajustes_cartaz_tamanho();
  if (mnCoe(h)) { *w = K[t]; *ht = K[t] * 1.5f; }
  else if (h->opera) { *w = 200 * O[t]; *ht = 300 * O[t]; } else { *w = N[t][0]; *ht = N[t][1]; }
}
static void mnSelo(float x, float y, float w, float a) {   // watched, on the poster
  int m = ajustes_selo_visto_modo();
  if (m == 1) { float d = 40, p = w * 0.06f; mnCor(x + w - p - d, y + p, d, d, 20, 0.95f, 0.95f, 0.95f, a); mnIcone("aj_check", x + w - p - d * 0.5f, y + p + d * 0.5f, 24, 0.08f, 0.08f, 0.1f, a); }
  if (m == 2) { float p = w * 0.06f, l = mnLarg("Visto", 20, 1) + 26; mnCor(x + w - p - l, y + p, l, 34, 17, 0.95f, 0.95f, 0.95f, a); mnTxtRGB("Visto", 20, 1, x + w - p - l + 13, y + p + 5, 0, 20, 20, 24, a); }
}
static void mnFoco(float x, float y, float w, float h, float raio, float a) {
  if (ajustes_borda_foco()) mnAnel(x, y, w, h, raio, 5, 5, 1, 1, 1, a);
}
// A row of posters. The focus stays at the left and the row slides under it, as at home.
static int mnSemZoom;   // Continue watching always opens on its landscape picture (home.c, operaCw)
// Casa (2026-12-27): on the coherent home the card in focus follows AJ_CARTAZ_FOCO: it grows, opens to its picture or gains the
// panel with the story. Elsewhere AJ_EXPANDIR decides, as before.
static void mnPannello(int id, float x, float y, float w, float ht, float a) {   // hcPainelTexto
  const MnTit *T = &MNT[mnTitDe(id)];
  MnH solo;
  float t = mnSuave((a - 0.25f) / 0.55f), d = y + 34;
  int antes[5], n;
  memset(&solo, 0, sizeof solo); solo.marca = -1;
  if (t < 0.01f) return;
  gfx_recorte_dentro(mnR(x, y, w, ht), antes);
  if (ajustes_hero_notas()) { mnDatiSo = 1; mnDati(&solo, T, x + 36, d, NV_R_TXT_CORPO, t); d += 44; }
  if (ajustes_hero_ano() || ajustes_hero_genero() || ajustes_hero_duracao()) { mnDatiSo = 2; mnDati(&solo, T, x + 36, d, NV_R_TXT_CORPO, t); d += 53; }
  mnDatiSo = 0;
  n = (int)((y + ht - 18 - d) / 40);
  if (n > 4) n = 4;
  if (n > 0) mnBloco(MN_TRAMA, NV_R_TXT_CORPO, x + 36, d, 460, 40, n, 0.88f * t);
  gfx_recorte_volta(antes);
}
static void mnFila(const MnH *h, const char *titulo, const int *ids, float y, float foco, float a, int visto) {
  const int coe = mnCoe(h), modo = !coe ? -1 : mnSemZoom ? AJ_FOCO_LARGA : h->cf;
  float w, ht, x0 = mnFilaX0(h), gap = coe ? 24 : h->opera ? 25 : 22, raio = ajustes_raio_poster_px() * 1.0f, x, W, base = foco < 0 ? 0 : foco;
  int i, volta, zoom = ajustes_expandir_zoom() && !mnSemZoom && modo != AJ_FOCO_CONTA, exp = coe ? modo != AJ_FOCO_CRESCE : ajustes_expandir_poster();
  int dim = !coe && h->opera && foco < 0;
  mnCartazMedida(h, &w, &ht);
  W = modo == AJ_FOCO_CONTA ? w + 528 : ht * 16.0f / 9.0f;
  mnTxtRGB(titulo, coe ? NV_R_TXT_SECAO : 30, 1, x0, y, 0, 245, 245, 247, a * (dim ? 0.55f : coe ? 1 : 0.95f));
  y += mnTitoloAlt(h);
  x = x0 - base * (w + gap);
  for (volta = 0; volta < 2; volta++) {   // the focused one on top of the others
    float cx = x;
    for (i = 0; i < 8; i++) {
      float e = foco < 0 ? 0 : 1 - fabsf(foco - (float)i), ab, cw, px, py, pw, ph, r2 = raio;
      if (e < 0) e = 0;
      ab = exp ? e * h->expande : 0;
      cw = mnLerp(w, W, ab);
      px = cx; py = y; pw = cw; ph = ht;
      if (modo == AJ_FOCO_CRESCE) { float g = (NV_R_CARD_FOCO_ESCALA - 1) * e; px -= pw * g * 0.5f; py -= ph * g * 0.5f; pw *= 1 + g; ph *= 1 + g; }
      cx += cw + gap;
      if ((e > 0.5f) != volta) continue;
      if (px > 1920 || px + pw < 0) continue;
      if (modo == AJ_FOCO_CONTA) {   // the poster keeps its size, the panel comes out beside it
        if (ab > 0.01f) { mnCor(px, py, pw, ph, r2, 0.094f, 0.071f, 0.063f, a); mnPannello(ids[i], px + w, py, pw - w, ph, a * ab); }
        mnImg(AJA_POSTER, ids[i], px, py, w, ph, r2, a);
      } else {
        if (zoom) mnSobe = 1.6f;
        mnImg(AJA_POSTER, ids[i], px, py, pw, ph, r2, a * (dim ? 0.70f : 1) * (zoom ? 1 : 1 - ab * ab));   // zoom: the same poster, cropped to the open card
        mnSobe = 1.0f;
        if (ab > 0.01f && !zoom) {
          float t = mnSuave(ab * 2 - 1);
          mnImg(AJA_FUNDO, ids[i], px, py, pw, ph, r2, a * ab);
          const int parla = coe && !mnSemZoom && ((h->scorri == AJ_SCORRI_PRIMA && h->riga > 0.5f) || ajustes_hero_parado());   // hcCartaoParla
          if (!coe || mnSemZoom || parla) mnVeu(px, py, pw, ph, r2, 0.6f, 0.75f * ab * a);
          if (parla) {   // hcCartaoAberto: logo and one line of facts
            MnH solo; int antes[5];
            memset(&solo, 0, sizeof solo); solo.marca = -1;
            gfx_recorte_dentro(mnR(px, py, pw, ph), antes);
            mnLogo(ids[i], px + 28, py + ph - 66, 330, 104, a * t);
            mnDati(&solo, &MNT[mnTitDe(ids[i])], px + 28, py + ph - 57, NV_R_TXT_CORPO, a * t);
            gfx_recorte_volta(antes);
          } else if (!coe || mnSemZoom) mnLogo(ids[i], px + 26, py + ph - 26, pw * 0.42f, ph * 0.26f, a * t);
        }
      }
      if (visto && i == visto - 1) mnSelo(px, py, pw, a);
      if (e > 0.01f) {
        if (!coe) mnFoco(px, py, pw, ph, r2, e * a);
        else if (ajustes_borda_foco()) mnAnel(px, py, pw, ph, r2, 0, NV_R_CARD_FOCO_BORDA, 1, 1, 1, e * a);
      }
      { int t = ajustes_titulos_cartaz(); float ta = h->opera ? 0 : t == 2 ? 1 : t == 1 ? e : 0;
        if (ta > 0.01f) mnTxtRGB(ids == MN_R1 ? (i == 0 ? "The Day of the Jackal" : i == 1 ? "One Battle After Another" : i == 2 ? "Project Hail Mary" : i == 3 ? "3 Body Problem" : i == 4 ? "Off the Grid" : i == 5 ? "Fallout" : i == 6 ? "1992" : "The Martian") : "", 24, 0, px, py + ph + 12, pw, 245, 245, 247, ta * 0.92f * a); }
    }
  }
}
// Continue watching, in its shapes (home_continua.inc, cwvMedida).
static const char *mnEp[8] = { "S1E4", "", "", "S1E6", "", "S2E1", "S1E2", "" };
static float mnFrac[8] = { 0.62f, 0.35f, 0.80f, 0.48f, 0.22f, 0.70f, 0.15f, 0.55f };
static void mnProgresso(float x, float y, float w, float h, float raio, float frac, float a) {   // the strip on the foot
  GfxRect q = mnR(x, y, w, h);
  float f = h / 15.0f;
  int antes[5];
  if (mnFora(q)) return;
  gfx_recorte_dentro(mnR(x, y + h - f, w, f), antes);
  mnCor(x, y, w, h, raio, 0, 0, 0, 0.55f * a);
  gfx_recorte_volta(antes);
  gfx_recorte_dentro(mnR(x, y + h - f, w * frac, f), antes);
  mnCor(x, y, w, h, raio, 0.898f, 0.035f, 0.078f, a);
  gfx_recorte_volta(antes);
}
// Casa (2026-12-27): G610, the four shapes with one language, as cwnDentro draws them: the white disc of the hero,
// the glass capsule that fills up, the white bar.
static void mnPlay(float cx, float cy, float d, float a) {
  if (d < 2) return;
  mnCor(cx - d * 0.5f, cy - d * 0.5f, d, d, d * 0.5f, NV_R_PLAY_DISCO, NV_R_PLAY_DISCO_A * a);
  mnIcone("play", cx + d * 0.034f, cy, d * 0.42f, NV_R_PLAY_TINTA, a);   // the full triangle of the cards
}
static void mnCapsula(float x, float y, float w, float h, float frac, float disco, float a) {
  int antes[5];
  if (a <= 0.004f || mnFora(mnR(x, y, w, h))) return;
  mnCor(x, y, w, h, h * 0.5f, NV_R_CAPSULA, NV_R_CAPSULA_A * a);
  gfx_recorte_dentro(mnR(x, y, h * disco + (w - h * disco) * frac, h), antes);
  mnCor(x, y, w, h, h * 0.5f, NV_R_CHEIO, NV_R_CHEIO_A * a);
  gfx_recorte_volta(antes);
  mnPlay(x + h * 0.5f, y + h * 0.5f, h * disco, a);
}
static void mnBarraCw(float x, float y, float w, float frac, float a) {
  mnCor(x, y, w, 6, 3, NV_R_CHEIO, NV_R_CHEIO_A * a);
  mnCor(x, y, fmaxf(w * frac, 6), 6, 3, NV_R_FOCO_R, NV_R_FOCO_G, NV_R_FOCO_B, a);
}
static void mnCwCarta(int f, int id, const char *ep, float frac, float x, float y, float w, float h, float r, float k, float a) {
  float disco = mnSuave((k - 0.35f) / 0.65f), ab = disco * a, base = y + h, tardi = mnSuave((k - 0.7f) / 0.3f) * a;
  char s[128], nome[64], fim[64], longa[64], riga[144];
  snprintf(s, sizeof s, "%s%s51 min", ep, ep[0] ? NV_R_SEP : "");
  snprintf(fim, sizeof fim, i18n("Termina às %s"), "00:40");
  snprintf(longa, sizeof longa, i18n("%d min restantes"), 51);
  if (ep[0]) snprintf(nome, sizeof nome, i18n("Episódio %d"), atoi(strchr(ep, 'E') + 1)); else nome[0] = 0;
  // Casa (2026-12-27): the measures of cwnDentro: one height, nothing changes size, the card opens sideways only.
  if (f == AJ_CW_VISUAL_LADO) {
    float px = x + 344, fch = (1 - mnSuave(k / 0.35f)) * a, cw = fminf(388, x + w - 28 - px), ch = fminf(48, cw);
    int antes[5];
    mnCor(x, y, w, h, r, 0.078f, 0.086f, 0.106f, a);
    mnImg(AJA_FUNDO, id, x, y, 320, h, r, a);
    if (k > 0.01f) gfx_rect(mnR(x + 320 - 110 * k, y, 110 * k + 1, h), 0, GFX_VEU_CSS, 0, 3, 1, 0, 0.078f, 0.086f, 0.106f, a * M.a);
    mnVeu(x, y, 320, h, r, 0.80f, 0.74f * fch);
    mnLogo(id, x + 24, base - 70, 272, 60, fch);
    mnCapsula(x + 12, base - 60, 296, 48, frac, 0, fch);
    mnTxt(s, 29, 0, x + 30, base - 54, fch);
    if (px >= x + w) return;
    gfx_recorte_dentro(mnR(x, y, w, h), antes);
    mnLogo(id, px, base - 114, 300, 48, a);
    mnTxt(nome[0] ? nome : fim, 29, 1, px, base - 108, tardi);
    if (ch > 2) mnCapsula(px, base - 42 - ch * 0.5f, cw, ch, frac, disco, a);   // it grows with the edge of the card, always whole
    gfx_recorte_volta(antes);
    gfx_recorte_dentro(mnR(x, y, w - 42, h), antes);
    snprintf(s, sizeof s, "%s%s%s", ep, ep[0] ? NV_R_SEP : "", longa);
    mnTxt(s, 29, 0, px + 66, base - 60, a);
    gfx_recorte_volta(antes);
    return;
  }
  mnImg(AJA_FUNDO, id, x, y, w, h, r, a);
  mnVeu(x, y, w, h, r, f == AJ_CW_VISUAL_GRANDE ? 0.70f : f == AJ_CW_VISUAL_ZOOM ? mnLerp(0.64f, 0.96f, k) : 0.80f, 0.76f * a);
  if (f == AJ_CW_VISUAL_VIDRO) {
    mnLogo(id, x + 24, base - 70, 272, 60, a);
    mnCapsula(x + 12, base - 60, w - 24, 48, frac, disco, a);
    if (k > 0.5f) snprintf(s, sizeof s, "%s%s%s", ep, ep[0] ? NV_R_SEP : "", longa);
    mnTxt(s, 29, 0, x + 30 + 48 * disco, base - 54, a);
  } else if (f == AJ_CW_VISUAL_GRANDE) {
    float bx = x + 24 + mnLarg(s, 24, 0) + 18;
    mnLogo(id, x + 24, base - 58, 300, 66, a);
    mnTxt(s, 24, 0, x + 24, base - 47, 0.92f * a);
    mnBarraCw(bx, base - 35, x + w - 24 - bx, frac, a);
    mnPlay(x + w - 56, base - 90, 64 * disco, a);
  } else {
    mnLogo(id, x + 24, base - mnLerp(38, 106, k), 272, 60, a);
    snprintf(riga, sizeof riga, "%s%s%s", ep[0] ? ep : longa, nome[0] ? NV_R_SEP : "", nome);
    mnTxt(riga, 29, 1, x + 24, base - 102, tardi);
    snprintf(riga, sizeof riga, "%s%s%s", ep[0] ? longa : "", ep[0] ? NV_R_SEP : "", fim);
    if (ep[0] && mnLarg(riga, 24, 0) > 352) snprintf(riga, sizeof riga, "51 min%s%s", NV_R_SEP, fim);
    mnTxt(riga, 24, 0, x + 24, base - 65, 0.85f * tardi);
    mnPlay(x + w - 56, base - 74, 64 * disco, a);
    mnBarraCw(x + 24, base - 24, w - 48, frac, a);
  }
}
static float mnContinuaDesl;   // how far the row has slid because its first card left
static void mnContinua(const MnH *h, float y, float foco, float a) {
  // closed width, height, open width, gap, radius: cwvMedida's
  static const float D[AJ_CW_VISUAL_N][5] = { { NV_NUV_CWR_W, NV_NUV_CWR_H, NV_NUV_CWR_AW, 24, 24 }, { NV_NUV_CWR_W, NV_NUV_CWR_H, NV_NUV_CWR_LADO_AW, 24, 24 },
                                 { NV_NUV_CWG_W, NV_NUV_CWG_H, NV_NUV_CWG_AW, 24, 24 }, { NV_NUV_CWR_W, NV_NUV_CWR_H, NV_NUV_CWR_AW, 24, 24 }, { 200, 300, 533, 25, 10 } };
  int f = h->cw < 0 || h->cw >= AJ_CW_VISUAL_N ? AJ_CW_VISUAL_OPERA : h->cw, i;
  const float *d = D[f];
  float x0 = mnFilaX0(h), x = x0 - (foco < 0 ? mnContinuaDesl : foco) * (d[0] + d[3]), ty = mnTitoloAlt(h);
  if (f == AJ_CW_VISUAL_OPERA) {
    MnH o = *h;
    mnSemZoom = 1; mnFila(&o, h->fila1, MN_R1, y, foco, a, 0); mnSemZoom = 0;
    { float w, ht, W, cx; mnCartazMedida(h, &w, &ht); W = ht * 16 / 9;
      cx = x0 - (foco < 0 ? 0 : foco) * (w + (mnCoe(h) ? 24 : h->opera ? 25 : 22));
      for (i = 0; i < 8; i++) {
        float e = foco < 0 ? 0 : fmaxf(0, 1 - fabsf(foco - i)), ab = mnCoe(h) || ajustes_expandir_poster() ? e * h->expande : 0, cw = mnLerp(w, W, ab);
        mnProgresso(cx, y + ty, cw, ht, ajustes_raio_poster_px(), mnFrac[i], a * (foco < 0 && h->opera && !mnCoe(h) ? 0.7f : 1));
        if (e > 0.01f) {
          mnTxt(MNT[i % MN_NT].serie ? "S1E4 · 51 min" : "51 min", 28, 1, cx, y + ty + ht + 18, e * a);
          mnCor(cx, y + ty + ht + 64, 460, 10, 5, 1, 1, 1, 0.40f * e * a); mnCor(cx, y + ty + ht + 90, 330, 10, 5, 1, 1, 1, 0.25f * e * a);
        }
        cx += cw + (mnCoe(h) ? 24 : h->opera ? 25 : 22);
      } }
    return;
  }
  mnTxt(h->fila1, mnCoe(h) ? NV_R_TXT_SECAO : 30, 1, x0, y, 0.95f * a);
  y += ty;
  for (i = 0; i < 8; i++) {
    float e = foco < 0 ? 0 : fmaxf(0, 1 - fabsf(foco - i)), k = mnSuave(e), w = mnLerp(d[0], d[2], k);
    int id = MN_R1[i];
    if (x < 1920 && x + w > 0) {   // Casa (2026-12-27): G610
      mnCwCarta(f, id, mnEp[i], mnFrac[i], x, y, w, d[1], d[4], k, a);
      if (e > 0.01f && ajustes_borda_foco()) mnAnel(x, y, w, d[1], d[4], 0, 4, 1, 1, 1, e * a);   // touching the card
    }
    x += w + d[3];
  }
}
static float mnFilaAlta(const MnH *h, int cw) {   // from the title of a row to the title of the next
  float w, ht;
  mnCartazMedida(h, &w, &ht);
  if (cw >= 0 && cw != AJ_CW_VISUAL_OPERA) return mnTitoloAlt(h) + (cw == AJ_CW_VISUAL_GRANDE ? NV_NUV_CWG_H : NV_NUV_CWR_H) + (mnCoe(h) ? 42 : 52);
  return mnTitoloAlt(h) + ht + (cw == AJ_CW_VISUAL_OPERA ? 124 : 0) + (ajustes_titulos_cartaz() && !h->opera ? 44 : 0) + (mnCoe(h) ? 42 : 48);
}
static void mnHome(const MnH *h) {
  float y, alt = mnFilaAlta(h, h->cw), f2;
  int coe = mnCoe(h), taglio, antes[5];
  mnFundo(h);
  // Coherent home: the row that leaves goes behind the low highlight; with AJ_SCORRI_PRIMA nothing covers it.
  y = mnLinha(h) - (coe ? h->riga * alt : 0);
  taglio = coe && h->riga > 0.001f && h->scorri != AJ_SCORRI_PRIMA;
  if (!coe || h->cheia) mnHero(h);   // whole screen: the first row lies on the cover
  if (taglio) gfx_recorte_dentro(mnR(0, 124 - mnSobeBarra(h) + 346, 1920, 1080), antes);
  if (h->cw >= 0) mnContinua(h, y, h->riga > 0.5f ? -1 : h->foco, taglio ? 1 - mnSuave(h->riga * 1.8f) : 1);
  else { MnH g = *h; g.riga = 0; mnFila(&g, h->fila1, MN_R1, y, h->riga > 0.5f ? -1 : h->foco, taglio ? 1 - mnSuave(h->riga * 1.8f) : 1, 0); }
  f2 = coe && h->riga > 0.5f ? h->foco : -1;
  mnFila(h, h->fila2, MN_R2, y + alt, f2, 1, 0);
  if (coe && h->riga > 0.3f) mnFila(h, "Populares", MN_R1, y + alt + mnFilaAlta(h, -1), -1, 1, 0);
  if (taglio) gfx_recorte_volta(antes);
  if (coe && !h->cheia) mnHero(h);
  mnBarra(h, h->barra ? 1 : 0);
}

// --- the scenes: the home ------------------------------------------------------------------
// A row the layout in use turns off is shown on the layout where it works: only the copy of the demonstration changes.
static void mnForca(int op, int v) { if (demoLig && SDL_ThreadID() == demoFio) valor[op] = v; }
// The highlight shows the title under the focus (or stays, with "the highlight does not follow").
static void mnSegue(MnH *h, float p, int segue) {
  int a = (int)p, b = a + 1;
  h->t0 = h->t1 = mnTitDe(26); h->mix = 0;
  if (!segue) return;
  h->t0 = mnTitDe(MN_R1[a]); h->t1 = mnTitDe(MN_R1[b]); h->mix = p - (float)a;
  if (p > 2.0f) { h->t0 = h->t1 = mnTitDe(MN_R1[2]); h->mix = 0; }
}
static void mnPilula(const char *s, float x, float y, float px, float a) {
  float w = mnLarg(s, px, 1) + px * 1.3f;
  mnCor(x, y, w, px * 1.8f, px * 0.9f, 0.08f, 0.085f, 0.10f, 0.86f * a);
  mnTxt(s, px, 1, x + px * 0.65f, y + px * 0.3f, a);
}
static int mnCanaisPil;   // Casa (2026-12-29): 1 = the compact row, logo and name
static void mnCanais(const MnH *h, float y, float a) {   // live channels: wide cards with the programme that is on
  static const int V[6] = { 14, 22, 37, 1, 9, 28 };
  static const char *const N[6] = { "Rai 1", "La7", "Nove", "Rai 2", "TV8", "Rai 3" };
  int i;
  float x = mnFilaX0(h);
  mnTxt("Canais ao vivo", mnCoe(h) ? NV_R_TXT_SECAO : 30, 1, x, y, 0.95f * a);
  y += mnTitoloAlt(h) - 48;
  for (i = 0; i < 6 && mnCanaisPil; i++, x += 374) {
    mnCor(x, y + 48, 350, 80, 40, 1, 1, 1, 0.12f * a);
    mnImg(AJA_FUNDO, V[i], x + 22, y + 64, 84, 48, 10, a);
    mnTxt(N[i], 34, 1, x + 126, y + 66, a);
  }
  for (i = 0; i < 6 && !mnCanaisPil; i++, x += 344) {
    mnImg(AJA_FUNDO, V[i], x, y + 48, 320, 180, 18, a);
    mnVeu(x, y + 48, 320, 180, 18, 0.6f, 0.8f * a);
    mnTxt(N[i], 28, 1, x + 20, y + 48 + 126, a);
    mnCor(x + 20, y + 48 + 164, 280, 5, 2.5f, 1, 1, 1, 0.3f * a); mnCor(x + 20, y + 48 + 164, 60 + 34 * i, 5, 2.5f, 0.9f, 0.04f, 0.08f, a);
  }
}
static void mnServicos(const MnH *h, float y, float a) {   // one folder per streaming service
  static const char *const N[6] = { "Netflix", "Prime Video", "Disney+", "HBO Max", "Apple TV", "Now" };
  static const float K[6][3] = { { 0.55f, 0.03f, 0.06f }, { 0.03f, 0.35f, 0.56f }, { 0.05f, 0.12f, 0.42f }, { 0.28f, 0.10f, 0.50f }, { 0.16f, 0.16f, 0.18f }, { 0.04f, 0.38f, 0.36f } };
  int i;
  float x = mnFilaX0(h);
  mnTxt("Populares", mnCoe(h) ? NV_R_TXT_SECAO : 30, 1, x, y, 0.95f * a);
  y += mnTitoloAlt(h) - 48;
  for (i = 0; i < 6; i++, x += 344) {
    mnCor(x, y + 48, 320, 180, 18, K[i][0], K[i][1], K[i][2], a);
    mnTxt(N[i], 36, 1, x + 160 - mnLarg(N[i], 36, 1) * 0.5f, y + 48 + 68, a);
  }
}
// The Android TV home, outside the app: with the option on it has a row of ours.
static void mnTelaTv(float k) {
  static const float K[7][3] = { { 0.898f, 0.035f, 0.078f }, { 0.12f, 0.40f, 0.75f }, { 0.16f, 0.16f, 0.18f }, { 0.55f, 0.20f, 0.10f }, { 0.10f, 0.42f, 0.30f }, { 0.35f, 0.20f, 0.55f }, { 0.20f, 0.22f, 0.26f } };
  int i;
  mnCam(960, 540, 1);
  mnCor(0, 0, 1920, 1080, 0, 0.070f, 0.075f, 0.095f, 1);
  mnTxt("21:07", 40, 1, 1700, 70, 0.9f);
  mnTxt("Android TV", 40, 1, 104, 70, 0.9f);
  for (i = 0; i < 7; i++) {
    mnCor(104 + i * 252, 200, 228, 128, 18, K[i][0], K[i][1], K[i][2], 1);
    if (!i) mnTxt("Nuviofy", 40, 1, 104 + 114 - mnLarg("Nuviofy", 40, 1) * 0.5f, 238, 1);
  }
  if (k > 0.01f) {
    mnTxt("Nuviofy", 34, 1, 104, 420 + 40 * (1 - k), k);
    mnTxt("Continuar assistindo", 30, 0, 104 + mnLarg("Nuviofy", 34, 1) + 24, 423 + 40 * (1 - k), 0.7f * k);
    for (i = 0; i < 5; i++) {
      float x = 104 + i * 424, y = 480 + 40 * (1 - k);
      mnImg(AJA_FUNDO, MN_R1[i], x, y, 400, 225, 18, k);
      mnVeu(x, y, 400, 225, 18, 0.6f, 0.75f * k);
      mnLogo(MN_R1[i], x + 22, y + 192, 220, 74, k);
      mnProgresso(x, y, 400, 225, 18, mnFrac[i], k);
    }
    mnMarca(92, 408, 1760, 312, 24);
  }
  for (i = 0; i < 5; i++) mnCor(104 + i * 424, 480 + 320 * k, 400, 225, 18, 0.14f, 0.15f, 0.18f, 1);
}
static int mnCenaHome(int op) {
  MnH h;
  float p = mnPassos(), ida = mnIdaVolta(), y;
  int nuv = 0;
  // Casa (2026-12-27): only without the coherent highlight Essential is still the home of its old miniature.
  if (op == AJ_HOME_LAYOUT && !ajustes_home_nuviofy() && !ajustes_hero_coerente()) {
    AjMini o = ajMiniPadrao();
    o.lay = ajustes_home_layout();
    ajMiniHome(o, C.x, C.y, C.w);
    gfx_recorte(C.x, C.y, C.w, C.h);
    return 1;
  }
  // Casa (2026-12-27): Essential shows itself; without the coherent highlight (or on the phone) its rows are shown on Nuviofy.
  if (op != AJ_HOME_LAYOUT && !ajustes_home_nuviofy() && !ajustes_hero_coerente() && (op != AJ_HERO || telefoneui_ativo())) { mnForca(AJ_HOME_LAYOUT, HOME_LAYOUT_NUVIOFY); if (op != AJ_HERO_ESTILO) mnForca(AJ_HERO_ESTILO, 0); }
  switch (op) {   // off on the Opera home
    case AJ_HERO_ESTILO: case AJ_HERO_TRANSICAO: case AJ_TITULOS_CARTAZ: case AJ_EXPANDIR: case AJ_EXPANDIR_ATRASO: case AJ_CW_VISUAL:
      mnForca(AJ_HOME_LAYOUT, HOME_LAYOUT_NUVIOFY); nuv = 1; break;
    case AJ_CW_FORMA_OPERA: mnForca(AJ_HOME_LAYOUT, HOME_LAYOUT_OPERA); break;
    default: break;
  }
  if (op == AJ_HERO_SCORRI || op == AJ_CARTAZ_FOCO) mnForca(AJ_HERO_ESTILO, 0);
  { int apre = op == AJ_EXPANDIR || op == AJ_EXPANDIR_ZOOM || op == AJ_EXPANDIR_ATRASO, spento = !ajustes_hero_ligado();
    if (op != AJ_HERO && !apre) mnForca(AJ_HERO, 0);
    if (op == AJ_EXPANDIR && ajustes_hero_coerente()) mnForca(AJ_HERO, 1);   // that row rules only without the coherent highlight
    if (op == AJ_EXPANDIR_ZOOM || op == AJ_EXPANDIR_ATRASO) {
      if (!spento && ajustes_hero_coerente() && (op == AJ_EXPANDIR_ZOOM || ajustes_cartaz_foco() == AJ_FOCO_CRESCE)) mnForca(AJ_CARTAZ_FOCO, AJ_FOCO_LARGA);
      mnForca(AJ_EXPANDIR, 0);
    } }
  if (op == AJ_EXPANDIR_ATRASO) mnForca(AJ_EXPANDIR_ZOOM, 1);
  if (op == AJ_RELOGIO_12H || op == AJ_RELOGIO_DATA) mnForca(AJ_RELOGIO, 0);
  if (op == AJ_HERO_SINOPSE_TAM || op == AJ_HERO_SINOPSE) mnForca(AJ_HERO_TAMANHO, 0);
  if (op == AJ_HERO_SINOPSE_TAM || op == AJ_HERO_TAMANHO) mnForca(AJ_HERO_SINOPSE, 0);
  mnEstado(&h);
  if (nuv) h.opera = 0;
  memset(&mnPeca, 0, sizeof mnPeca);
  mnCam(960, 540, 1);
  if (ajustes_cw_ligado()) h.cw = ajustes_cw_visual();
  switch (op) {
    case AJ_HERO_SCORRI: {   // the cover, the first row, the second one; then back
      float giu = mnVai(0.35f, 0.8f), su = 1 - mnVai(3.15f, 3.55f), apre = mnVai(1.55f, 1.9f) * (1 - mnVai(3.0f, 3.2f));
      h.scorri = mnVi(op); h.cw = -1; h.fila1 = "Em alta"; h.fila2 = "Filmes";
      h.rol = giu * su; h.riga = mnVai(1.2f, 1.6f) * su;
      h.foco = h.rol > 0.5f ? 0 : -1; h.expande = h.riga > 0.5f ? apre : giu;
      h.t0 = mnTitDe(MN_R1[0]); h.t1 = mnTitDe(MN_R2[0]); h.mix = h.riga;
      mnHome(&h);
      return 1; }
    case AJ_CARTAZ_FOCO:   // the low highlight and the first row, where the focus walks
      h.cf = mnVi(op); h.cw = -1; h.fila1 = "Em alta"; h.fila2 = "Filmes";
      h.rol = 1; h.foco = p; mnSegue(&h, p, 1);
      mnCam(800, 540, 1.2f);
      mnHome(&h);
      return 1;
    case AJ_HOME_LAYOUT: case AJ_HERO: case AJ_HERO_ESTILO: case AJ_BARRA_TOPO: case AJ_BARRA_ESSENCIAL: case AJ_OPERA_CHEIA:
      if (op == AJ_HERO_ESTILO) h.est = mnVi(op);
      if (op == AJ_OPERA_CHEIA) { h.cheia = mnVi(op) == 0; ida = 0; }   // Casa (2026-12-29)
      if (op == AJ_BARRA_TOPO || op == AJ_BARRA_ESSENCIAL) ida = 0;
      h.rol = h.hero ? ida : 1;
      if (ida > 0.5f || !h.hero) h.foco = h.hero ? 0 : p;
      if (mnCoe(&h) && h.foco >= 0) h.t0 = h.t1 = mnTitDe(MN_R1[0]);
      mnHome(&h);
      return 1;
    case AJ_HERO_PARADO: case AJ_HERO_CW:
      h.rol = 1; h.foco = p; h.est = h.opera ? 0 : h.est;
      if (op == AJ_HERO_CW) { mnSegue(&h, p, ajustes_hero_cw()); if (h.cw < 0) h.cw = ajustes_home_opera() ? AJ_CW_VISUAL_OPERA : ajustes_cw_visual(); }
      else { mnSegue(&h, p, mnVi(op) != 0); h.cw = -1; h.fila1 = "Em alta"; h.fila2 = "Populares"; }
      mnHome(&h);
      return 1;
    case AJ_HERO_TRANSICAO:
      h.est = 1; h.desliza = mnVi(op) == 0;
      { float a = mnVai(0.5f, 1.2f), b = mnVai(2.4f, 3.1f);
        h.t0 = b > 0 ? 1 : 0; h.t1 = b > 0 ? 0 : 1; h.mix = b > 0 ? b : a; }
      mnHome(&h);
      return 1;
    case AJ_FUNDO_NUV:
      h.rol = 1; h.foco = p; h.cw = -1; h.fila1 = "Em alta"; h.fila2 = "Populares";
      mnSegue(&h, p, 1);
      mnHome(&h);
      return 1;
    case AJ_HERO_NOTAS: case AJ_HERO_ANO: case AJ_HERO_DURACAO: case AJ_HERO_GENERO: case AJ_HERO_SINOPSE: case AJ_HERO_SINOPSE_TAM: case AJ_HERO_TAMANHO: {
      int sin = op == AJ_HERO_SINOPSE || op == AJ_HERO_SINOPSE_TAM;
      float z = op == AJ_HERO_TAMANHO ? 1.55f : sin ? 1.8f : 2.2f;
      h.est = 0; h.marca = op;
      if (op == AJ_HERO_SINOPSE_TAM) {   // Casa (2026-12-27): the plot of the highlight has one size now: the change shows on the title page
        float gp = ajustes_sinopse_tamanho() ? 36 : 29;
        mnCam(720, 640, 1.4f);
        mnImg(AJA_FUNDO, 33, 0, 0, 1920, 1080, 0, 1);
        mnSombraLado(0, 0, 1920, 1080, 0, 0.85f); mnVeu(0, 0, 1920, 1080, 0, 0.8f, 0.7f);
        mnLogo(33, 104, 520, 620, 180, 1);
        h.marca = -1; mnDati(&h, &MNT[1], 104, 552, 29, 1);
        mnBloco(MN_TRAMA, gp, 104, 612, 860, gp * 1.4f, 4, 0.9f);
        mnMarca(90, 602, 888, gp * 1.4f * (gp > 30 ? 3 : 2) + 24, 14);
        return 1;
      }
      if (op == AJ_HERO_TAMANHO) mnCam(0, 560, z); else mnCam(h.cheia ? 504 : 560, (sin ? 700 : 655) + (h.cheia ? 38 : 0), z);   // the whole-screen text starts further left and lower
      mnHome(&h);
      mnMarca(mnPeca.x, mnPeca.y, mnPeca.w, mnPeca.h, 14);
      return 1; }
    case AJ_CARTAZ_TAM: case AJ_TITULOS_CARTAZ: case AJ_RAIO_DP: case AJ_BORDA_FOCO: case AJ_EXPANDIR: case AJ_EXPANDIR_ZOOM: case AJ_EXPANDIR_ATRASO: case AJ_SELO_VISTO: {
      float z = op == AJ_CARTAZ_TAM ? 1.25f : op == AJ_TITULOS_CARTAZ ? 1.7f : op == AJ_RAIO_DP || op == AJ_SELO_VISTO ? 2.4f : 1.8f, w, ht;
      mnCartazMedida(&h, &w, &ht);
      h.rol = 1; h.foco = op == AJ_SELO_VISTO ? -1 : op == AJ_RAIO_DP ? 0 : p; h.cw = -1; h.fila1 = "Em alta"; h.fila2 = "Populares";
      mnSegue(&h, h.foco < 0 ? 0 : p, h.foco >= 0 && op != AJ_RAIO_DP);
      if (op == AJ_EXPANDIR_ATRASO) {   // the wait, shortened to fit: 10 s last 1.6 s here
        h.foco = 0; h.expande = mnVai(0.5f + mnV(op) * 0.16f, 0.9f + mnV(op) * 0.16f) * (1 - mnVai(3.1f, 3.5f));
      }
      if (op == AJ_SELO_VISTO) h.foco = 0;
      { MnH g = h;
        mnFundo(&g);
        mnCam(0, 0, 1);
        y = mnLinha(&h);
        mnCam(z > 2 ? 400 : 560, y + mnTitoloAlt(&h) + ht * 0.5f + (op == AJ_CARTAZ_TAM ? 60 : 0), z);
        mnHero(&g);
        mnFila(&g, g.fila1, MN_R1, y, op == AJ_SELO_VISTO ? -1 : g.foco, 1, op == AJ_SELO_VISTO ? 2 : 0);
        mnFila(&g, g.fila2, MN_R2, y + mnFilaAlta(&g, -1), -1, 1, 0); }
      if (op == AJ_EXPANDIR_ATRASO && mnV(op) > 0.5f) {
        char b[16]; int s;
        float k = (mnFase() - 0.5f) / (mnV(op) * 0.16f);
        s = (int)ceilf((float)mnVi(op) * (1 - (k < 0 ? 0 : k > 1 ? 1 : k)));
        if (s > 0) { snprintf(b, sizeof b, "%d s", s); mnPilula(b, mnFilaX0(&h) + 20, y + mnTitoloAlt(&h) + 20, 30, 1); }
      }
      return 1; }
    case AJ_CW_LIGADO:
      h.rol = 1; h.foco = -1;
      if (h.cw < 0) { h.fila1 = "Em alta"; h.fila2 = "Populares"; }
      mnCam(960, 640, 1.2f);
      mnHome(&h);
      if (h.cw >= 0) { float w, ht; mnCartazMedida(&h, &w, &ht); mnMarca(mnFilaX0(&h) - 20, mnLinha(&h) - 14, 1200, mnTitoloAlt(&h) + (h.cw == AJ_CW_VISUAL_OPERA ? ht : h.cw == AJ_CW_VISUAL_GRANDE ? 207 : 180) + 40, 20); }
      return 1;
    case AJ_CW_VISUAL: case AJ_CW_FORMA_OPERA:
      h.rol = 1; h.foco = p; h.cw = mnVi(op); h.opera = op == AJ_CW_FORMA_OPERA; h.est = h.opera ? 0 : h.est;
      mnSegue(&h, p, 1);
      mnCam(0, 620, 1.45f);
      mnHome(&h);
      return 1;
    case AJ_CW_PROXIMO: {   // the episode ends: the next one takes its place, or the card leaves
      float fim = mnVai(0.5f, 1.3f), troca = mnVai(1.4f, 1.9f) * (1 - mnVai(3.2f, 3.55f)), f0 = mnFrac[0], fy;
      const char *e0 = mnEp[0];
      int prox = mnLiga(op);
      h.rol = 1; h.cw = AJ_CW_VISUAL_VIDRO; h.foco = -1;
      mnCam(0, 620, 1.75f);
      mnFundo(&h); mnHero(&h); fy = mnLinha(&h);
      if (prox && troca > 0.5f) mnEp[0] = "S1E5";
      mnFrac[0] = prox && troca > 0.5f ? 0 : f0 + (1 - f0) * (troca > 0 && !prox ? 1 : fim);
      if (prox) mnContinua(&h, fy, -1, 1);
      else { MnH g = h; g.foco = troca; g.fila1 = h.fila1; mnContinuaDesl = troca; mnContinua(&g, fy, -1, 1); mnContinuaDesl = 0; }
      mnFrac[0] = f0; mnEp[0] = e0;
      if (prox) mnMarca(mnFilaX0(&h) - 4, fy + mnTitoloAlt(&h) - 4, 328, 188, 24);   // Casa (2026-12-27): the capsule says which episode
      mnFila(&h, h.fila2, MN_R2, fy + mnTitoloAlt(&h) + 180 + 60, -1, 1, 0);
      return 1; }
    case AJ_CANAIS_FORMA:   // Casa (2026-12-29): the same row, as it is chosen
    case AJ_BIB_HOME: case AJ_CANAIS_HOME: case AJ_POPULARES: {
      const int forma = op == AJ_CANAIS_FORMA;
      float k = forma || mnLiga(op) ? 1 : 0, alt, w, ht, fy;
      h.rol = 1; h.foco = -1; h.cw = AJ_CW_VISUAL_VIDRO; h.est = h.opera ? 0 : h.est;
      if (h.est) h.est = 0;
      mnCam(960, 720, 1.15f);
      mnFundo(&h); fy = mnHero(&h);
      mnCartazMedida(&h, &w, &ht);
      mnContinua(&h, fy, -1, 1);
      fy += mnTitoloAlt(&h) + 180 + 52;
      mnCanaisPil = forma && mnVi(op) == 1;
      alt = mnTitoloAlt(&h) + (op == AJ_BIB_HOME ? ht : mnCanaisPil ? 80 : 180) + 48;
      if (k > 0) {
        if (op == AJ_BIB_HOME) mnFila(&h, "Biblioteca", MN_R2, fy, -1, 1, 0);
        else if (op == AJ_CANAIS_HOME || forma) mnCanais(&h, fy, 1);
        else mnServicos(&h, fy, 1);
        mnMarca(mnFilaX0(&h) - 18, fy - 12, 1770, alt - 18, 22);
        fy += alt;
      }
      mnFila(&h, "Em alta", MN_R1, fy, -1, 1, 0);
      mnBarra(&h, h.barra ? 1 : 0);
      return 1; }
    case AJ_CANAL_TV: mnTelaTv(mnLiga(op) ? 1 : 0); return 1;
    case AJ_RELOGIO: case AJ_RELOGIO_12H: case AJ_RELOGIO_DATA:
      mnCam(1920, 0, 2.2f);
      mnHome(&h);
      if (ajustes_relogio_ligado()) mnMarca(mnHora.x, mnHora.y, mnHora.w, mnHora.h, mnHora.h * 0.5f);
      return 1;
    default: break;
  }
  return 0;
}

// --- the glass: the real material over a picture that moves -----------------------------------------
static int mnCenaVidro(int op) {
  float d = C.red ? 0 : 120.0f * sinf(C.t * 6.2831853f / MN_PER);
  static const char *const B[3] = { "Reproduzir", "Fontes", "Detalhes" };
  int i, foco = C.red ? 0 : (int)(mnFase() / 1.2f) % 3;
  GfxRect q;
  switch (op) {
    case AJ_VIDRO: case AJ_VIDRO_ESTILO: case AJ_VIDRO_BOLHA: case AJ_VIDRO_CONTORNO: case AJ_VIDRO_FOSCO: case AJ_VIDRO_OPAC: case AJ_VIDRO_QUALIDADE: break;
    default: return 0;
  }
  if (op != AJ_VIDRO && ajustes_vidro() == 0) mnForca(AJ_VIDRO, 0);
  mnCam(960, 540, 1);
  mnImg(AJA_FUNDO, 13, -160 + d, -90, 2240, 1260, 0, 1);
  gfx_vidro_sujar();
  q = mnR(440, 90, 1040, 120);
  gfx_chrome(q, 0.5f, C.a);
  q = mnR(1560, 90, 120, 120);
  gfx_chrome(q, 0.5f, C.a);
  q = mnR(440, 320, 1040, 590);
  gfx_vidro_ou_solido(q, 56.0f / 590.0f, GFX_VIDRO_DENS, C.a, 0.10f, 0.105f, 0.125f, 1);
  for (i = 0; i < 3; i++) {
    q = mnR(500, 520 + 122 * i, 920, 104);
    gfx_vidro_sombra(q, 0.5f, C.a);   // as every button does: it is what hands the body to the new glass (lgCorpo)
    gfx_vidro_painel(q, 0.5f, 0.5f, C.a);
    if (i == foco) gfx_vidro_pilula_cheia(q, 0.5f, 1, C.a);
  }
  mnIcone("aj_search", 520, 150, 44, 1, 1, 1, 0.9f);
  mnTxt("Início", 46, 1, 600, 122, 1); mnTxt("Filmes", 46, 0, 820, 122, 0.75f); mnTxt("Séries", 46, 0, 1050, 122, 0.75f);
  mnIcone("aj_settings-2", 1620, 150, 48, 1, 1, 1, 0.9f);
  mnTxt("Project Hail Mary", 64, 1, 510, 372, 1);
  for (i = 0; i < 3; i++) {
    int t = i == foco ? gfx_vidro_tinta(1) : 245;
    mnTxtRGB(B[i], 48, 1, 560, 542 + 122 * i, 0, t, t, t, 1);
  }
  return 1;
}

// --- the player and the subtitles ----------------------------------------------------------------
static void mnVideo(int arte, float zoom, float escuro) {   // a film that plays: a slow push of the camera
  float z = C.red ? 1.04f : 1.04f + 0.03f * sinf(C.t * 6.2831853f / MN_PER), w = 1920 * z * zoom, h = 1080 * z * zoom;
  mnImg(AJA_FUNDO, arte, 960 - w * 0.5f, 540 - h * 0.5f, w, h, 0, 1);
  if (escuro > 0) mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, escuro);
}
static void mnControles(float frac, float a) {   // Netflix style: title at the top, bar at the bottom, buttons in the middle
  mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.34f * a);
  mnCor(104, 890, 1712, 12, 6, 1, 1, 1, 0.30f * a);
  mnCor(104, 890, 1712 * frac, 12, 6, 0.95f, 0.95f, 0.95f, a);
  mnCor(104 + 1712 * frac - 22, 879, 44, 34, 17, 1, 1, 1, a);
  mnTxt("1:02:14", 32, 1, 104, 926, a);
  mnTxt("-56:30", 32, 1, 1816 - mnLarg("-56:30", 32, 1), 926, a);
  mnCor(880, 460, 160, 160, 80, 0.12f, 0.125f, 0.14f, 0.85f * a); mnIcone("aj_pause", 960, 540, 66, 1, 1, 1, a);
  mnCor(650, 480, 120, 120, 60, 0.12f, 0.125f, 0.14f, 0.75f * a); mnIcone("nf_back10", 710, 540, 62, 1, 1, 1, a);
  mnCor(1150, 480, 120, 120, 60, 0.12f, 0.125f, 0.14f, 0.75f * a); mnIcone("nf_fwd10", 1210, 540, 62, 1, 1, 1, a);
}
static void mnFormatos(int m, float x, float y, float a) {   // the format badges beside the player's title
  static const char *const T[3] = { "4K", "HDR10", "Dolby Atmos" };
  int i;
  if (m == 0) { mnTxt("4K · HDR10 · Dolby Atmos", 32, 0, x, y, 0.85f * a); return; }
  for (i = 0; i < 3; i++) {
    float w = mnLarg(T[i], 28, 1) + (m == 2 ? 0 : 36);
    if (m == 1) { mnCor(x, y - 6, w, 50, 25, 1, 1, 1, 0.20f * a); mnTxt(T[i], 28, 1, x + 18, y + 2, a); }
    else if (m == 3) { mnCor(x, y - 6, w, 50, 10, 0.95f, 0.95f, 0.95f, a); mnTxtRGB(T[i], 28, 1, x + 18, y + 2, 0, 18, 18, 22, a); }
    else mnTxt(T[i], 30, 1, x, y, a);
    x += w + (m == 2 ? 34 : 16);
  }
}
static int mnCenaPlayer(int op) {
  float ida = mnIdaVolta();
  char fim[80];
  snprintf(fim, sizeof fim, i18n("Termina às %s"), "22:04");
  mnCam(960, 540, 1);
  switch (op) {
    case AJ_RELOGIO_PLAYER: {   // the controls leave: the clock stays, or leaves with them
      float a = 1 - ida, r = mnLiga(op) ? 1 : a, w = mnLarg("21:07", 44, 1);
      mnCam(1920, 0, 1.35f);
      mnVideo(33, 1, 0);
      mnControles(0.52f, a);
      mnTxt("The Day of the Jackal", 46, 1, 520, 66, a);
      mnTxt("21:07", 44, 1, 1816 - w, 62, r);
      mnTxt(fim, 30, 0, 1816 - mnLarg(fim, 30, 0), 120, 0.8f * r);
      if (mnLiga(op)) mnMarca(1816 - 320, 46, 344, 126, 20);
      return 1; }
    case AJ_RELOGIO_TAM: case AJ_RELOGIO_OPAC: {   // Casa (2026-12-29): the film with the clock alone over it, as it is chosen
      const float e = ajustes_relogio_player_escala(), o = ajustes_relogio_player_opacidade();
      const float h = 60 * e, px = 30 * e, w = mnLarg("21:07", px, 1) + mnLarg(fim, px, 0) + 76 * e;
      mnCam(1920, 0, 2.2f);
      mnVideo(33, 1, 0);
      mnCor(1856 - w, 48, w, h, h * 0.5f, 0.10f, 0.11f, 0.13f, 0.72f * o);
      mnTxt(fim, px, 0, 1856 - w + 24 * e, 48 + 11 * e, 0.85f * o);
      mnTxt("21:07", px, 1, 1856 - 24 * e - mnLarg("21:07", px, 1), 48 + 11 * e, o);
      return 1; }
    case AJ_PLR_FORMATO: case AJ_PLR_FORMATO_POS: {
      int m = mnVi(AJ_PLR_FORMATO), pos = mnVi(AJ_PLR_FORMATO_POS);
      if (op == AJ_PLR_FORMATO_POS && m == 4) m = 1;
      mnCam(0, op == AJ_PLR_FORMATO ? 0 : 540, op == AJ_PLR_FORMATO ? 1.9f : 1);
      mnVideo(33, 1, 0);
      mnControles(0.52f, 1);
      mnTxt("The Day of the Jackal", op == AJ_PLR_FORMATO ? 46 : 52, 1, 104, 66, 1);
      mnTxt("S1 E4 · 2024", 32, 0, 104, 132, 0.85f);
      if (m != 4) {
        float x = 104, y = 190;
        if (op == AJ_PLR_FORMATO_POS && pos == 1) { x = 104; y = 820; }
        mnFormatos(m, x, y, 1);
        mnMarca(x - 18, y - 18, 560, 76, 18);
      }
      return 1; }
    case AJ_BRILHO_PLAYER: {
      static const float G[4] = { 1.0f, 0.8f, 0.65f, 0.5f };   // the texts on the player, not the picture
      float g = G[ajustes_brilho_player()];
      mnVideo(33, 1, 0);
      gfx_osd_mult = g;
      mnControles(0.52f, 1);
      mnTxt("The Day of the Jackal", 56, 1, 104, 66, 1);
      mnTxt("21:07", 48, 1, 1816 - mnLarg("21:07", 48, 1), 66, 1);
      gfx_osd_mult = 1.0f;
      return 1; }
    case AJ_SAIDA_PLAYER: {   // leaving halfway: the picture shrinks to the corner of the home, or the title page is there
      int casa = mnLiga(op);
      float k = ida, w = mnLerp(1920, 420, k), hh = w * 9 / 16, x, y;
      MnH h;
      if (casa) {
        mnForca(AJ_HOME_LAYOUT, ajustes_home_nuviofy() || ajustes_hero_coerente() ? valor[AJ_HOME_LAYOUT] : HOME_LAYOUT_NUVIOFY);
        mnEstado(&h); h.rol = 1; h.foco = 0; h.cw = AJ_CW_VISUAL_VIDRO; h.t0 = h.t1 = 1; mnHome(&h);
        x = mnLerp(0, 1440, k); y = mnLerp(0, 780, k);
        mnImg(AJA_FUNDO, 33, x, y, w, hh, 28 * k, 1);
        mnAnel(x, y, w, hh, 28 * k, 0, 4, 1, 1, 1, 0.9f * k);
        if (k > 0.5f) { mnCor(x + 24, y + hh - 34, w - 48, 8, 4, 1, 1, 1, 0.35f * k); mnCor(x + 24, y + hh - 34, (w - 48) * 0.52f, 8, 4, 0.898f, 0.035f, 0.078f, k); }
      } else {
        mnImg(AJA_FUNDO, 33, 0, 0, 1920, 1080, 0, 1);
        mnSombraLado(0, 0, 1920, 1080, 0, 0.85f * k);
        mnVeu(0, 0, 1920, 1080, 0, 0.8f, 0.7f * k);
        mnLogo(33, 104, 560, 760, 220, k);
        // Casa (2026-12-27): word by word, the joined line is no key of the table.
        { char gen[96]; snprintf(gen, sizeof gen, "%s • %s • 2024", i18n("Série"), i18n("Suspense")); mnTxt(gen, 34, 0, 104, 590, 0.9f * k); }
        mnBloco(MN_TRAMA, 32, 104, 650, 860, 46, 3, 0.9f * k);
        mnCor(104, 820, 260, 84, 42, 0.95f, 0.95f, 0.94f, k); mnTxtRGB("Retomar", 34, 1, 104 + 130 - mnLarg("Retomar", 34, 1) * 0.5f, 842, 0, 20, 20, 24, k);
      }
      if (k < 0.99f) mnTxt("The Day of the Jackal", 52, 1, 104, 66, 1 - mnSuave(k * 2));
      return 1; }
    case AJ_PROXIMO_CONTAGEM: {   // the card of the next episode, with the seconds of the choice running out
      float seg = mnV(op), f = C.red ? 0.4f : (mnFase() - 0.3f) / (MN_PER - 0.7f), falta;
      char b[24];
      f = f < 0 ? 0 : f > 1 ? 1 : f;
      falta = ceilf(seg * (1 - f));
      mnCam(1920, 1080, 1.5f);
      mnVideo(33, 1, 0.12f);
      mnCor(1130, 640, 690, 340, 32, 0.09f, 0.095f, 0.11f, 0.94f);
      mnTxt("Próximo episódio", 32, 0, 1170, 672, 0.75f);
      mnTxt("S1 E5", 52, 1, 1170, 722, 1);
      snprintf(b, sizeof b, "%d s", (int)falta);
      mnTxt(b, 74, 1, 1780 - mnLarg(b, 74, 1), 700, 1);
      mnCor(1170, 850, 610, 84, 42, 0.30f, 0.31f, 0.33f, 1);
      { int antes[5]; gfx_recorte_dentro(mnR(1170, 850, 610 * f, 84), antes);
        mnCor(1170, 850, 610, 84, 42, 0.95f, 0.95f, 0.94f, 1); gfx_recorte_volta(antes); }
      mnTxtRGB("Reproduzir", 34, 1, 1475 - mnLarg("Reproduzir", 34, 1) * 0.5f, 872, 0, f > 0.55f ? 20 : 245, f > 0.55f ? 20 : 245, f > 0.55f ? 24 : 247, 1);
      return 1; }
    default: return 0;
  }
}
// One line of subtitle with the style of the settings, centred on 960; returns the top of what it drew.
static float mnLegLinhas(const VideoLegendaEstilo *e, const char *const *linhas, int n, float base, float a) {
  static const int RGB[VIDEO_LEG_NCORES][3] = { { 255, 255, 255 }, { 255, 222, 48 }, { 64, 224, 112 }, { 78, 156, 255 }, { 255, 80, 80 }, { 20, 20, 20 } };
  int i, c = e->cor >= 0 && e->cor < VIDEO_LEG_NCORES ? e->cor : 0, fam = e->familia >= 0 && e->familia < TXT_FAMILIA_N ? e->familia : 0;
  float px = (float)(e->tamanho > 0 ? e->tamanho : 120) * 0.4f, lh = px * 1.32f, f, ma = 0, y0 = base - lh * (float)n;
  unsigned bc = ajustes_leg_borda_rgb(e->corBorda);
  TxtEstilo est;
  TxtLinha l[3], b[3];
  f = mnEscala(px, e->negrito, &est);
  if (f <= 0) return base;
  a *= 1 - 0.25f * (float)(e->opacidade > 0 && e->opacidade < 4 ? e->opacidade : 0);
  for (i = 0; i < n; i++) {
    const char *s = i18n(linhas[i]);
    l[i] = txt_linha_familia(est, s, RGB[c][0], RGB[c][1], RGB[c][2], 255, (TxtFamilia)fam);
    b[i] = l[i];
    if (e->borda) b[i] = txt_linha_familia(est, s, (int)(bc >> 16 & 255), (int)(bc >> 8 & 255), (int)(bc & 255), 255, (TxtFamilia)fam);
    l[i].w = (int)lroundf(l[i].w * f); l[i].h = (int)lroundf(l[i].h * f); l[i].pw = l[i].ph = 0;
    b[i].w = l[i].w; b[i].h = l[i].h; b[i].pw = b[i].ph = 0;
    if ((float)l[i].w > ma) ma = (float)l[i].w;
  }
  ma /= M.k;
  if (e->fundo > 0) mnCor(960 - ma * 0.5f - 24, y0 - 6, ma + 48, lh * n + 14, 14, 0, 0, 0, 0.25f * e->fundo);
  for (i = 0; i < n; i++) {
    float X = mnX(960) - l[i].w * 0.5f, Y = mnY(y0 + lh * i) + (lh * M.k - l[i].h) * 0.5f, d = 3.0f * M.k;
    int j;
    if (d < 1.2f) d = 1.2f;
    if (e->borda == 2) txt_desenhar_alpha(b[i], X + d * 1.6f, Y + d * 1.6f, 0.85f * a);
    else if (e->borda == 1) for (j = 0; j < 8; j++) { float an = 0.7853982f * j; txt_desenhar_alpha(b[i], X + cosf(an) * d, Y + sinf(an) * d, a); }
    txt_desenhar_alpha(l[i], X, Y, a);
  }
  return y0;
}
static int mnCenaLegenda(int op) {
  static const char *const PT[2] = { "Não olhe para trás.", "Eles já sabem que estamos aqui." }, *const EN[1] = { "Don't look back." };
  VideoLegendaEstilo e = *player_leg_estilo(), s;
  int v = mnVi(op), seg = 0;
  float base, z = 1.7f, falta = 1, falta2 = 1, topo;
  switch (op) {
    case AJ_LEG1_TAMANHO: e.tamanho = v; break;
    case AJ_LEG1_FONTE: e.familia = v; break;
    case AJ_LEG1_COR: e.cor = v; break;
    case AJ_LEG1_OPACIDADE: e.opacidade = v; break;
    case AJ_LEG1_FUNDO: e.fundo = v; break;
    case AJ_LEG1_POSICAO: e.posicao = v; z = 1; break;
    case AJ_LEG1_BORDA: e.borda = v; break;
    case AJ_LEG1_COR_BORDA: e.corBorda = v; if (!e.borda) e.borda = 1; break;
    case AJ_LEG1_NEGRITO: e.negrito = !v; break;
    case AJ_LEG1_ATRASO: e.atrasoMs = v; break;
    case AJ_LEG2_COR_BORDA: mnForca(AJ_LEG2_BORDA, 2); seg = 1; break;
    case AJ_LEG2_TAMANHO: case AJ_LEG2_FONTE: case AJ_LEG2_COR: case AJ_LEG2_OPACIDADE: case AJ_LEG2_BORDA: case AJ_LEG2_FUNDO:
    case AJ_LEG2_NEGRITO: case AJ_LEG2_ATRASO: seg = 1; break;
    case AJ_LEG2_POSICAO: seg = 1; z = 1; break;
    case AJ_LEG2_POS: mnForca(AJ_LEG2_POSICAO, 0); seg = 1; z = 1; break;
    default: return 0;
  }
  if (seg && op != AJ_LEG2_POSICAO && op != AJ_LEG2_POS) { mnForca(AJ_LEG2_POSICAO, 0); mnForca(AJ_LEG2_POS, 1); }
  if (z > 1) { if (e.posicao > 3) e.posicao = 3; }
  mnCam(960, 1080, z);
  mnVideo(op == AJ_LEG1_COR || op == AJ_LEG1_BORDA || op == AJ_LEG1_COR_BORDA ? 12 : 33, 1, 0);
  base = e.posicao >= 3 ? 1000.0f - (e.posicao - 3) * 48.0f : 1000.0f + (3 - e.posicao) * 20.0f;
  // The delay: the voice (the waves) starts, the subtitle comes later or earlier by what was chosen (at most 1 s here).
  if (op == AJ_LEG1_ATRASO || op == AJ_LEG2_ATRASO) {
    float d = mnV(op) / 1000.0f, voz = mnVai(1.2f, 1.35f) * (1 - mnVai(2.9f, 3.1f)), dd = d > 1 ? 1 : d < -1 ? -1 : d, q = mnVai(1.2f + dd, 1.35f + dd) * (1 - mnVai(2.9f + (dd < 0 ? dd : 0), 3.1f + (dd < 0 ? dd : 0)));
    int i;
    if (C.red) q = voz = 1;
    if (op == AJ_LEG1_ATRASO) falta = q; else falta2 = q;
    for (i = 0; i < 7; i++) { float h = 24 + 56 * voz * (0.5f + 0.5f * sinf(C.t * 14 + i * 1.7f)); mnCor(960 - 105 + i * 32, 620 - h * 0.5f, 16, h, 8, 1, 1, 1, 0.35f + 0.6f * voz); }
  }
  if (!seg) { mnLegLinhas(&e, PT, 2, base, falta); return 1; }
  ajustes_leg2_estilo(&e, &s);
  { int px = s.tamanho > 0 ? s.tamanho : 108, pos = ajustes_leg2_posicao();
    float h2 = px * 0.4f * 1.32f;
    if (pos >= 0) { topo = mnLegLinhas(&e, PT, 2, base, 1); (void)topo; mnLegLinhas(&s, EN, 1, pos >= 3 ? 1000.0f - (pos - 3) * 48.0f : 1000.0f + (3 - pos) * 20.0f, falta2); }
    else if (ajustes_leg2_junto()) { mnLegLinhas(&e, PT, 2, base - h2 - 10, 1); mnLegLinhas(&s, EN, 1, base + 10, falta2); }
    else { mnLegLinhas(&e, PT, 2, base, 1); mnLegLinhas(&s, EN, 1, 80 + h2, falta2); } }
  return 1;
}
// --- the Christmas opening (Casa, 2026-12-26) --------------------------------------------------------
// The opening as it stands on screen at the end of the movement, with the snow; off, the mark of the rest of the year.
static int mnCenaNatal(int op) {
  static char cam[600];
  const int liga = mnLiga(op);
  const char *c; GLuint t; float asp, w, x, yc; int i;
  if (op != AJ_NATAL) return 0;
  if (!cam[0]) snprintf(cam, sizeof cam, "%s/natal/previa.png", uxDirArte);
  mnCam(960, 540, 1.7f);
  mnCor(0, 0, 1920, 1080, 0, 14 / 255.0f, 15 / 255.0f, 18 / 255.0f, 1);
  if (liga) for (i = 0; i < 26; i++) {   // each flake falls a whole number of heights in one loop, so nothing jumps
    const float d = 7.0f + (float)(i * 7 % 5) * 1.6f, alt = 760.0f;
    const float fase = (float)(i * 37 % 101) / 101.0f + (C.red ? 0 : C.t / MN_PER);
    const float px = 420.0f + (float)(i * 61 % 109) / 109.0f * 1080.0f + 10.0f * sinf(6.2831853f * (fase + (float)i * 0.13f));
    mnCor(px, 160.0f + alt * (fase - floorf(fase)), d, d, d * 0.5f, 0.87f, 0.90f, 1, 0.20f + 0.12f * (float)(i % 4));
  }
  c = liga ? cam : logoapp_caminho(LOGO_NOVO, LOGO_F_MARCA);
  w = liga ? 460.8f : 720.0f; x = liga ? 700.0f : 600.0f; yc = liga ? 485.4f : 540.0f;
  t = tex_obter_larg(c, w * M.k);
  if (!t) { if (!tex_falhou(c)) ajCenaFaltas++; return 1; }
  asp = tex_aspecto(c); if (asp <= 0) asp = 1;
  gfx_tex_aspect_atual = 0;
  gfx_rect(mnR(x, yc - w / asp * 0.5f, w, w / asp), t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, M.a);
  return 1;
}
