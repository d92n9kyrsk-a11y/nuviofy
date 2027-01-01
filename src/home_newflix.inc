// Casa (2026-12-29): NEWFLIX, the fourth home style (HOME_LAYOUT_NEWFLIX). Included by home.c right before home_desenhar_.
//
// Asked by the owner on 29/12 ("identical to Netflix, home, search, episodes and ratings too"). The measures come from
// Netflix's own pictures of its TV app at 1920x1080. Not taken from there: logo, red N, sound and typeface.
//
// home.c goes on running everything that is not drawing (rows, focus, highlight, trailers, OK, menus): here are only the
// place of things and their movement. Numbers are REAL px of 1920x1080: the whole page is drawn at factor 1.
//
// The rule of the page: the frame never moves. The card in focus is always at NFX_X and the row runs under it; the row in
// focus is always at the same height and the page runs under it. Every card is a 16:9 landscape card (Netflix Arabic
// home): the wide picture is the card itself, focused or not, so nothing opens and the focus is only the white frame.
// What the focused card tells is written below it, in a place kept for it since the first frame.
#include "newflix.h"
#define NFX_BB_Y      141.0f    // the billboard
#define NFX_BB_W     1784.0f
#define NFX_BB_H      765.0f
#define NFX_BB_RAIO    26.0f
#define NFX_CARD_W    432.0f    // 16:9 landscape card: 4 whole cards and a peek of the fifth in the 1784 band
#define NFX_CARD_H    243.0f    // 432 * 9 / 16
#define NFX_VAO        18.0f
#define NFX_TIT_FOCO  153.0f    // centre of the title of the row in focus
#define NFX_TIT_CARD   35.0f    // from there to the cards
#define NFX_TIT_CAPA  962.0f    // the first row's title under the billboard
#define NFX_PASSO     468.0f    // title to title: 35 + 243 card + meta/plot under the focus + air before the next title
#define NFX_VAO_FIL   104.0f    // under a row that is not of landscape cards (friends, channels, collections)
#define NFX_META       39.0f    // under the card: centre of the facts line, then of the two lines of the plot
#define NFX_TRAMA      81.0f
#define NFX_TRAMA_L    40.0f
#define NFX_APAGADA     0.42f   // a row without the focus
#define NFX_NUM       116.0f    // room for the big number of a Top 10, beside its landscape card
#define NFX_OMEGA       8.6f    // critically damped: 0.8-0.9 s, as in the recordings
#define NFX_OMEGA_AB   11.0f
#define NFX_CONTA_W   760.0f    // width of what the focused card tells, under it (wider than the card, as before)
#define NFX_CHEV       28.0f    // the row title's chevron, at the title's start edge (right edge in RTL)
#define NFX_CHEV_VAO   10.0f

static struct {
  float sy, vsy;                       // how far the page has gone
  float p[MAX_FIL], vp[MAX_FIL];       // the column under the frame, in columns
  float rf[MAX_FIL], vrf[MAX_FIL];     // how much of the focus the row has
  unsigned chave[MAX_FIL];
  float tit[MAX_FIL], h[MAX_FIL];      // page y of the title's centre, height of the cards
  int n, pronto, comCapa;
  unsigned focoChave;
  int focoItem;                        // title under the frame, and since when
  Uint32 focoEm;
  int txItem; float txA;               // what is written under the frame
  int bbDe, bbItem; Uint32 bbEm;       // billboard: the title that leaves, the one there, when it changed
  float bb, luz;                       // light of the focus on the billboard
} nfx;

