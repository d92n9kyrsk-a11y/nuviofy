// Casa (2026-12-27): THE CARD HANDED TO THE POSTER MENU (owner: "why does it do this glitch?"). Included by home.c after the drawing of
// the cards. While the menu's panel grows out of the focused card and goes back into it, there is one card on the screen and not two:
// the row leaves its place empty (home_cartao_cobrir) and the menu paints it itself, over the veil and with the opacity it needs
// (home_cartao_sopra). Asked by ctxmenu.c at every frame, good for the next drawing of the Home only.

// 1 with the focused card in the menu's hands in this frame.
static int cobreCard(int indice) { return cobreOra.n > 0 && indice >= 0 && cobreOra.indice == indice; }
// What stands under the panel or the menu, or is cut by their edge, leaves: read between the two pieces of glass it was one more text.
static float cobreAlfa(GfxRect q) {
  int i;
  for (i = 0; i < cobreOra.n; i++) {
    const GfxRect *p = &cobreOra.q[i];
    if (q.x < p->x + p->w && q.x + q.w > p->x && q.y < p->y + p->h && q.y + q.h > p->y) return 1.0f - cobreOra.k;
  }
  return 1.0f;
}
static void cobreComeca(void) {
  cobreOra = cobreProssimo;
  cobreProssimo.n = 0;
  if (detail_progresso() > 0.001f) cobreOra.n = 0;   // a page is opening from the card: it needs it
}
void home_cartao_cobrir(int indice, const GfxRect *q, int n, float k) {
  const float u = homeUnidade();
  int i;
  cobreProssimo.n = 0;
  if (indice < 0 || !q) return;
  for (i = 0; i < n && i < COBRE_MAX; i++)
    cobreProssimo.q[cobreProssimo.n++] = (GfxRect){ q[i].x / u, q[i].y / u, q[i].w / u, q[i].h / u };
  cobreProssimo.indice = indice;
  cobreProssimo.k = anim_clamp(k, 0.0f, 1.0f);
}
static int home_cartao_sopra_(int indice, float alfa, int anel) {
  const float og = gfx_opacidade_grupo;
  if (!homeNaTela() || !temItemFoco || itemFoco.indice != indice || (!cwnFoco.tem && !temCartaoFoco)) return 0;
  if (alfa <= 0.004f) return 1;
  gfx_opacidade_grupo = alfa;
  if (cwnFoco.tem) cwnPinta(&cwnFoco, anel);
  else {
    CartaoFoco k = cartaoFoco;
    if (alfa < 0.999f) k.trailer = 0.0f;   // no hole to the video through a card that is leaving
    semAnelFoco = !anel;
    if (k.wFicha > 0.0f) desenhaFicha(k.cItem, k.px, k.py, k.wFicha, k.h, k.f);
    pintarCartao(&k, cartaoFocoRaio);
    semAnelFoco = 0;
  }
  gfx_opacidade_grupo = og;
  return 1;
}
int home_cartao_sopra(int indice, float alfa, int anel) {
  int r;
  TXT_INI(); r = home_cartao_sopra_(indice, alfa, anel); TXT_FIM();
  return r;
}
