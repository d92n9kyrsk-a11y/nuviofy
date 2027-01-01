// Casa (2026-12-29): NEWFLIX, the fourth home style (HOME_LAYOUT_NEWFLIX). Included by home.c right before home_desenhar_.
//
// Asked by the owner on 29/12 ("identical to Netflix, home, search, episodes and ratings too"). The measures come from
// Netflix's own pictures of its TV app at 1920x1080. Not taken from there: logo, red N, sound and typeface.
//
// home.c goes on running everything that is not drawing (rows, focus, highlight, trailers, OK, menus): here are only the
// place of things and their movement. Numbers are REAL px of 1920x1080: the whole page is drawn at factor 1.
//
// Cino (nuvioX): black page, charcoal cards, white titles/play/focus ring, gray secondary text and a hot
// pink/magenta accent (NFX_MAGENTA in newflix.h: progress bars + hero TOP 10 badge). The hero is a huge
// wide rounded card with a thin light frame; under it a row of wide dark genre cards (cinoGeneros in
// home.c, which also owns its focus step between hero and row 0 and opening a genre). Cairo, RTL Arabic,
// portrait posters opening to landscape on focus, bell and library are untouched.
//
// The rule of the page: the frame never moves. The card in focus is always at NFX_X and the row runs under it; the row in
// focus is always at the same height and the page runs under it. The poster under the frame opens to a wide picture, and
// what it tells is written below it, in a place kept for it since the first frame.
#include "newflix.h"
#define NFX_BB_Y      141.0f    // the billboard
#define NFX_BB_W     1784.0f
#define NFX_BB_H      765.0f
#define NFX_BB_RAIO    32.0f    // Cino: generously rounded hero card
// nuvioX (AJ_X_CARTAZ_TAM): the poster size scales the whole card geometry
// (width, height, the opened 16:9 width and the row pitch below), medium
// (k=1) being the measures of always. Focus/columns are logical, so nothing
// else moves: the frame stays at NFX_X and rows run under it as before.
#define NFX_CARD_W    (311.0f * ajustes_x_cartaz_k())
#define NFX_CARD_H    (502.0f * ajustes_x_cartaz_k())
#define NFX_ABERTO_W  (892.0f * ajustes_x_cartaz_k())    // 502 * 16 / 9, scaled with the card
#define NFX_VAO        18.0f
#define NFX_TIT_FOCO  153.0f    // centre of the title of the row in focus
#define NFX_TIT_CARD   35.0f    // from there to the cards
#define NFX_TIT_CAPA  962.0f    // the first row's title under the billboard
#define NFX_PASSO     (793.0f + 502.0f * (ajustes_x_cartaz_k() - 1.0f))    // row pitch: the gap under a row is kept at every size
#define NFX_VAO_FIL   104.0f    // under a row that is not of posters (friends, channels, collections)
#define NFX_META       39.0f    // under the card: centre of the facts line, then of the two lines of the plot
#define NFX_TRAMA      81.0f
#define NFX_TRAMA_L    40.0f
#define NFX_APAGADA     0.42f   // a row without the focus
#define NFX_NUM       132.0f    // room for the big number of a Top 10
#define NFX_OMEGA       8.6f    // critically damped: 0.8-0.9 s, as in the recordings
#define NFX_OMEGA_AB   11.0f
#define NFX_TROCA       0.80f   // the poster is gone at this point of the opening
#define NFX_CHEV       28.0f    // the row title's chevron, at the title's start edge (right edge in RTL)
#define NFX_CHEV_VAO   10.0f
// Cino genre cards under the hero: one row of six wide charcoal cards filling the hero's width.
// Page y of their top; the first row's title is pushed down by CINO_GEN_PASSO to make room.
#define CINO_GEN_Y     (NFX_BB_Y + NFX_BB_H + 24.0f)   // 930
#define CINO_GEN_H     100.0f
#define CINO_GEN_RAIO   18.0f
#define CINO_GEN_PASSO 100.0f    // first title: 962 -> 1062 (genre cards 930..1030, title peeks below)
#define CINO_GEN_SY    670.0f    // page scroll with the genre row in focus: cards at 260, row 0 under them

