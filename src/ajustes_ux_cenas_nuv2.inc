// THE OTHER SCENES (Casa, 2026-12-26), after the owner approved the first group: the title page, the sources, the sound,
// the player, the interface and live TV. Same pieces and same rules as ajustes_ux_cenas_nuv.inc: what changes between two
// values has to be visible in one turn of the loop, and the texts are the ones the app already has, in every language.
// Where the effect cannot be seen (a connection, a cache) the scene shows its consequence: who starts first.

// --- pieces --------------------------------------------------------------------------------
static void mnPainel(float x, float y, float w, float h, float raio, float a) {
  mnCor(x, y, w, h, raio, 0.085f, 0.090f, 0.105f, 0.95f * a);
  if (ajustes_vidro_contorno()) mnFio(x, y, w, h, raio, 0.20f * a);
}
static void mnBotao(const char *s, float x, float y, float w, float h, float px, int foco, float a) {
  float l = mnLarg(s, px, 1);
  if (l > w - 24) { px *= (w - 24) / l; l = w - 24; }
  if (foco) mnCor(x, y, w, h, h * 0.5f, 0.95f, 0.95f, 0.94f, a);
  else mnCor(x, y, w, h, h * 0.5f, 0.30f, 0.31f, 0.33f, 0.90f * a);
  mnTxtRGB(s, px, 1, x + (w - l) * 0.5f, y + (h - px * 1.2f) * 0.5f, 0, foco ? 20 : 245, foco ? 20 : 245, foco ? 24 : 247, a);
}
static int mnTinta(void) { return 0.299f * C.ar + 0.587f * C.ag + 0.114f * C.ab > 0.60f ? 20 : 245; }   // the ink over the accent: the white one wants it dark
static void mnMeio(const char *s, float px, int forte, float cx, float y, float a) { mnTxt(s, px, forte, cx - mnLarg(s, px, forte) * 0.5f, y, a); }
static void mnFoto(const char *rel, float x, float y, float w, float h, float raio, float a) {   // any picture of the package, in its own shape
  char c[1200];
  GfxRect q = mnR(x, y, w, h);
  if (a <= 0.003f || mnFora(q)) return;
  snprintf(c, sizeof c, "%s/%s", uxDirArte, rel);
  ajImg(c, q, mnRaio(q, raio) * q.h, a * M.a);
}
static void mnEpisodio(int n, float x, float y, float w, float raio, float a) {
  char c[40];
  snprintf(c, sizeof c, "ep/15_1_%02d.jpg", 1 + n % 8);
  mnFoto(c, x, y, w, w * 9 / 16, raio, a);
}
static void mnVolto(int titulo, int n, float x, float y, float d, float a) {
  char c[40];
  snprintf(c, sizeof c, "elenco/%02d_%d.jpg", titulo, n % 6);
  mnFoto(c, x, y, d, d, d * 0.5f, a);
}
static void mnValorTexto(int op, char *b, size_t n) { uxValorTexto(op, mnVi(op), b, n); }
static void mnOndas(float cx, float cy, float alto, float forca, float a) {   // a voice
  int i;
  for (i = 0; i < 7; i++) {
    float h = alto * (0.25f + 0.75f * forca * (0.5f + 0.5f * sinf((C.red ? 1.0f : C.t) * 14 + i * 1.7f)));
    mnCor(cx - 105 + i * 32, cy - h * 0.5f, 16, h, 8, 1, 1, 1, (0.40f + 0.55f * forca) * a);
  }
}
static void mnGiro(float cx, float cy, float d, float a) {   // something is loading
  int i;
  float g = C.red ? 0 : C.t * 9.0f;
  for (i = 0; i < 8; i++) {
    float an = 0.7853982f * i, k = fmodf((float)i - g + 800.0f, 8.0f) / 8.0f, p = d * 0.15f;
    mnCor(cx + cosf(an) * d * 0.40f - p * 0.5f, cy + sinf(an) * d * 0.40f - p * 0.5f, p, p, p, 1, 1, 1, a * (0.20f + 0.80f * k));
  }
}
static void mnBarraTempo(float x, float y, float w, float frac, float cheio, float a) {   // played, and already downloaded
  mnCor(x, y, w, 12, 6, 1, 1, 1, 0.22f * a);
  if (cheio > frac) mnCor(x, y, w * cheio, 12, 6, 1, 1, 1, 0.45f * a);
  mnCor(x, y, fmaxf(12, w * frac), 12, 6, 0.898f, 0.035f, 0.078f, a);
  mnCor(x + w * frac - 15, y - 9, 30, 30, 15, 1, 1, 1, a);
}

// --- the title page ---------------------------------------------------------------------------
static void mnPaginaFundo(int t, float a) {
  mnCor(0, 0, 1920, 1080, 0, 0.030f, 0.032f, 0.038f, a);
  mnImg(AJA_FUNDO, MNT[t].arte, 0, 0, 1920, 1080, 0, a);
  mnSombraLado(0, 0, 1920, 1080, 0, 0.80f * a);
  mnVeu(0, 0, 1920, 1080, 0, 0.75f, 0.92f * a);
}
static void mnPaginaTitulo(int t, float a) {   // the logo, the line under it and the buttons
  const MnTit *T = &MNT[t];
  char b[160];
  mnLogo(T->arte, 180, 455, 560, 200, a);
  snprintf(b, sizeof b, "%s • %s • %s", i18n(T->serie ? "Série" : "Filme"), i18n(T->gen), T->ano);
  mnTxt(b, 29, 0, 180, 490, 0.9f * a);
  mnBotao("Reproduzir", 180, 552, 270, 72, 29, 1, a);
  mnBotao("Fontes", 470, 552, 210, 72, 29, 0, a);
}
static void mnPagina(int t, float a) { mnPaginaFundo(t, a); mnPaginaTitulo(t, a); }
static void mnTrama(float a) { mnBloco(MN_TRAMA, 29, 180, 664, 860, 42, 3, 0.92f * a); }
static float mnBollo(float x, float y, float r, float g, float b, const char *icone, const char *txt, float a) {
  mnCor(x, y, 52, 52, 26, r, g, b, a);
  if (icone) mnIcone(icone, x + 26, y + 26, 34, r + g > 1.6f ? 0.1f : 1, r + g > 1.6f ? 0.1f : 1, r + g > 1.6f ? 0.1f : 1, a);
  if (txt) mnTxt(txt, 22, 1, x + 26 - mnLarg(txt, 22, 1) * 0.5f, y + 13, a);
  return x + 52 + 14;
}
static void mnBollini(int idade, int oficial, int icones, int nomes, float a) {
  float x = 180, y = 820;
  if (idade) x = oficial ? mnBollo(x, y, 0.95f, 0.55f, 0.12f, NULL, "14+", a) : mnBollo(x, y, 0.95f, 0.76f, 0.0f, "bl_familia", NULL, a);
  if (icones) {
    static const struct { float r, g, b; const char *ic, *nome; } K[3] = {
      { 0.29f, 0.33f, 0.40f, "bl_violencia", "Violência" }, { 0.96f, 0.71f, 0.25f, "bl_linguagem", "Linguagem Imprópria" }, { 0.36f, 0.17f, 0.51f, "bl_medo", "Conteúdo Assustador" } };
    int i;
    for (i = 0; i < 3; i++) {
      x = mnBollo(x, y, K[i].r, K[i].g, K[i].b, K[i].ic, NULL, a);
      if (nomes) x += mnTxt(K[i].nome, 24, 0, x - 2, y + 11, 0.85f * a) + 24;
    }
  }
}
static void mnEpFila(float y, int n, float a) {   // the episodes: the picture, the number and the title under it
  static const char *const E[4] = { "S1 E1", "S1 E2", "S1 E3", "S1 E4" };
  int i;
  for (i = 0; i < n; i++) {
    float x = 180 + i * 424;
    mnEpisodio(i, x, y, 400, 18, a);
    mnTxt(E[i % 4], 26, 1, x, y + 238, a);
    mnCor(x + 86, y + 250, 210, 10, 5, 1, 1, 1, 0.35f * a);
  }
}
// The same line in the languages TMDB can answer in (V_TMDB_LING); it is content, not interface: never through i18n.
static const char *const MN_LINGUAS[34] = { NULL, "Uma viagem entre as estrelas.", "A journey among the stars.", "Un viaje entre las estrellas.",
  "Un voyage parmi les étoiles.", "Eine Reise zu den Sternen.", "Un viaggio tra le stelle.", "Uma viagem entre as estrelas.", "星々をめぐる旅。", "별들 사이의 여행.", "群星之间的旅程。",
  "O călătorie printre stele.", "Подорож серед зірок.", "Путешествие среди звёзд.", "Een reis tussen de sterren.", "Podróż wśród gwiazd.", "Yıldızlar arasında bir yolculuk.",
  "En resa bland stjärnorna.", "En rejse blandt stjernerne.", "En reise blant stjernene.", "Cesta mezi hvězdami.", "Cesta medzi hviezdami.", "Potovanje med zvezdami.", "Utazás a csillagok között.",
  "Kelionė tarp žvaigždžių.", "Putovanje među zvijezdama.", "Путовање међу звездама.", "Пътешествие сред звездите.", "Ένα ταξίδι ανάμεσα στα αστέρια.", "Perjalanan di antara bintang-bintang.",
  "Chuyến du hành giữa các vì sao.", "群星之間的旅程。", "رحلة بين النجوم.", "Un viaje entre las estrellas." };

