// Casa (2026-12-27): THE CARD IN FOCUS on the coherent home (home_coerente.inc). Included by home.c before pintarCartaoCorpo.
//   AJ_FOCO_CONTA  the poster keeps its size and a dark panel opens beside it: thumb, facts, plot;
//   AJ_FOCO_LARGA  the poster opens to its 16:9 picture; where the highlight has left the screen, logo and one line of facts on it.
// Numbers are real px, ANC() turns them into layout px.

// "3 of 10" beside the row's title. The figure sits in a slot as wide as its digits can be, so what follows never trembles.
static float hcContadorLarg(int r) {
  char pos[64];
  snprintf(pos, sizeof pos, i18n("%d de %d"), fileiras[r].n, fileiras[r].n);
  return ANC(16.0f) + fmaxf(txt_largura_fixa(TXT_R_CORPO, pos), (float)txt_largura(TXT_R_CORPO, "Ver tudo"));
}
static void hcContador(int r, float x, float y, float hTit) {
  const int c = foco.fileira == r ? foco.coluna : foco.colunaLembrada[r];
  const float a = 0.55f * anim_clamp(animFocoFil[r], 0.0f, 1.0f);
  char fmt[64], num[12], resto[64];
  char *p;
  TxtLinha l;
  if (a <= 0.004f) return;
  // RTL: x is the title's left (reading) end; the counter sits left of it.
  x = rtl_ativo() ? x - hcContadorLarg(r) : x + ANC(16.0f);
  l = txt_linha(TXT_R_CORPO, "0", 255, 255, 255, 255);
  y += (hTit - (float)l.h) * 0.5f + ANC(1.0f);
  if (c < 0 || c >= fileiras[r].n) {
    if (ajustes_titulo_fil() == 3 && fileiras[r].verTudo) return;   // Acento has just written "See all >" itself
    l = txt_linha(TXT_R_CORPO, "Ver tudo", 255, 255, 255, 255);
    txt_desenhar_alpha(l, rtl_ativo() ? x + hcContadorLarg(r) - ANC(16.0f) - (float)l.w : x, y, a);
    return;
  }
  snprintf(fmt, sizeof fmt, "%s", i18n("%d de %d"));
  p = strstr(fmt, "%d");
  if (!p || p != fmt || bidi_tem_arabe(fmt)) {   // the figure is not first, or the line reads right to left: in one piece
    snprintf(resto, sizeof resto, i18n("%d de %d"), c + 1, fileiras[r].n);
    l = txt_linha(TXT_R_CORPO, resto, 255, 255, 255, 255);
    txt_desenhar_alpha(l, rtl_ativo() ? x + hcContadorLarg(r) - ANC(16.0f) - (float)l.w : x, y, a);
    return;
  }
  snprintf(num, sizeof num, "%d", c + 1);
  snprintf(resto, sizeof resto, p + 2, fileiras[r].n);
  { const float vao = resto[0] == ' ' ? (float)(txt_largura(TXT_R_CORPO, "n n") - txt_largura(TXT_R_CORPO, "nn")) : 0.0f;
    const float slot = txt_largura_fixa(TXT_R_CORPO, num);
    TxtLinha ln = txt_linha(TXT_R_CORPO, num, 255, 255, 255, 255);
    TxtLinha lr = txt_linha(TXT_R_CORPO, resto + (resto[0] == ' '), 255, 255, 255, 255);
    if (rtl_ativo()) {   // figure rightmost, the rest to its left
      const float bx = x + hcContadorLarg(r) - ANC(16.0f) - slot;
      txt_desenhar_alpha(ln, bx + slot - (float)ln.w, y, a);
      txt_desenhar_alpha(lr, bx - vao - (float)lr.w, y, a);
    } else {
      txt_desenhar_alpha(ln, x + slot - (float)ln.w, y, a);
      txt_desenhar_alpha(lr, x + slot + vao, y, a);
    } }
}

