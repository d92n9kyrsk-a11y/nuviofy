// Casa (2026-12-28): THE SOURCES BESIDE THE FILM (design "2: 40%", chosen by the owner on 28/12). Inside the player, with a
// picture on the screen, the versions open in a panel on the right 40 % while the film goes on at full size: no veil over
// it, no pause. Everywhere else (the title page, the opening card, an error) the whole page of fontesnova.inc stays.
// Included by fontesnova.inc, after the page: the data, the filters, the order and the words are the ones of the page.
// On top there are two cards, the version playing (row 1) and the recommended one (row 0), or one card when they are the
// same file. Real px on 1920x1080, whatever the size chosen for the interface: the sizes are the ones of the design.
#define PN_X 1152.0f         // the panel
#define PN_W 768.0f
#define PN_RAIO 48.0f
#define PN_CX 1172.0f        // what is in it
#define PN_CW 716.0f
#define PN_TX 1196.0f        // the words
#define PN_TD 1864.0f        // their right edge
#define PN_TOPO 112.0f       // the part that scrolls
#define PN_FIM 712.0f
#define PN_FICHA_W 352.0f
#define PN_Q_Y 722.0f        // the explanation, always there and always as high
#define PN_Q_H 318.0f
enum { PN_AZERAR = FL_F_N, PN_MOSTRAR };   // nova.bar on the page of the filters, after the six filters

static int pnConta(void) { return nova.modo == FN_M_LISTA ? fnLin - fnFora : 0; }   // the one playing does not count when a filter leaves it out
static int pnTemFiltros(void) { return fnTemFiltros() || nova.modo != FN_M_LISTA || fnLin > 1; }   // one version: nothing to filter

// ---------------------------------------------------------------- keys
static void pnEvento(SDL_Keycode k, int volta, int ok, const SDL_Event *e) {
  const int fichas = nova.modo == FN_M_LISTA ? fnFichas : 0;
  if (nova.pag) {
    if (volta) { nova.pag = 0; nova.zona = FN_Z_LISTA; }
    else if (k == SDLK_UP) nova.bar = nova.bar == PN_MOSTRAR ? FL_F_N - 1 : !nova.bar || nova.bar == PN_AZERAR ? PN_AZERAR : nova.bar - 1;
    else if (k == SDLK_DOWN) nova.bar = nova.bar == PN_AZERAR ? 0 : nova.bar >= FL_F_N - 1 ? PN_MOSTRAR : nova.bar + 1;
    else if (!ok) return;
    else if (nova.bar < FL_F_N) { if (fnUtil(nova.bar)) fnAbrirPop(nova.bar); }
    else if (nova.bar == PN_MOSTRAR) { nova.pag = 0; nova.zona = FN_Z_LISTA; }
    else if (fnTemFiltros()) { fnTirar(-1); nova.bar = 0; }
    return;
  }
  if (nova.zona == FN_Z_FILTROS) {
    if (k == SDLK_RIGHT && fnTemOrdem()) nova.zona = FN_Z_ORDEM;
    else if (k == SDLK_DOWN || volta) nova.zona = FN_Z_LISTA;       // the row of before: nothing changed
    else if (ok) { nova.pag = 1; nova.bar = 0; }
    return;
  }
  if (nova.zona == FN_Z_ORDEM) {
    if (k == SDLK_LEFT && pnTemFiltros()) nova.zona = FN_Z_FILTROS;
    else if (k == SDLK_DOWN || volta) nova.zona = FN_Z_LISTA;
    else if (ok) fnAbrirPop(FN_POP_ORDEM);
    return;
  }
  if (volta && nova.onde) { fnFecharOnde(); return; }
  if (volta) { aberta = 0; fechouVoltar = 1; return; }
  if (stream_detalhe_tecla_abre(e)) { const int i = novaSel(); if (i >= 0) detalheAbrir(&lista[i]); return; }
  if (ok) { fnOkLista(e); return; }
  if (nova.row < fichas) {                     // the two cards: the one playing on the left, the recommended one on the right
    const int uso = fichas == 2 && nova.row == 1;
    nova.ficha = nova.row;
    if (k == SDLK_DOWN) { if (fnLin > fichas) nova.row = fichas; }
    else if (uso && k == SDLK_RIGHT) nova.row = 0;
    else if (!uso && fichas == 2 && k == SDLK_LEFT) nova.row = 1;
    else if (k == SDLK_RIGHT || (k == SDLK_UP && !uso && fichas == 2 && fnTemOrdem())) { if (fnTemOrdem()) nova.zona = FN_Z_ORDEM; }
    else if ((k == SDLK_LEFT || k == SDLK_UP) && pnTemFiltros()) nova.zona = FN_Z_FILTROS;
    return;
  }
  if (k == SDLK_LEFT || (k == SDLK_UP && !nova.row)) { if (pnTemFiltros()) nova.zona = FN_Z_FILTROS; }
  else if (k == SDLK_RIGHT) { if (fnTemOrdem()) nova.zona = FN_Z_ORDEM; }
  else if (k == SDLK_UP) nova.row = fichas && nova.row == fichas ? (nova.ficha < fichas ? nova.ficha : 0) : nova.row - 1;
  else if (k == SDLK_DOWN && nova.row < fnLinhas() - 1) nova.row++;
}