static void mnFolhaFundo(void);   // Casa (2026-12-27): below, with the scenes of the sheet
static int mnCenaPagina(int op) {
  int v = mnVi(op), on = mnLiga(op);
  switch (op) {
    case AJ_SELO_IDADE: case AJ_SELO_ICONES: case AJ_SELO_ESTILO: {
      int id = op == AJ_SELO_IDADE ? on : 1, ic = op == AJ_SELO_ICONES ? on : 1;
      mnCam(620, 760, 1.75f);
      mnPagina(1, 1); mnTrama(1);
      mnBollini(id, op == AJ_SELO_ESTILO && v == 1, ic, 1, 1);
      if (op == AJ_SELO_ICONES) { if (on) mnMarca(236, 808, 830, 76, 38); }
      else if (id) mnMarca(172, 812, 68, 68, 34);
      return 1; }
    case AJ_RESUMO_FONTES: {
      char a[80], b[80];
      float w, w2, k = on ? mnVai(0.4f, 0.8f) : 0;
      snprintf(a, sizeof a, i18n("%d fontes encontradas"), 26);
      snprintf(b, sizeof b, i18n("%d prontas na hora"), 9);
      mnCam(560, 760, 1.75f);
      mnPagina(1, 1); mnTrama(1);
      mnBollini(1, 0, 1, 0, 1);
      if (C.red) k = on;
      w = mnLarg(a, 25, 1) + 44; w2 = mnLarg(b, 25, 1) + 44;
      if (k > 0) {
        mnCor(460, 820, w, 52, 26, 0.20f, 0.205f, 0.22f, 0.95f * k); mnTxt(a, 25, 1, 482, 831, k);
        mnCor(472 + w, 820, w2, 52, 26, 0.13f, 0.42f, 0.24f, 0.95f * k); mnTxt(b, 25, 1, 494 + w, 831, k);
        mnMarca(452, 812, w + w2 + 28, 68, 34);
      }
      return 1; }
    case AJ_NOTAS_SECAO: {   // the page scrolled down to the votes: a big card, a low band, or the next section in their place
      static const char *const F[4] = { "IMDb", "Rotten Tomatoes", "Trakt", "TMDB" }, *const N[4] = { "8.1", "88%", "84%", "8.0" };
      float y = 120, d = v == 0 ? 430 : v == 1 ? 200 : 0;
      int i;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      if (v == 0) {
        mnTxt("Avaliações", 40, 1, 180, y, 1);
        mnPainel(180, y + 80, 500, 290, 30, 1);
        mnTxt("8.4", 130, 1, 220, y + 125, 1); mnIcone("aj_star", 560, y + 205, 90, 0.96f, 0.76f, 0.12f, 1);
        for (i = 0; i < 4; i++) {
          float x = 704 + (i % 2) * 524, yy = y + 80 + (i / 2) * 150;
          mnPainel(x, yy, 500, 138, 26, 1);
          mnTxt(F[i], 32, 0, x + 32, yy + 48, 0.8f); mnTxt(N[i], 52, 1, x + 468 - mnLarg(N[i], 52, 1), yy + 36, 1);
        }
        mnMarca(168, y + 68, 1588, 314, 36);
      } else if (v == 1) {
        float x = 420;
        mnPainel(180, y, 1552, 120, 60, 1);
        mnIcone("aj_star", 240, y + 60, 52, 0.96f, 0.76f, 0.12f, 1); mnTxt("8.4", 56, 1, 284, y + 26, 1);
        for (i = 0; i < 4; i++) { x += mnTxt(F[i], 30, 0, x, y + 42, 0.75f) + 14; x += mnTxt(N[i], 34, 1, x, y + 39, 1) + 50; }
        mnMarca(168, y - 12, 1576, 144, 72);
      }
      mnTxt("Elenco", 40, 1, 180, y + d, 1);
      for (i = 0; i < 6; i++) { mnVolto(3, i, 180 + i * 270, y + d + 84, 220, 1); mnCor(210 + i * 270, y + d + 326, 160, 12, 6, 1, 1, 1, 0.30f); }
      if (v) mnTxt("Mais como este", 40, 1, 180, y + d + 410, 1);
      for (i = 0; i < 7 && v; i++) mnImg(AJA_POSTER, MN_R2[i], 180 + i * 260, y + d + 480, 232, 348, 20, 1);
      return 1; }
    case AJ_DET_NUMEROS: {   // Casa (2026-12-29): the season charts and the ratings, the ratings alone on the whole width, or the cast in their place
      float y = 120, d = v == 0 ? 640 : v == 1 ? 470 : 0;
      char tit[80];
      int i, t;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      if (v == 0) {
        static const float K[5][3] = { { 0.26f, 0.83f, 0.62f }, { 0.36f, 0.62f, 0.98f }, { 0.96f, 0.76f, 0.12f }, { 0.75f, 0.45f, 0.95f }, { 0.96f, 0.48f, 0.42f } };
        snprintf(tit, sizeof tit, i18n("Números da temporada %d"), 2);
        mnTxt(tit, 40, 1, 180, y, 1);
        mnPainel(180, y + 80, 830, 236, 28, 1);
        for (i = 0; i < 10; i++) mnCor(220 + i * 76, y + 120 + i * 9, 62, 160 - i * 9, 10, 0.26f, 0.83f, 0.62f, 0.85f);
        mnPainel(180, y + 340, 830, 236, 28, 1);
        for (t = 0; t < 4; t++) for (i = 0; i < 10; i++) mnCor(220 + i * 76, y + 372 + t * 45, 62, 34, 8, K[t][0], K[t][1], K[t][2], 0.25f + 0.075f * (float)((i * 7 + t * 3) % 10));
      } else if (v == 1) mnTxt("Notas por episódio", 40, 1, 180, y, 1);
      if (v < 2) {
        static const float R[4][3] = { { 0.93f, 0.62f, 0.24f }, { 0.90f, 0.78f, 0.28f }, { 0.50f, 0.79f, 0.38f }, { 0.18f, 0.72f, 0.45f } };
        float x0 = v ? 180 : 1034, w = v ? 1560 : 706, h = v ? 326 : 496, cw = v ? 138 : 56, ch = v ? 78 : 62, px = v ? 146 : 63, py = v ? 88 : 72;
        int nt = v ? 3 : 6;
        mnPainel(x0, y + 80, w, h, 28, 1);
        for (t = 0; t < nt; t++) for (i = 0; i < 10; i++) {
          int n = 72 + (t * 11 + i * 7) % 22;
          const float *k = R[n < 77 ? 0 : n < 82 ? 1 : n < 88 ? 2 : 3];
          char s[8];
          mnCor(x0 + 40 + i * px, y + 114 + t * py, cw, ch, 14, k[0], k[1], k[2], 1);
          snprintf(s, sizeof s, "%d.%d", n / 10, n % 10);
          if (v) mnTxtRGB(s, 36, 1, x0 + 40 + i * px + (cw - mnLarg(s, 36, 1)) * 0.5f, y + 130 + t * py, 0, 13, 18, 16, 1);
        }
        mnMarca(168, y + 68, 1584, v ? 350 : 520, 36);
      }
      mnTxt("Elenco", 40, 1, 180, y + d, 1);
      for (i = 0; i < 6; i++) { mnVolto(3, i, 180 + i * 270, y + d + 84, 220, 1); mnCor(210 + i * 270, y + d + 326, 160, 12, 6, 1, 1, 1, 0.30f); }
      if (v == 2) { mnTxt("Mais como este", 40, 1, 180, y + 410, 1); for (i = 0; i < 7; i++) mnImg(AJA_POSTER, MN_R2[i], 180 + i * 260, y + 480, 232, 348, 20, 1); }
      return 1; }
    case AJ_DET_FRASES: {
      static const char *const Q[2] = { "Não olhe para trás.", "Eles já sabem que estamos aqui." };
      float w = on ? 600 : 1552;
      int i, vez = on && !C.red ? mnFase() > 1.9f : 0;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Elenco", 40, 1, 180, 90, 1);
      for (i = 0; i < 6; i++) mnVolto(3, i, 180 + i * 270, 170, 220, 1);
      mnPainel(180, 500, w, 420, 34, 1);
      mnTxt("Produção", 34, 1, 224, 540, 1);
      for (i = 0; i < 4; i++) { mnCor(224, 624 + i * 66, 150, 14, 7, 1, 1, 1, 0.28f); mnCor(400, 624 + i * 66, i % 2 ? 260 : 320, 14, 7, 1, 1, 1, 0.55f); }
      if (on) {
        float k = C.red ? 0 : fmaxf(mnVai(1.75f, 2.05f), 0) * (1 - mnVai(3.3f, 3.55f));
        mnPainel(812, 500, 920, 420, 34, 1);
        mnIcone("aj_quote", 890, 580, 72, C.ar, C.ag, C.ab, 1);
        mnBloco(Q[vez], 54, 862, 660, 820, 72, 3, fabsf(2 * k - 1));
        mnMarca(800, 488, 944, 444, 42);
      }
      return 1; }
    case AJ_DET_IMERSIVA: {   // the series page: everything on one screen, or the plot with the episodes below
      float k = on ? 0 : mnIdaVolta();
      int i;
      mnCam(960, 540, 1);
      if (!on) {
        mnPaginaFundo(3, 1);
        mnCor(0, 0, 1920, 1080, 0, 0.030f, 0.032f, 0.038f, 0.60f * k);
        mnCam(960, 540 + 640 * k, 1);   // the picture stays, the page scrolls
        mnPaginaTitulo(3, 1); mnTrama(1); mnBollini(1, 0, 1, 0, 1);
        mnTxt("Episódios", 40, 1, 180, 966, 1);
        mnEpFila(1040, 4, 1);
        return 1;
      }
      mnImg(AJA_FUNDO, 15, 0, 0, 1920, 1080, 0, 1);
      mnSombraLado(0, 0, 1920, 1080, 0, 0.55f);
      mnLogo(15, 104, 380, 620, 210, 1);
      mnBotao("Reproduzir", 104, 430, 270, 72, 29, 0, 1);
      gfx_vidro_sujar();
      { GfxRect q = mnR(60, 580, 1800, 450); gfx_vidro_ou_solido(q, 44.0f / 450.0f, GFX_VIDRO_DENS, C.a, 0.09f, 0.095f, 0.115f, 1); }
      mnBotao("Episódios", 100, 610, 250, 64, 28, mnFase() < 1.9f || C.red, 1);
      mnBotao("Mais informações", 366, 610, 330, 64, 28, !C.red && mnFase() >= 1.9f, 1);
      if (C.red || mnFase() < 1.9f) for (i = 0; i < 4; i++) { mnEpisodio(i, 100 + i * 436, 704, 412, 18, 1); mnCor(100 + i * 436, 956, 240, 12, 6, 1, 1, 1, 0.45f); }
      else mnBloco(MN_TRAMA, 34, 110, 720, 1500, 52, 4, 1);
      mnMarca(48, 568, 1824, 474, 50);
      return 1; }
    case AJ_DET_ORIGEM: {   // whose words, whose data
      static const char *const D[4] = { "Add-on", "Add-on", "Nuvio", "Nuvio" }, *const T[4] = { "Add-on", "Nuvio", "Add-on", "Nuvio" };
      float x;
      if (v < 0 || v > 3) v = 0;
      mnCam(700, 800, 1.45f);
      mnPagina(3, 1); mnTrama(1);
      mnTxt("Episódios", 36, 1, 180, 830, 1);
      mnEpFila(890, 4, 1);
      x = 180 + mnLarg("Episódios", 36, 1) + 30;
      { float w = mnLarg(T[v], 27, 1) + 84, w2 = mnLarg(D[v], 27, 1) + 84, on2 = !strcmp(T[v], "Nuvio"), on3 = !strcmp(D[v], "Nuvio");
        mnCor(1070, 690, w, 58, 29, on2 ? 0.898f : 0.16f, on2 ? 0.035f : 0.30f, on2 ? 0.078f : 0.52f, 1);
        mnIcone(on2 ? "aj_languages" : "aj_puzzle", 1104, 719, 30, 1, 1, 1, 1); mnTxt(T[v], 27, 1, 1130, 703, 1);
        mnCor(x, 826, w2, 58, 29, on3 ? 0.898f : 0.16f, on3 ? 0.035f : 0.30f, on3 ? 0.078f : 0.52f, 1);
        mnIcone(on3 ? "aj_database" : "aj_puzzle", x + 34, 855, 30, 1, 1, 1, 1); mnTxt(D[v], 27, 1, x + 60, 839, 1); }
      return 1; }
    case AJ_ONDE_PAIS: {   // Casa (2026-12-27): the country, and the services that answer for it
      static const char *const N[3] = { "Netflix", "Prime Video", "Disney+" };
      static const float K[3][3] = { { 0.55f, 0.03f, 0.06f }, { 0.03f, 0.35f, 0.56f }, { 0.05f, 0.12f, 0.42f } };
      char b[64];
      int i;
      mnFolhaFundo();
      mnValorTexto(op, b, sizeof b);
      mnTxt("Onde ver", 42, 1, 1076, 396, 1);
      mnPilula(b, 1076, 466, 30, 1);
      mnMarca(1068, 458, mnLarg(b, 30, 1) + 55, 70, 35);
      for (i = 0; i < 3; i++) {
        mnCor(1066, 560 + 124 * i, 760, 104, 24, 1, 1, 1, 0.08f);
        mnCor(1084, 578 + 124 * i, 68, 68, 16, K[i][0], K[i][1], K[i][2], 1);
        mnTxt(N[i], 32, 1, 1176, 590 + 124 * i, 1);
      }
      return 1; }
    case AJ_PAGINA_DIRETA: {   // Casa (2026-12-29): the card between its neighbours, or the page
      int i;
      mnCam(960, 540, 1);
      if (on) { mnPagina(2, 1); mnTrama(1); return 1; }
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      for (i = -1; i <= 1; i += 2) mnImg(AJA_FUNDO, MNT[i < 0 ? 0 : 1].arte, 960 + i * 1440 - 690, 150, 1380, 780, 40, 0.45f);
      mnImg(AJA_FUNDO, MNT[2].arte, 270, 110, 1380, 860, 40, 1);
      mnVeu(270, 110, 1380, 860, 40, 0.75f, 0.92f);
      mnLogo(MNT[2].arte, 340, 810, 520, 180, 1);
      mnBotao("Reproduzir", 340, 840, 270, 72, 29, 1, 1);
      return 1; }
    case AJ_TITULO_ORIGINAL: {   // Casa (2026-12-29): the name changes, the plot under it does not
      int l = indiceTmdbLing(ajustes_tmdb_idioma());
      char b[120];
      if (l < 1 || l > 33) l = 2;
      snprintf(b, sizeof b, "%s", MN_LINGUAS[!on ? l : l == 4 ? 6 : 4]);
      { size_t n = strlen(b); if (n && b[n - 1] == '.') b[n - 1] = 0; }
      mnCam(640, 620, 1.55f);
      mnPaginaFundo(2, 1); mnTrama(1);
      mnTxt(b, 58, 1, 180, 440, 1);
      mnBotao("Reproduzir", 180, 552, 270, 72, 29, 1, 1);
      mnBotao("Fontes", 470, 552, 210, 72, 29, 0, 1);
      mnMarca(164, 428, mnLarg(b, 58, 1) + 32, 96, 24);
      return 1; }
    case AJ_TMDB_IDIOMA: {
      char b[64];
      const char *s = v >= 1 && v < 34 ? MN_LINGUAS[v] : NULL;
      if (!s) {   // the language of the interface: its own words
        mnCam(640, 700, 1.55f); mnPagina(2, 1); mnTrama(1); mnMarca(168, 654, 890, 138, 20); return 1;
      }
      mnCam(640, 700, 1.55f);
      mnPagina(2, 1);
      mnValorTexto(op, b, sizeof b);
      mnTxt(s, 44, 1, 180, 676, 1);
      mnPilula(b, 180, 756, 26, 1);
      mnMarca(168, 662, mnLarg(s, 44, 1) + 24, 74, 20);
      return 1; }
    default: return 0;
  }
}