// What the card tells: the same as the highlight (hcCopiaTitulo), so a started series is on its episode here too. Plot and
// thumb are asked for here too: with "Highlight stays still" the highlight does not ask for them. Only the card in focus asks and
// waits: the one closing beside it just shows what is there, or the two would restart each other's requests at every frame.
static void hcCartaoCopia(HcCopia *c, const CartaoFoco *k, char *dados, size_t n) {
  const CatItem *ci = k->cItem;
  static char pedido[sizeof ci->imdb];
  static CatItem ep;
  const int viva = k->r == expFileira && k->c == expColuna, idx = fileiraItemIndice(&fileiras[k->r], k->c);
  memset(c, 0, sizeof *c);
  c->copia = viva ? hcEspera(ci, 1) : ci->episodio > 0 && continuar_pendente(ci) ? 0.0f : 1.0f;
  if (viva && strcmp(pedido, ci->imdb)) {
    snprintf(pedido, sizeof pedido, "%s", ci->imdb);
    if (idx >= 0) desc_sinopse_hero(&idx, 1);
    heroPedirNota(ci);
  }
  if (ci->episodio > 0) ci = continuar_efetivo(ci, &ep);
  if (!ci) { c->copia = 0.0f; dados[0] = 0; return; }
  c->ci = ci;
  hcDadosPartes(ci, dados, n);
  c->dados = dados;
  if (ajustes_hero_notas()) { c->pct = heroPolegar(ci); c->pctEspera = c->pct <= 0 && heroPolegarEspera(ci); }
  c->trama = heroTrama(ci, &c->luzTrama);
}

// AJ_FOCO_CONTA: the frame `q` (poster and panel), `wP` the poster's width in it, `abre` 0..1 how far it has opened. The poster keeps
// its round corners on the left; on the right they straighten as the panel comes out from under them.
static void hcPainel(const CartaoFoco *k, GfxRect q, float wP, float raio, float aArte) {
  const float rpx = raio * q.h, sob = q.w - wP;
  const int rtl = rtl_ativo();
  const GfxRect card = { rtl ? q.x + sob : q.x, q.y, wP, q.h };
  int antes[5];
  if (sob <= 0.5f) { desenhaArteCard(card, k->tipo, k->caminho, k->t, k->cItem, k->f, raioDe(wP, q.h), aArte, k->varre); return; }
  gfx_cor(q, raio, HC_PAINEL_COR, 1.0f);
  { const float xb = rtl ? q.x + sob + rpx : q.x + wP - rpx, rd = fmaxf(0.0f, rpx - sob);
    gfx_recorte_dentro(rtl ? (GfxRect){ xb, 0.0f, NV_TELA_W - xb, NV_TELA_H } : (GfxRect){ 0.0f, 0.0f, xb, NV_TELA_H }, antes);
    desenhaArteCard(card, k->tipo, k->caminho, k->t, k->cItem, k->f, raioDe(wP, q.h), aArte, k->varre);
    gfx_recorte_volta(antes);
    gfx_recorte_dentro(rtl ? (GfxRect){ 0.0f, 0.0f, xb, NV_TELA_H } : (GfxRect){ xb, 0.0f, NV_TELA_W, NV_TELA_H }, antes);
    desenhaArteCard(card, k->tipo, k->caminho, k->t, k->cItem, k->f, rd / q.h, aArte, k->varre);
    gfx_recorte_volta(antes); }
}
static void hcPainelTexto(const CartaoFoco *k, GfxRect q, float wP) {
  // x is the text's start edge: the panel's left in LTR, its right in RTL.
  const float x = rtl_ativo() ? q.x + (q.w - wP) - ANC(36.0f) : q.x + wP + ANC(36.0f), larg = ANC(460.0f);
  float a = anim_clamp((k->painel - 0.25f) / 0.55f, 0.0f, 1.0f);
  char dados[420];
  HcCopia c, v;
  float y = q.y + ANC(34.0f);
  int antes[5], linhas;
  if (!k->cItem || a <= 0.004f) return;
  hcCartaoCopia(&c, k, dados, sizeof dados);
  a *= c.copia;
  if (a <= 0.004f) return;
  gfx_recorte_dentro(rtl_ativo() ? (GfxRect){ q.x, q.y, fmaxf(q.w - wP, 0.0f), q.h }
                                 : (GfxRect){ q.x + wP, q.y, fmaxf(q.w - wP, 0.0f), q.h }, antes);
  if (c.pct > 0 || c.pctEspera) {
    v = c; v.dados = NULL;
    hcDadosDesenha(&v, x, y, larg, a);
    y += ANC(44.0f);
  }
  c.pct = c.pctEspera = 0;
  if (dados[0]) { hcDadosDesenha(&c, x, y, larg, a); y += ANC(53.0f); }
  linhas = (int)((q.y + q.h - ANC(18.0f) - y) / ANC(40.0f));
  if (linhas > 4) linhas = 4;
  if (linhas > 0 && c.trama && c.trama[0])
    txt_bloco_corta(TXT_R_CORPO, c.trama, 255, 255, 255, rtl_ativo() ? x - larg : x, y, larg, ANC(40.0f), 0.88f * a * c.luzTrama, linhas);
  gfx_recorte_volta(antes);
}