// ---------------------------------------------------------------- mouse and touch
static void pnPontPagina(int a, int b) { (void)b; nova.pag = a; nova.zona = a ? FN_Z_FILTROS : FN_Z_LISTA; nova.bar = 0; }
static void pnPontFiltros(int a, int b) { (void)a; (void)b; if (pnTemFiltros()) nova.zona = FN_Z_FILTROS; }

// ---------------------------------------------------------------- drawing
// Behind everything the picture of the film, blurred and dark as on the page, but opaque: the letters never lie on the
// video. The rect goes 48 px past the right edge of the screen, so only the corners on the left are round.
static void pnFundo(float a) {
  const GfxRect r = { PN_X, 0, PN_W + PN_RAIO, NV_LAYOUT_REAL_H };
  const float raio = PN_RAIO / r.w;
  GLuint tb = 0;
  if (fnArteBase[0]) {
    GLuint t = tex_obter_larg(fnArteBase, 480);
    if (t) tb = gfx_desfocado(t, fnArteBase);
  }
  if (tb) {
    gfx_tex_aspect_atual = tex_aspecto(fnArteBase);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_veu_card_limpar(); gfx_veu_card_por(1.0f, 0.48f);   // darker towards the bottom, inside the round corners
    gfx_rect(r, tb, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
    gfx_veu_card_limpar();
    gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0;
    gfx_cor(r, raio, FN_COR_TINTA, 0.82f * a);
  } else gfx_cor(r, raio, FN_COR_FUNDO, a);
  gfx_anel(r, raio, 1.5f, FN_COR_BRANCO, 0.17f * a);
}
// A veil over the panel only, with its shape: the film never darkens. In the scale that is on.
static void pnVeu(float r, float g, float b, float a) {
  const float e = gfx_escala();
  gfx_cor((GfxRect){ PN_X / e, 0, (PN_W + PN_RAIO) / e, NV_LAYOUT_REAL_H / e }, PN_RAIO / (PN_W + PN_RAIO), r, g, b, a);
}
static void folhaVeu(float x, float w, float a) {   // under the details and the files of a source (streams.c)
  if (folhaNova && fnPainel) pnVeu(0, 0, 0, a);
  else gfx_cor(folhaNova ? (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H } : (GfxRect){ x, 0, w, NV_TELA_H }, 0, 0, 0, 0, a);
}
// Their card. In the new screen it is the one of its windows: glass let the rows be read through the words.
static void folhaCartao(GfxRect r, float raio, float a) {
  if (!folhaNova) { ajustes_ui_ilha_a(r, raio, 1, a); return; }
  raio /= r.h < r.w ? r.h : r.w;
  gfx_cor(r, raio, FN_COR_POP, a);
  gfx_anel(r, raio, 1.5f, FN_COR_BRANCO, 0.17f * a);
}
static void pnBotao(GfxRect r, const char *t, int sel, int ativo, float f, float a) {
  const int c = sel ? plrui_linha_foco_tinta() : 255;
  gfx_cor(r, 0.5f, FN_COR_BRANCO, (ativo ? 0.27f : 0.10f) * a);
  if (sel) plrui_linha_foco(r, 34.0f, a);
  fnTxtCabe(TXT_R_PAINEL, t, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w - 36.0f, c, f * a, 1);
}
static void pnOrdenar(float a, int ptr) {
  const GfxRect r = { 1588.0f, 40.0f, 300.0f, 68.0f };
  char t[128], nome[64];
  snprintf(nome, sizeof nome, "%s", i18n(FN_ORD[nova.ord]));
  if (!fnIdiomaEm("de tr el")) fnMinuscola(nome);
  snprintf(t, sizeof t, i18n("Ordenar: %s"), nome);
  // "Sort by: largest first" does not fit here in every language: then the order says itself.
  if (txt_largura_fixa(TXT_R_PAINEL, t) * FN_CABE_MIN > r.w - 36.0f) snprintf(t, sizeof t, "%s", i18n(FN_ORD[nova.ord]));
  gfx_foco_grupo(GFX_FOCO_FN_ORDEM, 0, 0);
  pnBotao(r, t, nova.zona == FN_Z_ORDEM && fnTemOrdem(), 0, fnTemOrdem() ? 1.0f : 0.45f, a);
  gfx_foco_grupo_fim();
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontOrdem, NULL, 0, 0);
}
static void pnTestata(float a, int ptr, int ordem) {
  const GfxRect r = { 1426.0f, 40.0f, 150.0f, 68.0f };
  char t[96];
  if (nova.modo == FN_M_LISTA) fnTextoVersoes(pnConta(), t, sizeof t);
  else snprintf(t, sizeof t, "%s", i18n(nova.modo == FN_M_BUSCA ? "Ainda procurando" : "Fontes"));
  fnTxtCabe(TXT_FN_40B, t, PN_TX, 74.0f, r.x - 12.0f - PN_TX, 255, a, 0);
  gfx_foco_grupo(GFX_FOCO_FN_FILTROS, 0, 0);
  pnBotao(r, i18n("Filtros"), nova.zona == FN_Z_FILTROS && !nova.pag, fnTemFiltros(), pnTemFiltros() ? 1.0f : 0.45f, a);
  gfx_foco_grupo_fim();
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, pnPontFiltros, NULL, 0, 0);
  if (ordem) pnOrdenar(a, ptr);
}
// One of the cards on top. r = 0 the recommended one, 1 the one playing.
static void pnFicha(int r, float x, float y, float w, float a) {
  static const float NORMAL[5] = { 32, 80, 130, 171, 214 }, DENSO[5] = { 26, 64, 105, 142, 180 };
  const float *const YC = fnDenso ? DENSO : NORMAL;
  const FlVoz *v = &fnV[fnOrdem[r]];
  const int sel = nova.zona == FN_Z_LISTA && nova.row == r, c = sel ? plrui_linha_foco_tinta() : 255;
  const int uso = fnTocando && v->id == atual, rec = !r && fl_consigliata(v, fnTemPref);
  const char *q = i18n(FN_QUAL[v->qual]);
  const float tx = x + 24.0f, tw = w - 48.0f;
  const TxtEstilo eq = fnDenso ? TXT_FN_38B : txt_largura_fixa(TXT_FN_46B, q) <= tw ? TXT_FN_46B : txt_largura_fixa(TXT_FN_44B, q) <= tw ? TXT_FN_44B : TXT_FN_38B;
  char t[160];
  fnTxtCabe(fnDenso ? TXT_FN_28 : TXT_FN_32, i18n(uso && rec ? "Recomendada, você está assistindo" : uso ? (fnFichas == 2 ? "Reproduzindo agora" : "Você está assistindo a esta") : rec ? "Recomendada" : "A melhor que há"),
            tx, y + YC[0], tw, c, (sel ? 1.0f : 0.8f) * a, 0);
  fnTxtCabe(eq, q, tx, y + YC[1], tw, c, a, 0);
  fnTextoLingCol(v->linguas, TXT_R_PAINEL, tw, t, sizeof t);
  fnTxtCabe(TXT_R_PAINEL, t, tx, y + YC[2], tw, c, a, 0);
  fnTextoCentro(v, t, sizeof t);
  fnTxtCabe(TXT_R_PAINEL, t, tx, y + YC[3], tw, c, a, 0);
  fnTextoGB(v->mb, t, sizeof t);
  fnTxt(fnDenso ? TXT_FN_32 : TXT_FN_37, t, tx, y + YC[4], tw, c, c, c, a, 0);
}
static GfxRect pnFichaRect(int r, float y) {
  return (GfxRect){ fnFichas == 2 && !r ? PN_CX + PN_CW - PN_FICHA_W : PN_CX, y, fnFichas == 2 ? PN_FICHA_W : PN_CW, PN_FICHA_H };
}
static void pnLinha(int r, float y, float a) {
  const int k = fnOrdem[r], sel = nova.zona == FN_Z_LISTA && nova.row == r, c = sel ? plrui_linha_foco_tinta() : 255;
  const FlVoz *v = &fnV[k];
  const float f = sel || !v->contra ? 1.0f : 0.64f, tw = PN_TD - PN_TX;
  const TxtEstilo e0 = fnDenso ? TXT_FN_33B : TXT_FN_40B;
  const float y1 = y + (fnDenso ? 23.0f : 36.0f), y2 = y + (fnDenso ? 54.0f : 78.0f);
  char b0[160], b1[200], dif[96], t[160];
  float w;
  fnTextoGB(v->mb, t, sizeof t);
  w = fnTxt(fnDenso ? TXT_FN_32 : TXT_FN_37, t, PN_TD, y1, 240.0f, c, c, c, f * a, 2);
  w = tw - (w > 0.0f ? w + 24.0f : 0.0f);
  fnTextoCentro(v, b1, sizeof b1);
  if (fnMostraCentro(fnGrupo[r])) fnTextoLingCol(v->linguas, e0, w, b0, sizeof b0);   // its quality is the title of the group
  else {
    snprintf(b0, sizeof b0, "%s", i18n(FN_QUAL[v->qual]));
    fnTextoLingCol(v->linguas, TXT_R_PAINEL, tw - 24.0f - (b1[0] ? (float)txt_largura(TXT_R_PAINEL, b1) : 0.0f), t, sizeof t);
    if (b1[0]) { const size_t q = strlen(t); snprintf(t + q, sizeof t - q, ", %s", b1); }
    snprintf(b1, sizeof b1, "%s", t);
  }
  fnTextoDif(k, fnDif[r], dif, sizeof dif);
  if (dif[0]) {
    const size_t q = strlen(b1);
    snprintf(b1 + q, sizeof b1 - q, "%s%s", q ? ", " : "", dif);
    if (txt_largura(TXT_R_PAINEL, b1) * FN_CABE_MIN > tw) snprintf(b1, sizeof b1, "%s", dif);
  }
  fnMaisDetalhes(k, fnDif[r], b1, sizeof b1, tw);
  fnTxtCabe(e0, b0, PN_TX, y1, w, c, f * a, 0);
  fnTxtCabe(TXT_R_PAINEL, b1, PN_TX, y2, tw, c, (sel ? 1.0f : 0.78f) * f * a, 0);
}
// The rows die away in the last 24 px before the explanation, and in the first 34 when the list went under the header.
// There is a picture behind them, so no veil can do it: the row that is there is drawn again in four strips, each fainter.
#define PN_FAIXAS 4
#define PN_SUMIR 24.0f
#define PN_SUMIR_TOPO 34.0f
static void pnTiras(int ini, int fim, int tit, float base, float y0, float h, int desce, float a) {
  int antes[5];
  char t[128];
  const float y00 = y0, h0 = h;
  for (int s = 0; s < PN_FAIXAS; s++) {
    const float p = (s + 0.5f) / PN_FAIXAS, sa = a * (desce ? 1.0f - p : p);
    y0 = roundf(y00 + h0 * s / PN_FAIXAS); h = roundf(y00 + h0 * (s + 1) / PN_FAIXAS) - y0;   // whole px: no line between two
    if (h < 1.0f) continue;
    gfx_recorte_dentro((GfxRect){ PN_X, y0, PN_W, h }, antes);
    for (int r = ini; r < fim; r++) {
      const float y = base + fnY[r];
      if (y < y0 + h && y + PN_L_H > y0) {
        gfx_cor((GfxRect){ PN_CX, y, PN_CW, PN_L_H }, FN_L_RAIO / PN_L_H, FN_COR_BRANCO, 0.08f * sa);
        if (y + PN_L_H - (fnDenso ? 4.0f : 12.0f) > y0 && y + 12.0f < y0 + h) pnLinha(r, y, sa);
      } else if (fnTemTit(r) && r != tit && y - FN_TIT_Y - 26.0f < y0 + h && y - FN_TIT_Y + 26.0f > y0) {
        fnTextoGrupo(fnGrupo[r], fnV[fnOrdem[r]].linguas, t, sizeof t);
        fnTxt(FN_L_TIT, t, PN_TX, y - FN_TIT_Y, PN_TD - PN_TX, 255, 255, 255, sa, 0);
      }
    }
    gfx_recorte_volta(antes);
  }
}
static void pnDesenharLista(float a, int ptr) {
  const float base = 128.0f - nova.rol, chao = PN_FIM - PN_SUMIR;
  const int f = fnFichas;
  int antes[5], ini = f, fim, tit = -1;
  float topo = PN_TOPO, ty = 150.0f, some = 0.0f;
  char t[128];
  // The title of the group one is in stays under the header, pushed away by the next one.
  for (int r = f; r < fnLin; r++) if (fnTemTit(r)) {
    const float yc = base + fnY[r] - FN_TIT_Y;
    if (yc <= 150.5f) { tit = r; continue; }
    if (tit >= 0 && yc < 204.0f) ty = yc - 54.0f;
    if (tit >= 0) topo = yc < 198.0f ? yc - 26.0f : 172.0f;   // the next title goes up whole, right behind the one it pushes
    break;
  }
  if (tit >= 0 && topo == PN_TOPO) topo = 172.0f;
  topo = roundf(topo);
  while (ini < fnLin && base + fnY[ini] + PN_L_H < topo + 1.0f) ini++;
  for (fim = ini; fim < fnLin && base + fnY[fim] - 60.0f < PN_FIM; fim++) ;
  if (ini < fnLin) some = topo - (base + fnY[ini]);        // how much of the first row is under the header
  if (some > PN_L_H - some) some = PN_L_H - some;  // and how much of it is still out: the next one stays whole
  some = some < 0.0f ? 0.0f : some > PN_SUMIR_TOPO ? PN_SUMIR_TOPO : roundf(some);
  if (base + PN_FICHA_H > PN_TOPO) {
    const float av = (base + PN_FICHA_H - PN_TOPO) / (fnDenso ? 155.0f : 200.0f), fa = a * (av < 1.0f ? av : 1.0f);   // the cards go away while they slide under it
    gfx_recorte_dentro((GfxRect){ PN_X, PN_TOPO, PN_W, PN_FIM - PN_TOPO }, antes);
    gfx_foco_grupo(GFX_FOCO_FN_MELHOR, 0, base);
    for (int r = 0; r < f; r++) {
      const GfxRect c = pnFichaRect(r, base);
      gfx_cor(c, 36.0f / c.h, FN_COR_BRANCO, 0.17f * fa);
    }
    for (int r = 0; r < f; r++) {
      const GfxRect c = pnFichaRect(r, base);
      if (nova.zona == FN_Z_LISTA && nova.row == r) plrui_linha_foco(c, 36.0f, a);
      if (ptr) ponteiro_alvo_faixa(c.x, c.y, c.w, c.h, PN_TOPO, PN_FIM, fnPontLinha, NULL, r, 0);
    }
    gfx_foco_grupo_fim();
    for (int r = 0; r < f; r++) { const GfxRect c = pnFichaRect(r, base); pnFicha(r, c.x, c.y, c.w, fa); }
    gfx_recorte_volta(antes);
  }
  gfx_recorte_dentro((GfxRect){ PN_X, topo + some, PN_W, chao - topo - some }, antes);
  gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);
  for (int r = ini; r < fim; r++) {
    const GfxRect lr = { PN_CX, base + fnY[r], PN_CW, PN_L_H };
    gfx_cor(lr, FN_L_RAIO / lr.h, FN_COR_BRANCO, 0.08f * a);
    if (nova.zona == FN_Z_LISTA && nova.row == r) plrui_linha_foco(lr, FN_L_RAIO, a);
    if (ptr) ponteiro_alvo_faixa(lr.x, lr.y, lr.w, lr.h, topo, PN_FIM, fnPontLinha, NULL, r, 0);
  }
  gfx_foco_grupo_fim();
  for (int r = ini; r < fim; r++) {
    const float y = base + fnY[r];
    if (y < chao) pnLinha(r, y, a);
    if (fnTemTit(r) && r != tit) {
      fnTextoGrupo(fnGrupo[r], fnV[fnOrdem[r]].linguas, t, sizeof t);
      fnTxt(FN_L_TIT, t, PN_TX, y - FN_TIT_Y, PN_TD - PN_TX, 255, 255, 255, a, 0);
    }
  }
  gfx_recorte_volta(antes);
  if (some > 0.5f) pnTiras(ini, fim, tit, base, topo, some, 0, a);
  pnTiras(ini, fim, tit, base, chao, PN_SUMIR, 1, a);
  if (tit >= 0) {
    gfx_recorte_dentro((GfxRect){ PN_X, PN_TOPO, PN_W, PN_FIM - PN_TOPO }, antes);
    fnTextoGrupo(fnGrupo[tit], fnV[fnOrdem[tit]].linguas, t, sizeof t);
    fnTxt(FN_L_TIT, t, PN_TX, ty, PN_TD - PN_TX, 255, 255, 255, a * fnVisivel(ty, PN_TOPO + 12.0f), 0);
    gfx_recorte_volta(antes);
  }
}
// Which filter to take off, where to watch, what to do with nothing found: the same rows as the page, in the panel.
static void pnDesenharOutras(float a, int ptr) {
  const float topo = 172.0f, base = 180.0f - nova.rol;
  const int nl = fnLinhas();
  int antes[5];
  char t[160], v[96];
  fnTituloOutras(t, sizeof t);
  fnTxt(TXT_FN_38B, t, PN_TX, 150.0f, PN_TD - PN_TX, 255, 255, 255, a, 0);
  gfx_recorte_dentro((GfxRect){ PN_X, topo, PN_W, PN_FIM - topo }, antes);
  gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);
  for (int r = 0; r < nl; r++) {
    const GfxRect lr = { PN_CX, base + r * PN_PASSO, PN_CW, PN_LINHA_H };
    if (lr.y > PN_FIM || lr.y + lr.h < topo) continue;
    gfx_cor(lr, 28.0f / lr.h, FN_COR_BRANCO, 0.08f * a);
    if (nova.zona == FN_Z_LISTA && nova.row == r) plrui_linha_foco(lr, 28.0f, a);
    if (ptr) ponteiro_alvo_faixa(lr.x, lr.y, lr.w, lr.h, topo, PN_FIM, fnPontLinha, NULL, r, 0);
  }
  gfx_foco_grupo_fim();
  for (int r = 0; r < nl; r++) {
    const float y = base + r * PN_PASSO;
    const int sel = nova.zona == FN_Z_LISTA && nova.row == r, c = sel ? plrui_linha_foco_tinta() : 255;
    char logo[sizeof ((OndeVer *)0)->logo];
    float x = PN_TX;
    if (y > PN_FIM || y + PN_LINHA_H < topo) continue;
    if (!fnTextoOutras(r, t, sizeof t, v, sizeof v, logo, sizeof logo)) continue;
    if (nova.modo == FN_M_ONDE) { fnLogoServico(logo, x, y + PN_LINHA_H * 0.5f, a); x += 80.0f; }
    fnTxtCabe(TXT_FN_40B, t, x, y + (v[0] ? 36.0f : 56.0f), PN_TD - x, c, a, 0);
    fnTxtCabe(TXT_R_PAINEL, v, x, y + 78.0f, PN_TD - x, c, (sel ? 1.0f : 0.78f) * a, 0);
  }
  gfx_recorte_volta(antes);
}
// The explanation of the version one is on. Same height and same places whatever it says.
static void pnQuadro(float a) {
  static const float EX[3] = { 1246, 1378, 1502 }, EW[3] = { 122, 114, 228 };
  FlQuadro q;
  const FlVoz *v;
  const char *res;
  char t[420];
  gfx_cor((GfxRect){ PN_CX, PN_Q_Y, PN_CW, PN_Q_H }, 34.0f / PN_Q_H, FN_COR_BRANCO, 0.09f * a);
  if (nova.modo != FN_M_LISTA) {
    fnTxtCabe(TXT_FN_44B, i18n(nova.modo == FN_M_TIRA ? "Nenhuma versão assim" : nova.modo == FN_M_ONDE ? "Onde ver" : "Nenhuma versão encontrada"),
              PN_TX, 768.0f, PN_TD - PN_TX, 255, a, 0);
    if (nova.modo == FN_M_SEM) fnCausa(t, sizeof t);
    else snprintf(t, sizeof t, "%s", i18n(nova.modo == FN_M_TIRA ? "Acima você vê quantas encontra tirando um filtro de cada vez."
                                                                 : "Disponibilidade: TMDB / JustWatch."));
    txt_bloco(TXT_R_PAINEL, t, 255, 255, 255, PN_TX, 804.0f, PN_TD - PN_TX, 46, 0.84f * a, 5);
    return;
  }
  v = &fnV[fnOrdem[nova.row < fnLin ? nova.row : 0]];
  fl_quadro(v, telaHdr, telaDv, ajustes_fonte_hdr() == 2, &q);
  res = fnResolucao(v);
  fnTextoTitulo(v, t, sizeof t);
  fnTxtCabe(TXT_FN_44B, t, PN_TX, 768.0f, PN_TD - PN_TX, 255, a, 0);
  fnSinal(1192.0f, 828.0f, q.sinal[1], a);
  if (q.tv == FL_TV_FORMATO || q.tv == FL_TV_DV5) fnTxtCabe(TXT_FN_33B, i18n(FN_TV[q.tv]), 1256.0f, 828.0f, PN_TD - 1256.0f, 255, a, 0);
  else fnEtiquetas(res, &q, EX, EW, 800.0f, a);
  fnTextoQuadroLing(v, &q, PN_TD - 1256.0f, t, sizeof t);
  fnSinal(1192.0f, 892.0f, q.sinal[2], a);
  fnTxtCurto(t, 1256.0f, 892.0f, PN_TD - 1256.0f, a);
  fnSinal(1192.0f, 942.0f, q.sinal[3], a);
  fnTxtCabe(TXT_FN_33B, i18n(FN_INICIO[q.inicio]), 1256.0f, 942.0f, PN_TD - 1256.0f, 255, a, 0);
  fnFraseRede(v, q.sinal[0], 1192.0f, 994.0f, PN_TD - 1256.0f, a);
}
static void pnBusca(float a) {
  const int grupos = nova.ord != FL_ORD_GRANDES && nova.ord != FL_ORD_LEVES;
  int antes[5];
  fnSagoma(PN_CX, 128.0f, PN_FICHA_W, PN_FICHA_H, 36.0f, a);
  fnSagoma(PN_CX + PN_CW - PN_FICHA_W, 128.0f, PN_FICHA_W, PN_FICHA_H, 36.0f, a);
  if (grupos) fnSagoma(PN_TX, 128.0f + PN_FICHA_H + (fnDenso ? 18.0f : 24.0f), 190.0f, 34.0f, 12.0f, a);
  gfx_recorte_dentro((GfxRect){ PN_X, PN_TOPO, PN_W, PN_FIM - PN_SUMIR - PN_TOPO }, antes);
  for (float y = 128.0f + PN_FICHA_H + (!grupos ? 12.0f : fnDenso ? 60.0f : 72.0f); y < PN_FIM - PN_SUMIR; y += PN_L_PASSO) fnSagoma(PN_CX, y, PN_CW, PN_L_H, FN_L_RAIO, a);
  gfx_recorte_volta(antes);
  fnSagoma(PN_CX, PN_Q_Y, PN_CW, PN_Q_H, 34.0f, a);
}