static struct {
  float sy, vsy;                       // how far the page has gone
  float p[MAX_FIL], vp[MAX_FIL];       // the column under the frame, in columns
  float rf[MAX_FIL], vrf[MAX_FIL];     // how much of the focus the row has
  float ab[MAX_FIL], vab[MAX_FIL];     // how much its cards may open: 0 while it runs fast
  unsigned chave[MAX_FIL];
  // Whether the wide picture of a card is there. A card without it stays a poster: it opens when it has it, never halfway.
  struct { unsigned fila; int c, idx; float a, v; Uint32 em; } pr[12];
  float tit[MAX_FIL], h[MAX_FIL];      // page y of the title's centre, height of the cards
  int n, pronto, comCapa;
  unsigned focoChave;
  int focoItem;                        // title under the frame, and since when
  Uint32 focoEm;
  int txItem; float txA;               // what is written under the frame
  int bbDe, bbItem; Uint32 bbEm;       // billboard: the title that leaves, the one there, when it changed
  float bb, luz;                       // light of the focus on the billboard
  float genRf, vGenRf;                 // Cino: how much of the focus the genre row has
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

// The wide picture a card opens to: its address, and its texture once it can be drawn.
static GLuint nfxLarga(int r, int c, const char **arte) {
  const Fileira *f = &fileiras[r];
  const char *ch = c >= 0 && c < f->n ? arte_por_identidade(fileiraItemIndice(f, c), nfxContinua(r) ? 3 : formatoDeitado(f->tipo)) : NULL;
  const GLuint t = ch ? tex_obter_larg_qualquer(ch, NFX_ABERTO_W) : 0;
  if (arte) *arte = ch;
  return t && tex_aspecto(ch) > 1.2f ? t : 0;
}
static int nfxProntaAcha(int r, int c) {
  const int idx = fileiraItemIndice(&fileiras[r], c);
  for (int i = 0; i < 12; i++) if (nfx.pr[i].em && nfx.pr[i].c == c && nfx.pr[i].idx == idx && nfx.pr[i].fila == nfx.chave[r]) return i;
  return -1;
}
static void nfxPronta(int r, int c, float dt, Uint32 agora) {
  int i, k = 0;
  GLuint t;
  if (c < 0 || c >= fileiras[r].n) return;
  t = nfxLarga(r, c, NULL);
  if ((i = nfxProntaAcha(r, c)) < 0) {
    for (int j = 1; j < 12; j++) if (nfx.pr[j].em < nfx.pr[k].em) k = j;
    i = k;
    nfx.pr[i].fila = nfx.chave[r]; nfx.pr[i].c = c; nfx.pr[i].idx = fileiraItemIndice(&fileiras[r], c); nfx.pr[i].em = 0;
  }
  if (nfx.pr[i].em == agora) return;
  if (!nfx.pr[i].em || agora - nfx.pr[i].em > 250u) { nfx.pr[i].a = t ? 1.0f : 0.0f; nfx.pr[i].v = 0.0f; }   // not on its way open: nothing to animate
  else if (t || nfx.pr[i].a > 0.0f) nfx.pr[i].a = nfxMola(&nfx.pr[i].v, nfx.pr[i].a, 1.0f, dt, NFX_OMEGA, 0.001f);
  nfx.pr[i].em = agora ? agora : 1u;
}

static void nfxAtualizar(float dt, Uint32 agora) {
  const float u = gfx_escala_txt();
  const int capa = ajustes_hero_ligado() && cat_n() > 0;
  int alvo, item = -1, salta = !nfx.pronto || nfx.comCapa != capa;
  float y = capa ? NFX_TIT_CAPA + CINO_GEN_PASSO : NFX_TIT_FOCO, s;   // Cino: room for the genre cards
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
  if (!capa) cinoGenFoco = 0;   // Cino: no hero, no genre row (it lives under the billboard)
  // alvo -2 = the Cino genre row, a focus step of its own between the hero (-1) and row 0.
  alvo = cinoGenFoco && capa ? -2 : focoHero && capa ? -1 : foco.fileira >= 0 && foco.fileira < nFileiras ? foco.fileira : capa ? -1 : 0;
  s = alvo == -2 ? CINO_GEN_SY : alvo < 0 || nFileiras < 1 ? 0.0f : nfx.tit[alvo] - NFX_TIT_FOCO;
  nfx.genRf = nfxMola(&nfx.vGenRf, nfx.genRf, alvo == -2 ? 1.0f : 0.0f, dt, NFX_OMEGA_AB, 0.002f);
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
      nfx.chave[r] = ch; nfx.p[r] = (float)c; nfx.rf[r] = quer; nfx.ab[r] = 1.0f;
      nfx.vp[r] = nfx.vrf[r] = nfx.vab[r] = 0.0f;
    }
    nfx.p[r] = nfxMola(&nfx.vp[r], nfx.p[r], (float)c, dt, NFX_OMEGA, 0.001f);
    nfx.rf[r] = nfxMola(&nfx.vrf[r], nfx.rf[r], quer, dt, NFX_OMEGA_AB, 0.002f);
    nfx.ab[r] = nfxMola(&nfx.vab[r], nfx.ab[r], fabsf((float)c - nfx.p[r]) > 1.5f ? 0.0f : 1.0f, dt, NFX_OMEGA_AB, 0.002f);
  }
  // The row in focus: the card the focus goes to, from the first frame, and the two under the frame. The row that loses it: its two.
  for (int r = 0; r < nFileiras; r++) if ((r == alvo || nfx.rf[r] > 0.0f) && !nfxEspecial(r) && !planoFalta(r)) {
    const int k = (int)floorf(nfx.p[r]), c = nfxCol(r);
    if (nfx.p[r] > (float)k || k != c) { nfxPronta(r, k, dt, agora); if (k + 1 != c) nfxPronta(r, k + 1, dt, agora); }
    nfxPronta(r, c, dt, agora);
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
      gfx_cor(b, 0.5f, 1.0f, 1.0f, 1.0f, a);   // Cino capsule: white play
      ink = 0.08f;
    } else {
      const float bg = 0.16f + 0.22f * f;
      gfx_cor(b, 0.5f, bg, bg, bg, (0.62f + 0.23f * f) * a);   // Cino capsule: translucent gray
      ink = 1.0f;
    }
    if (foc && f > 0.01f)
      gfx_anel((GfxRect){ b.x - 4.0f, b.y - 4.0f, b.w + 8.0f, b.h + 8.0f }, 0.5f, 3.0f, 1.0f, 1.0f, 1.0f, 0.92f * f * a);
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
// The carousel dots, centred inside the foot of the billboard (Cino): the title on show is the long white one, the
// rest small and dim. In RTL the sequence runs right-to-left, as the carousel itself does.
// Drawn inside nfxCapa's group opacity, so they fade with the billboard as the page scrolls.
static void nfxPontos(GfxRect r, float a) {
  const int n = heroNLista();
  int pos = heroPosDe(heroAtual);
  const float passo = n > 24 ? 14.0f : 24.0f, d = n > 24 ? 7.0f : 10.0f, longa = n > 24 ? 18.0f : 28.0f;
  const float total = longa + (float)(n - 1) * passo, y = r.y + r.h - 34.0f;   // Cino: inside the hero's foot, genre cards own the strip below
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
// Cino TOP 10 badge: only when the hero title really is in a Top 10 row (first ten columns, same
// imdb+type); rank from that row. No data, no badge -- never invented.
static int nfxTop10Rank(const CatItem *ci) {
  if (!ci || !ci->imdb[0]) return 0;
  for (int r = 0; r < nFileiras; r++) {
    if (!nfxTop10(r)) continue;
    for (int c = 0; c < fileiras[r].n && c < 10; c++) {
      const CatItem *o = cat_item_exato(fileiraItemIndice(&fileiras[r], c));
      if (o && !strcmp(o->imdb, ci->imdb) && !strcmp(o->tipo, ci->tipo)) return fileiraRanking(&fileiras[r], c);
    }
  }
  return 0;
}
static void nfxSeloTop10(GfxRect r, const CatItem *ci, float a) {
  const int rank = nfxTop10Rank(ci);
  char s[64];
  TxtLinha l, chip;
  float w, cw;
  const float h = 48.0f, pad = 14.0f, gap = 12.0f;
  GfxRect b;
  if (!rank || a <= 0.004f) return;
  if (rtl_ativo()) snprintf(s, sizeof s, "#%d ضمن الترتيب الأسبوعي", rank);
  else snprintf(s, sizeof s, i18n("Nº %d no Top 10"), rank);
  l = txt_linha_crua(TXT_NF_28B, s, 255, 255, 255, 255);
  chip = txt_linha_crua(TXT_NF_28B, "TOP 10", 255, 255, 255, 255);
  cw = (float)chip.w + 24.0f;
  w = cw + gap + (float)l.w + 2.0f * pad;
  // Bottom-left in RTL (the buttons are on the right there); mirrored in LTR so it never sits on them.
  b = (GfxRect){ rtl_ativo() ? r.x + 28.0f : r.x + r.w - 28.0f - w, r.y + r.h - 28.0f - h, w, h };
  gfx_cor(b, 12.0f / h, 0.05f, 0.05f, 0.06f, 0.82f * a);   // Cino dark pill
  { float cr, cg, cb; ajustes_cor_interface(&cr, &cg, &cb);   // nuvioX: cor da interface
    gfx_cor((GfxRect){ b.x + pad, b.y + 8.0f, cw, h - 16.0f }, 8.0f / (h - 16.0f), cr, cg, cb, a); }
  nfxTxt(chip, b.x + pad + (cw - (float)chip.w) * 0.5f, b.y + h * 0.5f, a);
  nfxTxt(l, b.x + pad + cw + gap, b.y + h * 0.5f, a);
}
// Cino hero facts: فيلم · حركة · رعب · 1959 · 2س · 7.5
// (type, up to two genres, year, duration, rating x10). Empty when the
// title is not a movie/series, so social/collection heroes keep c.dados.
static int nfxDadosCino(const CatItem *ci, char *dst, size_t n) {
  char ano[28] = "", dur[64] = "", gen[160];
  const char *p[6];
  char g1[64] = "", g2[64] = "", nota[16] = "";
  int np = 0;
  size_t o = 0;
  if (!ci || (strcmp(ci->tipo, "movie") && strcmp(ci->tipo, "series"))) return 0;
  p[np++] = rtl_ativo() ? (!strcmp(ci->tipo, "movie") ? "فيلم" : "مسلسل")
                        : i18n(!strcmp(ci->tipo, "movie") ? "Filme" : "Série");
  snprintf(gen, sizeof gen, "%s", ci->genero);
  { char *q = gen;   // genero is "type · genre · genre": skip the type segment
    for (int seg = 0; q && *q && np < 3; seg++) {
      char *sep = strstr(q, NV_R_SEP);
      if (sep) *sep = 0;
      while (*q == ' ') q++;
      if (seg > 0 && *q) {
        char *g = np == 1 ? g1 : g2;
        snprintf(g, 64, "%s", i18n(q));
        p[np++] = g;
      }
      q = sep ? sep + strlen(NV_R_SEP) : NULL;
    } }
  if (ci->meta[0]) {
    partirMeta(ci->meta, ano, sizeof ano, dur, sizeof dur);
    if (ano[0] && !dur[0])
      for (const char *c = ano; *c; c++) if (*c < '0' || *c > '9') { snprintf(dur, sizeof dur, "%s", ano); ano[0] = 0; break; }
  }
  if (ano[0]) p[np++] = ano;
  if (dur[0]) p[np++] = dur;
  if (ci->nota > 0 && ci->nota <= 100) { snprintf(nota, sizeof nota, "%d.%d", ci->nota / 10, ci->nota % 10); p[np++] = nota; }
  dst[0] = 0;
  for (int i = 0; i < np; i++) {
    int k = snprintf(dst + o, n - o, "%s%s", o ? NV_R_SEP : "", p[i]);
    if (k < 0 || (size_t)k >= n - o) break;
    o += (size_t)k;
  }
  return dst[0] != 0;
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
  { // Cino: the text side of the backdrop is darkened so logo/meta/plot read over any art.
    const float w = 980.0f, av = 0.62f;
    gfx_moldura_abrir(r, NFX_BB_RAIO);
    if (rtl_ativo()) {
      gfx_cor((GfxRect){ r.x + r.w - 620.0f, r.y, 620.0f, r.h }, 0.0f, 0, 0, 0, av);
      gfx_veu_css((GfxRect){ r.x + r.w - w, r.y, w - 620.0f, r.h }, 3, 0.0f, 1.0f, av);
    } else {
      gfx_cor((GfxRect){ r.x, r.y, 620.0f, r.h }, 0.0f, 0, 0, 0, av);
      gfx_veu_css((GfxRect){ r.x + 620.0f, r.y, w - 620.0f, r.h }, 2, 0.0f, 1.0f, av);
    }
    gfx_moldura_fechar();
  }
  // Cino: a thin light frame around the hero card at all times; focus only brightens it.
  gfx_anel(r, NFX_BB_RAIO / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.30f + 0.45f * nfx.luz);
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
      { char meta[420]; HcCopia cm = c;
        if (nfxDadosCino(c.ci, meta, sizeof meta)) { cm.dados = meta; cm.pct = 0; cm.pctEspera = 0; cm.selo = NULL; }
        nfxDados(&cm, NULL, x, r.y + 408.0f, 900.0f, k * c.copia); }
      if (c.trama && c.trama[0]) {
        if (rtl_ativo())   // each Arabic line ends at the right edge, as in Cino
          txt_bloco_corta_crua_dir(TXT_NF_28, c.trama, 236, 236, 236, x, r.y + 445.0f, 780.0f, 42.0f, k * c.copia * c.luzTrama, 3);
        else
          txt_bloco_corta(TXT_NF_28, c.trama, 236, 236, 236, x, r.y + 445.0f, 780.0f, 42.0f, k * c.copia * c.luzTrama, 3);
      }
      nfxBotoes(c.ci, x, r.y + 625.0f, k);
      nfxSeloTop10(r, c.ci, k);   // Cino magenta TOP 10 badge, bottom-left in RTL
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

// ---------------------------------------------------------------- a row of posters
// One card. `o` how far it is open, `alvo` 1 = the one the focus is on.
static void nfxCartao(int r, int c, GfxRect q, float o, int alvo, float u, Uint32 agora) {
  const Fileira *f = &fileiras[r];
  const int idx = fileiraItemIndice(f, c), cont = nfxContinua(r);
  const CatItem *ci = cat_item_exato(idx);
  const char *cv = arte_por_identidade(idx, 0), *ch = NULL;
  const float raio = NFX_RAIO / q.h;
  const int comFoco = alvo && !focoHero && !cinoGenFoco && foco.fileira == r;   // Cino: genre row holds the focus, no card does
  GLuint tv, th = 0;
  float aV, m = 0.0f, aTr = 0.0f, rgb[3];
  alvoCard(q.x / u, q.y / u, q.w / u, q.h / u, r, c);
  if (!ci) { gfx_esqueleto(q, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f); return; }
  tv = cv ? tex_obter_larg_qualquer(cv, NFX_CARD_W) : 0;
  aV = revela_arte(&revArte[r][c], tv != 0, agora);
  if (o > 0.0f || comFoco) {
    th = nfxLarga(r, c, &ch);
    // One movement: while the frame widens, the wide picture is there at its own size (the frame uncovers it) and the poster, at its
    // own size too, dissolves on it. Neither of the two is ever enlarged.
    m = th ? anim_suave(anim_clamp(o / NFX_TROCA, 0.0f, 1.0f)) : 0.0f;
  }
  if (aV < 0.999f && m <= 0.0f) { corDeEspera(cv, rgb); cinzaQuadro += !tv; gfx_cor(q, raio, rgb[0], rgb[1], rgb[2], 1.0f); }
  if (th && m > 0.0f) {
    if (comFoco && o >= 0.999f) aTr = cartaoTrailerAlpha(idx, agora);
    if (aTr > 0.004f) gfx_furo_raio(q, raio);
    if (home_proximo_desfocar(ci, ch)) th = gfx_desfocado(th, ch);
    if (th) gfx_arte_plena(q, th, tex_aspecto(ch), raio, 1.0f - aTr);
  }
  if (tv && m < 0.996f && aV > 0.004f) {
    if (home_proximo_desfocar(ci, cv)) tv = gfx_desfocado(tv, cv);
    if (tv && m > 0.0f) {
      const float sobra = (q.w - NFX_CARD_W) * 0.5f;
      gfx_arte_solta((GfxRect){ q.x + sobra, q.y, NFX_CARD_W, q.h }, tv, tex_aspecto(cv), raio, fminf(0.5f, sobra * 1.6f / NFX_CARD_W), aV * (1.0f - m));
    } else if (tv) gfx_arte_plena(q, tv, tex_aspecto(cv), raio, aV);
  }
  { const float al = anim_clamp((o - 0.66f) / 0.34f, 0.0f, 1.0f) * m;
    const int pct = ci->progresso;
    const float barra = cont && pct > 0 ? 1.0f : 0.0f;
    if (al > 0.004f && !arteComTitulo(ci, ch)) {
      const char *lg = artehero_logo_sessao_larg(ci, 420.0f);
      GLuint tl = lg && lg[0] ? tex_obter_logo_larg_qualquer(lg, 420.0f) : 0;
      gfx_veu_base(q, raio, 0.55f, 0.62f * al);
      if (tl || !lg || !lg[0] || tex_falhou(lg))
        nfxLogoDir(ci ? ci->titulo : NULL, lg, tl, rtl_ativo() ? q.x + q.w - 28.0f : q.x + 28.0f, q.y + q.h - (barra > 0.0f ? 52.0f : 32.0f), 400.0f, 170.0f, TXT_NF_44B, 52.0f, al, rtl_ativo());
    } else if (barra > 0.0f) gfx_veu_base(q, raio, 0.22f, 0.55f);
    if (barra > 0.0f) nfxBarra(q.x + 20.0f, q.y + q.h - 26.0f, q.w - 40.0f, 6.0f, pct / 100.0f, 1.0f);
    if (!cont && o < 0.5f && ajustes_selo_visto() && cat_visto(ci)) (void)badges_selo_visto(q.x, q.y, q.w, 1.0f - o * 2.0f); }
  if (comFoco) {
    GfxRect d = { q.x / u, q.y / u, q.w / u, q.h / u };
    itemFoco.indice = idx;
    itemFoco.rect = d;
    itemFoco.arte = th && m > 0.5f ? ch : cv;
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
    cartaoTrailerServe = cartaoTrailerPode && th && o >= 0.999f && nfx.sy == nfx.tit[r] - NFX_TIT_FOCO;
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
// The numbers of a Top 10: grey, partly behind the poster.
static void nfxNumero(int n, float px, float pw, float y, float h, float a, int magenta) {
  char s[8];
  TxtLinha l;
  float nh, nw, e;
  snprintf(s, sizeof s, "%d", n);
  // nuvioX/Cino: the weekly Top 10 numerals are hot magenta, other rankings grey.
  l = magenta ? txt_linha_crua(TXT_RANK_GRANDE, s, 255, 45, 149, 255)
              : txt_linha_crua(TXT_RANK_GRANDE, s, 96, 96, 96, 255);
  if (!l.tex || a <= 0.004f) return;
  e = fminf(1.75f, (NFX_NUM + 34.0f) / (float)l.w);
  nw = (float)l.w * e; nh = (float)l.h * e;
  gfx_rect((GfxRect){ rtl_ativo() ? px + pw - 34.0f : px + 34.0f - nw, y + h - nh * 0.86f, nw, nh }, l.tex, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
}
static float nfxAbre(int r, int c) {
  const float d = fabsf((float)c - nfx.p[r]);
  int i;
  if (d >= 1.0f || c >= fileiras[r].n || (i = nfxProntaAcha(r, c)) < 0) return 0.0f;
  return (1.0f - d) * nfx.rf[r] * nfx.ab[r] * nfx.pr[i].a;
}
static int nfxPedeLarga(int r, int c) {
  const Fileira *f = &fileiras[r];
  const char *ch = c >= 0 && c < f->n ? arte_por_identidade(fileiraItemIndice(f, c), nfxContinua(r) ? 3 : formatoDeitado(f->tipo)) : NULL;
  return ch && tex_precarga_fila(ch, NFX_ABERTO_W) >= 0;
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
    for (int i = 0; i < 6; i++) gfx_esqueleto((GfxRect){ nfxEspX(NFX_X + num + (float)i * (NFX_CARD_W + NFX_VAO + num), NFX_CARD_W), y, NFX_CARD_W, NFX_CARD_H }, NFX_RAIO / NFX_CARD_H,
                                              NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    return;
  }
  if (k < 0) k = 0;
  if (k > n - 1) k = n - 1;
#define NFX_LARG(c) (NFX_CARD_W + ((c) < f->n ? (NFX_ABERTO_W - NFX_CARD_W) * nfxAbre(r, (c)) : 0.0f))
#define NFX_FOLGA(c) (top && (c) < f->n ? NFX_NUM * (1.0f - nfxAbre(r, (c))) : 0.0f)
  wK = NFX_LARG(k); lK = NFX_FOLGA(k); lK1 = NFX_FOLGA(k + 1);
  { const float d = p - (float)k; x0 = NFX_X + lK + (lK1 - lK) * d - d * (wK + NFX_VAO + lK1); }
  while (k > 0 && x0 > -40.0f) { x0 -= NFX_FOLGA(k) + NFX_VAO; k--; x0 -= NFX_LARG(k); }
  tex_grade_movendo(fabsf(nfx.vp[r]) > 0.4f);
  tex_grade_velocidade(nfx.vp[r] / 60.0f);
  for (float x = x0; k < n && x - NFX_NUM < NV_TELA_W; k++) {
    const float w = NFX_LARG(k), o = k < f->n ? nfxAbre(r, k) : 0.0f;
    const GfxRect q = { nfxEspX(x, w), y, w, NFX_CARD_H };
    if (x + w > -40.0f) {
      if (vis0 < 0) vis0 = k;
      vis1 = k;
      if (top && k < f->n) nfxNumero(fileiraRanking(f, k), q.x, w, y, NFX_CARD_H, 1.0f - o,
                                     !strncmp(f->chave, "top10_", 6));
      if (k < f->n) nfxCartao(r, k, q, o, k == alvo, u, agora);
      else nfxVerTudo(r, k, q, u);
    }
    x += w + NFX_VAO + NFX_FOLGA(k + 1);
  }
  tex_grade_movendo(0);
  // The frame stays, the row runs under it.
  { const float a = nfx.rf[r];
    if (a > 0.01f) {
      const int k0 = (int)floorf(p);   // as wide as the two cards under it are open, the "see all" one never is
      const float fw = NFX_CARD_W + (NFX_ABERTO_W - NFX_CARD_W) * (nfxAbre(r, k0) + nfxAbre(r, k0 + 1));
      GfxRect q = { nfxEspX(NFX_X, fw), y, fw, NFX_CARD_H };
      const float z = okCliqueFil == r && okClique > 0.0f ? 3.0f * sinf(okClique * 3.14159f) : 0.0f;
      nfxAnel(q, NFX_RAIO, z, a);
      if (pressaoNoCard(r, alvo)) { desenhaAnelPressao(q, NFX_RAIO, NFX_BAIXO); gfx_recorte(0.0f, NFX_BAIXO, NV_TELA_W, NV_TELA_H - NFX_BAIXO); }
    } }
  // Loading ahead: the wide pictures the next key would open, then the posters of the row from the frame outwards, then two more wide ones.
  if (r == foco.fileira && !focoHero && !cinoGenFoco && f->n > 0) {
    static const int V[4] = { 1, -1, 2, -2 };
    int pediu = 0;
    const int lim = f->n <= NV_PRECARGA_FILA_MAX ? f->n : 14, calmo = fabsf(nfx.vp[r]) < 1.6f;
    for (int j = 0; j < 2 && calmo && !pediu; j++) pediu = nfxPedeLarga(r, alvo + V[j]);
    for (int j = 0; j < 2 * lim && !pediu; j++) {
      const int c = alvo + ((j & 1) ? (j + 1) / 2 : -(j / 2));
      if (c < 0 || c >= f->n || (c >= vis0 && c <= vis1)) continue;
      pediu = tex_precarga_fila(arte_por_identidade(fileiraItemIndice(f, c), 0), NFX_CARD_W) >= 0;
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
  nfxDados(&c, antes, rtl_ativo() ? nfxDirX() : NFX_X, y + NFX_META, NFX_ABERTO_W + 120.0f, a);
  s = heroTrama(ci, &luz);
  if (s[0]) {
    if (rtl_ativo())
      txt_bloco_corta_crua_dir(TXT_NF_28, s, 188, 188, 188, nfxDirX(), y + NFX_TRAMA - 19.0f, NFX_ABERTO_W + 20.0f, NFX_TRAMA_L, a * luz, 2);
    else
      txt_bloco_corta(TXT_NF_28, s, 188, 188, 188, NFX_X, y + NFX_TRAMA - 19.0f, NFX_ABERTO_W + 20.0f, NFX_TRAMA_L, a * luz, 2);
  }
}

// ---------------------------------------------------------------- the page
static void nfxFundo(void) {
  const char *arte = arte_por_identidade(heroAtual, 2);
  // nuvioX (AJ_X_FUNDO): Preto AMOLED is pure black with no artwork glow;
  // Escuro (the default) is this page as it always was.
  const float a = ajustes_x_amoled() ? 0.0f
                : nfx.comCapa ? anim_clamp(1.0f - nfx.sy / 760.0f, 0.0f, 1.0f) : 0.0f;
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
// Cino genre cards: wide charcoal rounded cards, white centred Arabic names, white focus ring.
// Logical column 0 stands at the start edge (right in RTL); all six fit the hero's width, no scroll.
static void nfxGeneros(float desce, float a) {
  const float gap = 18.0f, w = (NFX_BB_W - gap * (float)(CINO_NGEN - 1)) / (float)CINO_NGEN;
  const float y = CINO_GEN_Y - nfx.sy + desce;
  if (!nfx.comCapa || a <= 0.004f || y + CINO_GEN_H < NFX_BAIXO || y > NV_TELA_H) return;
  for (int c = 0; c < CINO_NGEN; c++) {
    const float f = c == cinoGenCol ? nfx.genRf : 0.0f;
    const float bg = 0.13f + 0.10f * f;   // charcoal, lightening under the focus
    GfxRect q = { nfxEspX(NFX_X + (float)c * (w + gap), w), y, w, CINO_GEN_H };
    const char *rot = rtl_ativo() ? cinoGeneros[c].ar : i18n(desc_genero_pt(cinoGeneros[c].en));
    TxtLinha l;
    if (f > 0.01f && okCliqueFil == -3 && okClique > 0.0f) {
      const float z = 1.0f - 0.04f * sinf(okClique * 3.14159f);
      q = (GfxRect){ q.x + q.w * (1 - z) * 0.5f, q.y + q.h * (1 - z) * 0.5f, q.w * z, q.h * z };
    }
    if (q.y >= NFX_BAIXO && q.y + q.h <= NV_TELA_H)   // only the fully visible card takes the pointer
      ponteiro_alvo(q.x, q.y, q.w, q.h, ponteiroGenero, ponteiroGeneroAbrir, c, 0);
    gfx_cor(q, CINO_GEN_RAIO / q.h, bg, bg, bg + 0.01f, a);
    if (f > 0.01f) {   // nuvioX: anel de foco do chip na cor da interface
      float cr, cg, cb; ajustes_cor_interface(&cr, &cg, &cb);
      gfx_anel((GfxRect){ q.x - 4.0f, q.y - 4.0f, q.w + 8.0f, q.h + 8.0f },
               (CINO_GEN_RAIO + 4.0f) / (q.h + 8.0f), 3.0f, cr, cg, cb, 0.92f * f * a);
    }
    l = txt_linha_corta_crua(TXT_NF_32B, rot, 255, 255, 255, 255, q.w - 32.0f);
    nfxTxt(l, q.x + (q.w - (float)l.w) * 0.5f, q.y + q.h * 0.5f, a);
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
  if (!vazio && cinema < 0.996f) {   // Cino genre cards, scrolling with the page
    ESCALA_REAL_INI();
    gfx_recorte(0.0f, NFX_BAIXO, NV_TELA_W, NV_TELA_H - NFX_BAIXO);
    nfxGeneros(desce, (1.0f - pd) * (1.0f - cinema));
    gfx_sem_recorte();
    ESCALA_REAL_FIM();
  }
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
    // Still: the row below and the one above, the posters that will be on screen.
    if (parado && pd <= 0.001f) {
      static const int V[3] = { 1, 2, -1 };
      const int base = focoHero ? -1 : foco.fileira;
      for (int j = 0, pediu = 0; j < 3 && !pediu; j++) {
        const int r = base + V[j];
        if (r < 0 || r >= nFileiras || fileiras[r].tipo == FILEIRA_SOCIAL || fileiraEhCanal(&fileiras[r])) continue;
        // The wide picture of the card the focus would land on comes first: it opens as the row arrives.
        if (j != 1 && fileiras[r].tipo != FILEIRA_CATALOGOS && !planoFalta(r)) pediu = nfxPedeLarga(r, nfxCol(r));
        for (int i = 0, c0 = nfxCol(r); i < 7 && !pediu; i++) {
          if (c0 + i >= fileiras[r].n) break;
          pediu = fileiras[r].tipo == FILEIRA_CATALOGOS ? tex_lookahead_pedir(arteColecao(r, c0 + i), larguraFil(r))
                : tex_lookahead_pedir(arte_por_identidade(fileiraItemIndice(&fileiras[r], c0 + i), 0), NFX_CARD_W);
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
      tex_residencia_marcar(arte_por_identidade(idx, 0), r);
      if (abs(c - c0) <= (perto ? 2 : 0)) tex_residencia_marcar(arte_por_identidade(idx, nfxContinua(r) ? 3 : formatoDeitado(f->tipo)), r); }
  }
}
