// Casa (2026-12-29): the living previews of the Newflix style and of the three rows it brings: the home, the title page as a
// menu, the episodes one under the other, the search as a grid. Same rules and same tools as ajustes_ux_cenas_nuv.inc.
static void mnNfxNero(void) { mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 1); }
static void mnNfxPillola(float x, float y, float w, float h, float a) { mnCor(x, y, w, h, h * 0.5f, 0.957f, 0.949f, 0.933f, a); }
static void mnNfxScuro(const char *s, float px, float x, float y, float a) { mnTxtRGB(s, px, 1, x, y, 0, 18, 18, 18, a); }
static void mnNfxBarra(float a) {
  static const char *const V[4] = { "Início", "Séries", "Filmes", "Minha lista" };
  float w = 0, x;
  for (int i = 0; i < 4; i++) w += mnLarg(V[i], 32, 1) + 64;
  x = 960 - w * 0.5f;
  for (int i = 0; i < 4; i++) {
    const float l = mnLarg(V[i], 32, 1) + 64;
    if (!i) { mnNfxPillola(x, 40, l, 60, a); mnNfxScuro(V[i], 32, x + 32, 52, a); }
    else mnTxt(V[i], 32, 1, x + 32, 52, 0.8f * a);
    x += l;
  }
}
static void mnNfxHome(void) {   // the cover, then the row: the chosen poster stays where it is and opens
  const float giu = mnVai(0.5f, 1.0f) * (1 - mnVai(3.3f, 3.7f)), passo = mnVai(2.0f, 2.35f) * (1 - mnVai(3.3f, 3.4f));
  const float apre = mnVai(1.1f, 1.5f) * (1 - mnVai(1.95f, 2.1f)) + mnVai(2.45f, 2.8f) * (1 - mnVai(3.2f, 3.35f));
  const float dy = -793 * giu, y = 1010 + dy, w0 = 311, h0 = 502, larga = 892 - w0;
  int i;
  mnCam(960, 540, 1);
  mnNfxNero();
  if (giu < 0.99f) {
    mnImg(AJA_FUNDO, 13, 68, 141 + dy, 1784, 765, 14, 1);
    mnVeu(68, 141 + dy, 1784, 765, 14, 0.6f, 0.85f);
    mnLogo(13, 132, 700 + dy, 560, 190, 1);
    mnNfxPillola(132, 770 + dy, 260, 78, 1); mnNfxScuro("Assistir", 36, 190, 786 + dy, 1);
  }
  mnTxt("Em alta", 40, 1, 68, y - 66, 1);
  for (i = 5; i >= 0; i--) {
    const float o = (float)i - passo, aperta = i == (passo > 0.5f ? 1 : 0) ? apre * giu : 0;
    const float x = 68 + o * 329 + (o > 0.5f ? larga * apre * giu : 0), w = w0 + larga * aperta;
    if (o < -1.2f) continue;
    mnImg(AJA_POSTER, MN_R1[i], x, y, w0, h0, 10, (1 - aperta) * (o < 0 ? 0.6f : 1));
    if (aperta > 0.01f) {
      mnImg(AJA_FUNDO, MN_R1[i], x, y, w, h0, 10, aperta);
      mnVeu(x, y, w, h0, 10, 0.5f, 0.8f * aperta);
      mnLogo(MN_R1[i], x + 40, y + h0 - 40, 380, 130, aperta);
    }
  }
  if (giu > 0.5f) {
    const float k = (giu - 0.5f) * 2;
    mnAnel(68, y, w0 + larga * apre * giu, h0, 10, 5, 5, 1, 1, 1, k);
    mnBloco(MN_TRAMA, 30, 68, y + h0 + 34, 860, 42, 2, 0.85f * k * apre);
  }
  mnNfxBarra(1 - giu);
}
static void mnNfxTesta(int t, float a) {
  mnImg(AJA_FUNDO, MNT[t].arte, 384, 0, 1536, 864, 0, a);
  gfx_rect(mnR(383, 0, 1180, 864), 0, GFX_VEU_CSS, 1.1f, 2.0f, 1.0f, 0.0f, 0, 0, 0, a);   // the veils of the page itself (dnDesenharArte)
  gfx_rect(mnR(383, 444, 1537, 421), 0, GFX_VEU_CSS, 1.4f, 0.0f, 1.0f, 0.0f, 0, 0, 0, a);
}
static int mnCenaNewflix(int op) {
  const int v = mnVi(op);
  int i;
  switch (op) {
    case AJ_HOME_LAYOUT:
      if (!ajustes_home_newflix()) return 0;
      mnNfxHome();
      return 1;
    case AJ_DET_FORMA: case AJ_DET_FORMA_NFX: {
      static const char *const E[6] = { "Assistir", "Episódios", "Mais como este", "Trailer", "Sua lista", "Elenco" };
      static const char *const IC[6] = { "pl_play-f", "aj_layers", "aj_layout-dashboard", "aj_film", "aj_plus", "aj_users" };
      const float p = mnPassos(), y0 = 560, py = y0 + 78 * p;
      mnCam(960, 540, 1);
      if (v != 1) { mnPagina(3, 1); mnTrama(1); return 1; }
      mnNfxNero();
      mnNfxTesta(3, 1);
      mnLogo(MNT[3].arte, 90, 250, 480, 170, 1);
      mnBloco(MN_TRAMA, 30, 90, 330, 780, 44, 3, 0.92f);
      mnNfxPillola(74, py, 566, 70, 1);
      for (i = 0; i < 6; i++) {
        const float y = y0 + 78 * i, k = 1 - mnSuave(fabsf((float)i - p) * 1.6f);
        const float c = 1 - 0.93f * k;
        mnIcone(IC[i], 120, y + 35, 32, c, c, c, 1);
        mnTxtRGB(E[i], 34, 1, 162, y + 14, 0, (int)(245 * c), (int)(245 * c), (int)(245 * c), 1);
      }
      return 1; }
    case AJ_EP_LISTA: case AJ_EP_LISTA_NFX: {
      const float p = mnPassos();
      mnCam(960, 540, 1);
      if (v != 1) { mnPaginaFundo(3, 1); mnTxt("Episódios", 44, 1, 104, 300, 1); mnEpFila(380, 4, 1); return 1; }
      mnNfxNero();
      mnLogo(MNT[3].arte, 90, 230, 420, 150, 1);
      mnCor(74, 330, 612, 70, 35, 1, 1, 1, 0.22f);
      for (i = 0; i < 3; i++) { char b[64]; snprintf(b, sizeof b, i18n("Temporada %d"), i + 1); mnTxt(b, 34, !i, 104, 344 + 78 * i, i ? 0.7f : 1); }
      gfx_recorte(C.x, C.y, C.w, C.h);
      for (i = 0; i < 6; i++) {
        char b[64];
        const float y = 130 + 278 * ((float)i - p);
        if (y < -260 || y > 1080) continue;
        mnEpisodio(i, 786, y, 446, 10, i < p - 0.5f ? 0.5f : 1);
        snprintf(b, sizeof b, i18n("Episódio %d"), i + 1);
        mnTxt(b, 36, 1, 1264, y + 14, 1);
        mnBloco(MN_TRAMA, 29, 1264, y + 72, 590, 42, 3, 0.75f);
      }
      mnAnel(786, 130, 446, 251, 10, 5, 5, 1, 1, 1, 1);
      return 1; }
    case AJ_BUSCA_ESTILO: case AJ_BUSCA_ESTILO_NFX: {
      const float p = mnPassos();
      const int k = (int)(p + 0.5f);
      static const int ONDE[3] = { 8, 9, 15 };
      if (v != 2) return 0;
      mnCam(960, 540, 1);
      mnNfxNero();
      for (i = 0; i < 36; i++) {   // six by six, letters and digits
        const char c[2] = { (char)(i < 26 ? 'A' + i : '0' + i - 26), 0 };
        const float x = 68 + 84 * (i % 6), y = 180 + 84 * (i / 6), l = mnLarg(c, 34, 1);
        const int f = i == ONDE[k];
        if (f) mnCor(x, y, 78, 78, 10, 0.957f, 0.949f, 0.933f, 1); else mnCor(x, y, 78, 78, 10, 1, 1, 1, 0.10f);
        if (f) mnNfxScuro(c, 34, x + 39 - l * 0.5f, y + 17, 1); else mnTxt(c, 34, 1, x + 39 - l * 0.5f, y + 17, 0.9f);
      }
      mnTxt("Em alta", 40, 1, 640, 104, 1);
      for (i = 0; i < 8; i++) mnImg(AJA_POSTER, i < 4 ? MN_R1[(i + k) % 8] : MN_R2[(i + k) % 8], 640 + 308 * (i % 4), 180 + 446 * (i / 4), 286, 424, 10, 1);
      return 1; }
    default: return 0;
  }
}