// The page of the filters: it takes the place of the list inside the panel. so: only this row (-1 = all of them but
// `menos`): the row a window belongs to is drawn after the veil, not under it.
static void pnFiltros(float a, int ptr, int so, int menos) {
  static const char *const NOME[FL_F_N] = { "Vídeo", "Idioma", "Áudio", "Peso", "Fontes", "Outros" };
  const int tinta = plrui_linha_foco_tinta(), q = pnConta();
  char t[96];
  if (so < 0) {
    gfx_icone((GfxRect){ 1180, 53, 42, 42 }, "pl_chevron-left", FN_COR_BRANCO, a);
    fnTxt(TXT_FN_40B, i18n("Filtros"), 1236.0f, 74.0f, 460.0f, 255, 255, 255, a, 0);
    if (ptr) ponteiro_alvo(PN_CX, 40, 300, 68, NULL, pnPontPagina, 0, 0);
  }
  gfx_foco_grupo(GFX_FOCO_FN_FILTROS, 0, 0);
  for (int k = 0; k <= PN_MOSTRAR; k++) {
    const int sel = nova.bar == k, c = sel ? tinta : 255;
    if ((so >= 0 && so != k) || k == menos) continue;
    if (k == PN_AZERAR) {
      const GfxRect r = { 1718, 40, 170, 68 };
      pnBotao(r, i18n("Zerar"), sel, 0, fnTemFiltros() ? 1.0f : 0.45f, a);
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontBar, NULL, k, 0);
    } else if (k == PN_MOSTRAR) {
      const GfxRect r = { PN_CX, 940, PN_CW, 100 };
      gfx_cor(r, 30.0f / r.h, FN_COR_BRANCO, 0.10f * a);
      if (sel) plrui_linha_foco(r, 30.0f, a);
      if (nova.modo == FN_M_BUSCA) snprintf(t, sizeof t, "%s", i18n("Ainda procurando"));
      else if (nova.modo == FN_M_ONDE) snprintf(t, sizeof t, "%s", i18n("Onde ver"));
      else if (q == 1) snprintf(t, sizeof t, "%s", i18n("Mostrar 1 versão"));
      else if (q) snprintf(t, sizeof t, i18n("Mostrar %d versões"), q);
      else snprintf(t, sizeof t, "%s", i18n("Nenhuma versão assim"));
      fnTxtCabe(TXT_FN_40B, t, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w - 48.0f, c, a, 1);
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontBar, NULL, k, 0);
    } else {
      const GfxRect r = { PN_CX, 128.0f + k * PN_PASSO, PN_CW, PN_LINHA_H };
      const int ativo = nova.f[k] || (k == FL_F_ADDON && nova.onde);
      const float f = fnUtil(k) ? 1.0f : 0.45f;
      float w;
      gfx_cor(r, 30.0f / r.h, FN_COR_BRANCO, (ativo ? 0.27f : 0.10f) * a);
      if (sel) plrui_linha_foco(r, 30.0f, a);
      if (ativo) { if (k == FL_F_ADDON && nova.onde) snprintf(t, sizeof t, "%s", i18n("Onde ver")); else fnTextoFiltro(k, nova.f[k], 0, t, sizeof t); }
      else snprintf(t, sizeof t, "%s", i18n(k == FL_F_LINGUA ? "Todos eles" : k == FL_F_ADDON ? "Todas elas" : k == FL_F_OUTRO ? "Nenhum" : "Todos"));
      w = fnTxt(TXT_FN_40B, i18n(NOME[k]), PN_TX, r.y + 56.0f, 330.0f, c, c, c, f * a, 0);
      fnTxt(TXT_FN_37, t, PN_TD, r.y + 56.0f, PN_TD - PN_TX - w - 32.0f, c, c, c, (sel || ativo ? 1.0f : 0.76f) * f * a, 2);
      if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontBar, NULL, k, 0);
    }
  }
  gfx_foco_grupo_fim();
}