// --- the sources -------------------------------------------------------------------------------
// The sheet of the sources: every line says what the option looks at (quality, weight, language, IMAX). The lines take
// their new places in front of the viewer, then the one the app would open by itself gets the ring.
typedef struct { const char *nome, *det; int alt, gb, lin, imax; } MnFonte;   // lin: 0 = the language asked for, 1 = English, 2 = French
static const MnFonte MNF[5] = {
  { "2160p REMUX",  "4K · HDR10 · TrueHD",  2160, 58, 1, 0 },
  { "2160p WEB-DL", "4K · Dolby Vision",    2160, 19, 0, 1 },
  { "1080p BluRay", "1080p · DTS",          1080, 11, 2, 0 },
  { "1080p WEB-DL", "1080p · AAC",          1080,  6, 0, 0 },
  { "720p WEB",     "720p · AAC",            720,  2, 1, 0 },
};
static const char *mnSigla(int lin) {
  const char *c = ling_audio(), *s;
  if (!c || !c[0] || c[0] == '*' || c[0] == '~') c = "it";
  s = ling_selo(c);
  if (!s || !s[0]) s = "IT";
  if (lin == 0) return s;
  if (!strcmp(s, "EN")) return lin == 1 ? "ES" : "FR";
  return lin == 1 ? "EN" : !strcmp(s, "FR") ? "ES" : "FR";
}
static void mnFolhaFundo(void) {
  mnCam(1446, 660, 1.5f);
  mnPagina(1, 1);
  mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.35f);
  mnPainel(1037, 32, 818, 1016, 36, 1);
  mnTxt("Fontes", 42, 1, 1076, 318, 1);
}
static void mnFonteLinha(const MnFonte *f, float y, int escolhida, float a, const char *estado, float ka) {
  char b[24];
  float w;
  const char *s = mnSigla(f->lin);
  mnCor(1066, y, 760, 104, 24, 1, 1, 1, (escolhida ? 0.17f : 0.08f) * a);
  mnTxt(f->nome, 31, 1, 1096, y + 14, a);
  mnTxt(f->det, 25, 0, 1096, y + 58, 0.72f * a);
  snprintf(b, sizeof b, "%d GB", f->gb);
  mnTxt(b, 29, 1, 1796 - mnLarg(b, 29, 1), y + 16, a);
  w = mnLarg(s, 22, 1) + 24;
  mnCor(1796 - w, y + 57, w, 34, 10, 1, 1, 1, 0.16f * a); mnTxt(s, 22, 1, 1796 - w + 12, y + 61, a);
  if (f->imax) { mnCor(1796 - w - 98, y + 57, 88, 34, 10, 0.10f, 0.36f, 0.72f, a); mnTxt("IMAX", 22, 1, 1796 - w - 98 + 44 - mnLarg("IMAX", 22, 1) * 0.5f, y + 61, a); }
  if (estado) mnPilula(estado, 1300, y + 28, 26, ka);
  if (escolhida) mnAnel(1066, y, 760, 104, 24, 2, 5, 1, 1, 1, a);
}
static int mnCenaFontes(int op) {
  int v = mnVi(op), on = mnLiga(op), i, pos[5] = { 0, 1, 2, 3, 4 }, fora[5] = { 0 }, esc = 0;
  float k = C.red ? 1 : mnVai(0.6f, 1.2f) * (1 - mnVai(3.2f, 3.55f)), a;
  switch (op) {
    case AJ_FONTE_DENSO: {   // Casa (2026-12-29): the same list, with the rows as high as they are chosen
      const int d = v == 1, q = d ? 9 : 5;
      const float passo = d ? 64 : 104, h = d ? 57 : 94, px = d ? 32 : 40, y0 = d ? 330 : 390;
      mnCam(1200, 540, 1.15f);
      mnPagina(1, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.027f, 0.039f, 0.071f, 0.94f);
      mnCor(700, 170, 1040, d ? 130 : 190, 30, 1, 1, 1, 0.24f);
      mnTxt("Recomendada", d ? 28 : 34, 0, 736, 188, 1); mnTxt("4K HDR", d ? 44 : 58, 1, 736, d ? 226 : 246, 1);
      mnTxt("19 GB", d ? 36 : 42, 1, 1704 - mnLarg("19 GB", d ? 36 : 42, 1), d ? 212 : 240, 1);
      for (i = 0; i < q; i++) {
        const int m = 1 + i % 4;
        char b[24];
        const float y = y0 + passo * i;
        mnCor(700, y, 1040, h, d ? 20 : 26, 1, 1, 1, 0.09f);
        mnTxt(MNF[m].det, px, 1, 736, y + (h - px * 1.25f) * 0.5f, 0.95f);
        snprintf(b, sizeof b, "%d GB", MNF[m].gb); mnTxt(b, px, 1, 1704 - mnLarg(b, px, 1), y + (h - px * 1.25f) * 0.5f, 0.95f);
      }
      return 1; }
    case AJ_FONTE_ARQUIVO: {   // Casa (2026-12-29): the title page, with the file under it: first the search, then its name
      const float n = C.red ? 1 : mnVai(1.3f, 1.55f);
      mnCam(960, 540, 1);
      mnPagina(1, 1); mnTrama(1);
      if (on) {
        if (n < 1) mnCor(180, 880, 700, 30, 15, 1, 1, 1, 0.22f * (1 - n));
        mnIcone("aj_film", 200, 895, 44, 1, 1, 1, 0.9f * n);
        mnTxt("Film.2160p.WEB-DL.DV.Atmos-FLUX.mkv", 42, 1, 244, 868, n);
        mnMarca(156, 846, 1120, 98, 30);
      }
      return 1; }
    case AJ_FONTE_ELENCO: {   // Casa (2026-12-29): the two lists as they are: the best one with its reasons, or the names of the files
      static const char *const ARQ[3] = { "Film.2160p.REMUX-FraMeSToR", "Film.2160p.WEB-DL-FLUX", "Film.1080p.BluRay-CtrlHD" };
      if (v != 1) {
        static const char *const Q[3] = { "Boa para a sua conexão", "A sua TV mostra em HDR", "Começa na hora" };
        mnCam(960, 540, 1.15f);
        mnPagina(1, 1);
        mnCor(0, 0, 1920, 1080, 0, 0.027f, 0.039f, 0.071f, 0.94f);
        for (i = 0; i < 3; i++) {
          mnCor(190, 560 + 118 * i, 600, 100, 26, 1, 1, 1, 0.09f);
          mnIcone("aj_check", 232, 610 + 118 * i, 40, 0.482f, 0.890f, 0.612f, 1);
          mnTxt(Q[i], 34, 1, 268, 588 + 118 * i, 1);
        }
        mnCor(190, 196, 600, 340, 26, 1, 1, 1, 0.12f);
        mnTxt("A melhor para você", 42, 1, 226, 456, 1);
        mnCor(840, 196, 890, 150, 30, 1, 1, 1, 0.24f);
        mnTxt("Recomendada", 34, 0, 876, 214, 1); mnTxt("4K HDR", 54, 1, 876, 262, 1);
        mnTxt("19 GB", 40, 1, 1694 - mnLarg("19 GB", 40, 1), 250, 1);
        for (i = 1; i < 5; i++) {
          char b[24];
          mnCor(840, 280 + 116 * i, 890, 98, 26, 1, 1, 1, 0.08f);
          mnTxt(MNF[i].det, 38, 1, 876, 305 + 116 * i, 0.9f);
          snprintf(b, sizeof b, "%d GB", MNF[i].gb); mnTxt(b, 38, 1, 1694 - mnLarg(b, 38, 1), 305 + 116 * i, 0.9f);
        }
        return 1;
      }
      mnFolhaFundo();
      for (i = 0; i < 3; i++) {
        static const char *const SELO[3][3] = { { "4K", "Dolby Vision", "Atmos" }, { "4K", "Dolby Vision", "5.1" }, { "1080p", "BluRay", "DTS" } };
        char b[24];
        const float y = 390 + 196 * i;
        float x = 1096;
        int k;
        mnCor(1066, y, 760, 180, 26, 1, 1, 1, i ? 0.08f : 0.20f);
        mnTxt(ARQ[i], 36, 1, 1096, y + 26, 1);
        for (k = 0; k < 3; k++) {
          const float w = mnLarg(SELO[i][k], 30, 1) + 32;
          mnCor(x, y + 100, w, 54, 14, 1, 1, 1, 0.16f);
          mnTxt(SELO[i][k], 30, 1, x + 16, y + 109, 1);
          x += w + 14;
        }
        snprintf(b, sizeof b, "%d GB", MNF[i].gb); mnTxt(b, 36, 1, 1796 - mnLarg(b, 36, 1), y + 104, 1);
      }
      return 1; }
    case AJ_QUALIDADE: case AJ_IMAX: case AJ_FONTE_GRUPO_IDIOMA: {
      static const int LIM[4] = { 9999, 2160, 1080, 720 };
      if (op == AJ_QUALIDADE) { esc = 5; for (i = 0; i < 5; i++) { fora[i] = MNF[i].alt > LIM[v >= 0 && v < 4 ? v : 0]; if (!fora[i] && esc == 5) esc = i; } }
      if (op == AJ_IMAX && on) { pos[0] = 1; pos[1] = 0; esc = 1; }
      if (op == AJ_FONTE_GRUPO_IDIOMA && on) { static const int G[5] = { 2, 0, 3, 1, 4 }; for (i = 0; i < 5; i++) pos[i] = G[i]; }   // inside a group the order stays, and the automatic choice does not change
      mnFolhaFundo();
      for (i = 0; i < 5; i++) {
        float grupo = op == AJ_FONTE_GRUPO_IDIOMA && on ? 30.0f * (pos[i] >= 2) : 0;
        float y = 390 + 116 * mnLerp((float)i, (float)pos[i], k) + grupo * k;
        mnFonteLinha(&MNF[i], y, i == esc && k > 0.9f, 1 - 0.72f * k * (float)fora[i], NULL, 0);
      }
      if (op == AJ_FONTE_GRUPO_IDIOMA && on) mnMarca(1058, 382, 776, 236, 28);
      return 1; }
    case AJ_FALHA_ADDONS: case AJ_FALHA_PROVEDORES: {   // the first one does not answer: the next is tried, or it ends there
      static const char *const A[3] = { "Torrentio", "Comet", "MediaFusion" }, *const P[3] = { "Real-Debrid", "TorBox", "Premiumize" };
      const char *const *N = op == AJ_FALHA_ADDONS ? A : P;
      float t = mnFase();
      int passo = t < 1.2f ? 0 : on ? (t < 2.2f ? 1 : 2) : 3;
      mnCam(960, 540, 1.25f);
      mnVideo(33, 1, passo == 2 ? 0 : 0.72f);
      if (passo == 2) {
        float x = 960 - mnLarg(N[1], 34, 1) * 0.5f - 22;
        mnPilula(N[1], x, 880, 34, 1);
        return 1;
      }
      for (i = 0; i < 3; i++) {
        float y = 330 + i * 146;
        int agora = (i == 0 && passo == 0) || (i == 1 && passo == 1), ko = i == 0 && passo > 0;
        mnCor(560, y, 800, 122, 30, 1, 1, 1, agora ? 0.20f : 0.09f);
        mnIcone(op == AJ_FALHA_ADDONS ? "aj_puzzle" : "aj_zap", 624, y + 61, 48, 1, 1, 1, 0.9f);
        mnTxt(N[i], 40, 1, 676, y + 36, ko ? 0.55f : 1);
        if (agora) mnGiro(1296, y + 61, 58, 1);
        if (ko) { mnCor(1268, y + 33, 56, 56, 28, 0.82f, 0.16f, 0.18f, 1); mnIcone("aj_x", 1296, y + 61, 34, 1, 1, 1, 1); }
      }
      if (passo == 3) mnMarca(548, 318, 824, 146, 38);
      return 1; }
    case AJ_LINK_PRAZO: case AJ_MANTER_PRAZO: {   // a clock that runs: within the time it opens at once, after it searches again
      char b[64];
      float f = C.red ? 0.45f : mnVai(0.3f, 3.2f), corte;
      int nv = nValores(op), sem = op == AJ_MANTER_PRAZO && v == nv - 1;
      corte = sem ? 1.05f : 0.18f + 0.68f * (float)v / (float)(nv > 1 ? nv - 1 : 1);
      mnCam(960, 540, 1);
      mnVideo(33, 1, 0.55f);
      mnValorTexto(op, b, sizeof b);
      mnIcone(op == AJ_LINK_PRAZO ? "aj_link" : "aj_play", 960, 330, 130, 1, 1, 1, f < corte ? 1 : 0.30f);
      mnMeio(b, 64, 1, 960, 440, 1);
      mnCor(360, 620, 1200, 26, 13, 1, 1, 1, 0.20f);
      mnCor(360, 620, 1200 * (corte > 1 ? 1 : corte), 26, 13, 0.20f, 0.66f, 0.36f, 1);
      mnCor(360 + 1200 * f - 24, 609, 48, 48, 24, 1, 1, 1, 1);
      a = f < corte ? 1 : 0;
      if (a > 0) { mnCor(860, 730, 200, 100, 50, 0.95f, 0.95f, 0.94f, 1); mnIcone("aj_play", 964, 780, 54, 0.08f, 0.08f, 0.1f, 1); }
      else { mnGiro(960, 780, 100, 1); }
      return 1; }
    case AJ_FONTE_ANTECIPAR: {   // three steps; the ones done while the page is still open light up before the press
      static const char *const P[3] = { "aj_plug", "aj_link", "aj_play" };
      static const char *const N[3] = { "Debrid", "Fonte", "Vídeo" };
      float t = mnFase(), ok = 1.5f, fine;
      int feitos = v < 0 ? 0 : v > 3 ? 3 : v;
      fine = ok + 0.50f * (float)(3 - feitos) + 0.05f;
      mnCam(960, 540, 1);
      if (t >= fine && !C.red) { mnVideo(3, 1, 0); mnControles(0.02f, 1); return 1; }
      mnPagina(0, 1);
      if (t > ok) mnAnel(180, 552, 270, 72, 36, 6, 6, 1, 1, 1, 1);
      for (i = 0; i < 3; i++) {
        float ini = i < feitos ? 0.3f + 0.3f * i : ok + 0.5f * (i - feitos), f = (t - ini) / (i < feitos ? 0.3f : 0.5f), x = 180 + i * 330;
        if (C.red) f = i < feitos;
        f = f < 0 ? 0 : f > 1 ? 1 : f;
        mnCor(x, 720, 300, 190, 30, 0.10f, 0.105f, 0.12f, 0.90f);
        mnCor(x, 720, 300, 190, 30, 0.14f, 0.52f, 0.29f, 0.95f * (f >= 1));
        mnIcone(P[i], x + 150, 788, 66, 1, 1, 1, 0.35f + 0.65f * (f >= 1));
        mnMeio(N[i], 29, 1, x + 150, 844, 1);
        if (f > 0 && f < 1) mnGiro(x + 262, 758, 40, 1);
      }
      return 1; }
    case AJ_PROVEDORES_ESCOPO: {   // two people, one account for both or one each
      float p = mnVai(0.4f, 1.0f);
      static const char *const N[2] = { "Real-Debrid", "TorBox" };
      if (C.red) p = 1;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.050f, 0.052f, 0.060f, 1);
      for (i = 0; i < 2; i++) {
        float x = 560 + i * 800, cx = v == 0 ? 960 : x;
        int j;
        mnCor(x - 110, 170, 220, 220, 110, i ? 0.62f : 0.22f, i ? 0.30f : 0.46f, i ? 0.24f : 0.72f, 1);
        mnIcone("aj_user-round", x, 280, 120, 1, 1, 1, 1);
        for (j = 0; j < 9; j++) { float f = (float)(j + 1) / 10; if (f <= p) mnCor(mnLerp(x, cx, f) - 7, mnLerp(400, 690, f) - 7, 14, 14, 7, 1, 1, 1, 0.75f); }
        if (i == 0 || v) {
          mnPainel(cx - 260, 700, 520, 190, 40, 1);
          mnIcone("aj_zap", cx - 180, 795, 72, 0.98f, 0.76f, 0.18f, 1);
          mnTxt(v ? N[i] : N[0], 46, 1, cx - 120, 766, 1);
        }
      }
      return 1; }
    default: return 0;
  }
}

// --- the sound --------------------------------------------------------------------------------------
static int mnCenaSom(int op) {
  int v = mnVi(op), on = mnLiga(op), i;
  float t = C.red ? 1.2f : C.t;
  if (op != AJ_DOWNMIX && op != AJ_AUDIO_FALAS && op != AJ_AUDIO_NOITE) return 0;
  mnCam(960, 540, 1);
  if (op == AJ_DOWNMIX) {   // six speakers around the sofa, or everything in the two of the TV
    static const float P[6][2] = { { 470, 300 }, { 1450, 300 }, { 960, 210 }, { 300, 800 }, { 1620, 800 }, { 1200, 230 } };
    mnCor(0, 0, 1920, 1080, 0, 0.055f, 0.057f, 0.066f, 1);
    mnCor(690, 330, 540, 24, 12, 0.24f, 0.25f, 0.28f, 1);
    mnImg(AJA_FUNDO, 33, 660, 60, 600, 0 + 270, 18, 1);
    mnCor(710, 780, 500, 170, 50, 0.20f, 0.21f, 0.24f, 1); mnCor(750, 740, 420, 110, 36, 0.27f, 0.28f, 0.31f, 1);
    for (i = 0; i < 6; i++) {
      float x = P[i][0], y = i == 2 || i == 5 ? 420 : P[i][1], o = fmodf(t * 1.4f + i * 0.13f, 1.0f);
      int viva = !on || i < 2;
      if (i == 2) x = 860;
      if (i == 5) x = 1060;
      if (on && i < 2) { x = i ? 1370 : 550; y = 210; }
      if (viva) { mnAnel(x - 46, y - 46, 92, 92, 46, 10 + 60 * o, 5, C.ar, C.ag, C.ab, 0.9f * (1 - o)); }
      mnCor(x - 46, y - 46, 92, 92, 24, viva ? 0.92f : 0.20f, viva ? 0.92f : 0.21f, viva ? 0.93f : 0.24f, 1);
      mnIcone("aj_volume-2", x, y, 52, viva ? 0.1f : 0.5f, viva ? 0.1f : 0.5f, viva ? 0.12f : 0.5f, 1);
    }
    mnMeio(on ? "2.0" : "5.1", 90, 1, 960, 560, 1);
    return 1;
  }
  mnVideo(33, 1, 0.50f);
  if (op == AJ_AUDIO_FALAS) {   // the voice grows, the rest stays as it is
    static const float G[4] = { 0.34f, 0.52f, 0.74f, 1.0f };
    float g = G[v >= 0 && v < 4 ? v : 0];
    mnIcone("aj_message-square", 300, 400, 110, 1, 1, 1, 1);
    mnIcone("aj_music", 300, 760, 110, 1, 1, 1, 0.55f);
    for (i = 0; i < 30; i++) {
      float s = fabsf(sinf(t * 5.2f + i * 0.9f) * sinf(i * 1.7f + t)), h = 30 + 320 * g * (0.25f + 0.75f * s), h2 = 26 + 90 * fabsf(sinf(t * 3 + i * 1.3f));
      mnCor(460 + i * 42, 400 - h * 0.5f, 24, h, 12, C.ar, C.ag, C.ab, 1);
      mnCor(460 + i * 42, 760 - h2 * 0.5f, 24, h2, 12, 1, 1, 1, 0.45f);
    }
    return 1;
  }
  { // night: the loud peaks are held down and the whispers come up
    static const float F[4] = { 0, 0.40f, 0.68f, 0.90f };
    float f = F[v >= 0 && v < 4 ? v : 0];
    static const float L[12] = { 0.16f, 0.22f, 0.12f, 0.95f, 1.0f, 0.85f, 0.20f, 0.14f, 0.26f, 0.98f, 0.40f, 0.18f };
    float teto = mnLerp(1.0f, 0.46f, f);
    mnIcone("aj_moon", 250, 540, 130, 1, 1, 1, v ? 1 : 0.30f);
    for (i = 0; i < 34; i++) {
      float s = L[(i + (int)(t * 6)) % 12], h = s > teto ? teto : mnLerp(s, fmaxf(s, 0.34f), f);
      if (v && s > teto) mnCor(420 + i * 40, 540 - 380 * s, 24, 760 * s, 12, 1, 1, 1, 0.14f);
      mnCor(420 + i * 40, 540 - 380 * h, 24, 760 * h, 12, s > 0.6f ? 0.95f : C.ar, s > 0.6f ? 0.45f : C.ag, s > 0.6f ? 0.20f : C.ab, 1);
    }
    return 1; }
}