static int nfxAtiva(void) { return ajustes_home_newflix() && !homeRetratoTelefone(); }
// RTL: the frame stands at the right and the row runs under it right-to-left.
// Positions are computed in the LTR layout and each rect mirrored in the band
// [NFX_X, NV_TELA_W - NFX_X]; logical columns and springs are unchanged.
static float nfxDirX(void) { return NV_TELA_W - NFX_X; }
static float nfxEspX(float x, float w) { return rtl_ativo() ? NFX_X + nfxDirX() - x - w : x; }
static int nfxEspecial(int r) {
  TipoFileira t = fileiras[r].tipo;
  return t == FILEIRA_SOCIAL || t == FILEIRA_CANAIS || t == FILEIRA_CATALOGOS;
}
static int nfxTop10(int r) { return fileiras[r].tipo == FILEIRA_TOP10 || fileiras[r].tipo == FILEIRA_TOP10_NUM; }
static int nfxContinua(int r) {
  return fileiras[r].tipo == FILEIRA_CONTINUE || fileiras[r].tipo == FILEIRA_RETORNO || !strcmp(fileiras[r].chave, "continue_watching");
}
static int nfxCol(int r) {
  int c = foco.fileira == r && !focoHero ? foco.coluna : r < FOCUS_MAX_FILEIRAS ? foco.colunaLembrada[r] : 0;
  const int n = fileiras[r].n + (fileiras[r].verTudo ? 1 : 0);
  return c >= n ? (n > 0 ? n - 1 : 0) : c < 0 ? 0 : c;
}
static unsigned nfxChave(int r) {
  unsigned h = 2166136261u;
  for (const char *s = fileiras[r].chave; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h ? h : 1u;
}
static float nfxMola(float *v, float x, float alvo, float dt, float om, float eps) {
  x = anim_mola2_reduzida(v, x, alvo, dt, om, ajustes_animacoes_reduzidas());
  if (fabsf(alvo - x) < eps && fabsf(*v) < eps * 20.0f) { x = alvo; *v = 0.0f; }
  return x;
}

// The wide picture every card is: its address, and its texture once it can be drawn. Same choice the opened card
// made before (formatoDeitado): the addon's 16:9 poster with its printed (Arabic) title on normal rows, the backdrop
// on editorial rows, the episode still on Continue watching. A picture that is not wide is no wide picture: the
// caller falls back to the portrait poster, cover-cropped into the same 16:9 rect, so the layout never changes.
static GLuint nfxLarga(int r, int c, const char **arte) {
  const Fileira *f = &fileiras[r];
  const char *ch = c >= 0 && c < f->n ? arte_por_identidade(fileiraItemIndice(f, c), nfxContinua(r) ? 3 : formatoDeitado(f->tipo)) : NULL;
  const GLuint t = ch ? tex_obter_larg_qualquer(ch, NFX_CARD_W) : 0;
  if (arte) *arte = ch;
  return t && tex_aspecto(ch) > 1.2f ? t : 0;
}
static void nfxAtualizar(float dt, Uint32 agora) {
  const float u = gfx_escala_txt();
  const int capa = ajustes_hero_ligado() && cat_n() > 0;
  int alvo, item = -1, salta = !nfx.pronto || nfx.comCapa != capa;
  float y = capa ? NFX_TIT_CAPA : NFX_TIT_FOCO, s;
  ajustes_fonte_interface_conferir();
  for (int r = 0; r < nFileiras; r++) {
    // Here the Top 10 is a row like the others, with its numbers: never a pile to open first.
    if (fileiras[r].tipo == FILEIRA_TOP10 && fileiras[r].stackN) {
      fileiras[r].n = fileiras[r].stackN; fileiras[r].stackN = 0; fileiras[r].verTudo = 1;
      if (r < FOCUS_MAX_FILEIRAS) foco.nColunas[r] = fileiras[r].n + 1;
    }
    nfx.tit[r] = y;
    nfx.h[r] = nfxEspecial(r) ? alturaTotalFil(r) * u : NFX_CARD_H;
    y += nfxEspecial(r) ? NFX_TIT_CARD + nfx.h[r] + NFX_VAO_FIL : NFX_PASSO;
  }
  alvo = focoHero && capa ? -1 : foco.fileira >= 0 && foco.fileira < nFileiras ? foco.fileira : capa ? -1 : 0;
  s = alvo < 0 || nFileiras < 1 ? 0.0f : nfx.tit[alvo] - NFX_TIT_FOCO;
  { // A row that arrives above the one in focus must not move the page: it is the page that takes the new place.
    const unsigned ch = alvo >= 0 ? nfxChave(alvo) : 0;
    int antes = -1;
    if (ch && ch == nfx.focoChave) for (int r = 0; r < nfx.n; r++) if (nfx.chave[r] == ch) antes = r;
    if (antes >= 0 && antes != alvo) nfx.sy += (float)(alvo - antes) * NFX_PASSO;
    nfx.focoChave = ch; }
  for (int r = 0; r < nFileiras; r++) {
    const unsigned ch = nfxChave(r);
    const int c = nfxCol(r), nova = r >= nfx.n || nfx.chave[r] != ch || salta;
    const float quer = r == alvo ? 1.0f : 0.0f;
    if (nova) {
      nfx.chave[r] = ch; nfx.p[r] = (float)c; nfx.rf[r] = quer;
      nfx.vp[r] = nfx.vrf[r] = 0.0f;
    }
    nfx.p[r] = nfxMola(&nfx.vp[r], nfx.p[r], (float)c, dt, NFX_OMEGA, 0.001f);
    nfx.rf[r] = nfxMola(&nfx.vrf[r], nfx.rf[r], quer, dt, NFX_OMEGA_AB, 0.002f);
  }
  nfx.n = nFileiras; nfx.pronto = nFileiras > 0; nfx.comCapa = capa;
  if (salta) { nfx.sy = s; nfx.vsy = 0.0f; }
  nfx.sy = nfxMola(&nfx.vsy, nfx.sy, s, dt, NFX_OMEGA, 0.2f);
  nfx.luz = anim_mola(nfx.luz, focoHero && !menu_aberto() ? 1.0f : 0.0f, dt, 14.0f);   // never two lit things at once

  // The title under the frame: its plot and thumb are asked for once it rests, and the trailer counts from here.
  if (alvo >= 0) item = nfxEspecial(alvo) ? -1 : fileiraItemIndice(&fileiras[alvo], nfxCol(alvo));
  if (item != nfx.focoItem) { nfx.focoItem = item; nfx.focoEm = agora; if (!focoHero) heroPendenteEm = agora; }
  if (item >= 0 && agora - nfx.focoEm >= 250u) {
    static int pedido = -1; static unsigned rev;
    heroPreBuscarInfo(item);
    if (pedido != item || rev != cat_revisao()) { pedido = item; rev = cat_revisao(); desc_sinopse_hero(&item, 1); if (cat_item(item)) heroPedirNota(cat_item(item)); }
  }
  { const int assente = alvo >= 0 && item >= 0 && fabsf(nfx.p[alvo] - (float)nfxCol(alvo)) < 0.42f && nfx.rf[alvo] > 0.45f;
    if (nfx.txItem != item) {
      nfx.txA = fmaxf(0.0f, nfx.txA - dt * 9.0f);
      if (nfx.txA <= 0.0f && (assente || item < 0)) nfx.txItem = item;
    } else nfx.txA = assente ? fminf(1.0f, nfx.txA + dt * 5.0f) : fmaxf(0.0f, nfx.txA - dt * 9.0f);
    if (item < 0) { nfx.txA = fmaxf(0.0f, nfx.txA - dt * 9.0f); } }

  // The highlight changes in place, one picture over the other, when the new one is in hand.
  if (heroDesejado >= 0 && heroDesejado != heroAtual) {
    const char *arte = arte_por_identidade(heroDesejado, 2);
    if (!arte || !arte[0] || nfx.sy > NFX_BB_H || tex_obter_hero(arte) || tex_falhou(arte) ||
        SDL_GetTicks() - heroDesejadoEm >= NV_HERO_ESPERA_MS) hcTrocaOculta();
  } else hcTrocaOculta();
  if (nfx.bbItem != heroAtual) { nfx.bbDe = nfx.bbItem; nfx.bbItem = heroAtual; nfx.bbEm = agora; if (salta) nfx.bbDe = -1; }
  nfx.bb = ajustes_animacoes_reduzidas() ? 1.0f : anim_suave(anim_clamp((agora - nfx.bbEm) / 550.0f, 0.0f, 1.0f));
  if (nfx.bb >= 1.0f) nfx.bbDe = -1;
}

// ---------------------------------------------------------------- pieces
// [thumb 83%] · 2024 · genre · length · 14. Whole parts leave from the end when they do not fit.
static void nfxDados(const HcCopia *c, const char *antes, float x, float cy, float larg, float a) {
  char lin[460];
  const float x0 = x;   // x is the start edge: left in LTR, right in RTL
  const float dir = rtl_ativo() ? -1.0f : 1.0f;
  if (a <= 0.004f) return;
  snprintf(lin, sizeof lin, "%s%s%s%s%s", antes ? antes : "", antes && antes[0] && c->dados && c->dados[0] ? NV_R_SEP : "",
           c->dados ? c->dados : "", c->selo && ((c->dados && c->dados[0]) || (antes && antes[0])) ? NV_R_SEP : "", c->selo ? c->selo : "");
  if (c->pct > 0 || c->pctEspera) {
    char pct[16];
    const float vaga = 32.0f + 8.0f + (float)txt_largura(TXT_NF_28B, c->pct >= 100 ? "100%" : "88%");
    if (c->pct > 0) {
      TxtLinha pl;
      snprintf(pct, sizeof pct, "%d%%", c->pct);
      pl = txt_linha_crua(TXT_NF_28B, pct, 63, 208, 127, 255);
      gfx_icone((GfxRect){ rtl_ativo() ? x - 32.0f : x, cy - 16.0f, 32.0f, 32.0f }, "pl_thumbs-up", 0.247f, 0.816f, 0.498f, a);
      nfxTxt(pl, rtl_ativo() ? x - 40.0f - (float)pl.w : x + 40.0f, cy, a);
    }
    x += dir * vaga;
    if (lin[0]) { TxtLinha pt = txt_linha_crua(TXT_NF_28M, "\xc2\xb7", 205, 205, 205, 255);
                  nfxTxt(pt, rtl_ativo() ? x - 11.0f - (float)pt.w : x + 11.0f, cy, a); x += dir * 29.0f; }
  }
  if (!lin[0]) return;
  while ((float)txt_largura(TXT_NF_28M, lin) > larg - fabsf(x - x0)) {
    char *f = NULL;
    for (char *q = lin; (q = strstr(q, NV_R_SEP)) != NULL; q += strlen(NV_R_SEP)) f = q;
    if (!f) break;
    *f = 0;
  }
  { TxtLinha l = txt_linha_corta_crua(TXT_NF_28M, lin, 255, 255, 255, 255, larg - fabsf(x - x0));
    nfxTxt(l, rtl_ativo() ? x - (float)l.w : x, cy, a); }
}
// ---------------------------------------------------------------- the billboard
static void nfxArteBB(GfxRect r, int idx, float a) {
  const char *arte = arte_por_identidade(idx, 2);
  const CatItem *ci = cat_item_exato(idx);
  HcArteEst *e = hcArteEst(arte);
  GLuint t = 0;
  float aT;
  if (arte && arte[0]) {
    t = tex_obter_hero(arte);
    if (!t) t = tex_obter_larg(arte, NV_NUV2_PEQ_W);
    if (!t && !tex_falhou(arte)) heroEsperaQuadro = 1;
  }
  aT = arte && arte[0] ? revela_arte(&e->rv, t != 0, SDL_GetTicks()) : 0.0f;
  if (a >= 0.999f) gfx_cor(r, NFX_BB_RAIO / r.h, e->rgb[0], e->rgb[1], e->rgb[2], 1.0f);
  if (!t || aT <= 0.004f) return;
  if (home_proximo_desfocar(ci, arte)) t = gfx_desfocado(t, arte);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(arte);
  gfx_rect(r, t, GFX_VITRINE, 0.85f, 0.22f, 0.0f, NFX_BB_RAIO / r.h, 0.0f, 0, 0, a * aT);
  gfx_tex_aspect_atual = 0.0f;
}
static void nfxBotoes(const CatItem *ci, float x, float y, float a) {
  int acts[4];
  const int nb = heroBotoesLista(ci, acts), i = heroAcaoIdx(acts, nb);
  for (int k = 0; k < nb; k++) {
    char rot[96];
    const int foc = k == i;
    const float f = foc ? nfx.luz : 0.0f, H = 76.0f;
    const char *ic = NULL;
    float w, tx, ink;
    TxtLinha l;
    GfxRect b;
    if (acts[k] == HB_RETOMAR) {
      ic = "play";
      if (heroTemRetomada(ci)) {
        if (ci->temporada > 0 && ci->episodio > 0) snprintf(rot, sizeof rot, "%s S%d E%d", i18n("Retomar"), ci->temporada, ci->episodio);
        else snprintf(rot, sizeof rot, "%s", i18n("Retomar"));
      } else snprintf(rot, sizeof rot, "%s", i18n("Reproduzir"));
    } else if (acts[k] == HB_TRAILER) {
      const int toca = heroTrailerNoAr() && trailer_tocando();
      snprintf(rot, sizeof rot, "%s", i18n(!toca ? "Trailer" : heroSomManual ? "Sem som" : "Áudio"));
    } else snprintf(rot, sizeof rot, "%s", i18n("Mais informações"));
    l = txt_linha_crua(TXT_NF_28M, rot, 255, 255, 255, 255);
    w = (float)l.w + 76.0f + (ic ? 42.0f : 0.0f);
    if (acts[k] == HB_TRAILER) {   // one width for its three words
      static const char *const P[3] = { "Trailer", "Áudio", "Sem som" };
      for (int q = 0; q < 3; q++) w = fmaxf(w, (float)txt_largura(TXT_NF_28M, i18n(P[q])) + 76.0f);
    }
    b = (GfxRect){ rtl_ativo() ? x - w : x, y, w, H };   // x is the start edge
    if (foc && okCliqueFil == -2 && okClique > 0.0f) { const float z = 1.0f - 0.04f * sinf(okClique * 3.14159f); b = (GfxRect){ b.x + w * (1 - z) * 0.5f, y + H * (1 - z) * 0.5f, w * z, H * z }; }
    ponteiro_alvo(b.x, b.y, b.w, b.h, ponteiroHero, NULL, 0, 0);
    // Netflix's billboard buttons: Play is always the white one with dark ink, the rest dark and
    // translucent with white ink, focused or not. Focus is told by the white ring (and the dark
    // ones lightening), so moving the focus never swaps which button is the primary one.
    if (acts[k] == HB_RETOMAR) {
      gfx_cor(b, 10.0f / H, 1.0f, 1.0f, 1.0f, a);
      ink = 0.08f;
    } else {
      const float bg = 0.16f + 0.22f * f;
      gfx_cor(b, 10.0f / H, bg, bg, bg, (0.62f + 0.23f * f) * a);
      ink = 1.0f;
    }
    if (foc && f > 0.01f)
      gfx_anel((GfxRect){ b.x - 4.0f, b.y - 4.0f, b.w + 8.0f, b.h + 8.0f }, 14.0f / (H + 8.0f), 3.0f, 1.0f, 1.0f, 1.0f, 0.92f * f * a);
    tx = b.x + (b.w - ((float)l.w + (ic ? 42.0f : 0.0f))) * 0.5f;
    if (ic && rtl_ativo()) {
      txt_desenhar_tom(l, tx, floorf(b.y + (b.h - (float)l.h) * 0.5f + 0.5f), ink, ink, ink, a);
      gfx_icone((GfxRect){ tx + (float)l.w + 12.0f, b.y + b.h * 0.5f - 15.0f, 30.0f, 30.0f }, ic, ink, ink, ink, a);
    } else {
      if (ic) { gfx_icone((GfxRect){ tx, b.y + b.h * 0.5f - 15.0f, 30.0f, 30.0f }, ic, ink, ink, ink, a); tx += 42.0f; }
      txt_desenhar_tom(l, tx, floorf(b.y + (b.h - (float)l.h) * 0.5f + 0.5f), ink, ink, ink, a);
    }
    x += (rtl_ativo() ? -1.0f : 1.0f) * (w + 20.0f);
  }
}
// The carousel dots, centred under the billboard: the title on show is the long white one, the
// rest small and dim. In RTL the sequence runs right-to-left, as the carousel itself does.
// Drawn inside nfxCapa's group opacity, so they fade with the billboard as the page scrolls.
static void nfxPontos(GfxRect r, float a) {
  const int n = heroNLista();
  int pos = heroPosDe(heroAtual);
  const float passo = n > 24 ? 14.0f : 24.0f, d = n > 24 ? 7.0f : 10.0f, longa = n > 24 ? 18.0f : 28.0f;
  const float total = longa + (float)(n - 1) * passo, y = r.y + r.h + 20.0f;
  float x = r.x + (r.w - total) * 0.5f;
  if (n < 2 || a <= 0.004f) return;
  if (pos < 0) pos = 0;
  for (int k = 0; k < n; k++) {
    const int i = rtl_ativo() ? n - 1 - k : k;
    const float w = i == pos ? longa : d;
    gfx_cor((GfxRect){ x, y, w, d }, 0.5f, 1.0f, 1.0f, 1.0f, (i == pos ? 0.95f : 0.38f) * a);
    x += w + (passo - d);
  }
}
static void nfxCapa(Uint32 agora, float u, float saida) {
  GfxRect r = { NFX_X, NFX_BB_Y - nfx.sy, NFX_BB_W, NFX_BB_H };
  const CatItem *ci = cat_item_exato(heroAtual);
  const char *arteA = arte_por_identidade(heroAtual, 2);
  // It leaves under the bar, and its light goes with it.
  const float a = (1.0f - saida) * anim_clamp(1.0f - nfx.sy / 620.0f, 0.0f, 1.0f), og = gfx_opacidade_grupo;
  float aTr;
  HcCopia c;
  (void)agora;
  heroArteRect = (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u };
  if (a <= 0.004f) return;
  if (arteA) corviva_definir(arteA, CORVIVA_HOME);
  gfx_opacidade_grupo = og * a;
  if (nfx.bbDe >= 0) { nfxArteBB(r, nfx.bbDe, 1.0f); nfxArteBB(r, heroAtual, nfx.bb); }
  else nfxArteBB(r, heroAtual, 1.0f);
  aTr = heroTrailerFade > 0.005f && heroTrailerItem == heroAtual && !heroTrailerNoCartao && nfx.sy < 1.0f ? heroTrailerFade : 0.0f;
  if (aTr > 0.0f) {
    const float cobre = aTr < 0.5f ? aTr * 2.0f : (1.0f - aTr) * 2.0f;
    if (aTr >= 0.5f) { gfx_furo_raio(r, NFX_BB_RAIO / r.h); gfx_veu_base(r, NFX_BB_RAIO / r.h, 0.55f, 0.75f); }
    if (cobre > 0.004f) gfx_cor(r, NFX_BB_RAIO / r.h, 0, 0, 0, cobre);
    // Casa (2026-12-29): the plot stays with the trailer. Behind the words the video is nearly gone, as in the other homes
    // (hcTrailer): a bright scene, or the trailer's own writing, must not cross them.
    { const float av = 0.90f * aTr, w = 620.0f;
      gfx_moldura_abrir(r, NFX_BB_RAIO);
      if (rtl_ativo()) {
        gfx_cor((GfxRect){ r.x + r.w - w, r.y, w, r.h }, 0.0f, 0, 0, 0, av);
        gfx_veu_css((GfxRect){ r.x + r.w - w - 620.0f, r.y, 620.0f, r.h }, 3, 0.0f, 1.0f, av);
      } else {
        gfx_cor((GfxRect){ r.x, r.y, w, r.h }, 0.0f, 0, 0, 0, av);
        gfx_veu_css((GfxRect){ r.x + w, r.y, 620.0f, r.h }, 2, 0.0f, 1.0f, av);
      }
      gfx_moldura_fechar(); }
  }
  if (nfx.luz > 0.01f) gfx_anel(r, NFX_BB_RAIO / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.42f * nfx.luz);
  { const int troca = nfx.bbDe >= 0;
    const float aT = troca ? anim_suave(anim_clamp((nfx.bb - 0.45f) / 0.55f, 0.0f, 1.0f)) : 1.0f;
    const float aB = troca ? anim_suave(anim_clamp(1.0f - nfx.bb / 0.45f, 0.0f, 1.0f)) : 0.0f;
    const float x = rtl_ativo() ? r.x + r.w - 40.0f : r.x + 40.0f;   // start edge
    for (int q = 0; q < 2; q++) {
      const float k = q ? aT : aB;
      if (k <= 0.004f || (!q && !troca)) continue;
      hcCopiaTitulo(&c, q ? heroAtual : nfx.bbDe, q, k);
      if (!c.ci) continue;
      nfxLogoDir(c.ci->titulo, c.logo, c.tlogo, x, r.y + 352.0f, 520.0f, 210.0f, TXT_NF_60B, 72.0f, k, rtl_ativo());
      nfxDados(&c, NULL, x, r.y + 408.0f, 900.0f, k * c.copia);
      if (c.trama && c.trama[0])
        txt_bloco_corta(TXT_NF_28, c.trama, 236, 236, 236, rtl_ativo() ? x - 780.0f : x, r.y + 445.0f, 780.0f, 42.0f, k * c.copia * c.luzTrama, 3);
      nfxBotoes(c.ci, x, r.y + 625.0f, k);
    } }
  nfxPontos(r, 1.0f - aTr);
  gfx_opacidade_grupo = og;
  if (focoHero && ci && heroNLista() > 0) {
    itemFoco.indice = heroAtual;
    itemFoco.rect = heroArteRect;
    itemFoco.arte = arteDoItem(ci, NULL);
    itemFoco.titulo = ci->titulo;
    itemFoco.genero = ci->genero;
    itemFoco.meta = ci->meta;
    publicarItemFoco();
  }
}

// ---------------------------------------------------------------- a row of landscape cards
// One 16:9 card, the same focused or not; `alvo` 1 = the one the focus is on (only the frame and the trailer care).
static void nfxCartao(int r, int c, GfxRect q, int alvo, float u, Uint32 agora) {
  const Fileira *f = &fileiras[r];
  const int idx = fileiraItemIndice(f, c), cont = nfxContinua(r);
  const CatItem *ci = cat_item_exato(idx);
  const char *cv = arte_por_identidade(idx, 0), *ch = NULL;
  const float raio = NFX_RAIO / q.h;
  const int comFoco = alvo && !focoHero && foco.fileira == r;
  GLuint th, tv = 0;
  float aV, aTr = 0.0f, rgb[3];
  alvoCard(q.x / u, q.y / u, q.w / u, q.h / u, r, c);
  if (!ci) { gfx_esqueleto(q, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f); return; }
  th = nfxLarga(r, c, &ch);
  // No wide picture (yet, or none exists): the portrait poster fills the same rect cover-cropped, never a
  // portrait card in a landscape row. It is asked for only then, so a normal row decodes one picture per card.
  if (!th && cv) tv = tex_obter_larg_qualquer(cv, NFX_CARD_W);
  aV = revela_arte(&revArte[r][c], (th || tv) != 0, agora);
  if (aV < 0.999f) { corDeEspera(th ? ch : cv, rgb); cinzaQuadro += !(th || tv); gfx_cor(q, raio, rgb[0], rgb[1], rgb[2], 1.0f); }
  if (comFoco) aTr = cartaoTrailerAlpha(idx, agora);   // the trailer plays in the card itself: it is already 16:9
  if (aTr > 0.004f) gfx_furo_raio(q, raio);
  if (th) {
    if (home_proximo_desfocar(ci, ch)) th = gfx_desfocado(th, ch);
    if (th) gfx_arte_plena(q, th, tex_aspecto(ch), raio, aV * (1.0f - aTr));
  } else if (tv) {
    if (home_proximo_desfocar(ci, cv)) tv = gfx_desfocado(tv, cv);
    if (tv) gfx_arte_plena(q, tv, tex_aspecto(cv), raio, aV * (1.0f - aTr));
  }
  { const int pct = ci->progresso;
    const float barra = cont && pct > 0 ? 1.0f : 0.0f;
    // A backdrop/episode still carries no title: the logo (or the written title) stands on every such card, at
    // the start-bottom corner (bottom-right in RTL), clear of the progress bar. The 16:9 poster already prints
    // its title, and the portrait fallback prints its own, so neither gets a second one.
    if (th && !arteComTitulo(ci, ch) && aTr < 0.996f) {
      const char *lg = artehero_logo_sessao_larg(ci, 300.0f);
      GLuint tl = lg && lg[0] ? tex_obter_logo_larg_qualquer(lg, 300.0f) : 0;
      gfx_veu_base(q, raio, 0.55f, 0.62f * aV * (1.0f - aTr));
      if (tl || !lg || !lg[0] || tex_falhou(lg))
        nfxLogoDir(ci->titulo, lg, tl, rtl_ativo() ? q.x + q.w - 24.0f : q.x + 24.0f, q.y + q.h - (barra > 0.0f ? 52.0f : 28.0f), 260.0f, 84.0f, TXT_NF_32B, 38.0f, aV * (1.0f - aTr), rtl_ativo());
    } else if (barra > 0.0f) gfx_veu_base(q, raio, 0.22f, 0.55f);
    if (barra > 0.0f) nfxBarra(q.x + 20.0f, q.y + q.h - 26.0f, q.w - 40.0f, 6.0f, pct / 100.0f, 1.0f);
    if (!cont && ajustes_selo_visto() && cat_visto(ci)) (void)badges_selo_visto(q.x, q.y, q.w, 1.0f); }
  if (comFoco) {
    GfxRect d = { q.x / u, q.y / u, q.w / u, q.h / u };
    itemFoco.indice = idx;
    itemFoco.rect = d;
    itemFoco.arte = th ? ch : cv;
    itemFoco.titulo = ci->titulo; itemFoco.genero = ci->genero; itemFoco.meta = ci->meta;
    publicarItemFoco();
    itemFoco.cartao = itemFoco.inteiro = d;
    itemFoco.raio = NFX_RAIO / u;
    itemFoco.anel = NFX_ANEL / u;
    itemFoco.anelCor[0] = itemFoco.anelCor[1] = itemFoco.anelCor[2] = 1.0f;
    itemFoco.pressao = pressaoNoCard(r, c) ? okAnelA : 0.0f;
    // "Continue watching" too, unlike the other homes: here it is a row of cards like the rest, the first one under the billboard.
    cartaoTrailerItem = idx;
    cartaoTrailerRect = d;
    cartaoTrailerPode = q.x >= 0.0f && q.y >= 0.0f;
    // Serves once the row and the page have settled under the frame (no opening left to wait for).
    cartaoTrailerServe = cartaoTrailerPode && fabsf(nfx.p[r] - (float)c) < 0.01f && nfx.sy == nfx.tit[r] - NFX_TIT_FOCO;
    if (tPrimeiraFileiraPintada < 0) { tPrimeiraFileiraPintada = (int)agora; marco("primeira fileira pintada"); }
  }
}
static void nfxVerTudo(int r, int c, GfxRect q, float u) {
  TxtLinha s = txt_linha_crua(TXT_NF_60B, rtl_ativo() ? "\xe2\x86\x90" : "\xe2\x86\x92", 255, 255, 255, 255), l = txt_linha(TXT_NF_28M, "Ver tudo", 255, 255, 255, 255);
  const float cy = q.y + q.h * 0.5f;
  alvoCard(q.x / u, q.y / u, q.w / u, q.h / u, r, c);
  gfx_cor(q, NFX_RAIO / q.h, 0.16f, 0.16f, 0.16f, 1.0f);
  nfxTxt(s, q.x + (q.w - (float)s.w) * 0.5f, cy - 26.0f, 1.0f);
  nfxTxt(l, q.x + (q.w - (float)l.w) * 0.5f, cy + 40.0f, 1.0f);
}
// The numbers of a Top 10: grey, partly behind the card, never taller than it.
static void nfxNumero(int n, float px, float pw, float y, float h, float a) {
  char s[8];
  TxtLinha l;
  float nh, nw, e;
  snprintf(s, sizeof s, "%d", n);
  l = txt_linha_crua(TXT_RANK_GRANDE, s, 96, 96, 96, 255);
  if (!l.tex || a <= 0.004f) return;
  e = fminf(1.75f, fminf((NFX_NUM + 34.0f) / (float)l.w, h / ((float)l.h * 0.86f)));
  nw = (float)l.w * e; nh = (float)l.h * e;
  gfx_rect((GfxRect){ rtl_ativo() ? px + pw - 34.0f : px + 34.0f - nw, y + h - nh * 0.86f, nw, nh }, l.tex, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
}
static int nfxPedeLarga(int r, int c) {
  const Fileira *f = &fileiras[r];
  const char *ch = c >= 0 && c < f->n ? arte_por_identidade(fileiraItemIndice(f, c), nfxContinua(r) ? 3 : formatoDeitado(f->tipo)) : NULL;
  return ch && tex_precarga_fila(ch, NFX_CARD_W) >= 0;
}
static void nfxFila(int r, float yT, float u, Uint32 agora) {
  const Fileira *f = &fileiras[r];
  const int top = nfxTop10(r), n = f->n + (f->verTudo ? 1 : 0), alvo = nfxCol(r);
  const float y = yT + NFX_TIT_CARD, p = nfx.p[r];
  float x0, wK, lK, lK1;
  int k = (int)floorf(p), vis0 = -1, vis1 = -1;
  if (planoFalta(r) || n < 1) {   // its place from the first frame
    const float num = top ? NFX_NUM : 0.0f;   // the room of the big numbers
    if (!f->titulo[0]) gfx_esqueleto((GfxRect){ nfxEspX(NFX_X, 280.0f), yT - 14.0f, 280.0f, 28.0f }, 0.35f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    for (int i = 0; i < 5; i++) gfx_esqueleto((GfxRect){ nfxEspX(NFX_X + num + (float)i * (NFX_CARD_W + NFX_VAO + num), NFX_CARD_W), y, NFX_CARD_W, NFX_CARD_H }, NFX_RAIO / NFX_CARD_H,
                                              NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    return;
  }
  if (k < 0) k = 0;
  if (k > n - 1) k = n - 1;
  // Every card is the same 16:9 rect, so the scroll is the old formula with a constant width: p is still in
  // columns, the focused card still lands at NFX_X (+ the Top 10 number's room) and x0 still walks back over
  // the cards before it. Only the Top 10 folga varies, and only at the "see all" card, which has no number.
#define NFX_LARG(c) (NFX_CARD_W)
#define NFX_FOLGA(c) (top && (c) < f->n ? NFX_NUM : 0.0f)
  wK = NFX_LARG(k); lK = NFX_FOLGA(k); lK1 = NFX_FOLGA(k + 1);
  { const float d = p - (float)k; x0 = NFX_X + lK + (lK1 - lK) * d - d * (wK + NFX_VAO + lK1); }
  while (k > 0 && x0 > -40.0f) { x0 -= NFX_FOLGA(k) + NFX_VAO; k--; x0 -= NFX_LARG(k); }
  tex_grade_movendo(fabsf(nfx.vp[r]) > 0.4f);
  tex_grade_velocidade(nfx.vp[r] / 60.0f);
  for (float x = x0; k < n && x - NFX_NUM < NV_TELA_W; k++) {
    const float w = NFX_LARG(k);
    const GfxRect q = { nfxEspX(x, w), y, w, NFX_CARD_H };
    if (x + w > -40.0f) {
      if (vis0 < 0) vis0 = k;
      vis1 = k;
      if (top && k < f->n) nfxNumero(fileiraRanking(f, k), q.x, w, y, NFX_CARD_H, 1.0f);
      if (k < f->n) nfxCartao(r, k, q, k == alvo, u, agora);
      else nfxVerTudo(r, k, q, u);
    }
    x += w + NFX_VAO + NFX_FOLGA(k + 1);
  }
  tex_grade_movendo(0);
  // The frame stays, the row runs under it.
  { const float a = nfx.rf[r];
    if (a > 0.01f) {
      const float fx = NFX_X + NFX_FOLGA(alvo);   // the focused card's own place, number's room included
      GfxRect q = { nfxEspX(fx, NFX_CARD_W), y, NFX_CARD_W, NFX_CARD_H };
      const float z = okCliqueFil == r && okClique > 0.0f ? 3.0f * sinf(okClique * 3.14159f) : 0.0f;
      nfxAnel(q, NFX_RAIO, z, a);
      if (pressaoNoCard(r, alvo)) { desenhaAnelPressao(q, NFX_RAIO, NFX_BAIXO); gfx_recorte(0.0f, NFX_BAIXO, NV_TELA_W, NV_TELA_H - NFX_BAIXO); }
    } }
  // Loading ahead: the wide pictures of the next keys, then the rest of the row from the frame outwards.
  if (r == foco.fileira && !focoHero && f->n > 0) {
    static const int V[4] = { 1, -1, 2, -2 };
    int pediu = 0;
    const int lim = f->n <= NV_PRECARGA_FILA_MAX ? f->n : 14, calmo = fabsf(nfx.vp[r]) < 1.6f;
    for (int j = 0; j < 2 && calmo && !pediu; j++) pediu = nfxPedeLarga(r, alvo + V[j]);
    for (int j = 0; j < 2 * lim && !pediu; j++) {
      const int c = alvo + ((j & 1) ? (j + 1) / 2 : -(j / 2));
      if (c < 0 || c >= f->n || (c >= vis0 && c <= vis1)) continue;
      pediu = nfxPedeLarga(r, c);
    }
    for (int j = 2; j < 4 && calmo && !pediu; j++) pediu = nfxPedeLarga(r, alvo + V[j]);
  }
#undef NFX_LARG
#undef NFX_FOLGA
}
// What the card under the frame tells. Always in the same place; it goes and comes in place.
static void nfxConta(int r, float yT) {
  static CatItem ep;
  char dados[420], antes[96] = "";
  const CatItem *ci = cat_item_exato(nfx.txItem);
  const float y = yT + NFX_TIT_CARD + NFX_CARD_H, a = nfx.txA * nfx.rf[r];
  const char *s;
  float luz;
  HcCopia c;
  if (!ci || a <= 0.004f || nfxEspecial(r)) return;
  memset(&c, 0, sizeof c);
  if (ci->episodio > 0) ci = continuar_efetivo(ci, &ep);
  if (!ci) return;
  hcDadosPartes(ci, dados, sizeof dados);
  c.ci = ci; c.dados = dados;
  if (ajustes_hero_notas()) { c.pct = heroPolegar(ci); c.pctEspera = c.pct <= 0 && heroPolegarEspera(ci); }
  if (ci->classificacao[0] && ajustes_selo_idade() && ci->episodio <= 0) c.selo = ci->classificacao;
  if (nfxTop10(r)) snprintf(antes, sizeof antes, i18n("Nº %d no Top 10"), fileiraRanking(&fileiras[r], nfxCol(r)));
  else if (nfxContinua(r) && ci->progresso > 0 && ci->restanteMin > 0) {
    if (ci->restanteMin >= 60) snprintf(antes, sizeof antes, i18n("%d h %02d min restantes"), ci->restanteMin / 60, ci->restanteMin % 60);
    else snprintf(antes, sizeof antes, i18n("%d min restantes"), ci->restanteMin);
  }
  { const float sx = NFX_X + (nfxTop10(r) ? NFX_NUM : 0.0f);   // under the focused card, not under its number
    nfxDados(&c, antes, rtl_ativo() ? NV_TELA_W - sx : sx, y + NFX_META, NFX_CONTA_W, a);
    s = heroTrama(ci, &luz);
    if (s[0]) txt_bloco_corta(TXT_NF_28, s, 188, 188, 188, rtl_ativo() ? NV_TELA_W - sx - NFX_CONTA_W : sx, y + NFX_TRAMA - 19.0f, NFX_CONTA_W, NFX_TRAMA_L, a * luz, 2); }
}

// ---------------------------------------------------------------- the page
static void nfxFundo(void) {
  const char *arte = arte_por_identidade(heroAtual, 2);
  const float a = nfx.comCapa ? anim_clamp(1.0f - nfx.sy / 760.0f, 0.0f, 1.0f) : 0.0f;
  gfx_ambiente(0.0f);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  if (a > 0.004f) {
    const float *c = hcArteEst(arte)->rgb;
    // The picture's own colour, brightest under the bar and gone at the foot of the page.
    float m = fmaxf(c[0], fmaxf(c[1], c[2])), k = m > 0.02f ? fminf(2.4f, 0.42f / m) : 1.0f;
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_VEU_CSS, 0.9f, 1.0f, 1.12f, 0.0f, c[0] * k, c[1] * k, c[2] * k, a);
  }
}
static void nfxTitulo(int r, float yT, float a) {
  const char *t = fileiras[r].titulo;
  char sem[96];
  if (!ajustes_sufixo_tipo() && t) {
    const char *u = NULL, *c = strstr(t, " - ");
    while (c) { u = c; c = strstr(c + 3, " - "); }
    if (u && (!strcmp(u + 3, "Filme") || !strcmp(u + 3, "S\xc3\xa9rie") || !strcmp(u + 3, i18n("Filme")) || !strcmp(u + 3, i18n("S\xc3\xa9rie")) ||
              desc_rotulo_tipo_cru(u + 3))) {
      size_t n = (size_t)(u - t);
      if (n >= sizeof sem) n = sizeof sem - 1;
      memcpy(sem, t, n); sem[n] = 0; t = sem;
    }
  }
  if (t && t[0]) {
    // Netflix Arabic row title: chevron first at the start edge, title after it in reading order. In RTL that
    // is the far right -- "› الأكثر مشاهدة الآن" -- title right-aligned just left of the chevron; in LTR the
    // title stands at the left with the same chevron after it. An icon, not a glyph, so Cairo need not carry it.
    TxtLinha l = txt_linha_corta(TXT_NF_32B, t, 255, 255, 255, 255, NFX_BB_W - NFX_CHEV - NFX_CHEV_VAO);
    if (rtl_ativo()) {
      gfx_icone((GfxRect){ nfxDirX() - NFX_CHEV, yT - NFX_CHEV * 0.5f, NFX_CHEV, NFX_CHEV }, "aj_chevron-right", 1.0f, 1.0f, 1.0f, a);
      nfxTxt(l, nfxDirX() - NFX_CHEV - NFX_CHEV_VAO - (float)l.w, yT, a);
    } else {
      nfxTxt(l, NFX_X, yT, a);
      gfx_icone((GfxRect){ NFX_X + (float)l.w + NFX_CHEV_VAO, yT - NFX_CHEV * 0.5f, NFX_CHEV, NFX_CHEV }, "aj_chevron-right", 1.0f, 1.0f, 1.0f, a);
    }
  }
}
static void nfxDesenhar(Uint32 agora) {
  const float u = gfx_escala_txt(), pd = detail_progresso();
  const int vazio = homevazio_ativo(planoReais());
  const float cinema = trailercinema_t(&heroCinema), desce = pd * NV_TELA_H * 0.08f + cinema * NV_CINEMA_DESCE;
  homeResidencia();
  temItemFoco = 0; temCartaoFoco = 0; cwnFoco.tem = 0; temAncoraFoco = 0;
  cobreComeca();
#ifdef NV_TOUCH_UI
  if (!telefoneui_ativo()) { toqueHomeLimpar(); toqueHeroCancelar(); }
#endif
  cartaoTrailerItem = -1; cartaoTrailerPode = cartaoTrailerServe = 0;
  amigostitulo_atualizar();
  homePintadaEm = agora ? agora : 1u;
  gfx_borda_foco_atual = 0.0f;
  { ESCALA_REAL_INI();
    nfxFundo();
    if (nfx.comCapa && !vazio) {
      gfx_recorte(0.0f, NFX_BAIXO, NV_TELA_W, NV_TELA_H - NFX_BAIXO);
      nfxCapa(agora, u, pd);
      gfx_sem_recorte();
    }
    ESCALA_REAL_FIM(); }
  if (pd >= 0.996f) { gfx_borda_foco_atual = 1.0f; return; }
  if (vazio) homevazio_desenhar(1.0f - pd);
  else if (nFileiras < 1) {
    const int tab = homeFiltroTipo();
    ESCALA_REAL_INI();
    const float y = nfx.comCapa ? NFX_TIT_CAPA : 420.0f;
    { TxtLinha l = txt_linha(TXT_NF_32B, tab == 1 ? "Nenhuma fileira de filmes" : tab == 2 ? "Nenhuma fileira de séries" : "Nenhuma fileira ativa", 255, 255, 255, 255);
      nfxTxt(l, rtl_ativo() ? nfxDirX() - (float)l.w : NFX_X, y, 1.0f); }
    txt_bloco(TXT_NF_28, tab ? "Ative catálogos deste tipo em Ajustes, na categoria Fileiras da Home."
                             : "Ative fileiras em Ajustes, na categoria Fileiras da Home.", 188, 188, 188, NFX_X, y + 34.0f, NFX_BB_W, 40.0f, 1.0f, 2);
    ESCALA_REAL_FIM();
  }
  fileirasVistasEm = agora ? agora : 1u;
  for (int r = 0; r < (vazio || cinema >= 0.996f ? 0 : nFileiras); r++) {
    const float yT = nfx.tit[r] - nfx.sy + desce, y = yT + NFX_TIT_CARD;
    float a;
    if (r < MAX_FIL) filY[r] = (yT - 20.0f) / u;
    if (yT - 30.0f > NV_TELA_H || y + nfx.h[r] < NFX_BAIXO) continue;
    // Above the one in focus a row goes out while it leaves, and it does not come back over the bar.
    a = (NFX_APAGADA + (1.0f - NFX_APAGADA) * nfx.rf[r]) * (1.0f - pd) * (1.0f - cinema) * anim_clamp((y + nfx.h[r] - NFX_BAIXO) / 360.0f, 0.0f, 1.0f);
    if (a <= 0.004f) continue;
    gfx_opacidade_grupo = a;
    { ESCALA_REAL_INI();
      gfx_recorte(0.0f, NFX_BAIXO, NV_TELA_W, NV_TELA_H - NFX_BAIXO);
      nfxTitulo(r, yT, 1.0f);
      if (!nfxEspecial(r)) { nfxFila(r, yT, u, agora); gfx_opacidade_grupo = (1.0f - pd) * (1.0f - cinema); if (r == foco.fileira || nfx.rf[r] > 0.5f) nfxConta(r, yT); }
      ESCALA_REAL_FIM(); }
    if (nfxEspecial(r)) {   // friends, channels and collections keep their own drawing, in the layer it was made for
      const float cardY = y / u;
      gfx_recorte(0.0f, NFX_BAIXO / u, NV_TELA_W, NV_TELA_H - NFX_BAIXO / u);
      gfx_borda_foco_atual = 1.0f;
      if (planoFalta(r)) planoSagomas(r, cardY - NFX_TIT_CARD / u, cardY);
      else if (fileiras[r].tipo == FILEIRA_SOCIAL)
        amigosfil_desenhar(homeConteudoX() + bordaX(r), cardY, alturaFil(r), NFX_BAIXO / u, foco.fileira == r && !focoHero, foco.coluna, agora);
      else if (fileiras[r].tipo == FILEIRA_CANAIS) desenhaCanais(r, cardY, agora);
      else desenhaAtalhos(r, cardY);
      gfx_borda_foco_atual = 0.0f;
      if (foco.fileira == r && !focoHero && fileiras[r].tipo == FILEIRA_SOCIAL) temItemFoco = 0;
    }
    gfx_opacidade_grupo = 1.0f;
    gfx_sem_recorte();
  }
  { ESCALA_REAL_INI();
    const int fora = desc_catalogos_fora() + cortadasPeloLimite;
    if (fora > 0 && nFileiras > 0 && !vazio && cinema < 0.996f) {
      const int r = nFileiras - 1;
      const float y = nfx.tit[r] - nfx.sy + desce + (nfxEspecial(r) ? NFX_TIT_CARD + nfx.h[r] + NFX_VAO_FIL : NFX_PASSO);
      char av[160];
      snprintf(av, sizeof av, fora == 1 ? i18n("Cabe %d fileira a mais aqui") : i18n("Cabem %d fileiras a mais aqui"), fora);
      { TxtLinha l1 = txt_linha_crua(TXT_NF_28M, av, 200, 200, 200, 255);
        TxtLinha l2 = txt_linha(TXT_NF_28, "Ajustes  ·  Fileiras da Home  ·  Limite de fileiras", 150, 150, 150, 255);
        nfxTxt(l1, rtl_ativo() ? nfxDirX() - (float)l1.w : NFX_X, y, 1.0f - pd);
        nfxTxt(l2, rtl_ativo() ? nfxDirX() - (float)l2.w : NFX_X, y + 42.0f, 1.0f - pd); }
    }
    if (sairPerguntadoEm && SDL_GetTicks() - sairPerguntadoEm <= HOME_SAIR_MS) {
      TxtLinha t = txt_linha(TXT_NF_28M, "Aperte Voltar de novo para sair do aplicativo", 255, 255, 255, 255);
      const GfxRect b = { floorf((NV_TELA_W - (float)t.w - 72.0f) * 0.5f), NV_TELA_H - 132.0f, (float)t.w + 72.0f, 76.0f };
      gfx_cor(b, 0.5f, 0.17f, 0.17f, 0.17f, 1.0f);
      nfxTxt(t, b.x + 36.0f, b.y + 38.0f, 1.0f);
    }
    ESCALA_REAL_FIM(); }
  gfx_borda_foco_atual = 1.0f;
  gfx_opacidade_grupo = 1.0f;
  gfx_sem_recorte();
  { static TexLookahead adiante;
    int parado = tex_lookahead_parado(&adiante, nfx.sy);
    if (foco.fileira >= 0 && foco.fileira < nFileiras && fabsf(nfx.vp[foco.fileira]) > 0.02f) parado = 0;
    cartazcor_passo(parado);
    cinzaUltimo = cinzaQuadro; cinzaQuadro = 0;
    // Still: the row below and the one above, the landscape cards that will be on screen.
    if (parado && pd <= 0.001f) {
      static const int V[3] = { 1, 2, -1 };
      const int base = focoHero ? -1 : foco.fileira;
      for (int j = 0, pediu = 0; j < 3 && !pediu; j++) {
        const int r = base + V[j];
        if (r < 0 || r >= nFileiras || fileiras[r].tipo == FILEIRA_SOCIAL || fileiraEhCanal(&fileiras[r])) continue;
        // The wide picture of the card the focus would land on comes first.
        if (j != 1 && fileiras[r].tipo != FILEIRA_CATALOGOS && !planoFalta(r)) pediu = nfxPedeLarga(r, nfxCol(r));
        for (int i = 0, c0 = nfxCol(r); i < 6 && !pediu; i++) {
          if (c0 + i >= fileiras[r].n) break;
          pediu = fileiras[r].tipo == FILEIRA_CATALOGOS ? tex_lookahead_pedir(arteColecao(r, c0 + i), larguraFil(r))
                : tex_lookahead_pedir(arte_por_identidade(fileiraItemIndice(&fileiras[r], c0 + i), nfxContinua(r) ? 3 : formatoDeitado(fileiras[r].tipo)), NFX_CARD_W);
        }
      }
    } }
}
// For homeResidencia: what this style keeps in memory of row `r`.
static void nfxResidencia(int r) {
  const Fileira *f = &fileiras[r];
  const int c0 = nfxCol(r), perto = r == foco.fileira;
  for (int c = perto && f->n <= NV_PRECARGA_FILA_MAX ? 0 : c0 - 2; c < f->n; c++) {
    if (c < 0) continue;
    if (c > c0 + 7 && !(perto && f->n <= NV_PRECARGA_FILA_MAX)) break;
    if (f->tipo == FILEIRA_CATALOGOS) { tex_residencia_marcar(arteColecao(r, c), r); continue; }
    { const int idx = fileiraItemIndice(f, c);
      tex_residencia_marcar(arte_por_identidade(idx, nfxContinua(r) ? 3 : formatoDeitado(f->tipo)), r);
      if (abs(c - c0) <= (perto ? 2 : 0)) tex_residencia_marcar(arte_por_identidade(idx, 0), r); }
  }
}