// Over the open 16:9 picture, where no highlight tells (hcCartaoParla). `soDados`: the picture already carries its title, so only the facts are written. `wF` is the card's final width: what is written is measured on it, never on the growing one.
static void hcCartaoAberto(const CartaoFoco *k, float px, float py, float w, float h, float wF, float abre, int soDados) {
  const CatItem *ci = k->cItem;
  const float x = rtl_ativo() ? px + w - ANC(28.0f) : px + ANC(28.0f), larg = wF - ANC(56.0f), a = anim_clamp((abre - 0.25f) / 0.55f, 0.0f, 1.0f);
  const float wB = fminf(ANC(330.0f), larg), hB = fminf(ANC(104.0f), h * 0.36f), pe = py + h;
  const char *url = !soDados && ci->logo[0] ? artehero_logo_sessao_larg(ci, wF * 0.65f) : NULL;
  const GLuint tl = url && url[0] ? tex_obter_logo_larg_qualquer(url, wF * 0.65f) : 0;
  const float ap = tl ? tex_aspecto(url) : 0.0f;
  char dados[420];
  HcCopia c;
  int antes[5];
  if (a <= 0.004f) return;
  hcCartaoCopia(&c, k, dados, sizeof dados);
  gfx_recorte_dentro((GfxRect){ px, py, w, h }, antes);
  if (ap > 0.05f) {
    float hL = hB, wL = hL * ap;
    if (wL > wB) { wL = wB; hL = wL / ap; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ rtl_ativo() ? x - wL : x, pe - ANC(66.0f) - hB + (hB - hL) * 0.5f, wL, hL }, tl, tex_marca_escura(url) ? GFX_MARCA : GFX_TEXTO,
             0, 0, 0, 0.0f, 1, 1, 1, a);
  } else if (!soDados && ci->titulo[0] && (!url || !url[0] || tex_falhou(url))) {
    const TxtLinha l = txt_linha_corta_crua(TXT_R_SECAO, ci->titulo, 255, 255, 255, 255, larg);
    txt_desenhar_alpha(l, rtl_ativo() ? x - (float)l.w : x, pe - ANC(66.0f) - (float)l.h, a);
  }
  { const TxtLinha l = txt_linha(TXT_R_CORPO, "0", 255, 255, 255, 255);
    hcDadosDesenha(&c, x, pe - ANC(22.0f) - (float)l.h, larg, a * c.copia); }
  gfx_recorte_volta(antes);
}
