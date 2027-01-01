// Casa (2026-12-14): "CONTINUE WATCHING" ON THE NUVIOFY HOME. Included by home.c after the card drawing.
//
// Casa (2026-12-27): G610, the four shapes the owner chose (ajustes_cw_visual): Glass, Side by side, Large and Zoom, one
// language for all. Opera's shape is drawn by home.c (operaCw). Pills, Episode and Panel are gone.

#define CWN_ARTE_W   560.0f   // one size of art for closed and open: never decoded twice

typedef struct {
  const CatItem *ci;    // what the card announces (the next episode, when the last one is over)
  CatItem copia;
  int idx;
  const char *arte;
  GLuint tex, texClara; // texClara: the sharp one, or the blurred one when the next episode hides its picture
  float aArte, prog;    // prog 0..1
  int novo;             // 1 = new episode, 2 = new season
} CwCarta;

static float cwnPasso01(float t) { t = anim_clamp(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

static void cwnCarregar(CwCarta *k, int r, int c, Uint32 agora) {
  const CatItem *ori;
  k->idx = fileiraItemIndice(&fileiras[r], c);
  ori = cat_item_exato(k->idx);
  k->ci = ori ? continuar_efetivo(ori, &k->copia) : NULL;
  k->arte = arte_por_identidade(k->idx, 3);
  k->tex = k->arte ? tex_obter_larg(k->arte, CWN_ARTE_W * gfx_poster_k()) : 0;
  k->texClara = k->tex;
  if (k->tex && home_proximo_desfocar(ori, k->arte)) k->texClara = gfx_desfocado(k->tex, k->arte);
  // Casa (2026-12-15): the reveal waits for the picture that is DRAWN. With "blur next episode" on, texClara is
  // 0 while the blurred copy is not made yet (two per frame), and revealing on k->tex made it pop in, no fade.
  k->aArte = revela_arte(&revArte[r][c], k->texClara != 0, agora);
  k->prog = 0.0f;
  k->novo = 0;
  if (!k->ci) return;
  k->prog = anim_clamp(revela_progresso(k->ci->imdb, k->ci->temporada, k->ci->episodio,
                                        (float)k->ci->progresso, SDL_GetTicks()) / 100.0f, 0.0f, 1.0f);
  if (k->ci->progresso <= 0) k->prog = 0.0f;
  k->novo = continuar_novidade(ori);
  (void)heroTrama(k->ci, NULL);   // asked for ahead, so the hero has it when the focus gets here
}

static void cwnArte(const CwCarta *k, GLuint t, GfxRect q, float raioPx, float a) {
  if (t && a > 0.002f) {
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_tex_aspect_atual = tex_aspecto(k->arte);
    gfx_rect(q, t, GFX_CARD, 0, 0, 0, raioPx / q.h, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
    gfx_card_forcar_cover_atual = 0.0f;
  }
}
// Casa (2026-12-15): `maxW` = the widest the capsule may be (padding included). A longer translation is cut
// with an ellipsis instead of spilling out of the card; the height is unchanged. Callers pass widths taken
// from the CLOSED card, so the cut does not move while the card grows.
static float cwnChip(TxtEstilo st, float h, const char *chave, float x, float y, float a, float maxW) {
  TxtLinha t = txt_linha_corta(st, chave, 12, 13, 17, 255, fmaxf(maxW - 24.0f, 1.0f));
  float w = t.w + 24.0f;
  if (rtl_ativo()) x -= w;   // x is the start edge: the chip hangs left of it in RTL
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 1, 1, 1, 0.94f * a);
  txt_desenhar_alpha(t, x + 12.0f, y + (h - t.h) * 0.5f, a);
  return w;
}
static const char *cwnNovoTexto(int novo) { return novo == 2 ? "Nova temporada" : "Novo episódio"; }

static int cwnSerie(const CatItem *ci) {
  return !strcmp(ci->tipo, "series") && ci->temporada > 0 && ci->episodio > 0;
}
// "51 min left · ends at 23:27", "Up next", "Airs Oct 21".
static void cwnTempo(const CatItem *ci, char *dst, size_t cap) {
  dst[0] = 0;
  if (ci->progresso <= 0) {
    char quando[32];
    if (cwo_e_futuro(ci->imdb) &&
        cwo_data_curta(cwo_estreia(ci->imdb), (long long)time(NULL) * 1000LL, ajustes_idioma(), 0,
                       quando, sizeof quando))
      snprintf(dst, cap, i18n("Estreia %s"), quando);
    else snprintf(dst, cap, "%s", i18n("A seguir"));
    return;
  }
  if (ci->restanteMin > 0) {
    int h = ci->restanteMin / 60, m = ci->restanteMin % 60;
    char resta[64], fim[64], hh[8];
    time_t t = time(NULL) + (time_t)ci->restanteMin * 60;
    struct tm lt;
    if (h && m) snprintf(resta, sizeof resta, i18n("%dh %dmin Restantes"), h, m);
    else if (h) snprintf(resta, sizeof resta, i18n("%dh Restantes"), h);
    else snprintf(resta, sizeof resta, i18n("%dmin Restantes"), m);
    localtime_r(&t, &lt);
    snprintf(hh, sizeof hh, "%02d:%02d", lt.tm_hour, lt.tm_min);
    snprintf(fim, sizeof fim, i18n("Termina às %s"), hh);
    snprintf(dst, cap, "%s  ·  %s", resta, fim);
    return;
  }
  snprintf(dst, cap, "%d%%", ci->progresso);
}

// Casa (2026-12-27): G610, THE FOUR SHAPES THE OWNER CHOSE (Glass, Side by side, Large, Zoom), one language: the
// white play disc of the hero, the focus outline touching the card, corners of 24, texts of regras_ui.h (29 and 24
// real px), "S1E4 · 32 min left", white progress instead of the fixed red.
// `e` = one real pixel of these measures in the layer the home draws on (text layer and row size included).
// Every inner clip nests in the row's (gfx_recorte_dentro), so nothing here needs to know where the rows begin.
#define CWN_LOGO_Q 300.0f      // the only width the logo is asked at: closed and open share the texture
#define NV_CW_LADO_COR 0.078f, 0.086f, 0.106f   // the panel of Side by side
#define CWN_LINHA   36.0f      // the box of a line of text
static float cwnMix(float a, float b, float t) { return a + (b - a) * t; }
// 0..1 with a small bounce near the end (peak 1.08), stateless: it runs on the card's own spring.
static float cwnBalzo(float t) {
  t = anim_clamp(t, 0.0f, 1.0f) - 1.0f;
  return fmaxf(0.0f, 1.0f + t * t * (2.5f * t + 1.5f));
}
static void cwnPlay(float cx, float cy, float d, float a) {
  const float ic = d * 0.42f;
  if (d < 2.0f || a <= 0.004f) return;
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, NV_R_PLAY_DISCO, NV_R_PLAY_DISCO_A * a);
  gfx_icone((GfxRect){ cx - ic * 0.42f, cy - ic * 0.5f, ic, ic }, "play", NV_R_PLAY_TINTA, a);
}
// Casa (2026-12-28): what comes here is a title or has already been through i18n, so it is not translated (again).
static TxtLinha cwnTexto(TxtEstilo st, const char *s, float maxW) {
  return txt_linha_corta_crua(st, s, 244, 242, 238, 255, fmaxf(maxW, 1.0f));
}
static void cwnEscrita(TxtLinha t, float x, float cy, float a) { txt_desenhar_alpha(t, x, cy - (float)t.h * 0.5f, a); }
// A line uncovered from below inside its own box, from the point `da` of the opening on: no dissolve. It waits until the
// logo has made room for it.
static void cwnScopre(TxtLinha t, float x, float y, float e, float da, float ab, float a) {
  const float linha = CWN_LINHA * e, h = fmaxf(linha, (float)t.h);   // the letters do not shrink with the Compact row
  int antes[5];
  if (ab <= da) return;
  y -= (h - linha) * 0.5f;
  if (rtl_ativo()) x -= (float)t.w;
  gfx_recorte_dentro((GfxRect){ x - 1.0f, y, (float)t.w + 3.0f, h }, antes);
  cwnEscrita(t, x, y + h * 0.5f + (1.0f - cwnPasso01((ab - da) / (1.0f - da))) * h * 1.1f, a);
  gfx_recorte_volta(antes);
}
// The title's logo standing on `base`, one size open or closed; the written name, never wider than `tw`,
// only when there is no logo: one on its way leaves the place empty (G609, logoattesa.h).
static void cwnMarca(const CatItem *ci, float x, float base, float bw, float bh, float tw, float a) {
  const char *u = logotitulo_url(ci, CWN_LOGO_Q);
  const GLuint t = u ? tex_obter_logo_larg_qualquer(u, CWN_LOGO_Q) : 0;
  const float asp = t ? tex_aspecto(u) : 0.0f;
  float pn, p;
  logotitulo_passo(ci, u, CWN_LOGO_Q, asp > 0.01f, &pn, &p);
  if (a <= 0.004f) return;
  const float lead = 34.0f;
  const float alto = pn > 0.0f && (float)txt_largura_crua(TXT_R_SECAO, ci->titulo) > tw
                   ? txt_bloco_corta_crua(TXT_R_CORPO_B, ci->titulo, 244, 242, 238, 0.0f, 0.0f, tw, lead, 0.0f, 2) : 0.0f;
  // A long name takes two lines, never the three dots first. The card does not grow with the letters: at the largest text two
  // lines may not fit under its top edge, and only then the name stays on one.
  if (alto > 0.0f && alto <= bh * 1.3f) {
    txt_bloco_corta_crua(TXT_R_CORPO_B, ci->titulo, 244, 242, 238, rtl_ativo() ? x - tw : x, base - alto, tw, lead, a * pn, 2);
  } else if (pn > 0.0f) {
    const TxtLinha n = cwnTexto(alto > 0.0f ? TXT_R_CORPO_B : TXT_R_SECAO, ci->titulo, tw);
    cwnEscrita(n, rtl_ativo() ? x - (float)n.w : x, base - (float)n.h * 0.5f, a * pn);
  }
  if (asp > 0.01f) {
    float w = fminf(bw, tw), h = w / asp;   // Casa (2026-12-28): a wide logo stops where the name would, inside the smaller card
    if (h > bh) { h = bh; w = h * asp; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ rtl_ativo() ? x - w : x, base - h, w, h }, t, tex_marca_escura(u) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a * p);
  }
}
static void cwnDurata(int min, int longa, char *dst, size_t cap) {
  if (min >= 60) snprintf(dst, cap, i18n(longa ? "%d h %02d min restantes" : "%d h %02d min"), min / 60, min % 60);
  else snprintf(dst, cap, i18n(longa ? "%d min restantes" : "%d min"), min);
}
// What the card says: `curta` "32 min", `longa` "32 min left", `fim` "Ends at 00:40" (or empty).
typedef struct { char ep[24], curta[64], longa[96], fim[64], nome[256]; } CwDizer;
static void cwnDizer(const CwCarta *k, CwDizer *d) {
  const CatItem *ci = k->ci;
  memset(d, 0, sizeof *d);
  if (cwnSerie(ci)) {
    snprintf(d->ep, sizeof d->ep, "S%dE%d", ci->temporada, ci->episodio);
    snprintf(d->nome, sizeof d->nome, "%s", ci->nomeEpisodio);
  }
  if (k->novo) snprintf(d->curta, sizeof d->curta, "%s", i18n(cwnNovoTexto(k->novo)));
  else if (ci->progresso > 0 && ci->restanteMin > 0) {
    const time_t t = time(NULL) + (time_t)ci->restanteMin * 60;
    struct tm lt;
    char hh[8];
    cwnDurata(ci->restanteMin, 0, d->curta, sizeof d->curta);
    cwnDurata(ci->restanteMin, 1, d->longa, sizeof d->longa);
    localtime_r(&t, &lt);
    snprintf(hh, sizeof hh, "%02d:%02d", lt.tm_hour, lt.tm_min);
    snprintf(d->fim, sizeof d->fim, i18n("Termina às %s"), hh);
  } else cwnTempo(ci, d->curta, sizeof d->curta);
  if (!d->longa[0]) snprintf(d->longa, sizeof d->longa, "%s", d->curta);
}
static void cwnUnisci(char *dst, size_t cap, const char *a, const char *b) {
  snprintf(dst, cap, "%s%s%s", a, a[0] && b[0] ? NV_R_SEP : "", b);
}
// Cino (nuvioX): the watched part fills with the interface colour (padrao magenta #FF2E88).
// The glass capsule that fills up with the progress; `disco` = the play disc grown at its left end (0 = none).
static void cwnCapsula(GfxRect q, float prog, float disco, float e, float a) {
  // Casa (2026-12-27): the soft front is a plain rectangle, so it only starts where the capsule is already straight (half its
  // height): started inside the curve its corners stuck out by two pixels on a title barely begun. Hence the least filling.
  const float d = q.h * anim_clamp(disco, 0.0f, 1.0f), cheio = fmaxf(d + (q.w - d) * prog, q.h * 0.5f + fminf(12.0f * e, q.h * 0.27f));
  const float ponta = fminf(36.0f * e, cheio - q.h * 0.5f);
  float cr, cg, cb; ajustes_cor_interface(&cr, &cg, &cb);
  if (a <= 0.004f) return;
  gfx_cor(q, 0.5f, NV_R_CAPSULA, NV_R_CAPSULA_A * a);
  if (prog > 0.0f) {
    int antes[5];
    // The front of the filling is soft over its last 36 px; near the round ends it stays inside the capsule.
    const int morbida = prog < 0.995f && ponta > 4.0f * e && cheio <= q.w - q.h * 0.15f;
    // Both halves are clipped at the SAME place, counted from the left of the screen: the clip cuts its width to whole
    // pixels, and counted from the capsule it left a dark line of one pixel between them.
    if (rtl_ativo()) {
      const float taglio = q.x + q.w - (prog >= 0.995f ? q.w + 2.0f : morbida ? cheio - ponta : cheio);
      gfx_recorte_dentro((GfxRect){ taglio, q.y - 2.0f, NV_TELA_W - taglio, q.h + 4.0f }, antes);
      gfx_cor(q, 0.5f, cr, cg, cb, 0.55f * a);   // Cino magenta fill (alpha up from the white glass 0.28 so the pink reads, text stays white on top)
      gfx_recorte_volta(antes);
      if (morbida) {
        gfx_recorte_dentro((GfxRect){ taglio - ponta - 2.0f, q.y - 2.0f, ponta + 2.0f, q.h + 4.0f }, antes);
        gfx_rect((GfxRect){ taglio - ponta, q.y, ponta + 1.0f, q.h }, 0, GFX_VEU_CSS, 0.0f, 3.0f, 1.0f, 0.0f, cr, cg, cb, 0.55f * a);
        gfx_recorte_volta(antes);
      }
    } else {
      const float taglio = q.x + (prog >= 0.995f ? q.w + 2.0f : morbida ? cheio - ponta : cheio);
      gfx_recorte_dentro((GfxRect){ 0.0f, q.y - 2.0f, taglio, q.h + 4.0f }, antes);
      gfx_cor(q, 0.5f, cr, cg, cb, 0.55f * a);   // Cino magenta fill (alpha up from the white glass 0.28 so the pink reads, text stays white on top)
      gfx_recorte_volta(antes);
      if (morbida) {
        gfx_recorte_dentro((GfxRect){ taglio, q.y - 2.0f, ponta + 2.0f, q.h + 4.0f }, antes);
        gfx_rect((GfxRect){ taglio - 1.0f, q.y, ponta + 1.0f, q.h }, 0, GFX_VEU_CSS, 0.0f, 2.0f, 1.0f, 0.0f, cr, cg, cb, 0.55f * a);
        gfx_recorte_volta(antes);
      }
    }
  }
  cwnPlay(rtl_ativo() ? q.x + q.w - d * 0.5f : q.x + d * 0.5f, q.y + q.h * 0.5f, q.h * disco, a);   // from the start end, so it never touches the text
}
// The common progress: a magenta bar 6 tall with round ends over a faint track (Cino).
static void cwnBarra(float x, float y, float w, float e, float p, float a) {
  const float h = 6.0f * e;
  float cr, cg, cb; ajustes_cor_interface(&cr, &cg, &cb);
  if (p <= 0.0f || a <= 0.004f || w < h) return;
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, NV_R_CHEIO, NV_R_CHEIO_A * a);
  gfx_cor((GfxRect){ rtl_ativo() ? x + w - fmaxf(w * p, h) : x, y, fmaxf(w * p, h), h }, 0.5f, cr, cg, cb, a);   // Cino magenta progress
}
// Casa (2026-12-27): the cards stand ON the row: one height, open or closed, so nothing here changes size. In Glass and Side the capsule
// is 48 tall and its text 29 in both states; opening adds the play disc and the word "left".
#define CWN_CAPS   48.0f
#define CWN_LOGO_H 60.0f
// What the capsule says. `ab` 0 = the short text; opening, the disc pushes it to the right and "left" is uncovered. A language that
// writes "left" before the number has no common start: there it changes halfway. `lw` = the closed capsule, `W` = the open one.
static void cwnCapsulaDiz(const CwCarta *k, const CwDizer *d, GfxRect c, float lw, float W, float disco, float ab, float e, float a) {
  // tx = the start edge of the text (its right edge in RTL, past the disc).
  const float tx = rtl_ativo() ? c.x + c.w - 18.0f * e - c.h * fminf(disco, 1.0f)
                               : c.x + 18.0f * e + c.h * fminf(disco, 1.0f), spazio = W - c.h - 36.0f * e;
  const int comum = !strncmp(d->longa, d->curta, strlen(d->curta));
  char s[96 + 24 + 8];
  int dentro[5];
  TxtLinha b, t;
  float v;
  cwnCapsula(c, k->prog, disco, e, a);
  cwnUnisci(s, sizeof s, d->ep, d->curta);
  b = cwnTexto(TXT_R_CORPO, s, lw - 36.0f * e);
  if (ab < 0.002f) { cwnEscrita(b, rtl_ativo() ? tx - (float)b.w : tx, c.y + c.h * 0.5f, a); return; }
  cwnUnisci(s, sizeof s, d->ep, d->longa);
  t = cwnTexto(TXT_R_CORPO, s, 4000.0f);
  if ((float)t.w > spazio) {   // large letters or a long language: "left" goes, never the three dots
    cwnUnisci(s, sizeof s, d->ep, d->curta);
    t = cwnTexto(TXT_R_CORPO, s, spazio);
  }
  if (ab < (comum ? 0.35f : 0.5f)) t = b;
  v = comum ? cwnMix((float)b.w, (float)t.w, cwnPasso01((ab - 0.35f) / 0.65f)) : (float)t.w;
  if (rtl_ativo()) {
    const float larg = fmaxf(fminf(v + 2.0f, tx - (c.x + 14.0f * e)), 0.0f);
    gfx_recorte_dentro((GfxRect){ tx - larg, c.y, larg, c.h }, dentro);
    cwnEscrita(t, tx - (float)t.w, c.y + c.h * 0.5f, a);
  } else {
    gfx_recorte_dentro((GfxRect){ tx - 1.0f, c.y, fmaxf(fminf(v + 2.0f, c.x + c.w - 14.0f * e - tx), 0.0f), c.h }, dentro);
    cwnEscrita(t, tx, c.y + c.h * 0.5f, a);
  }
  gfx_recorte_volta(dentro);
}
// Everything over the picture. `lw`,`W` = the closed and the open width: what belongs to the open card stands still while the edge uncovers it.
static void cwnDentro(const CwCarta *k, int vis, GfxRect q, float lw, float W, float raio, float e, float ab, float a) {
  const float giu = q.y + q.h, disco = cwnBalzo((ab - 0.35f) / 0.65f);
  CwDizer d;
  char s[288];
  TxtLinha t;
  int antes[5];
  if (!k->ci || a <= 0.004f) return;
  cwnDizer(k, &d);
  // A little larger than the card: the clip cuts to whole pixels and left a bright thread of picture at the edge.
  gfx_recorte_dentro((GfxRect){ q.x - 2.0f, q.y - 2.0f, q.w + 5.0f, q.h + 5.0f }, antes);
  if (vis == AJ_CW_VISUAL_VIDRO) {
    const float m = 12.0f * e, h = CWN_CAPS * e;
    gfx_veu_base(q, raio / q.h, 0.80f, 0.74f * a);   // the same open or closed: the picture stays in sight
    cwnMarca(k->ci, rtl_ativo() ? q.x + q.w - 24.0f * e : q.x + 24.0f * e, giu - 70.0f * e, CWN_LOGO_Q * e, CWN_LOGO_H * e, lw - 48.0f * e, a);
    cwnCapsulaDiz(k, &d, (GfxRect){ q.x + m, giu - m - h, q.w - 2.0f * m, h }, lw - 2.0f * m, W - 2.0f * m, disco, ab, e, a);
  } else if (vis == AJ_CW_VISUAL_LADO) {
    // Closed, it is the Glass card. The picture never moves nor grows: the panel comes out from its right side. What the closed
    // card says leaves whole, pushed down through the edge, while the shade over the picture lightens.
    const float sai = cwnPasso01(ab / 0.45f), desce = sai * 150.0f * e, pw = W - lw - 52.0f * e;
    // px = the panel text's start edge: right of the picture in LTR, left of it (its right edge) in RTL.
    const float px = rtl_ativo() ? q.x + q.w - lw - 24.0f * e : q.x + lw + 24.0f * e;
    if (sai < 0.999f) {
      const float m = 12.0f * e, h = CWN_CAPS * e;
      int dentro[5];
      const GfxRect arte = { rtl_ativo() ? q.x + q.w - lw : q.x, q.y, lw, q.h };
      gfx_veu_base(arte, raio / q.h, 0.80f, 0.74f * a * (1.0f - sai));
      if (sai > 0.0f) gfx_recorte_dentro(arte, dentro);
      cwnMarca(k->ci, rtl_ativo() ? arte.x + lw - 24.0f * e : q.x + 24.0f * e, giu - 70.0f * e + desce, CWN_LOGO_Q * e, CWN_LOGO_H * e, lw - 48.0f * e, a);
      cwnCapsulaDiz(k, &d, (GfxRect){ arte.x + m, giu - m - h + desce, lw - 2.0f * m, h }, lw - 2.0f * m, 0.0f, 0.0f, 0.0f, e, a);
      if (sai > 0.0f) gfx_recorte_volta(dentro);
    }
    if (rtl_ativo() ? px > q.x + raio : px < q.x + q.w - raio) {
      // The capsule grows with the edge of the card, always whole and 28 px inside it; the edge uncovers the logo and the line.
      const float ch = CWN_CAPS * e, larg = fminf(pw, rtl_ativo() ? px - (q.x + 28.0f * e) : q.x + q.w - 28.0f * e - px), alt = fminf(ch, larg);
      int dentro[5];
      // Kept off the round corner while the card opens (the clip is square): 0.3 of the radius is where the arc passes.
      gfx_recorte_dentro((GfxRect){ rtl_ativo() ? q.x + raio * 0.3f : q.x, q.y, q.w - raio * 0.3f, q.h - raio * 0.3f }, dentro);
      cwnMarca(k->ci, px, giu - 114.0f * e, CWN_LOGO_Q * e, 48.0f * e, pw, a);
      // The episode, or when a film ends.
      if (d.nome[0] || d.fim[0]) cwnScopre(cwnTexto(TXT_R_CORPO_B, d.nome[0] ? d.nome : d.fim, pw), px, giu - 108.0f * e, e, 0.80f, ab, a);
      gfx_recorte_volta(dentro);
      if (alt > 2.0f)
        cwnCapsulaDiz(k, &d, (GfxRect){ rtl_ativo() ? px - larg : px, giu - 18.0f * e - (ch + alt) * 0.5f, larg, alt }, pw, pw, cwnBalzo((ab - 0.50f) / 0.50f),
                      fmaxf(ab, 0.01f), e, a);
    }
  } else if (vis == AJ_CW_VISUAL_GRANDE) {
    // Already big at rest: opening sideways only lengthens the bar and brings up the play disc.
    gfx_veu_base(q, raio / q.h, 0.70f, 0.78f * a);
    cwnMarca(k->ci, rtl_ativo() ? q.x + q.w - 24.0f * e : q.x + 24.0f * e, giu - 58.0f * e, CWN_LOGO_Q * e, 66.0f * e, lw - 48.0f * e, a);
    cwnUnisci(s, sizeof s, d.ep, d.curta);
    t = cwnTexto(TXT_R_APOIO, s, k->prog > 0.0f ? 300.0f * e : lw - 48.0f * e);
    cwnEscrita(t, rtl_ativo() ? q.x + q.w - 24.0f * e - (float)t.w : q.x + 24.0f * e, giu - 32.0f * e, 0.92f * a);
    { const float bw = q.w - 66.0f * e - (float)t.w;
      cwnBarra(rtl_ativo() ? q.x + 24.0f * e : q.x + q.w - 24.0f * e - bw, giu - 35.0f * e, bw, e, k->prog, a); }
    cwnPlay(rtl_ativo() ? q.x + 56.0f * e : q.x + q.w - 56.0f * e, giu - 90.0f * e, 64.0f * e * disco, a);
  } else {   // Zoom
    // The logo keeps its size and makes room for the two lines; a title not begun has no bar to stay clear of.
    const float m = 24.0f * e, riposo = k->prog > 0.0f ? 38.0f : 24.0f;
    gfx_veu_base(q, raio / q.h, cwnMix(0.64f, 0.96f, ab), cwnMix(0.62f, 0.84f, ab) * a);
    cwnMarca(k->ci, rtl_ativo() ? q.x + q.w - m : q.x + m, giu - cwnMix(riposo, 106.0f, ab) * e, CWN_LOGO_Q * e, CWN_LOGO_H * e, lw - 2.0f * m, a);
    if (k->novo && ab < 0.55f) {   // the open card says it in its second line: the chip leaves whole, through the top
      int dentro[5];
      if (ab > 0.0f) gfx_recorte_dentro(q, dentro);
      cwnChip(TXT_R_APOIO, 40.0f * e, cwnNovoTexto(k->novo), rtl_ativo() ? q.x + q.w - 12.0f * e : q.x + 12.0f * e, q.y + 12.0f * e - cwnPasso01(ab / 0.55f) * 56.0f * e, a, lw - 24.0f * e);
      if (ab > 0.0f) gfx_recorte_volta(dentro);
    }
    if (ab > 0.0f) {
      const float larg = W - 128.0f * e;
      // A film has no episode to name: how much is left takes that line, and when it ends stays under it.
      if (d.ep[0]) cwnUnisci(s, sizeof s, d.ep, d.nome); else snprintf(s, sizeof s, "%s", d.longa);
      cwnScopre(cwnTexto(TXT_R_CORPO_B, s, larg), rtl_ativo() ? q.x + q.w - m : q.x + m, giu - 102.0f * e, e, 0.80f, ab, a);
      if (d.ep[0]) cwnUnisci(s, sizeof s, d.longa, d.fim); else snprintf(s, sizeof s, "%s", d.fim);
      t = cwnTexto(TXT_R_APOIO, s, 4000.0f);
      if ((float)t.w > larg) { cwnUnisci(s, sizeof s, d.curta, d.fim); t = cwnTexto(TXT_R_APOIO, s, larg); }
      cwnScopre(t, rtl_ativo() ? q.x + q.w - m : q.x + m, giu - 68.0f * e, e, 0.80f, ab, 0.85f * a);
      cwnPlay(rtl_ativo() ? q.x + 56.0f * e : q.x + q.w - 56.0f * e, giu - 74.0f * e, 64.0f * e * disco, a);
    }
    cwnBarra(q.x + m, giu - 24.0f * e, q.w - 2.0f * m, e, k->prog, a);
  }
  gfx_recorte_volta(antes);
}
// The picture of Side by side: it stands still, whole, and melts to the right into the panel.
static void cwnArteLado(const CwCarta *k, GfxRect q, float lw, float raio, float e, float ab) {
  const GfxRect arte = { rtl_ativo() ? q.x + q.w - lw : q.x, q.y, lw, q.h };
  const float s = 110.0f * e * ab, v = ab > 0.002f ? 1.0f : 0.0f;   // solid as soon as it shows: the page never comes through
  gfx_cor(q, raio / q.h, NV_CW_LADO_COR, v);
  if (k->aArte < 0.999f)
    gfx_cor(arte, raio / q.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
  cwnArte(k, k->texClara, arte, raio, k->aArte);
  if (s > 1.0f)
    gfx_rect((GfxRect){ rtl_ativo() ? arte.x - 1.0f : arte.x + arte.w - s, q.y, s + 1.0f, q.h }, 0, GFX_VEU_CSS, 0.0f, rtl_ativo() ? 2.0f : 3.0f, 1.0f, 0.0f, NV_CW_LADO_COR, v);
}

// Casa (2026-12-27): the card in focus, with all it takes to paint it once more: the poster menu takes it over (home_ctx.inc).
typedef struct {
  int tem, r, vis;
  GfxRect q;
  float lw, W, raio, e, ab, dip, foco;   // `dip` the press, `foco` 0..1 the ring
  CwCarta k;
  char arte[NV_TEX_URL_MAX];
} CwFoco;
static CwFoco cwnFoco;
static GfxRect cwnEncolhe(GfxRect q, float k) {
  return (GfxRect){ q.x + q.w * (1.0f - k) * 0.5f, q.y + q.h * (1.0f - k) * 0.5f, q.w * k, q.h * k };
}
static void cwnPublicar(const CwCarta *k, GfxRect q, float dip, float raio, float anel, float pressao) {
  const CatItem *ci = cat_item_exato(k->idx);
  itemFoco.indice = k->idx;
  itemFoco.rect   = q;
  itemFoco.arte   = k->arte;
  itemFoco.titulo = ci ? ci->titulo : NULL;
  itemFoco.genero = ci ? ci->genero : NULL;
  itemFoco.meta   = ci ? ci->meta : NULL;
  publicarItemFoco();
  itemFoco.cartao = cwnEncolhe(q, dip);   // Casa (2026-12-27)
  itemFoco.raio = raio * dip; itemFoco.anel = anel * dip; itemFoco.pressao = pressao;
  itemFoco.anelCor[0] = itemFoco.anelCor[1] = itemFoco.anelCor[2] = 1.0f;
}
static float cwnEntra(int r, float ordem, Uint32 agora) {
  if (!filEntraEm[r]) return 1.0f;
  if (ordem < 0.0f) ordem = 0.0f;
  if (ordem > NV_ENTRA_MAX_COL) ordem = NV_ENTRA_MAX_COL;
  return revela_entra(filEntraEm[r], ordem * NV_ENTRA_PASSO_MS, agora);
}
static int cwnPedido(float x, float w, float vel) {
  if (x + w >= 0.0f && x <= NV_TELA_W) return 0;
  return (vel > 0.0f && x > NV_TELA_W) || (vel < 0.0f && x < 0.0f) ? 3 : 2;
}

// One card, whole. A clip set by the caller is lost when it is pressed (gfx_sem_transformar).
static void cwnPinta(const CwFoco *f, int anel) {
  const CwCarta *k = &f->k;
  const GfxRect q = f->q;
  const int preme = f->dip < 0.9995f;
  if (preme) gfx_transformar(q.x + q.w * 0.5f, q.y + q.h * 0.5f, f->dip, 0.0f, 0.0f);
  if (f->vis == AJ_CW_VISUAL_LADO) cwnArteLado(k, q, f->lw, f->raio, f->e, f->ab);
  else {
    if (k->aArte < 0.999f)
      gfx_cor(q, f->raio / q.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    cwnArte(k, k->texClara, q, f->raio, k->aArte);
  }
  cwnDentro(k, f->vis, q, f->lw, f->W, f->raio, f->e, f->ab, 1.0f);
  veuFileira(f->r, q, f->raio / q.h);   // Casa (2026-12-17): row without the focus at 70% (home.c)
  // Casa (2026-12-26): the outline setting holds here too; the card opens, and that marks it
  if (anel && f->foco > 0.01f && ajustes_borda_foco())
    gfx_anel_fora(q, f->raio / q.h, 0.0f, NV_R_CARD_FOCO_BORDA * f->e, 1, 1, 1, f->foco);
  if (preme) gfx_sem_transformar();
}
static void desenhaContinuaNuv(int r, float cardY, float corte, float grupoFil, Uint32 agora) {
  static CwFoco f;   // one at a time: each card is loaded, drawn and forgotten, but for the one in focus (cwnFoco)
  CwCarta *const k = &f.k;
  const int vis = ajustes_cw_visual(), n = fileiras[r].n;
  const float passo = passoFil(r), lw = larguraFil(r);
  const float esc = lw / larguraDe(FILEIRA_CONTINUE);   // the row's own size (Compact/Large)
  const float W = cwvMedida(CWV_AW) * esc, h = cwvMedida(CWV_H) * esc, raio = cwvMedida(CWV_RAIO) * esc;
  // Casa (2026-12-27): `e` = one real pixel of the measures.
  const float e = gfx_poster_k() * esc;
  const int naFila = !focoHero && foco.fileira == r;
  // The card gives way under the finger as a block, by two thirds of what the posters do: it is a big one.
  const float dip = naFila ? 1.0f - (1.0f - okEscala()) * 0.66f : 1.0f;
  if (n < 1 || passo <= 0.0f) return;
  tex_grade_movendo(fabsf(velX[r]) > 120.0f);
  tex_grade_velocidade(velX[r] / passo);

  float soma = 0.0f;
  for (int c = 0; c < n; c++) {
    const float ab = anim_clamp(cwZoom[r][c], 0.0f, 1.0f);
    float w = lw + (W - lw) * ab;
    // RTL: the open card's right edge is fixed and it grows leftwards, pushing the next cards left.
    float x = rtl_ativo() ? homeFileiraX(r, c) - soma - (W - lw) * ab : homeFileiraX(r, c) + soma;
    const int emFoco = naFila && foco.coluna == c;
    float entra;
    int coperta;
    GfxRect q;
    soma += (W - lw) * ab;
    if (rtl_ativo() ? x + w < -lw * 1.5f : x > NV_TELA_W + lw * 1.5f) break;
    if ((rtl_ativo() ? x > NV_TELA_W + lw * 1.5f : x + w < -lw * 1.5f) && !emFoco) continue;
    tex_pedido_fora(emFoco ? 0 : cwnPedido(x, w, homeDir() * velX[r]));
    entra = cwnEntra(r, (float)c - scrollX[r] / passo, agora);
    gfx_opacidade_grupo = grupoFil * entra;
    q = (GfxRect){ x, cardY + (1.0f - entra) * NV_ENTRA_DY, w, h };
    cwnCarregar(k, r, c, agora);
    alvoCard(q.x, q.y, q.w, q.h, r, c);
    if (emFoco) cwnPublicar(k, q, dip, raio, ajustes_borda_foco() ? NV_R_CARD_FOCO_BORDA * e : 0.0f, pressaoNoCard(r, c) ? okAnelA : 0.0f);
    if (x + w < 0.0f || x > NV_TELA_W) continue;
    f.r = r; f.vis = vis; f.q = q; f.lw = lw; f.W = W; f.raio = raio; f.e = e; f.ab = ab;
    f.dip = emFoco ? dip : 1.0f; f.foco = animFoco[r][c];
    coperta = emFoco && cobreCard(k->idx);
    if (!coperta) cwnPinta(&f, 1);
    if (emFoco) {   // Casa (2026-12-27): kept for the poster menu, with nothing in it that the next card writes over
      cwnFoco = f; cwnFoco.tem = 1;
      if (k->ci == &k->copia) cwnFoco.k.ci = &cwnFoco.k.copia;
      if (k->arte) { snprintf(cwnFoco.arte, sizeof cwnFoco.arte, "%s", k->arte); cwnFoco.k.arte = cwnFoco.arte; }
      if (f.dip < 0.9995f) gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte);
    }
    if (coperta) continue;
    if (emFoco && cliqueNoCard(r, c)) desenhaClique(cwnEncolhe(q, dip), raio * dip, corte);
    if (emFoco && pressaoNoCard(r, c)) desenhaAnelPressao(cwnEncolhe(q, dip), raio * dip, corte);
  }
  gfx_opacidade_grupo = grupoFil;
  tex_pedido_fora(0);
  if (tPrimeiraFileiraPintada < 0 && !focoHero) {
    tPrimeiraFileiraPintada = (int)agora;
    marco("primeira fileira pintada");
  }
}
