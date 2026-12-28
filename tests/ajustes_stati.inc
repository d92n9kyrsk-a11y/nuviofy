// THE ROWS OF THE NUVIOFY SETTINGS WHILE THEY ARE BEING CHANGED (Casa, 2026-12-27).
// Every other test looks at a screen at rest; this one opens the row and looks again. With the White accent:
//   red    no saturated red in a row, at rest, being changed, with any value, nor in the window of choices
//   still  opening a row adds the left arrow and touches nothing else; another value never touches the name
//   accent the switch that is on takes the colour of the accent (tried with a blue one), and with the White accent
//          its track can still be seen on the white plate of the focused row
//   width  the room kept for the value is enough for every value of every row, not only for the ones tried
// Exit 1 if anything is wrong. FOTO=1: only the pictures of the page, stato-<row>-<rest|edit>.png.
static unsigned char *stPix; static int stX, stY, stW, stH, stErro, stProvas;
static void stErrore(const char *che, int l, int e, const char *nome, const char *perche) {
  stErro++; printf("[stati] %s: %s %d%% %s: %s\n", che, idioma_iso(l), e, nome, perche);
}
// One frame of the row (or of the window, i < 0), read into `pix`; it waits for the springs to settle.
static void stFoto(int i, unsigned char *pix) {
  static unsigned char *prima; int q; size_t n = (size_t)stW * stH * 4;
  prima = realloc(prima, n);
  for (q = 0; q < 90; q++) {
    float a = gfx_escala();
    quadro(); gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.055f, 0.058f, 0.068f, 1);
    gfx_escala_sair(ajustes_tamanho_ajustes());
    if (i < 0) nuvDesenharVidro(1.0f); else nuvDesenharLinha(i, 400.0f, nuvPagH, 1, 1.0f);
    gfx_escala_sair(a);
    lerDe(pix, stX, stY, stW, stH); SDL_GL_SwapWindow(janela);
    if (q > 1 && !memcmp(pix, prima, n)) return;
    memcpy(prima, pix, n); SDL_Delay(8);
  }
}
static int stRosso(const unsigned char *p) {
  int i, n = 0;
  for (i = 0; i < stW * stH; i++, p += 4) n += p[0] > 110 && p[0] - (p[1] > p[2] ? p[1] : p[2]) > 60;
  return n;
}
static int stBlu(const unsigned char *p) { int i, n = 0; for (i = 0; i < stW * stH; i++, p += 4) n += p[2] > 110 && p[2] - p[0] > 60; return n; }
// The box where two pictures differ; 0 when they are the same.
static int stDiff(const unsigned char *a, const unsigned char *b, int *x0, int *y0, int *x1, int *y1) {
  int x, y; *x0 = stW; *y0 = stH; *x1 = *y1 = -1;
  for (y = 0; y < stH; y++) for (x = 0; x < stW; x++) {
    const unsigned char *p = a + (y * stW + x) * 4, *q = b + (y * stW + x) * 4;
    if (abs(p[0] - q[0]) + abs(p[1] - q[1]) + abs(p[2] - q[2]) <= 24) continue;
    if (x < *x0) *x0 = x; if (x > *x1) *x1 = x; if (y < *y0) *y0 = y; if (y > *y1) *y1 = y;
  }
  return *x1 >= 0;
}
static void stZona(float x, float y, float w, float h, float k) {
  stX = (int)(x * k); stY = (int)(y * k); stW = (int)(w * k); stH = (int)(h * k); stPix = realloc(stPix, (size_t)stW * stH * 4 * 3);
}
static void stRiga(int i, int l, int e) {
  int op = TELA[i].op, tog = ajTipo(op) == AJL_TOG, n = tog ? 2 : nValores(op), v, x0, y0, x1, y1; char m[200];
  const char *nome = NOMES[op] + 3; float a = gfx_escala(), k, nomeW; unsigned char *rip, *ed, *altro;
  gfx_escala_sair(ajustes_tamanho_ajustes());
  k = 1920.0f / NV_VTELA_W; nuvPagH = NUV_GRANDE ? fmaxf(NUV_LN_H, nuvLinhaAltG(op) + 4.0f) : NUV_LN_H;
  stZona(NUV_LST_X, 400.0f, NUV_LST_W, nuvPagH - 4.0f, k); nomeW = (26.0f + txt_largura(TXT_V3_LN, i18n(rotuloOpcao(op)))) * k;
  gfx_escala_sair(a);
  rip = stPix; ed = rip + stW * stH * 4; altro = ed + stW * stH * 4;
  uxCancelar(); stFoto(i, rip);
  if ((v = stRosso(rip))) { snprintf(m, sizeof m, "%d red pixels at rest", v); stErrore("red", l, e, nome, m); }
  uxAbrirEditor(op);
  if (!ajEditandoLinha(op)) { uxCancelar(); return; }
  stProvas++; stFoto(i, ed);
  if (stDiff(rip, ed, &x0, &y0, &x1, &y1) && (tog || x1 - x0 > 26 * k || y1 - y0 > 26 * k)) {
    snprintf(m, sizeof m, "OK changes %d x %d pixels of the row, from x %d", x1 - x0 + 1, y1 - y0 + 1, x0); stErrore("still", l, e, nome, m); }
  for (v = 0; v < n; v++) {
    int rossi;
    uxPendente = tog ? v : ajOrdemValor(op, v); stFoto(i, altro);
    if ((rossi = stRosso(altro))) { snprintf(m, sizeof m, "%d red pixels, value %d", rossi, v); stErrore("red", l, e, nome, m); }
    if (stDiff(ed, altro, &x0, &y0, &x1, &y1) && x0 < nomeW && y0 < stH / 2) {
      snprintf(m, sizeof m, "value %d touches the name (from x %d, y %d)", v, x0, y0); stErrore("still", l, e, nome, m); }
  }
  uxCancelar();
}
static void stFotoPagina(const char *dir, int op) {
  static unsigned char pix[1920 * 1080 * 4]; int i, i0 = -1, f, q; char nome[700];
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) i0 = i;
  nuvTemaMontar(); secAtual = secDoItem[i0]; uxIndice = secAtual + 2; nuvPorTema(nuvTemaItem[i0]); nuvTema = nuvTemaItem[i0];
  focoIndice = 0; nuvRepor = 0; focoItem = i0; focoOp = op;
  for (f = 0; f < 2; f++) {
    if (f) uxAbrirEditor(op);
    for (q = 0; q < 150; q++) {
      float a = gfx_escala();
      quadro(); ajCenaTrocaAtualizar(1.0f / 60); gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.055f, 0.058f, 0.068f, 1);
      gfx_escala_sair(ajustes_tamanho_ajustes()); ajNuvDesenhar(); gfx_escala_sair(a);
      if (q == 149) ler(pix, 1920, 1080);
      SDL_GL_SwapWindow(janela); SDL_Delay(12);
    }
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(pix, 1920, 1080, 32, 1920 * 4, SDL_PIXELFORMAT_RGBA32);
    snprintf(nome, sizeof nome, "%s/stato-%s-%s.png", dir, NOMES[op] + 3, f ? "edit" : "rest"); IMG_SavePNG(s, nome); SDL_FreeSurface(s);
  }
  uxCancelar();
}
static int statiRighe(const char *dir) {
  static const int ESC[] = { 85, 120 }; const char *lg = getenv("LINGUAS"); int e, l, i, v, vid, tog, fin;
  valor[AJ_TEMA] = 0; valor[AJ_VIDRO] = 0; valor[AJ_VIDRO_ESTILO] = 1; valor[AJ_VIDRO_BOLHA] = 0; valor[AJ_FUNDO] = 2; uxIndice = 2;
  montarTela();
  if (getenv("FOTO")) { gfx_escala_ui_definir(1.0f); gfx_escala_txt_definir(0.85f); stFotoPagina(dir, AJ_FUNDO); return 0; }
  for (l = 0; l < IDIOMA_N; l++) for (e = 0; e < 2; e++) {
    float a; int guarda = !lg || !lg[0] ? l == IDIOMA_IT || l == IDIOMA_DE : strstr(lg, idioma_iso(l)) != NULL;
    valor[AJ_IDIOMA] = l + 1; montarTela(); txt_novo_quadro(); gfx_escala_ui_definir(1.0f); gfx_escala_txt_definir(ESC[e] / 100.0f);
    a = gfx_escala_entrar();   // the room of every value, in every language
    for (i = 0; i < AJ_N_TELA; i++) {
      int op = TELA[i].op; float w, m = 0; char b[200];
      if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(op) || ajTipo(op) == AJL_TOG || ajTipo(op) == AJL_ACAO) continue;
      if (i % 16 == 0) txt_novo_quadro();
      for (v = 0; v < nValores(op); v++) { uxValorTexto(op, ajOrdemValor(op, v), b, sizeof b); w = txt_largura(TXT_V3_VAL, b); if (w > m) m = w; }
      w = nuvValorLargura(op, NULL);
      if (w < m - 0.5f) { snprintf(b, sizeof b, "room %.0f, widest value %.0f", w, m); stErrore("width", l, ESC[e], NOMES[op] + 3, b); }
    }
    gfx_escala_sair(a);
    if (!guarda) continue;
    for (vid = 0; vid < 2; vid++) {   // glass on, glass off
      valor[AJ_VIDRO] = vid;
      for (i = tog = fin = 0; i < AJ_N_TELA; i++) {
        int op = TELA[i].op;
        if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(op) || inativa(op)) continue;
        if (ajEmLinha(op) && (ajTipo(op) != AJL_TOG || tog++ < 3)) stRiga(i, l, ESC[e]);
        if (nuvVidroServe(op) && fin < 3 && nValores(op) > 2) {   // the window: the saved row focused, then the next one
          fin++; uxAbrirEditor(op); stZona(0, 0, 1920, 1080, 1);
          for (v = 0; v < 2; v++) {
            int r; char b[80];
            if (v) uxPendente = ajOrdemValor(op, ajOrdemPos(op, uxOriginal) ? 0 : 1);
            stFoto(-1, stPix); stProvas++;
            if ((r = stRosso(stPix))) { snprintf(b, sizeof b, "%d red pixels in the window", r); stErrore("red", l, ESC[e], NOMES[op] + 3, b); }
          }
          uxCancelar();
        }
      }
      // The switch follows the accent: a blue one gives a blue track.
      for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && ajTipo(TELA[i].op) == AJL_TOG && ajOpcaoDisponivel(TELA[i].op) && !inativa(TELA[i].op) && ajEmLinha(TELA[i].op)) break;
      if (i < AJ_N_TELA) {
        float g = gfx_escala(), k; int p, visti = 0;
        gfx_escala_sair(ajustes_tamanho_ajustes()); k = 1920.0f / NV_VTELA_W; nuvPagH = NUV_GRANDE ? fmaxf(NUV_LN_H, nuvLinhaAltG(TELA[i].op) + 4.0f) : NUV_LN_H;
        stZona(NUV_LST_X + NUV_LST_W - 130.0f, 400.0f, 120.0f, nuvPagH - 4.0f, k); gfx_escala_sair(g);   // the switch alone, not the plate
        uxAbrirEditor(TELA[i].op); uxPendente = 0; stFoto(i, stPix); stProvas++;
        for (p = 0; p < stW * stH; p++) visti += stPix[p * 4] < 215;
        if (vid && visti < 1000 * k * k) { char b[80]; snprintf(b, sizeof b, "the track that is on vanishes on the focused row (%d pixels)", visti); stErrore("accent", l, ESC[e], NOMES[TELA[i].op] + 3, b); }
        valor[AJ_TEMA] = 2; stFoto(i, stPix); stProvas++;
        if (stBlu(stPix) < 200) stErrore("accent", l, ESC[e], NOMES[TELA[i].op] + 3, "the switch that is on is not in the accent");
        uxCancelar(); valor[AJ_TEMA] = 0;
      }
    }
    valor[AJ_VIDRO] = 0;
  }
  printf("[stati] %d states looked at, %d wrong\n", stProvas, stErro);
  assert(stProvas > 20);
  return stErro != 0;
}