// --- the player, second part ---------------------------------------------------------------------------
// The film inside the screen: 2.39:1, so with its black bands. zx, zy = how much it is enlarged on each side.
static void mnFilme(int arte, float zx, float zy, float a) {
  int antes[5];
  float w = 1920 * zx, h = 1080 * zy, b = 803 * zy;
  GfxRect q = mnR(960 - w * 0.5f, 540 - h * 0.5f, w, h);
  const char *c = ajArte(AJA_FUNDO, arte);
  if (b > 1080) b = 1080;
  gfx_recorte_dentro(mnR(0, 540 - b * 0.5f, 1920, b), antes);
  ajImg(c, q, 0, a * M.a);   // stretched on purpose: one of the choices does deform the picture
  gfx_recorte_volta(antes);
}
static void mnBarraFilme(float y, float frac, float cheio, float a) {   // the time bar of the player, over a dark foot
  mnVeu(0, 0, 1920, 1080, 0, 0.55f, 0.85f * a);
  mnBarraTempo(160, y, 1600, frac, cheio, a);
}
// The panel of the tracks, as the player opens it: the chosen language ticked among the others.
static void mnTrilhas(const char *titulo, const char *const *lin, int n, unsigned marcadas, float x, float a) {
  int i;
  float y = 150;
  mnPainel(x, 90, 720, 130.0f + 118.0f * (float)n, 40, a);
  mnTxt(titulo, 40, 1, x + 44, 120, a);
  y = 196;
  for (i = 0; i < n; i++, y += 118) {
    int m = marcadas >> i & 1;
    mnCor(x + 28, y, 664, 100, 26, m ? 0.95f : 0.24f, m ? 0.95f : 0.25f, m ? 0.94f : 0.27f, a);
    mnTxtRGB(lin[i], 38, 1, x + 62, y + 27, 520, m ? 20 : 235, m ? 20 : 235, m ? 24 : 238, a);
    if (m) mnIcone("aj_check", x + 636, y + 50, 44, 0.08f, 0.08f, 0.10f, a);
  }
}
// "From the account", "Original" and the like are not the name of a track: the line gets a real language and says why.
static const char *mnLingua(const char *v, int seg, char *out, size_t n, int *todas) {
  const char *r = NULL;
  if (!strcmp(v, i18n("Todas"))) { r = seg ? "English" : "Italiano"; *todas = 1; snprintf(out, n, "%s", r); return r; }
  if (!strcmp(v, i18n("Da conta")) || !strcmp(v, i18n("Automático"))) r = seg ? "English" : "Italiano";
  else if (!strcmp(v, i18n("Original do título")) || !strcmp(v, i18n("Original"))) r = "English";
  if (r) snprintf(out, n, "%s · %s", r, v); else snprintf(out, n, "%s", v);
  return r ? r : out;
}
static int mnCenaTrilhas(int op) {
  static const char *const O[6] = { "Italiano", "English", "Español", "Français", "Deutsch", "Português" };
  static char b[2][120];
  char bruto[80];
  const char *l[5], *nu[5];   // the line, and the bare language under the film
  int n = 0, i, todas = 0, outra = 0, leg = op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2 || op == AJ_LEG_MOSTRAR;
  unsigned m = 1;
  if (op != AJ_AUD_LINGUA && op != AJ_AUD_LINGUA2 && op != AJ_LEG_LINGUA && op != AJ_LEG_LINGUA2 && op != AJ_TRAILER_AUDIO && op != AJ_LEG_MOSTRAR) return 0;
  mnCam(960, 540, 1);
  mnVideo(op == AJ_TRAILER_AUDIO ? 13 : 33, 1, 0.25f);
  if (op == AJ_LEG_MOSTRAR) {   // the list: only my languages, or every one there is
    int tutte = !mnLiga(op);
    l[0] = O[0]; l[1] = O[1];
    for (i = 2; i < 5; i++) l[i] = O[i];
    mnTrilhas("Legendas", l, tutte ? 5 : 2, 1, 1060, 1);
    return 1;
  }
  if (op == AJ_AUD_LINGUA2 || op == AJ_LEG_LINGUA2) {
    int um = op == AJ_AUD_LINGUA2 ? AJ_AUD_LINGUA : AJ_LEG_LINGUA;
    uxValorTexto(um, uxValorAtual(um), bruto, sizeof bruto);
    nu[n] = mnLingua(bruto, 0, b[1], sizeof b[1], &outra); l[n++] = b[1]; m = op == AJ_LEG_LINGUA2 ? 3 : 2;   // the audio falls back on the second one; the subtitles are both on screen
  }
  mnValorTexto(op, bruto, sizeof bruto);
  nu[n] = mnLingua(bruto, n, b[0], sizeof b[0], &todas);
  if (!n || strcmp(nu[n], nu[0])) l[n++] = b[0]; else m = 1;
  for (i = 0; i < 6 && n < 5; i++) { int j, gia = 0; for (j = 0; j < n; j++) gia |= !strcmp(nu[j], O[i]); if (!gia) { nu[n] = O[i]; l[n++] = O[i]; } }
  if (todas) m = 31;   // any of them will do
  mnTrilhas(leg ? "Legendas" : "Áudio", l, n, m, 1060, 1);
  if (op == AJ_AUD_LINGUA2) { mnCor(1604, 218, 64, 64, 32, 0.82f, 0.16f, 0.18f, 1); mnIcone("aj_x", 1636, 250, 38, 1, 1, 1, 1); }   // the first one is not there
  if (leg) {
    mnCor(150, 900, 760, 60, 14, 0, 0, 0, 0.55f); mnMeio(nu[0], 38, 1, 530, 908, 1);
    if (op == AJ_LEG_LINGUA2 && n > 1 && m == 3) { mnCor(150, 90, 760, 60, 14, 0, 0, 0, 0.55f); mnMeio(nu[1], 38, 1, 530, 98, 1); mnMarca(140, 80, 780, 80, 20); }
  } else { mnIcone("aj_volume-2", 330, 540, 120, 1, 1, 1, 1); mnOndas(620, 540, 220, 1, 1); }
  return 1;
}
static int mnCenaPlayer2(int op) {
  int v = mnVi(op), on = mnLiga(op), i;
  float t = mnFase();
  char b[80];
  switch (op) {
    case AJ_BUFFER: {   // the line drops: what was already downloaded keeps the film going, for longer or for less
      static const float R[6] = { 0.30f, 0.07f, 0.13f, 0.24f, 0.36f, 0.50f };
      float r = R[v >= 0 && v < 6 ? v : 0], p0 = 0.22f, cade = 0.9f, vel = 0.16f, fim, p, ch;
      int giu = t > cade || C.red;
      if (C.red) t = 2.2f;
      ch = p0 + vel * fminf(t, cade) + r;
      fim = cade + r / vel;
      p = p0 + vel * fminf(t, fim);
      mnCam(960, 540, 1);
      mnVideo(33, 1, t > fim ? 0.45f : 0);
      mnBarraFilme(890, p, fminf(ch, 1), 1);
      if (giu) { mnCor(1630, 70, 130, 130, 65, 0.82f, 0.16f, 0.18f, 1); mnIcone("aj_wifi-off", 1695, 135, 74, 1, 1, 1, 1); }
      if (t > fim) mnGiro(960, 500, 190, 1);
      mnMarca(150 + 1600 * p, 868, 1600 * fmaxf(0.02f, fminf(ch, 1) - p) + 20, 56, 28);
      return 1; }
    case AJ_CACHE_SEEK: {   // going back: what is kept starts at once, the rest is downloaded again
      static const float K[4] = { 0, 0.16f, 0.28f, 0.48f };
      float k = K[v >= 0 && v < 4 ? v : 0], p = 0.72f, q, x;
      int salto = t > 1.2f || C.red, gira;
      q = salto ? p - 0.12f + 0.012f * (t - 1.2f) : p;
      gira = salto && v == 0 && t < 2.8f;
      mnCam(960, 540, 1);
      mnVideo(33, 1, gira ? 0.45f : 0);
      mnVeu(0, 0, 1920, 1080, 0, 0.55f, 0.85f);
      mnCor(160, 890, 1600, 12, 6, 1, 1, 1, 0.22f);
      x = 160 + 1600 * (p - k);
      if (k > 0) mnCor(x, 884, 1600 * k, 24, 12, 0.20f, 0.66f, 0.36f, 1);
      mnCor(160 + 1600 * q - 20, 876, 40, 40, 20, 1, 1, 1, 1);
      if (k > 0) mnIcone("aj_hard-drive", x + 800 * k, 820, 60, 1, 1, 1, 1);
      if (salto && t < 2.0f) mnIcone("nf_back10", 960, 500, 170, 1, 1, 1, 1);
      if (gira && t >= 2.0f) mnGiro(960, 500, 190, 1);
      return 1; }
    case AJ_RETOMADA_MORNA: {   // back on the page, then Resume: at once, or after the source has been looked for again
      float parte = on ? 1.45f : 3.0f;
      mnCam(960, 540, 1);
      if (C.red ? !on : t < parte) {   // with less movement: the film already playing, or the search
        mnPagina(1, 1); mnTrama(1);
        mnBotao("Retomar", 180, 552, 270, 72, 29, 1, 1);
        if (on) { mnCor(180, 646, 270, 8, 4, 1, 1, 1, 0.25f); mnCor(180, 646, 270 * mnVai(0.1f, 1.1f), 8, 4, 0.20f, 0.66f, 0.36f, 1); }
        if (t > 1.2f) { mnAnel(180, 552, 270, 72, 36, 6, 6, 1, 1, 1, 1); if (!on) { mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.45f); mnGiro(960, 500, 190, 1); } }
      } else { mnVideo(33, 1, 0); mnBarraFilme(890, 0.52f + 0.004f * t, 0.60f, 1); }
      return 1; }
    case AJ_SEEKR_LIGADO: {   // the head runs on the bar: a picture of the point above it, or the time alone
      float p = C.red ? 0.5f : 0.22f + 0.56f * mnVai(0.3f, 3.3f), x = 160 + 1600 * p, w = 480;
      int s = (int)(p * 7000);
      mnCam(960, 640, 1.2f);
      mnVideo(33, 1, 0.10f);
      mnBarraFilme(910, p, 0, 1);
      snprintf(b, sizeof b, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60 / 10 * 10);
      if (on) { mnEpisodio((int)(p * 9), x - w * 0.5f, 560, w, 22, 1); mnAnel(x - w * 0.5f, 560, w, 270, 22, 0, 5, 1, 1, 1, 1); }
      mnPilula(b, x - (mnLarg(b, 34, 1) + 44) * 0.5f, on ? 762 : 826, 34, 1);
      return 1; }
    case AJ_ESTAT_TAMANHO: {   // the live statistics: everything, the main ones, a thin line
      static const char *const R[8] = { "Resolução", "Vídeo", "Áudio", "Quadros", "Fonte", "Quadros perdidos", "Legendas", "Taxa do arquivo" };
      static const char *const S[8] = { "3840 × 2160", "HEVC · HDR10", "DD+ 5.1", "23.976", "WEB-DL", "0", "SRT", "24 Mb/s" };
      static const int NL[4] = { 4, 8, 4, 0 };
      int n = NL[v >= 0 && v < 4 ? v : 0];
      float a = v == 0 && !C.red ? 1 - mnVai(1.1f, 1.3f) + mnVai(2.1f, 2.3f) : 1;   // closed and opened again: it comes back as it was
      mnCam(960, 540, 1);
      mnVideo(33, 1, 0);
      if (v == 3) {
        mnCor(100, 60, 1100, 74, 37, 0.05f, 0.052f, 0.06f, 0.82f);
        mnTxt("3840 × 2160 · 23.976 · HDR10 · 24 Mb/s", 38, 1, 140, 74, 1);
        return 1;
      }
      mnCor(100, 60, 860, 60.0f + 100.0f * (float)n, 40, 0.05f, 0.052f, 0.06f, 0.85f * a);
      for (i = 0; i < n; i++) { mnTxtRGB(R[i], 38, 0, 146, 100 + 100 * i, 400, 190, 190, 196, a); mnTxt(S[i], 40, 1, 580, 99 + 100 * i, a); }
      if (v == 0) { mnCor(1000, 60, 120, 120, 60, 0.05f, 0.052f, 0.06f, 0.85f); mnIcone("aj_clock", 1060, 120, 66, 1, 1, 1, 1); }
      return 1; }
    case AJ_REACAO_CREDITOS: {   // Casa (2026-12-27): the end titles, and the panel with or without the row of the thumbs
      const float k = mnVai(0.6f, 1.0f) * (1 - mnVai(3.2f, 3.5f));
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.012f, 0.012f, 0.014f, 1);
      for (i = 0; i < 9; i++) {
        float y = 1100 - 60 * t - 40 + (float)(i - 8) * 150;
        mnCor(420, y, 210 + 30 * (i % 3), 18, 9, 1, 1, 1, 0.45f); mnCor(690, y, 260 + 40 * (i % 2), 18, 9, 1, 1, 1, 0.80f);
      }
      if (k > 0.01f) {
        const float d = 60 * (1 - k), y0 = v == 0 ? 430 + d : 590 + d;
        mnPainel(560, y0, 1260, v == 0 ? 570 : 410, 44, k);
        if (v == 0) {
          for (i = 0; i < 3; i++) {
            float x = 1390 + 134 * i;
            mnCor(x, y0 + 28, 112, 112, 56, 1, 1, 1, (i == 1 ? 0.30f : 0.10f) * k);
            mnIcone(i ? "pl_thumbs-up" : "pl_thumbs-down", x + 56, y0 + 84, 58, 1, 1, 1, k);
            if (i == 2) mnIcone("pl_thumbs-up", x + 72, y0 + 98, 48, 1, 1, 1, k);
          }
          mnCor(610, y0 + 160, 1160, 2, 1, 1, 1, 1, 0.14f * k);
        }
        mnImg(AJA_POSTER, 33, 610, 640 + d, 207, 310, 22, k);
        mnTxt("Próximo episódio", 50, 1, 870, 660 + d, k);
        mnBotao("Começar agora", 870, 830 + d, 480, 104, 44, 1, k);
      }
      return 1; }
    case AJ_PROPORCAO_PADRAO: {
      static const float Z[10][2] = { { 1, 1 }, { 1, 1 }, { 1.345f, 1.345f }, { 1, 1.345f }, { 1.15f, 1.15f }, { 1.34f, 1.34f }, { 1.55f, 1.55f }, { 1.345f, 1.345f }, { 1, 1 }, { 1.1f, 1.1f } };
      int z = v < 0 || v > 9 ? 0 : v;
      float k = C.red ? 1 : mnIdaVolta(), zx, zy;
      if (z == 0) { k = C.red ? 1 : mnVai(1.4f, 1.9f) * (1 - mnVai(3.2f, 3.5f)); z = 5; }   // the one used last: it is whatever one leaves it on
      zx = mnLerp(1, Z[z][0], k); zy = mnLerp(1, Z[z][1], k);
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 1);
      mnFilme(33, zx, zy, 1);
      if (v == 0) { mnCor(890, 60, 140, 140, 70, 0.05f, 0.052f, 0.06f, 0.85f); mnIcone("aj_clock", 960, 130, 76, 1, 1, 1, 1); }
      return 1; }
    case AJ_TRAILER_ASPECTO: {
      static const float Z[4] = { 1.34f, 1.15f, 1.55f, 1.0f };
      float z = mnLerp(1, Z[v >= 0 && v < 4 ? v : 0], C.red ? 1 : mnIdaVolta());
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 1);
      mnFilme(13, z, z, 1);
      mnVeu(0, 0, 1920, 1080, 0, 0.6f, 0.75f); mnSombraLado(0, 0, 1920, 1080, 0, 0.6f);
      mnLogo(13, 130, 760, 640, 200, 1);
      mnBotao("Reproduzir", 130, 820, 330, 92, 38, 1, 1);
      return 1; }
    case AJ_TAXA_FILME: {   // the screen goes black for a moment and follows the film, or it stays as it is
      int nero = v == 1 && t > 0.7f && t < 1.5f && !C.red, hz = v == 1 && (t >= 1.5f || C.red) ? 24 : 60;
      mnCam(960, 540, 1);
      if (nero) { mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 1); return 1; }
      mnVideo(33, 1, 0.15f);
      snprintf(b, sizeof b, "%d Hz", hz);
      mnCor(660, 380, 600, 320, 60, 0.05f, 0.052f, 0.06f, 0.82f);
      mnMeio(b, 130, 1, 960, 420, 1);
      mnMeio(hz == 24 ? "24 fps = 24 Hz" : "24 fps", 44, 0, 960, 600, 0.8f);
      return 1; }
    case AJ_PAUSA_ESPERA: {   // paused: after the time chosen the panel with plot and cast comes up
      float s = 0.6f + 0.36f * (float)v, k = C.red ? 1 : mnVai(s, s + 0.4f) * (1 - mnVai(3.35f, 3.55f));
      mnCam(960, 540, 1);
      mnImg(AJA_FUNDO, 33, 0, 0, 1920, 1080, 0, 1);
      mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.55f * k);
      mnValorTexto(op, b, sizeof b);
      mnCor(850, 400, 220, 220, 110, 0.05f, 0.052f, 0.06f, 0.80f * (1 - k)); mnIcone("aj_pause", 960, 510, 110, 1, 1, 1, 1 - k);
      if (k < 0.99f) { mnMeio(b, 54, 1, 960, 660, 1 - k); mnCor(710, 750, 500, 16, 8, 1, 1, 1, 0.25f * (1 - k)); mnCor(710, 750, 500 * fminf(1, t / s), 16, 8, 1, 1, 1, 1 - k); }
      if (k > 0.01f) {
        mnLogo(33, 160, 430, 760, 230, k);
        mnBloco(MN_TRAMA, 42, 160, 480, 1200, 60, 3, k);
        for (i = 0; i < 5; i++) mnVolto(3, i, 160 + 230 * i, 730, 190, k);
      }
      return 1; }
    case AJ_LEG_SYNC_AUTO: case AJ_LEG_SYNC_AUDIO: {   // the voice and the subtitle on two lines: they come together, or they stay apart
      static const float P[5][2] = { { 0, 250 }, { 330, 180 }, { 590, 340 }, { 1010, 210 }, { 1300, 230 } };
      float d = 150 * (on ? 1 - (C.red ? 1 : mnVai(1.3f, 2.1f)) : 1);
      int ok = on && d < 2;
      mnCam(960, 540, 1);
      mnVideo(33, 1, 0.68f);
      mnIcone(op == AJ_LEG_SYNC_AUDIO ? "aj_mic" : "aj_message-square", 170, 380, 96, 1, 1, 1, 1);
      mnIcone("aj_captions", 170, 700, 96, 1, 1, 1, 1);
      for (i = 0; i < 5; i++) {
        float x = 300 + P[i][0], w = P[i][1];
        int j, n = (int)(w / 30);
        if (op == AJ_LEG_SYNC_AUDIO) for (j = 0; j < n; j++) { float h = 40 + 110 * fabsf(sinf(j * 1.9f + i * 2.3f)); mnCor(x + j * 30, 380 - h * 0.5f, 18, h, 9, C.ar, C.ag, C.ab, 1); }
        else mnCor(x, 330, w, 100, 24, C.ar, C.ag, C.ab, 1);
        mnCor(x + d, 650, w, 100, 24, ok ? 0.20f : 0.95f, ok ? 0.66f : 0.95f, ok ? 0.36f : 0.94f, 1);
        mnCor(x, 450, 4, 180, 2, 1, 1, 1, 0.30f);
      }
      if (ok) { mnCor(890, 870, 140, 140, 70, 0.20f, 0.66f, 0.36f, 1); mnIcone("aj_check", 960, 940, 84, 1, 1, 1, 1); }
      return 1; }
    case AJ_MPV: {   // who plays: the first player only, the second one when the first fails, always the second
      static const char *const N[2] = { "ExoPlayer", "mpv" };
      int fase = t < 1.3f && !C.red ? 0 : 1, usa = v == 2 ? 1 : v == 1 && fase ? 1 : 0, ko = v < 2 && fase, va = v == 2 || (v == 1 && fase);
      mnCam(960, 540, 1);
      mnVideo(33, 1, va && fase ? 0.30f : 0.75f);
      for (i = 0; i < 2; i++) {
        float x = 330 + 660 * i, a = i == usa ? 1 : 0.45f;
        mnCor(x, 350, 600, 380, 50, i == usa ? 0.20f : 0.10f, i == usa ? 0.205f : 0.105f, i == usa ? 0.22f : 0.12f, 0.94f);
        if (i == usa) mnAnel(x, 350, 600, 380, 50, 4, 6, 1, 1, 1, 1);
        mnMeio(N[i], 60, 1, x + 300, 610, a);
        if (i == 0 && ko) { mnCor(x + 230, 420, 140, 140, 70, 0.82f, 0.16f, 0.18f, 1); mnIcone("aj_x", x + 300, 490, 84, 1, 1, 1, 1); }
        else if (i == usa && !(va && fase)) mnGiro(x + 300, 490, 130, 1);
        else mnIcone("aj_play", x + 300, 490, 120, 1, 1, 1, a);
      }
      return 1; }
    case AJ_PLR_CODEC: {   // the line of the format with the codec, or without
      const char *l = on ? "Italiano · Dolby Digital Plus 5.1" : "Italiano · 5.1";
      mnCam(0, 0, 1.9f);
      mnVideo(33, 1, 0);
      mnControles(0.52f, 1);
      mnTxt("The Day of the Jackal", 50, 1, 104, 66, 1);
      mnTxt("S1 E4 · 2024", 32, 0, 104, 136, 0.85f);
      mnTxt("4K · HDR10", 36, 1, 104, 196, 0.9f);
      mnTxt(l, 36, 1, 104, 252, 1);
      if (on) mnMarca(104 + mnLarg("Italiano · ", 36, 1) - 10, 242, mnLarg("Dolby Digital Plus", 36, 1) + 20, 62, 16);
      return 1; }
    case AJ_HERO_TRAILER_ESPERA: {   // the picture stays still for the seconds chosen, then the trailer plays
      float s = mnV(op) / 10, k = (s - 0.2f) / 9.8f, fim = 0.7f + 2.1f * sqrtf(k < 0 ? 0 : k > 1 ? 1 : k), f = fminf(1, t / fim);
      int va = t >= fim || C.red, q = (int)ceilf(s * (1 - f));
      mnCam(960, 540, 1);
      if (va) mnVideo(13, 1.22f + 0.05f * (t - fim), 0); else mnImg(AJA_FUNDO, 13, 0, 0, 1920, 1080, 0, 1);
      mnVeu(0, 0, 1920, 1080, 0, 0.6f, 0.80f); mnSombraLado(0, 0, 1920, 1080, 0, 0.60f);
      mnLogo(13, 130, 760, 640, 200, 1);
      mnBotao("Reproduzir", 130, 820, 330, 92, 38, 1, 1);
      mnCor(1560, 780, 220, 160, 80, 0.05f, 0.052f, 0.06f, 0.82f);
      if (va) mnIcone("aj_play", 1674, 860, 84, 1, 1, 1, 1);
      else { snprintf(b, sizeof b, "%d s", q); mnMeio(b, 60, 1, 1670, 822, 1); }
      return 1; }
    case AJ_PLAYER_ANIME: {   // the episode opens here, in another app, or it asks
      int passo = t < 1.0f && !C.red ? 0 : 1;
      static const char *const Q[2] = { "VLC", "MX Player" };   // 0 as the player, 1 ours, 2 external, 3 ask, 4 and on a given app
      const char *app = v > 3 ? ppNome(op, v) : Q[0];
      mnCam(960, 540, 1);
      if (!passo || v == 3) {
        mnPagina(3, 1);
        mnTrama(1);
        if (!passo) mnAnel(180, 552, 270, 72, 36, 6, 6, 1, 1, 1, mnVai(0.4f, 0.6f));
        else {
          mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.5f);
          mnPainel(560, 330, 800, 420, 50, 1);
          for (i = 0; i < 2; i++) mnBotao(Q[i], 620, 400 + 150 * i, 680, 126, 50, i == (t > 2.4f), 1);
        }
        return 1;
      }
      mnVideo(15, 1, 0);
      if (v <= 1) { mnControles(0.12f, 1); return 1; }
      mnCor(0, 0, 1920, 150, 0, 0.95f, 0.45f, 0.05f, 1);   // the other app has its own look
      mnIcone("aj_smartphone", 90, 75, 70, 1, 1, 1, 1); mnTxt(app && app[0] ? app : Q[0], 64, 1, 150, 37, 1);
      mnCor(0, 960, 1920, 120, 0, 0.95f, 0.45f, 0.05f, 1); mnCor(120, 1012, 1680, 16, 8, 1, 1, 1, 0.4f); mnCor(120, 1012, 260, 16, 8, 1, 1, 1, 1);
      return 1; }
    default: return 0;
  }
}