static void pnDesenhar(Uint32 agora, float veu, float peso, int ptr, int pag) {
  const float a = 1.0f;                        // it slides in whole: nothing of the film shows through it
  const int janela = veu > 0.004f, ord = nova.popDes == FN_POP_ORDEM;
  gfx_deslocar_tela((1.0f - stream_folha_painel()) * PN_W);
  if (ptr) { ponteiro_camada(); ponteiro_alvo(0, 0, PN_X, NV_LAYOUT_REAL_H, NULL, fnPontVoltar, 0, 0); }
  pnFundo(a);
  if (nova.pag) pnFiltros(a, pag, -1, janela && !ord ? nova.popDes : -1);
  else {
    if (nova.modo == FN_M_BUSCA) pnBusca(a);
    else {
      if (nova.modo == FN_M_LISTA) pnDesenharLista(a, pag); else pnDesenharOutras(a, pag);
      pnQuadro(a);
    }
    pnTestata(a, pag, !(janela && ord));
  }
  if (janela) {
    pnVeu(FN_COR_VEU, 0.5f * veu * a);
    if (!ord && nova.pag) pnFiltros(a, 0, nova.popDes, -1);     // what the window belongs to stays lit
    else if (ord && !nova.pag) pnOrdenar(a, 0);
  }
  gfx_lg_foco_peso(peso);
  if (ptr && nova.pop >= 0) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H, NULL, fnPontFora, 0, 0); }
  fnDesenharPop(a, ptr);
  if (detAnim > .01f || ptAnim > .01f) {       // these two are of the old sheet and follow the size of the interface
    ESCALA_INI();
    const float e = gfx_escala(), x = PN_CX / e - 48.0f, w = PN_CW / e + 96.0f;   // they keep 48 px at each side: here the ones of the rows
    if (detAnim > .01f) desenhaDetalhe(x, w, ptr);
    if (ptAnim > .01f) desenhaPartes(x, w, ptr && ptAberto, agora);
    ESCALA_FIM();
  }
  gfx_deslocar_tela(0.0f);
}