// --- the interface ----------------------------------------------------------------------------------------
static void mnFamilia(const char *s, float px, int forte, float x, float y, int fam, float a) {   // a text in a given typeface
  TxtEstilo e;
  float f = mnEscala(px, forte, &e);
  TxtLinha l;
  if (f <= 0 || a <= 0.003f) return;
  l = txt_linha_familia(e, i18n(s), 245, 245, 247, 255, (TxtFamilia)fam);
  l.w = (int)lroundf(l.w * f); l.h = (int)lroundf(l.h * f); l.pw = l.ph = 0;
  txt_desenhar_alpha(l, mnX(x), mnY(y), a * M.a);
}
// A disc with the triangle of play, seen through a lens: in squares of `lado` px, or with an edge `mole` px soft.
static void mnLente(float lado, float mole, float realce) {
  const float cx = 960, cy = 540, R = 400, ti = mnTinta() > 128 ? 1 : 0.08f;
  float y;
  int i;
  mnCor(0, 0, 1920, 1080, 0, 0.070f, 0.074f, 0.090f, 1);
  if (lado > 0) {
    for (y = cy - R; y < cy + R; y += lado) {
      float d = y + lado * 0.5f - cy, m = sqrtf(fmaxf(0, R * R - d * d)), x0 = floorf((cx - m) / lado + 0.5f) * lado, x1 = floorf((cx + m) / lado + 0.5f) * lado, t = 230 - fabsf(d);
      if (x1 > x0) mnCor(x0, y, x1 - x0, lado + 0.6f, 0, C.ar, C.ag, C.ab, 1);
      if (t > 0) { float a0 = floorf((cx - 150) / lado + 0.5f) * lado, a1 = floorf((cx - 150 + t * 1.75f) / lado + 0.5f) * lado; if (a1 > a0) mnCor(a0, y, a1 - a0, lado + 0.6f, 0, ti, ti, ti, 1); }
    }
    return;
  }
  for (i = 0; i < 8; i++) { float r = R + mole * (0.5f - (float)i / 7.0f); mnCor(cx - r, cy - r, 2 * r, 2 * r, r, C.ar, C.ag, C.ab, i == 7 ? 1 : 0.22f); }
  if (realce > 0) mnAnel(cx - R, cy - R, 2 * R, 2 * R, R, 0, 12, 1, 1, 1, realce);   // the sharpening leaves a light line on the edge
  for (i = 0; i < 6; i++) {   // three strokes as thin as the text of the interface
    int j;
    for (j = 0; j < 5; j++) { float w = 34 + mole * (0.5f - (float)j / 4.0f); if (i % 2 == 0) mnCor(960 - w * 0.5f + (i - 2) * 80, 340, w, 400, w * 0.5f, ti, ti, ti, j == 4 ? 1 : 0.28f); }
  }
}
static void mnPerfis(float a) {   // who is watching?
  static const float K[4][3] = { { 0.22f, 0.46f, 0.72f }, { 0.62f, 0.30f, 0.24f }, { 0.28f, 0.52f, 0.34f }, { 0.52f, 0.36f, 0.66f } };
  int i;
  mnMeio("Quem está assistindo?", 66, 1, 960, 290, a);
  for (i = 0; i < 4; i++) {
    float x = 460 + 260 * i;
    mnCor(x, 470, 220, 220, 110, K[i][0], K[i][1], K[i][2], a);
    mnIcone("aj_user-round", x + 110, 580, 120, 1, 1, 1, a);
    if (!i) mnAnel(x, 470, 220, 220, 110, 6, 7, 1, 1, 1, a);
  }
}
static void mnFileTit(int estilo, const char *cat, const char *s, float x, float y, float k, float a) {   // the title of a row, in its four looks
  if (estilo == 1) {
    float w = mnLarg(s, 34, 1) + 160;
    mnCor(x, y - 12, w, 64, 32, 0.20f, 0.205f, 0.22f, 0.95f * a);
    if (ajustes_vidro_contorno()) mnFio(x, y - 12, w, 64, 32, 0.30f * a);
    mnIcone("aj_film", x + 40, y + 20, 34, 1, 1, 1, a); mnTxt(s, 34, 1, x + 72, y, a); mnTxt("24", 28, 0, x + w - 58, y + 4, 0.6f * a);
  } else if (estilo == 2) {
    mnTxtRGB(cat, 24, 1, x, y - 26, 0, (int)(C.ar * 255), (int)(C.ag * 255), (int)(C.ab * 255), a); mnTxt(s, 44, 1, x, y + 2, a);
  } else if (estilo == 3) {
    float w = 10 + 44 * k, h = 10 - 3 * k, bx = x + mnTxt(s, 36, 1, x, y, a) + 16, vx = bx + w + 16 - (1 - k) * 10;   // home.c: the stroke follows the title, "Ver tudo" follows the stroke
    int cr = (int)(C.ar * 255), cg = (int)(C.ag * 255), cb = (int)(C.ab * 255);
    mnCor(bx, y + 23 - h * 0.5f, w, h, h * 0.5f, C.ar, C.ag, C.ab, a);
    if (k > 0.02f) { mnTxtRGB("Ver tudo", 28, 0, vx, y + 5, 0, cr, cg, cb, k * a); mnIcone("aj_chevron-right", vx + mnLarg("Ver tudo", 28, 0) + 17, y + 23, 26, C.ar, C.ag, C.ab, k * a); }
  } else mnTxt(s, 36, 1, x, y, a);
}
static void mnPalcoFundo(int v, int t, float a) {   // the seven backgrounds of the Stage rows
  const MnTit *T = &MNT[t];
  int i;
  switch (v) {
    case 0: mnImg(AJA_FUNDO, T->arte, 640, 0, 1280, 720, 0, a); for (i = 0; i < 10; i++) mnCor(640, 0, 560 - 56 * i, 720, 0, 0.03f, 0.03f, 0.035f, 0.26f * a);
            mnVeu(640, 0, 1280, 720, 0, 0.5f, 0.95f * a); mnLogo(T->arte, 104, 400, 620, 210, a); break;
    case 1: mnImg(AJA_FUNDO, T->arte, 0, 0, 1920, 1080, 0, a); mnSombraLado(0, 0, 1920, 1080, 0, 0.8f * a); mnVeu(0, 0, 1920, 1080, 0, 0.8f, 0.95f * a);
            mnLogo(T->arte, 104, 320, 620, 200, a); mnBloco(MN_TRAMA, 30, 104, 350, 800, 44, 3, a); break;
    case 2: mnImg(AJA_FUNDO, T->arte, 0, 0, 1920, 1080, 0, a); mnVeu(0, 0, 1920, 1080, 0, 0.5f, 0.85f * a); break;
    case 3: break;
    case 4: for (i = 0; i < 6; i++) mnImg(AJA_FUNDO, T->arte, -160 - 40 * i, -90 - 24 * i, 2240 + 80 * i, 1260 + 48 * i, 0, 0.30f * a); mnCor(0, 0, 1920, 1080, 0, T->r * 1.4f, T->g * 1.4f, T->b * 1.4f, 0.62f * a); mnLogo(T->arte, 104, 400, 620, 210, a); break;
    case 5: for (i = 0; i < 3; i++) mnImg(AJA_FUNDO, i == 0 ? T->arte : i == 1 ? 34 : 12, 104 + 580 * i, 90, 552, 430, 26, a); break;
    default: mnCor(0, 0, 1920, 1080, 0, C.ar * 0.45f, C.ag * 0.45f, C.ab * 0.45f, a); mnImg(AJA_FUNDO, T->arte, 330, 60, 1260, 520, 40, 0.75f * a); mnCor(330, 60, 1260, 520, 40, C.ar, C.ag, C.ab, 0.42f * a); mnLogo(T->arte, 640, 420, 640, 220, a); break;
  }
}
static void mnPessoa(int n, float x, float y, float d, int viva, float a) {   // a friend: the photo and, if watching now, the green dot
  mnVolto(4 + n, n, x, y, d, a);
  if (viva) { mnCor(x + d * 0.72f, y + d * 0.72f, d * 0.28f, d * 0.28f, d * 0.14f, 0.05f, 0.05f, 0.055f, a); mnCor(x + d * 0.76f, y + d * 0.76f, d * 0.20f, d * 0.20f, d * 0.10f, 0.20f, 0.80f, 0.42f, a); }
}
static void mnAmigos(int v, float y) {
  int i;
  static const char *const N[6] = { "Marta", "Leo", "Sara", "Davide", "Ada", "Nico" };
  switch (v) {
    case 0: for (i = 0; i < 4; i++) { float x = 104 + 470 * i; mnPainel(x, y, 446, 210, 30, 1); mnPessoa(i, x + 28, y + 28, 90, i == 0, 1); mnTxt(N[i], 36, 1, x + 138, y + 32, 1); mnTxtRGB(MNT[i].titulo, 28, 0, x + 138, y + 80, 280, 200, 200, 206, 1); mnCor(x + 28, y + 160, 390, 12, 6, 1, 1, 1, 0.25f); mnCor(x + 28, y + 160, 120 + 70 * i, 12, 6, C.ar, C.ag, C.ab, 1); } break;
    case 1: mnImg(AJA_FUNDO, 33, 104, y, 850, 410, 34, 1); mnVeu(104, y, 850, 410, 34, 0.7f, 0.9f); mnPessoa(0, 144, y + 260, 110, 1, 1); mnTxt(N[0], 44, 1, 280, y + 262, 1); mnTxt("The Day of the Jackal", 34, 0, 280, y + 318, 0.85f);
            for (i = 1; i < 5; i++) { float x = 984 + 430 * ((i - 1) % 2), yy = y + 210 * ((i - 1) / 2); mnPainel(x, yy, 406, 196, 30, 1); mnPessoa(i, x + 26, yy + 48, 96, 0, 1); mnTxt(N[i], 34, 1, x + 142, yy + 54, 1); mnTxtRGB(MNT[i].titulo, 27, 0, x + 142, yy + 100, 246, 200, 200, 206, 1); } break;
    case 2: for (i = 0; i < 7; i++) { float x = 104 + 262 * i; mnImg(AJA_POSTER, MN_R1[i], x, y, 236, 376, 28, 1); mnVeu(x, y, 236, 376, 28, 0.5f, 0.85f); mnPessoa(i % 6, x + 20, y + 280, 76, i == 0, 1); mnTxt(N[i % 6], 28, 1, x + 108, y + 298, 1); } break;
    case 3: mnPainel(104, y, 1712, 112, 56, 1); for (i = 0; i < 6; i++) { float x = 130 + 280 * i; mnPessoa(i, x, y + 16, 80, i < 2, 1); mnTxt(N[i], 31, 1, x + 96, y + 36, 1); } break;
    case 4: for (i = 0; i < 5; i++) { float x = 104 + 350 * i; mnImg(AJA_POSTER, MN_R1[i], x, y, 220, 330, 24, 1); mnPessoa(i, x + 160, y + 250, 110, i == 0, 1); mnTxt(N[i], 30, 1, x, y + 342, 1); } break;
    default: for (i = 0; i < 6; i++) { float x = 104 + 290 * i; mnPessoa(i, x + 30, y, 200, i == 0, 1); mnMeio(N[i], 32, 1, x + 130, y + 212, 1); } break;
  }
}
static void mnColecao(int v) {   // a collection, in its ten views
  int i;
  static const char *const D[4] = { "1990", "2000", "2010", "2020" };
  mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
  mnTxt("Star Wars", 58, 1, 104, 70, 1);
  switch (v) {
    default: for (i = 0; i < 14; i++) mnImg(AJA_POSTER, i < 7 ? MN_R1[i] : MN_R2[i - 7], 104 + 250 * (i % 7), 190 + 370 * (i / 7), 226, 339, 22, 1); break;
    case 2: { static const int O[4] = { 1, 3, 0, 2 };   // vertudo.c, timelineCard: the years on a rail at the left, one wide card each
            mnCor(212, 176, 3, 904, 0, 0.48f, 0.47f, 0.46f, 0.45f); mnCor(211, 176, 5, 396, 0, C.ar, C.ag, C.ab, 1);
            for (i = 0; i < 4; i++) { const MnTit *T = &MNT[O[i]]; float y = 190 + 264 * i, d = i == 1 ? 30 : 18; int f = i == 1, pas = i < 1;
              mnCor(213.5f - d * 0.5f, y + 118 - d * 0.5f, d, d, d * 0.5f, f ? 0.95f : pas ? C.ar : 0.30f, f ? 0.95f : pas ? C.ag : 0.30f, f ? 0.97f : pas ? C.ab : 0.32f, 1);
              { float px = f ? 40 : 32; mnTxt(T->ano, px, f, 186 - mnLarg(T->ano, px, f), y + 118 - px * 0.6f, f ? 1 : 0.6f); }
              mnCor(262, y, 1554, 236, 26, f ? 0.17f : 0.09f, f ? 0.176f : 0.095f, f ? 0.204f : 0.105f, 1);
              mnImg(AJA_FUNDO, T->arte, 274, y + 12, 376, 212, 18, f ? 1 : 0.75f); mnTxt(T->titulo, 42, 1, 680, y + 44, f ? 1 : 0.75f); mnTxt(T->gen, 32, 0, 680, y + 108, f ? 0.75f : 0.55f); } } break;
    case 3: for (i = 0; i < 5; i++) { char b[8]; float x = 104 + 360 * i; snprintf(b, sizeof b, "%d", i + 1); mnTxt(b, 300, 1, x - 10, 560, 0.9f); mnImg(AJA_POSTER, MN_R1[i], x + 120, 330, 226, 339 * 1.2f, 22, 1); } break;
    case 4: for (i = 0; i < 3; i++) { char b[8]; float x = 104 + 590 * i; snprintf(b, sizeof b, "%d", i + 1); mnImg(AJA_FUNDO, i == 0 ? 13 : i == 1 ? 3 : 15, x, 230, 560, 640, 34, 1); mnVeu(x, 230, 560, 640, 34, 0.6f, 0.9f); mnTxt(b, 130, 1, x + 40, 690, 1); } break;
    case 5: for (i = 0; i < 4; i++) { int j; float y = 180 + 225 * i; mnTxt(D[i], 64, 1, 104, y + 70, 1); for (j = 0; j < 9; j++) mnImg(AJA_POSTER, j % 2 ? MN_R1[(j + i) % 8] : MN_R2[(j + i) % 8], 340 + 172 * j, y, 140, 210, 16, 1); } break;
    case 6: { static const float P[7][4] = { { 104, 190, 700, 480 }, { 828, 190, 480, 228 }, { 1332, 190, 484, 228 }, { 828, 442, 484, 228 }, { 1336, 442, 480, 480 }, { 104, 694, 588, 340 }, { 716, 694, 596, 340 } };
            static const int A[7] = { 13, 3, 33, 15, 26, 34, 12 };
            for (i = 0; i < 7; i++) mnImg(AJA_FUNDO, A[i], P[i][0], P[i][1], P[i][2], P[i][3], 26, 1); } break;
    case 7: mnImg(AJA_FUNDO, 13, 104, 180, 1712, 560, 40, 1); mnVeu(104, 180, 1712, 560, 40, 0.6f, 0.85f); mnLogo(13, 160, 690, 560, 170, 1); for (i = 0; i < 9; i++) mnImg(AJA_POSTER, MN_R1[i % 8], 104 + 194 * i, 780, 170, 255, 18, 1); break;
    case 8: for (i = 0; i < 3; i++) { float d = (float)(3 - i), w = 380 - 50 * d; mnImg(AJA_POSTER, MN_R2[i], 960 - 190 - 210 * d, 560 - w * 0.75f, w, w * 1.5f, 24, 1 - 0.2f * d); mnImg(AJA_POSTER, MN_R1[i + 1], 960 + 190 + 210 * d - w, 560 - w * 0.75f, w, w * 1.5f, 24, 1 - 0.2f * d); }
            mnImg(AJA_POSTER, 33, 730, 215, 460, 690, 30, 1); mnAnel(730, 215, 460, 690, 30, 6, 6, 1, 1, 1, 1); break;
    case 9: for (i = 0; i < 2; i++) { int j; char q[8]; float y = 172 + 467 * i, w = mnTxt(i ? "Suspense" : "Ação", 42, 1, 104, y, 1);   // one row per group, with its name and how many
              snprintf(q, sizeof q, "%d", i ? 9 : 12); mnTxt(q, 32, 0, 104 + w + 18, y + 7, 0.6f);
              for (j = 0; j < 8; j++) mnImg(AJA_POSTER, i ? MN_R2[j] : MN_R1[j], 104 + 254 * j, y + 72, 226, 339, 22, 1); } break;
  }
}
static void mnBusca(void) {   // the head of the search page
  mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
  mnCor(104, 60, 1100, 96, 48, 0.22f, 0.225f, 0.24f, 1);
  mnIcone("aj_search", 160, 108, 44, 1, 1, 1, 0.9f); mnTxt("star", 42, 0, 204, 82, 1);
}
static void mnGrupo(const char *nome, const char *fonte, const int *ids, float y, float h, float a) {
  int i;
  float x = 104 + mnTxt(nome, 38, 1, 104, y, a);
  if (fonte) { mnCor(x + 24, y - 2, mnLarg(fonte, 27, 1) + 40, 50, 25, C.ar, C.ag, C.ab, a); mnTxtRGB(fonte, 27, 1, x + 44, y + 6, 0, mnTinta(), mnTinta(), mnTinta(), a); }
  for (i = 0; i < 8; i++) mnImg(AJA_POSTER, ids[i], 104 + (h / 1.5f + 26) * i, y + 62, h / 1.5f, h, 20, a);
}
static void mnTeclas(float y, float a, int deTv) {   // the app's own keyboard is a strip of glass keys; Android's covers the foot of the screen
  static const char *const L[3] = { "qwertyuiop", "asdfghjkl", "zxcvbnm" };
  int i, j;
  if (deTv) mnCor(0, y, 1920, 1080 - y, 0, 0.86f, 0.87f, 0.89f, a); else mnPainel(104, y, 1712, 1040 - y, 44, a);
  for (i = 0; i < 3; i++) {
    int n = (int)strlen(L[i]);
    float kw = deTv ? 176 : 150, x0 = 960 - kw * (float)n * 0.5f;
    for (j = 0; j < n; j++) {
      char b[2] = { L[i][j], 0 };
      float x = x0 + kw * j, yy = y + 34 + 122 * i;
      mnCor(x + 6, yy, kw - 12, 108, deTv ? 12 : 54, deTv ? 1 : 0.26f, deTv ? 1 : 0.265f, deTv ? 1 : 0.28f, a);
      mnTxtRGB(b, 48, 1, x + kw * 0.5f - mnLarg(b, 48, 1) * 0.5f, yy + 24, 0, deTv ? 25 : 245, deTv ? 25 : 245, deTv ? 30 : 247, a);
    }
  }
}
// The background of the Essential home as home.c paints it (dinTinge, dinPasso): the hue of the colour, always dark.
static void mnFundoDin(const float rgb[3], float l0, float l1, float fator, float cap, float out[3]) {
  float lab[3], c, k;
  int i;
  corviva_srgb_para_oklab(rgb, lab);
  c = sqrtf(lab[1] * lab[1] + lab[2] * lab[2]);
  k = c > 1e-5f ? fminf(c * fator, cap) / c : 0;
  lab[0] = l0 + (l1 - l0) * fminf(fmaxf(lab[0], 0), 1); lab[1] *= k; lab[2] *= k;
  corviva_oklab_para_srgb(lab, out);
  for (i = 0; i < 3; i++) out[i] = fminf(fmaxf(out[i], 0), 1);
}
static int mnCenaTelas(int op) {
  int v = mnVi(op), on = mnLiga(op), i;
  float t = mnFase(), p = mnPassos();
  char b[80];
  MnH h;
  switch (op) {
    case AJ_ANIM: case AJ_CATALOGO_TAM: case AJ_TITULO_FIL: case AJ_ABERTURA: case AJ_ESMAECER: case AJ_LEMBRAR_PERFIL: case AJ_FUNDO_DIN: case AJ_FUNDO_DIN_COR:
      mnEstado(&h); break;
    default: break;
  }
  switch (op) {
    case AJ_ANIM: {   // the focus walks on the row: the cards open and slide, or they are simply in the new place
      float q = v == 1 ? floorf(p + 0.5f) : p;
      h.rol = 1; h.foco = q; h.cw = AJ_CW_VISUAL_VIDRO;
      mnSegue(&h, q, 1);
      if (v == 1) h.mix = h.mix > 0.5f;
      mnCam(0, 620, 1.45f);
      mnHome(&h);
      return 1; }
    case AJ_GPU_EFEITOS: {   // blur, glow and shadow: all of them, lighter, almost none
      int n = v == 0 ? 0 : v - 1;
      float d = C.red ? 0 : 120.0f * sinf(C.t * 6.2831853f / MN_PER);
      GfxRect q;
      mnCam(960, 540, 1);
      mnImg(AJA_FUNDO, 13, -160 + d, -90, 2240, 1260, 0, 1);
      if (n < 2) for (i = 0; i < (n ? 3 : 8); i++) mnCor(560 - 12 * i, 250 - 12 * i + 24, 800 + 24 * i, 520 + 24 * i, 56 + 12 * i, 0, 0, 0, 0.09f);
      q = mnR(560, 250, 800, 520);
      if (n == 0) { gfx_vidro_sujar(); gfx_vidro_ou_solido(q, 56.0f / 520.0f, GFX_VIDRO_DENS, C.a, 0.10f, 0.105f, 0.125f, 1); }
      else mnCor(560, 250, 800, 520, 56, 0.10f, 0.105f, 0.125f, n == 1 ? 0.80f : 1);
      mnTxt("Project Hail Mary", 60, 1, 620, 300, 1);
      for (i = 0; i < 2; i++) {
        float y = 430 + 150 * i;
        if (!i && n < 2) { int j; for (j = 0; j < (n ? 2 : 6); j++) mnCor(620 - 9 * j, y - 9 * j, 680 + 18 * j, 120 + 18 * j, 60 + 9 * j, 1, 1, 1, 0.07f); }
        mnBotao(i ? "Fontes" : "Reproduzir", 620, y, 680, 120, 50, !i, 1);
      }
      return 1; }
    case AJ_RESOLUCAO: { static const float L[4] = { 34, 34, 17, 51 };   // 4K has pixels half as wide as 1080p, 720p half as wide again
      mnCam(960, 540, 1); mnLente(L[v >= 0 && v < 4 ? v : 0], 0, 0); return 1; }
    case AJ_AMPLIACAO_ALGO: { static const float S[6] = { 26, 26, 8, 12, 40, 90 }, R[6] = { 0, 0, 0.45f, 0.35f, 0.12f, 0 };
      i = v >= 0 && v < 6 ? v : 0; mnCam(960, 540, 1); mnLente(0, S[i], R[i]); return 1; }
    case AJ_AMPLIACAO_NITIDEZ: { float k = mnV(op) / 4; mnCam(960, 540, 1); mnLente(0, 70 - 62 * (k < 0 ? 0 : k > 1 ? 1 : k), 0.6f * k); return 1; }
    case AJ_ABERTURA: {   // the logo leaves: it comes closer and fades, it only fades, or the home is there at once
      float ini = v == 0 ? 1.4f : v == 1 ? 1.0f : 0.5f, k = C.red ? 0.45f : mnVai(ini, ini + (v == 2 ? 0.06f : 0.6f)), z = v == 0 ? 1 + 0.7f * k : 1, d;
      h.rol = 0; h.t0 = h.t1 = 0;
      mnCam(960, 540, 1);
      mnHome(&h);
      mnCor(0, 0, 1920, 1080, 0, 0.02f, 0.02f, 0.024f, 1 - k);
      d = 420 * z;
      if (k < 0.99f) iconeapp_desenhar(0, mnR(960 - d * 0.5f, 540 - d * 0.5f, d, d), 0, (1 - k) * M.a);
      return 1; }
    case AJ_FONTE_UI:
      // Casa (2026-12-28): after the bundled menu fonts come the added ones, not a subtitle-only family.
      if (v >= TXT_FAMILIA_UI_N) v = legfontes_selecionada(LEGFONTE_INTERFACE) >= 0 ? TXT_FAMILIA_IMPORTADA_UI : TXT_FAMILIA_INTER;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.055f, 0.057f, 0.066f, 1);
      mnFamilia("Continuar assistindo", 104, 1, 130, 120, v, 1);
      mnFamilia("Aa Gg Rr 0123456789", 104, 0, 130, 330, v, 1);
      mnFamilia("Próximo episódio", 78, 0, 130, 560, v, 0.9f);
      mnFamilia("Mais informações", 78, 1, 130, 700, v, 0.9f);
      mnFamilia("Quem está assistindo?", 78, 0, 130, 840, v, 0.9f);
      return 1;
    case AJ_ESMAECER: {   // nobody touches the remote: after the time chosen the screen goes dark
      float s = 0.8f + 0.32f * (float)(v - 1), k = v == 0 ? 0 : C.red ? 1 : mnVai(s, s + 0.4f) * (1 - mnVai(3.35f, 3.55f)), f = v ? fminf(1, t / s) : 0;
      h.rol = 1; h.foco = 0; h.cw = AJ_CW_VISUAL_VIDRO; mnSegue(&h, 0, 1);
      mnCam(960, 540, 1);
      mnHome(&h);
      mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.88f * k);
      mnValorTexto(op, b, sizeof b);
      if (v) {
        float w = mnLarg(b, 54, 1) + 190;
        mnCor(960 - w * 0.5f, 460, w, 130, 65, 0.05f, 0.052f, 0.06f, 0.90f * (1 - k));
        mnIcone("aj_clock", 960 - w * 0.5f + 70, 525, 64, 1, 1, 1, 1 - k); mnTxt(b, 54, 1, 960 - w * 0.5f + 122, 492, 1 - k);
        mnCor(960 - w * 0.5f, 610, w, 14, 7, 1, 1, 1, 0.25f * (1 - k)); mnCor(960 - w * 0.5f, 610, w * f, 14, 7, 1, 1, 1, 1 - k);
        mnIcone("aj_moon", 960, 540, 200, 1, 1, 1, 0.55f * k);
      }
      return 1; }
    case AJ_PS_FUNDO: {
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.020f, 0.021f, 0.026f, 1);
      if (v == 0) { int j; float d = C.red ? 0 : 20 * C.t; for (j = 0; j < 4; j++) for (i = 0; i < 9; i++) mnImg(AJA_POSTER, (j * 9 + i * 5) % 37, -60 + 236 * i + 60 * (j % 2), fmodf(j * 330 + d, 1320) - 280, 214, 316, 18, 1); mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.66f); }
      else if (v == 1) { static const float K[6][3] = { { 0.36f, 0.05f, 0.08f }, { 0.48f, 0.12f, 0.06f }, { 0.50f, 0.25f, 0.05f }, { 0.08f, 0.32f, 0.30f }, { 0.06f, 0.18f, 0.42f }, { 0.24f, 0.10f, 0.40f } }; for (i = 0; i < 6; i++) mnCor(320 * i, 0, 321, 1080, 0, K[i][0], K[i][1], K[i][2], 1); }
      else if (v == 2) { mnImg(AJA_FUNDO, 13, -100, -60, 2120, 1200, 0, 1); mnCor(0, 0, 1920, 1080, 0, 0, 0, 0, 0.40f); }
      else if (v == 3) { for (i = 0; i < 12; i++) { float r = 900 - 66 * i; mnCor(570 - r, 580 - r, 2 * r, 2 * r, r, 0.22f, 0.46f, 0.72f, 0.075f); } }
      else {   // the projection room: the beam, the screen, the rows of seats
        for (i = 0; i < 12; i++) mnCor(960 - 90 - 70 * i, 90 * i, 180 + 140 * i, 92, 0, 1, 0.94f, 0.80f, 0.20f - 0.013f * i);
        mnCor(890, 0, 140, 40, 14, 1, 0.96f, 0.86f, 1);
        for (i = 0; i < 9; i++) { mnCor(-40 + 230 * i, 900, 200, 260, 60, 0.30f, 0.05f, 0.07f, 1); }
      }
      mnPerfis(1);
      return 1; }
    case AJ_LEMBRAR_PERFIL: {   // the app opens: the home of the last one, or the question
      float k = C.red ? 1 : mnVai(0.7f, 1.1f);
      mnCam(960, 540, 1);
      if (on) { h.rol = 1; h.foco = 0; h.cw = AJ_CW_VISUAL_VIDRO; mnSegue(&h, 0, 1); mnHome(&h); if (!h.opera && !h.ess) { mnCor(65, 26, 90, 90, 45, 0.22f, 0.46f, 0.72f, 1); mnIcone("aj_user-round", 110, 71, 52, 1, 1, 1, 1); } }
      else { mnCor(0, 0, 1920, 1080, 0, 0.030f, 0.032f, 0.040f, 1); mnPerfis(1); }
      mnCor(0, 0, 1920, 1080, 0, 0.02f, 0.02f, 0.024f, 1 - k);
      if (k < 0.99f) iconeapp_desenhar(0, mnR(750, 330, 420, 420), 0, (1 - k) * M.a);
      return 1; }
    case AJ_CATALOGO_TAM: {   // Casa (2026-12-29): the same width, with the columns of each size
      static const int COLUNAS[4] = { 7, 5, 4, 3 };
      int n = COLUNAS[v >= 0 && v < 4 ? v : 2], r;
      float w = (1712.0f - 24.0f * (float)(n - 1)) / (float)n;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Filmes", 58, 1, 104, 60, 1);
      for (r = 0; r < 4; r++) for (i = 0; i < n; i++) mnImg(AJA_POSTER, (r * n + i * 7) % 37, 104 + (w + 24) * i, 170 + (w * 1.5f + 24) * r, w, w * 1.5f, 20, 1);
      mnFoco(104, 170, w, w * 1.5f, 20, 1);
      return 1; }
    case AJ_TITULO_FIL: {
      float k = C.red ? 1 : mnIdaVolta();
      int r;
      mnCam(0, 540, 1.35f);
      mnFundo(&h);
      for (r = 0; r < 2; r++) {
        float y = 330 + 450 * r;
        mnFileTit(v, r ? "Séries" : "Filmes", r ? "Em alta" : "Populares", 104, y, r ? k : 1 - k, 1);
        for (i = 0; i < 9; i++) mnImg(AJA_POSTER, r ? MN_R1[i % 8] : MN_R2[i % 8], 104 + 244 * i, y + 70, 220, 330, 20, 1);
      }
      mnMarca(92, 296, 460, 88, 24);
      return 1; }
    case AJ_ABAS_ESTILO: {   // how one passes from a catalogue to the next, on the page of the films
      static const char *const A[4] = { "Populares", "Em alta", "Mais vistos", "Mais como este" };
      int n = 3, sel = C.red || t < 1.2f ? 0 : t < 2.4f ? 1 : 2, base = 0;
      float x, w = 0, y = 210;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Filmes", 62, 1, 104, 60, v == 2 || v == 4 ? 0 : 1);
      for (i = 0; i < n; i++) w += mnLarg(A[i], 38, 1) + 80;
      if (v == 0) for (x = 104, i = 0; i < n; i++) { float l = mnLarg(A[i], 38, 1) + 76; mnBotao(A[i], x, 170, l, 84, 38, i == sel, 1); x += l + 20; }
      else if (v == 1) {
        float l = 560;
        mnCor(104, 170, l, 84, 42, 0.95f, 0.95f, 0.94f, 1); mnTxtRGB(A[sel], 38, 1, 144, 187, 0, 20, 20, 24, 1); mnIcone("aj_chevron-down", 104 + l - 52, 212, 44, 0.1f, 0.1f, 0.1f, 1);
        base = 1;
      } else if (v == 2) { x = 960 - w * 0.5f; mnCor(x - 12, 60, w + 24, 104, 52, 0.20f, 0.205f, 0.22f, 1); mnFio(x - 12, 60, w + 24, 104, 52, 0.30f); for (i = 0; i < n; i++) { float l = mnLarg(A[i], 38, 1) + 80; if (i == sel) mnCor(x, 72, l, 80, 40, 0.95f, 0.95f, 0.94f, 1); mnTxtRGB(A[i], 38, 1, x + 40, 87, 0, i == sel ? 20 : 235, i == sel ? 20 : 235, i == sel ? 24 : 238, 1); x += l; } }
      else if (v == 3) { mnMeio(A[sel], 62, 1, 960, 150, 1); mnIcone("pl_chevron-left", 130, 660, 90, 1, 1, 1, 1); mnIcone("aj_chevron-right", 1790, 660, 90, 1, 1, 1, 1); for (i = 0; i < n; i++) mnCor(912 + 38 * i, 244, 20, 20, 10, 1, 1, 1, i == sel ? 1 : 0.35f); y = 240; }
      else { x = 960 - w * 0.5f; for (i = 0; i < n; i++) { float l = mnLarg(A[i], 38, i == sel); mnTxt(A[i], 38, i == sel, x, 80, i == sel ? 1 : 0.6f); if (i == sel) mnCor(x, 140, l, 7, 3.5f, C.ar, C.ag, C.ab, 1); x += mnLarg(A[i], 38, 1) + 80; } }
      if (v == 2 || v == 4) y = 150;
      for (i = 0; i < 14; i++) { int id = (sel * 13 + i * 5) % 37; mnImg(AJA_POSTER, id, (v == 3 ? 220 : 104) + (v == 3 ? 214 : 247) * (i % 7), y + 80 + (v == 3 ? 320 : 370) * (i / 7), v == 3 ? 194 : 226, v == 3 ? 291 : 339, 20, 1); }
      if (base) {   // the open menu, over the posters
        float k = C.red ? 1 : fmaxf(mnVai(0.7f, 0.9f) * (1 - mnVai(1.2f, 1.35f)), mnVai(1.9f, 2.1f) * (1 - mnVai(2.4f, 2.55f)));
        if (k > 0.01f) { mnPainel(104, 270, 560, 330, 40, k); for (i = 0; i < n; i++) { int s = i == sel; if (s) mnCor(120, 286 + 100 * i, 528, 94, 30, 0.95f, 0.95f, 0.94f, k); mnTxtRGB(A[i], 38, 1, 152, 308 + 100 * i, 0, s ? 20 : 235, s ? 20 : 235, s ? 24 : 238, k); } }
      }
      return 1; }
    case AJ_AMIGOS_ESTILO:
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Amigos assistindo", 44, 1, 104, 150, 1);
      mnAmigos(v < 0 || v > 5 ? 0 : v, 230);
      { static const float A[6] = { 210, 410, 376, 112, 376, 260 }; float y = 230 + A[v < 0 || v > 5 ? 0 : v] + 60; mnTxt("Em alta", 44, 1, 104, y, 1); for (i = 0; i < 8; i++) mnImg(AJA_POSTER, MN_R2[i], 104 + 254 * i, y + 80, 230, 345, 22, 1); }
      return 1;
    case AJ_COLECAO_EXIBICAO: mnCam(960, 540, 1); mnColecao(v); return 1;
    case AJ_PALCO_FUNDO: {
      float k = C.red ? 0 : mnVai(1.6f, 2.1f) * (1 - mnVai(3.2f, 3.55f));
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.018f, 0.018f, 0.022f, 1);
      mnPalcoFundo(v, 1, 1 - k); mnPalcoFundo(v, 2, k);
      for (i = 0; i < 8; i++) mnImg(AJA_POSTER, MN_R1[(i * 1) % 8], 104 + 262 * i - 0, 650, 236, 354, 22, 1);
      mnFoco(104 + 524 * k, 650, 236, 354, 22, 1);
      return 1; }
    case AJ_FUNDO_DIN: case AJ_FUNDO_DIN_COR: {   // the background of the Essential home, behind the rows
      float c[3] = { 28 / 255.0f, 28 / 255.0f, 30 / 255.0f }, queda = 1, k = C.red ? 0 : mnVai(1.4f, 2.2f) * (1 - mnVai(3.0f, 3.55f));
      int m = op == AJ_FUNDO_DIN ? v : 1;
      if (m == 1) { float q[3]; ajustes_fundo_din_cor(q); mnFundoDin(q, 0.27f, 0.27f, 0.5f, 0.07f, c); }
      if (m == 2) {
        const MnTit *A = &MNT[2], *B = &MNT[0]; float q[3], d[3], e[3];
        q[0] = A->r * 3; q[1] = A->g * 3; q[2] = A->b * 3; mnFundoDin(q, 0.20f, 0.25f, 0.45f, 0.045f, d);
        q[0] = B->r * 3; q[1] = B->g * 3; q[2] = B->b * 3; mnFundoDin(q, 0.20f, 0.25f, 0.45f, 0.045f, e);
        for (i = 0; i < 3; i++) c[i] = mnLerp(d[i], e[i], k);
        queda = 0.34f;
      }
      if (m == 3) { c[0] = 26 / 255.0f; c[1] = 27 / 255.0f; c[2] = 31 / 255.0f; queda = 0.56f; }
      mnCam(960, 540, 1);
      if (queda == 1) mnCor(0, 0, 1920, 1080, 0, c[0], c[1], c[2], 1);
      else for (i = 0; i < 36; i++) { float q = mnLerp(1, queda, (float)i / 35); mnCor(0, 30 * i, 1920, 31, 0, c[0] * q, c[1] * q, c[2] * q, 1); }
      mnImg(AJA_FUNDO, 13, 104, 90, 1010, 460, 34, 1 - k); mnImg(AJA_FUNDO, 3, 104, 90, 1010, 460, 34, k);
      mnImg(AJA_FUNDO, 15, 1144, 90, 1010, 460, 34, 1);
      mnTxt("Em alta", 42, 1, 104, 600, 1);
      for (i = 0; i < 8; i++) mnImg(AJA_POSTER, MN_R1[i], 104 + 254 * i, 676, 230, 345, 22, 1);
      return 1; }
    case AJ_BUSCA_NUVIO: {   // the groups of Nuvio before the add-ons, after them, or not asked for at all
      static const char *const N[3][2] = { { "Filmes", "Nuvio" }, { "Séries", "Add-on" }, { "Filmes", "Add-on" } };
      int o[3] = { 0, 1, 2 }, n = 3;
      if (v == 1) { o[0] = 1; o[1] = 2; o[2] = 0; }
      if (v == 2) { o[0] = 1; o[1] = 2; n = 2; }
      mnCam(960, 540, 1);
      mnBusca();
      for (i = 0; i < n; i++) {
        float y = 200 + 290 * i;
        mnGrupo(N[o[i]][0], NULL, o[i] == 0 ? MN_R1 : MN_R2, y, 200, 1);
        { float x = 104 + mnLarg(N[o[i]][0], 38, 1) + 24, w = mnLarg(N[o[i]][1], 27, 1) + 40; int nuv = o[i] == 0;
          mnCor(x, y - 2, w, 50, 25, nuv ? 0.898f : 0.24f, nuv ? 0.035f : 0.25f, nuv ? 0.078f : 0.28f, 1); mnTxt(N[o[i]][1], 27, 1, x + 20, y + 6, 1);
          if (nuv) mnMarca(84, y - 18, 1760, 290, 30); }
      }
      return 1; }
    case AJ_BUSCA_ORIGEM:
      mnCam(0, 400, 1.35f);
      mnBusca();
      mnGrupo("Filmes", on ? "AIOMetadata" : NULL, MN_R1, 200, 300, 1);
      mnGrupo("Séries", on ? "Cinemeta" : NULL, MN_R2, 610, 300, 1);
      if (on) mnMarca(104 + mnLarg("Filmes", 38, 1) + 14, 188, mnLarg("AIOMetadata", 27, 1) + 60, 70, 35);
      return 1;
    case AJ_BUSCA_ESTILO: case AJ_BUSCA_ESTILO_NFX:   // the grid: mnCenaNewflix
      mnCam(960, 540, 1);
      mnBusca();
      if (v == 0) { mnGrupo("Filmes", NULL, MN_R1, 200, 200, 1); mnGrupo("Séries", NULL, MN_R2, 490, 200, 1); mnGrupo("Pessoas", NULL, MN_R1, 780, 200, 0); mnTxt("Pessoas", 38, 1, 104, 780, 1); for (i = 0; i < 9; i++) mnVolto(3 + i % 3, i, 104 + 200 * i, 850, 170, 1); }
      else {
        static const char *const F[4] = { "Tudo", "Filmes", "Séries", "Pessoas" };
        float x = 104;
        for (i = 0; i < 4; i++) { float l = mnLarg(F[i], 34, 1) + 64; mnBotao(F[i], x, 186, l, 72, 34, !i, 1); x += l + 18; }
        mnImg(AJA_FUNDO, 13, 104, 290, 712, 400, 32, 1); mnVeu(104, 290, 712, 400, 32, 0.6f, 0.85f); mnLogo(13, 144, 650, 420, 130, 1);
        for (i = 0; i < 4; i++) mnImg(AJA_POSTER, MN_R1[i], 842 + 252 * i, 290, 226, 400, 22, 1);
        for (i = 0; i < 7; i++) mnImg(AJA_POSTER, MN_R2[i], 104 + 252 * i, 716, 226, 339, 22, 1);
      }
      return 1;
    case AJ_IMG_RAPIDAS: {   // small pictures: there sooner, a little less sharp; big ones: later, sharp
      int j, c0;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Em alta", 44, 1, 104, 80, 1);
      for (i = 0; i < 6; i++) {
        static const int A[6] = { 33, 13, 3, 15, 26, 34 };
        float x = 104 + 580 * (i % 3), y = 170 + 430 * (i / 3), q = (on ? 0.4f : 0.9f) + (on ? 0.10f : 0.42f) * i, k = C.red ? 1 : mnVai(q, q + 0.25f);
        mnCor(x, y, 552, 310, 28, 0.13f, 0.135f, 0.15f, 1);
        if (on) for (c0 = 0; c0 < 3; c0++) for (j = 0; j < 2; j++) mnImg(AJA_FUNDO, A[i], x - 3 + 3 * c0, y - 3 + 6 * j, 552, 310, 28, k / (1.0f + (float)(c0 * 2 + j)));   // the same picture a few times, a little off: softer
        else mnImg(AJA_FUNDO, A[i], x, y, 552, 310, 28, k);
        mnCor(x, y + 336, 300, 18, 9, 1, 1, 1, 0.35f);
      }
      return 1; }
    case AJ_TECLADO_ANDROID: {   // Automatic: ours in Search, the TV's for e-mail and password
      int tv = v == 2 || (v == 0 && t > 1.9f && !C.red);
      mnCam(960, 540, 1);
      if (v == 0 && tv) { mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1); mnCor(410, 200, 1100, 110, 55, 0.22f, 0.225f, 0.24f, 1); mnIcone("aj_user-round", 474, 255, 56, 1, 1, 1, 1); mnTxt("nome@mail.com", 48, 0, 530, 226, 1); }
      else { mnBusca(); for (i = 0; i < 8; i++) mnImg(AJA_POSTER, MN_R1[i], 104 + 254 * i, 210, 230, 345, 22, 1); }
      mnTeclas(tv ? 620 : 590, 1, tv);
      return 1; }
    case AJ_SALVOS_DEST: {   // + saves there, and the library comes from there
      float k = C.red ? 1 : mnVai(0.8f, 1.6f);
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnValorTexto(op, b, sizeof b);
      mnPainel(830, 170, 980, 740, 50, 1);
      mnIcone("aj_library", 910, 256, 66, 1, 1, 1, 1);
      mnTxtRGB(b, 48, 1, 966, 224, 800, 245, 245, 247, 1);
      for (i = 0; i < 6; i++) if (i) mnImg(AJA_POSTER, MN_R2[i], 890 + 296 * (i % 3), 340 + 290 * (i / 3), 180, 270, 20, 1);
      mnImg(AJA_POSTER, 33, 150, 300, 340, 510, 30, 1 - 0.5f * k);
      mnCor(430, 740, 130, 130, 65, 0.95f, 0.95f, 0.94f, 1);
      if (k > 0.98f) mnIcone("aj_check", 495, 805, 76, 0.08f, 0.08f, 0.1f, 1); else { mnCor(465, 799, 60, 12, 6, 0.08f, 0.08f, 0.1f, 1); mnCor(489, 775, 12, 60, 6, 0.08f, 0.08f, 0.1f, 1); }
      { float w = mnLerp(340, 180, k); mnImg(AJA_POSTER, 33, mnLerp(150, 890, k), mnLerp(300, 340, k), w, w * 1.5f, 24, 1); if (k > 0.98f) mnAnel(890, 340, 180, 270, 20, 4, 6, C.ar, C.ag, C.ab, 1); }
      return 1; }
    default: return 0;
  }
}

// --- live TV -------------------------------------------------------------------------------------------------
static const char *const MN_CAN[8] = { "Rai 1", "La7", "Nove", "TV8", "Cielo", "Rai News 24", "Rai Sport", "Rai Gulp" };
static void mnLinhaCanal(int n, float x, float y, float w, int foco, float a) {
  mnCor(x, y, w, 104, 28, foco ? 0.95f : 0.20f, foco ? 0.95f : 0.205f, foco ? 0.94f : 0.22f, a);
  mnImg(AJA_FUNDO, MN_R1[n % 8], x + 12, y + 12, 142, 80, 14, a);
  mnTxtRGB(MN_CAN[n % 8], 38, 1, x + 180, y + 27, w - 200, foco ? 20 : 240, foco ? 20 : 240, foco ? 24 : 243, a);
}
static void mnGrade(const char *const *nomes, const char *const *selo, int n, float y0) {   // the guide: channels on the left, programmes on the time line
  int i, j;
  static const float W[3][4] = { { 420, 300, 560, 400 }, { 260, 520, 340, 500 }, { 600, 240, 420, 380 } };
  static const char *const H[4] = { "20:30", "21:00", "21:30", "22:00" };
  for (i = 0; i < 4; i++) mnTxt(H[i], 32, 1, 540 + 380 * i, y0 - 60, 0.7f);
  for (i = 0; i < n; i++) {
    float y = y0 + 128 * i, x = 540;
    mnCor(104, y, 410, 112, 24, 0.20f, 0.205f, 0.22f, 1);
    mnTxtRGB(nomes[i], 38, 1, 132, y + (selo ? 14 : 32), 360, 245, 245, 247, 1);
    if (selo) mnTxtRGB(selo[i], 26, 0, 132, y + 64, 360, 190, 190, 198, 1);
    for (j = 0; j < 4 && x < 1920; j++) { float w = W[(i * 2 + 1) % 3][j]; mnCor(x, y, w - 12, 112, 24, 0.13f, 0.135f, 0.15f, 1); mnCor(x + 28, y + 34, w * 0.55f, 16, 8, 1, 1, 1, 0.65f); mnCor(x + 28, y + 66, w * 0.35f, 12, 6, 1, 1, 1, 0.28f); x += w; }
  }
  mnCor(780, y0 - 14, 5, 128.0f * (float)n + 10, 2.5f, 0.898f, 0.035f, 0.078f, 1);
}
static int mnCenaCanais(int op) {
  int v = mnVi(op), on = mnLiga(op), i;
  float t = mnFase();
  char b[80];
  switch (op) {
    case AJ_LIVE_SETAS: {   // the press of Down: the next channel, or the list over this one
      int passo = C.red ? 1 : t < 0.9f ? 0 : t < 2.0f ? 1 : 2;
      mnCam(960, 540, 1);
      mnVideo(v == 0 ? MN_R1[passo] : MN_R1[0], 1, 0);
      if (v == 0) { mnVeu(0, 0, 1920, 1080, 0, 0.4f, 0.8f); snprintf(b, sizeof b, "%d", passo + 1); mnTxt(b, 130, 1, 120, 830, 1); mnTxt(MN_CAN[passo], 72, 1, 240, 870, 1); }
      else if (passo) { float k = C.red ? 1 : mnVai(0.9f, 1.15f) * (1 - mnVai(3.3f, 3.55f)); mnPainel(1240 + 700 * (1 - k), 90, 600, 900, 44, 1); mnTxt("Canais", 44, 1, 1284 + 700 * (1 - k), 120, 1); for (i = 0; i < 6; i++) mnLinhaCanal(i, 1264 + 700 * (1 - k), 200 + 122 * i, 552, i == passo, 1); }
      { int ap = !C.red && ((t > 0.8f && t < 1.15f) || (t > 1.9f && t < 2.25f)); mnCor(100, 90, 150, 150, 75, ap ? 0.95f : 0.12f, ap ? 0.95f : 0.125f, ap ? 0.94f : 0.14f, 0.92f); mnIcone("aj_arrow-down", 175, 165, 84, ap ? 0.08f : 1, ap ? 0.08f : 1, ap ? 0.1f : 1, 1); }
      return 1; }
    case AJ_XTREAM_CONEXOES: {   // one line per account: the old channel is let go before the new one, or the two meet for a moment
      int um = v == 1 || v == 0;
      float f0 = um ? 1 - (C.red ? 1 : mnVai(0.9f, 1.3f)) : 1 - (C.red ? 1 : mnVai(1.7f, 2.0f)), f1 = um ? (C.red ? 1 : mnVai(1.7f, 2.2f)) : (C.red ? 1 : mnVai(0.9f, 1.3f));
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.050f, 0.052f, 0.060f, 1);
      mnCor(130, 400, 280, 280, 60, 0.20f, 0.205f, 0.22f, 1); mnIcone("aj_server", 270, 540, 150, 1, 1, 1, 1);
      for (i = 0; i < 2; i++) {
        float y = 130 + 440 * i, f = i ? f1 : f0; int j;
        for (j = 0; j < 14; j++) { float q = (float)j / 13, pt = 0.45f + 0.55f * sinf(q * 9 - (C.red ? 0 : C.t) * 10); mnCor(mnLerp(430, 960, q), mnLerp(530, y + 180, q), 24, 24, 12, 0.20f, 0.72f, 0.40f, f * pt); }
        mnImg(AJA_FUNDO, MN_R1[i], 1000, y, 680, 382, 36, 0.20f + 0.80f * f);
        mnTxt(MN_CAN[i], 58, 1, 1040, y + 290, 0.35f + 0.65f * f);
        if (f < 0.5f) mnIcone("aj_link-2-off", 1340, y + 170, 100, 1, 1, 1, 0.8f * (1 - 2 * f));
        else if (f > 0.98f) mnAnel(1000, y, 680, 382, 36, 4, 6, 0.20f, 0.72f, 0.40f, 1);
      }
      return 1; }
    case AJ_GUIA_FONTE: case AJ_EPG_PAIS: {
      static const char *const S[6] = { "Xtream", "M3U", "Stalker", "Xtream", "Add-on", "M3U" };
      const char *n[6], *s[6];
      int q = 0;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Guia de TV", 58, 1, 104, 60, 1);
      mnValorTexto(op, b, sizeof b);
      if (op == AJ_EPG_PAIS) {
        mnCor(500, 58, mnLarg(b, 40, 1) + 110, 80, 40, C.ar, C.ag, C.ab, 1);
        { float k = (float)mnTinta() / 255; mnIcone("aj_globe", 548, 98, 46, k, k, k, 1); mnTxtRGB(b, 40, 1, 586, 74, 0, mnTinta(), mnTinta(), mnTinta(), 1); }
        { static char c[6][16]; char k2[3] = "IT"; if (v > 0 && b[0]) { k2[0] = b[0]; k2[1] = b[1]; }
          for (i = 0; i < 6; i++) { snprintf(c[i], sizeof c[i], "%s: TV %d", k2, i + 1); n[i] = c[i]; } }
        mnGrade(n, NULL, 6, 260);
        return 1;
      }
      for (i = 0; i < 6; i++) if (v == 0 || !strcmp(S[i], v == 1 ? "Xtream" : v == 2 ? "M3U" : v == 3 ? "Stalker" : "Add-on")) { n[q] = MN_CAN[i]; s[q++] = S[i]; }
      mnGrade(n, s, q, 260);
      return 1; }
    case AJ_LIVETV_ESPERA: {   // the channel does not answer: how long before the next source is tried
      static const float S[3] = { 15, 25, 45 }, F[3] = { 1.0f, 1.6f, 2.7f };
      int j = v >= 0 && v < 3 ? v : 0;
      float f = fminf(1, t / F[j]);
      mnCam(960, 540, 1);
      if (t >= F[j] && !C.red) { mnVideo(MN_R1[0], 1, 0); mnVeu(0, 0, 1920, 1080, 0, 0.4f, 0.8f); mnTxt(MN_CAN[0], 80, 1, 120, 860, 1); mnPilula("Torrentio", 1500, 90, 48, 1); return 1; }
      mnCor(0, 0, 1920, 1080, 0, 0.012f, 0.012f, 0.014f, 1);
      mnGiro(960, 400, 220, 1);
      snprintf(b, sizeof b, "%d s", (int)(S[j] * (C.red ? 1 : f)));
      mnMeio(b, 110, 1, 960, 580, 1);
      mnCor(460, 780, 1000, 22, 11, 1, 1, 1, 0.22f); mnCor(460, 780, 1000 * f, 22, 11, C.ar, C.ag, C.ab, 1);
      return 1; }
    case AJ_LIVETV_SUGERIR: {   // the channels without a category find one, or stay all together
      static const char *const G[3] = { "Notícias", "Esportes", "Infantil" };
      static const int CH[3][2] = { { 5, 1 }, { 6, 3 }, { 7, 4 } };
      float k = on ? (C.red ? 1 : mnVai(0.9f, 1.7f) * (1 - mnVai(3.25f, 3.55f))) : 0;
      mnCam(960, 540, 1);
      mnCor(0, 0, 1920, 1080, 0, 0.045f, 0.047f, 0.055f, 1);
      mnTxt("Sem categoria", 52, 1, 104, 80, 1 - k);
      for (i = 0; i < 3; i++) mnTxt(G[i], 52, 1, 104 + 590 * i, 240, k);
      for (i = 0; i < 6; i++) {
        float x = mnLerp(104, 104 + 590 * (i / 2), k), y = mnLerp(180 + 134 * i, 330 + 134 * (i % 2), k);
        mnLinhaCanal(CH[i / 2][i % 2], x, y, mnLerp(1712, 560, k), 0, 1);
      }
      return 1; }
    default: return 0;
  }
}
#include "ajustes_ux_cenas_nfx.inc"   // Casa (2026-12-29)
static int mnCenaMais(int op) {   // everything in this file
  return mnCenaPagina(op) || mnCenaFontes(op) || mnCenaSom(op) || mnCenaTrilhas(op) || mnCenaPlayer2(op) || mnCenaTelas(op) || mnCenaCanais(op);
}
static int ajcNovaNuv(int op) {
  { // the built-in samples only: the titles, the logos and the colours of these scenes belong to them
    const int antes = ajArteSoAmostra; int r;
    ajArteSoAmostra = 1;
    // Casa (2026-12-26): merge, the Christmas opening (mnCenaNatal, ajustes_ux_cenas_nuv.inc) moved here with ajcNovaNuv.
    r = mnCenaNewflix(op) || mnCenaNatal(op) || mnCenaHome(op) || mnCenaVidro(op) || mnCenaPlayer(op) || mnCenaLegenda(op) || mnCenaMais(op);
    ajArteSoAmostra = antes;
    return r; }
}
