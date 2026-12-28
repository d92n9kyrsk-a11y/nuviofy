// EVERY TEXT OF THE NUVIOFY SETTINGS SCREEN AGAINST ITS ROOM, in all the languages, with the real fonts.
// The same widths and line counts the screen uses (ajustes_nuv.inc). One row per text that does not fit:
//   scale  language  kind  key  needed  allowed  text
static const char *const MIS_AJUDA[] = {   // every sentence ajudaOpcaoBase can return, whatever the state
#include "ajustes_misura_testi.h"
};
static FILE *misF; static int misEsc, misLing, misN[16], misTot[16];
static void misDiz(int tipo, const char *nome, const char *chave, float precisa, float cabe, const char *t) {
  misTot[tipo]++;
  if (precisa <= cabe + 0.5f) return;
  misN[tipo]++;
  { char b[2100]; size_t i; snprintf(b, sizeof b, "%s", t); for (i = 0; b[i]; i++) if (b[i] == '\n' || b[i] == '\t') b[i] = ' ';
    fprintf(misF, "%d\t%s-%d\t%s\t%s\t%.0f\t%.0f\t%s\n", misEsc, idioma_iso(misLing), misLing, nome, chave, precisa, cabe, b); }
}
static int misLinhas(TxtEstilo e, const char *t, float w, float passo) { return (int)(txt_bloco(e, t, 0, 0, 0, 0, 0, w, passo, 0.0f, 60) / passo + 0.5f); }
static void misAjuda(const char *chave, const char *t) {
  float w = NUV_PRV_W, cw = nuvCenaLarg(w), y = NUV_PAN_Y + 32.0f + (cw > 0 ? 72.0f + cw * 9.0f / 16.0f : 0.0f) + nuvNomeLinhas(w) * 44.0f + 12.0f, livre = NUV_PAN_B - 32.0f - y;
  int l24;
  if (!NUV_PRV_TEM || !t || !t[0]) return;
  misDiz(1, "help-small", chave, misLinhas(TXT_V2_28, t, w, 40.0f) * 40.0f, livre, t);   // it fits, but one size down
  l24 = misLinhas(TXT_V2_24, t, w, 33.0f);
  misDiz(0, "help", chave, l24, (int)(livre / 33.0f), t);
}
// A block that wraps: does its widest word fit the column?
static void misPalavra(int tipo, const char *nome, const char *k, TxtEstilo e, const char *t, float max) { misDiz(tipo, nome, k, nuvPalavraMaior(e, t), max, t); }
// Everything that is not a row: index, headers, block names, the reset's lines. And the rows with the text enlarged.
static void misGrande(void) {
  int i, d, v, n; float idx = NUV_IDX_W, r = NUV_LST_W, w, bd = NUV_GRANDE ? 18.0f : 30.0f, vao = NUV_GRANDE ? 12.0f : 20.0f;
  misDiz(10, "index-title", "Ajustes", fminf(txt_largura(TXT_TITULO3, i18n("Ajustes")), txt_largura(TXT_LOG_T34, i18n("Ajustes")) + (txt_largura(TXT_TITULO3, i18n("Ajustes")) > idx ? 0.0f : 9999.0f)), idx, i18n("Ajustes"));
  misDiz(10, "index-1", "Buscar", txt_largura(TXT_V3_LN, i18n("Buscar")), idx - 100.0f, i18n("Buscar"));
  for (i = 0; i <= nSecoes; i++) {
    const char *t = i18n(i < nSecoes ? TELA[secIni[i]].titulo : NUV_GUIA_TIT);
    if (txt_largura(TXT_V3_LN, t) > idx - 92.0f) { misDiz(10, "index-2", t, misLinhas(TXT_V2_26, t, idx - 92.0f, 31.0f), 2, t); misPalavra(10, "index-word", t, TXT_V2_26, t, idx - 92.0f); }
    w = r - bd - nuvReporTxtLarg(NULL) - 80.0f - vao;
    if (i == nSecoes) w = r - bd - nuvGuiaPilula(0) - vao; else if (!nuvReporTem(i)) w = r - bd;
    if (txt_largura(TXT_LOG_T34, t) > w) { misDiz(11, "header-group", t, misLinhas(TXT_V2_26, t, w, 31.0f), 2, t); misPalavra(11, "header-word", t, TXT_V2_26, t, w); }
  }
  for (i = 0; i < NUV_NTEMAS; i++) {
    const char *t = i18n(TEMAS[i].titulo);
    w = r - bd - 40.0f;
    if (txt_largura(TXT_LOG_T34, t) > w) misDiz(11, "header-topic", t, misLinhas(TXT_V2_26, t, w, 31.0f), 2, t);
    if (NUV_GRANDE) { misPalavra(2, "topic-word", TEMAS[i].titulo, TXT_V3_LN, t, NUV_TM_MAX); misPalavra(2, "topic-word", TEMAS[i].titulo, TXT_V3_SUB, i18n(TEMAS[i].sub), NUV_TM_MAX); }
  }
  { int duas; w = nuvReporTxtLarg(&duas); misDiz(11, "reset-pill", "-", duas ? misLinhas(TXT_V2_26, i18n("Restaurar este grupo"), w + 1.0f, 29.0f) : txt_largura(TXT_V2_26, i18n("Restaurar este grupo")), duas ? 2 : w, i18n("Restaurar este grupo")); }
  misDiz(11, "reset-line", "-", misLinhas(TXT_V3_LN, i18n("Pressione OK de novo para confirmar."), NUV_PRV_W, 38.0f), nuvCenaLarg(NUV_PRV_W) > 0 ? 2 : 3, i18n("Pressione OK de novo para confirmar."));
  { char b[200]; snprintf(b, sizeof b, i18n("%d ajustes diferentes do padrão"), 188); misDiz(11, "reset-line", "-", misLinhas(TXT_V3_LN, b, NUV_PRV_W, 38.0f), nuvCenaLarg(NUV_PRV_W) > 0 ? 2 : 3, b); }
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_ROT && TELA[i].titulo && TELA[i].titulo[0]) {
    float cl = ajCapsRGB(TXT_AJ_SECAO, TELA[i].titulo, 2.4f, -1, 0, 0.0f, 0, 0, 0); char up[200];
    if (!NUV_GRANDE || cl <= r) { misDiz(12, "block", TELA[i].titulo, cl, r, i18n(TELA[i].titulo)); continue; }
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(TELA[i].titulo)); misDiz(12, "block-2", TELA[i].titulo, misLinhas(TXT_AJ_SECAO, up, r, 28.0f), 2, up);
  }
  if (!NUV_GRANDE) return;
  for (i = 0; i < AJ_N_TELA; i++) {
    int op = TELA[i].op, tipo; const char *rot; float alt;
    if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(op)) continue;
    if (i % 16 == 0) txt_novo_quadro();
    tipo = ajTipo(op); n = tipo == AJL_TOG || tipo == AJL_ACAO ? 0 : nValores(op); rot = i18n(rotuloOpcao(op)); alt = nuvLinhaAltG(op);
    for (v = -1; v < n; v++) {
      char b[256]; NuvLinhaG g;
      { const char *a = v >= 0 ? NULL : tipo == AJL_TOG ? NULL : tipo == AJL_ACAO ? ajEstadoAcao(op) : textoValor(op); snprintf(b, sizeof b, "%s", a ? a : ""); }
      if (v >= 0) uxValorTexto(op, ajOrdemValor(op, v), b, sizeof b);
      g = nuvMedirG(op, 0, b);
      misPalavra(7, "row-name", NOMES[op] + 3, g.e, rot, g.max);
      misDiz(4, "row-fits", NOMES[op] + 3, nuvBlocoG(g.nome, g.sob), alt, b);   // every value, inside the height kept for the row
      if (g.sob) misPalavra(4, "row-value", NOMES[op] + 3, TXT_V3_SUB, b, g.max);
    }
    if (uxRequisito(op) >= 0) { char b[300]; NuvLinhaG g = nuvMedirG(op, 1, NULL); nuvDependeDe(op, b, sizeof b); misPalavra(8, "row-depends", NOMES[op] + 3, TXT_V3_SUB, b, g.max); misPalavra(7, "row-name", NOMES[op] + 3, g.e, rot, g.max); }
  }
  // The guide's entry: its four steps end inside the panel, no word is cut.
  misDiz(8, "guide-height", "-", 4 * (nuvGuiaAlt() + 8.0f), NUV_PAN_B - NUV_TOPO, "-");
  for (i = 0; i < 4; i++) { misPalavra(8, "guide-word", NUV_GUIA_PASSO[i], TXT_V3_LN, i18n(NUV_GUIA_PASSO[i]), r - 148.0f); misPalavra(8, "guide-word", NUV_GUIA_PASSO[i], TXT_SINOPSE_29, nuvGuiaValor(i), r - 148.0f); }
  // How tall the pages get: the average and the tallest row.
  { float soma = 0, maior = 0, h, ms = 0; int k = 0, tm = nuvTema;
    for (d = 0; d < NUV_NTEMAS; d++) { nuvTema = d; h = nuvPagAltura(TEMAS[d].sec); if (nuvTemaPrimeira(d, NULL) >= 0) { soma += h; k++; if (h > maior) maior = h; } }
    nuvTema = tm;
    for (d = 0; d < nSecoes; d++) ms = fmaxf(ms, nuvTemaAltura(d));
    printf("rows %.0f..%.0f topics %.0f scene %.0f | ", soma / k, maior, ms, nuvCenaLarg(NUV_PRV_W)); }
}
static void misura(const char *dir) {
  static const int ESC[] = { 85, 90, 100, 104, 108, 110, 117, 120, 130 };   // 104, 108, 117: the settings size at 80 or 90% with the text at 120 or 130%
  const char *so = getenv("ESCALAS");   // "100,120": only those
  char nome[600]; int e, l, i, t;
  snprintf(nome, sizeof nome, "%s/misura.tsv", dir); misF = fopen(nome, "w"); assert(misF);
  for (e = 0; e < (int)(sizeof ESC / sizeof *ESC); e++) {
    misEsc = ESC[e];
    { char b[8]; snprintf(b, sizeof b, "%d", misEsc); if (so && so[0] && !strstr(so, b)) continue; }
    gfx_escala_ui_definir(1.0f); gfx_escala_txt_definir(ESC[e] / 100.0f);
    for (l = 0; l < IDIOMA_N; l++) {
      float ant;
      misLing = l; valor[AJ_IDIOMA] = l + 1; montarTela(); txt_novo_quadro();
      memset(misN, 0, sizeof misN); memset(misTot, 0, sizeof misTot);
      ant = gfx_escala_entrar();
      for (i = 0; i < (int)(sizeof MIS_AJUDA / sizeof *MIS_AJUDA); i++) misAjuda("-", i18n(MIS_AJUDA[i]));
      misAjuda("GUIDE", i18n(NUV_GUIA_TXT));
      misGrande();
      if (!NUV_GRANDE) for (i = 0; i < NUV_NTEMAS; i++) {
        misDiz(2, "topic", TEMAS[i].titulo, txt_largura(TXT_V3_LN, i18n(TEMAS[i].titulo)), NUV_LST_W - 142.0f, i18n(TEMAS[i].titulo));
        misDiz(2, "topic-sub", TEMAS[i].titulo, txt_largura(TXT_V3_SUB, i18n(TEMAS[i].sub)), NUV_LST_W - 142.0f, i18n(TEMAS[i].sub));
      }
      for (i = 0; i < AJ_N_TELA; i++) {
        int op = TELA[i].op, n, v, q, tipo; const char *rot, *k; float r = NUV_LST_W, max, larg = 0;
        if (TELA[i].tipo != IT_OPC || !ajOpcaoDisponivel(op)) continue;
        if (i % 16 == 0) txt_novo_quadro();
        k = NOMES[op] + 3; rot = i18n(rotuloOpcao(op)); tipo = ajTipo(op); n = tipo == AJL_ACAO ? 0 : nValores(op);
        misAjuda(k, i18n(ajudaOpcao(op)));
        if (NUV_PRV_TEM && misLinhas(TXT_LOG_T34, rot, NUV_PRV_W, 44.0f) > nuvNomeLinhas(NUV_PRV_W)) misDiz(3, "name", k, misLinhas(TXT_V2_26, rot, NUV_PRV_W, 31.0f), 3, rot);
        if (tipo != AJL_TOG && tipo != AJL_ACAO) larg = nuvValorLargura(op, NULL);   // Casa (2026-12-27): the screen's own measure and rule
        for (v = 0; v < n; v++) {
          char b[200]; float w;
          uxValorTexto(op, ajOrdemValor(op, v), b, sizeof b);
          if (tipo != AJL_TOG) {
            if (!NUV_GRANDE && nuvValorSotto(op, NULL, &w)) misDiz(4, "value-row", k, txt_largura(TXT_V3_SUB, b), r - 52.0f - 64.0f - 16.0f, b);
            if (nuvVidroServe(op)) misDiz(5, "value-window", k, txt_largura(TXT_V2_28, b), NUV_VD_W - 48.0f - 104.0f, b);
          }
          if (NUV_PRV_TEM && nuvCenaLarg(NUV_PRV_W) > 0 && n > 1) { q = n > DM_MAX ? DM_MAX : n; w = NUV_PRV_W - 18.0f * q - 24.0f - 120.0f; if (txt_largura(TXT_V2_28, b) > w) { if (misLinhas(TXT_V2_24, b, w, 28.0f) > 2) w += 120.0f; misDiz(6, "value-scene", k, misLinhas(TXT_V2_24, b, w, 28.0f), 2, b); misPalavra(6, "value-scene-word", k, TXT_V2_24, b, w); } }
        }
        { float cauda = tipo == AJL_TOG ? nuvInterruptor(op, 1000, 500, 1, 0.0f) : 30.0f; int duas = 0;
          if (tipo != AJL_TOG && larg > 0) {
            duas = nuvValorSotto(op, NULL, &larg);
            cauda += duas ? 34.0f : larg + 46.0f;
          } else if (tipo == AJL_ACAO) duas = 1;   // the state can always be there
          max = r - 52.0f - cauda - 16.0f;
          if (NUV_GRANDE) ; else if (duas) { if (txt_largura(TXT_V3_LN, rot) > max) misDiz(7, "label-1", k, txt_largura(TXT_V2_26, rot), max, rot); else misTot[7]++; }
          else if (txt_largura(TXT_V3_LN, rot) > max) misDiz(7, "label-2", k, misLinhas(TXT_V2_26, rot, max, 31.0f), 2, rot);
          if (uxRequisito(op) >= 0) {
            char b[300]; snprintf(b, sizeof b, i18n("Depende de: %s"), i18n(rotuloOpcao(uxRequisito(op))));
            max = r - 52.0f - (tipo == AJL_TOG ? cauda : 0.0f) - 16.0f;
            if (!NUV_GRANDE) misDiz(8, "depends", k, txt_largura(TXT_V3_SUB, b), max, b);
            if (!NUV_GRANDE && txt_largura(TXT_V3_LN, rot) > max) misDiz(7, "label-1", k, txt_largura(TXT_V2_26, rot), max, rot);
            misDiz(9, "window-help", k, misLinhas(TXT_AJ_TEXTO, i18n(ajudaOpcao(op)), 712.0f, 30.0f), 6, i18n(ajudaOpcao(op)));
            misDiz(9, "window-name", k, misLinhas(TXT_ILHA_PERGUNTA, rot, 712.0f, 44.0f), 2, rot);
          } }
      }
      gfx_escala_sair(ant);
      printf("%d%% %s-%d", misEsc, idioma_iso(l), l);
      for (t = 0; t < 13; t++) printf(" %d/%d", misN[t], misTot[t]);
      printf("\n"); fflush(misF);
    }
  }
  fclose(misF);
}

// The "depends on" window with a long name, a longer one and a short one: dependencia-<n>.png.
static void misuraJanela(const char *dir) {
  static const struct { int lang, op; } C[] = { { IDIOMA_DE, AJ_CW_FURTHEST }, { IDIOMA_EL, AJ_CW_NAO_EXIBIDOS }, { IDIOMA_IT, AJ_HERO_CW } };
  static unsigned char pix[1920 * 1080 * 4];
  int i, q; char nome[600];
  for (i = 0; i < 3; i++) {
    valor[AJ_IDIOMA] = C[i].lang + 1; valor[AJ_ESCALA_TEXTO] = valorPadrao[AJ_ESCALA_TEXTO]; montarTela(); uxOp = C[i].op;
    for (q = 0; q < 4; q++) { quadro(); gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.1f, 0.11f, 0.13f, 1); ajDependencia(); if (q == 3) ler(pix, 1920, 1080); SDL_GL_SwapWindow(janela); }
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(pix, 1920, 1080, 32, 1920 * 4, SDL_PIXELFORMAT_RGBA32);
    snprintf(nome, sizeof nome, "%s/dependencia-%d.png", dir, i); IMG_SavePNG(s, nome); SDL_FreeSurface(s);
  }
}

// The whole screen at every text size, two rows in focus one after the other: tela-<lang>-<scale>-<page>-<row>.png.
// PAGINAS=KEY,KEY: the pages that hold those rows; LINGUAS=it,de.
static void misuraTelas(const char *dir) {
  static const int ESC[] = { 85, 100, 110, 120, 130 };
  static unsigned char pix[1920 * 1080 * 4];
  const char *so = getenv("ESCALAS"), *pg = getenv("PAGINAS"), *lg = getenv("LINGUAS"), *p;
  int e, l, q, f; char nome[700];
  if (!pg || !pg[0]) pg = "HERO_SINOPSE"; if (!lg || !lg[0]) lg = "it";
  for (l = 0; l < IDIOMA_N; l++) {
    if (!strstr(lg, idioma_iso(l)) || (l == 28 || l == 12)) continue;
    for (e = 0; e < 5; e++) {
      { char b[8]; snprintf(b, sizeof b, "%d", ESC[e]); if (so && so[0] && !strstr(so, b)) continue; }
      valor[AJ_IDIOMA] = l + 1; montarTela(); gfx_escala_ui_definir(1.0f); gfx_escala_txt_definir(ESC[e] / 100.0f);
      for (p = pg; p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL) {
        int op = -1, i, i0 = -1, i1, s, t; size_t n = strcspn(p, ",");
        for (i = 0; i < AJ_N; i++) if (strlen(NOMES[i] + 3) == n && !strncmp(p, NOMES[i] + 3, n)) op = i;
        for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op && ajOpcaoDisponivel(op)) i0 = i;
        if (i0 < 0) { printf("[telas] unknown or hidden: %.*s\n", (int)n, p); continue; }
        nuvTemaMontar(); s = secDoItem[i0]; t = nuvTemaItem[i0]; nuvPorTema(t); maisAberto[s] = 1; uxIndice = s + 2; secAtual = s;
        for (i1 = i0 + 1; i1 < secFim(s) && !focavel(i1); ) i1++;
        for (f = 0; f < 3; f++) {   // 0 and 1: two rows of the page; 2: the topics of the group
          float a = gfx_escala();
          if (f == 1 && i1 >= secFim(s)) continue;
          focoIndice = 0; nuvRepor = 0; nuvTema = f == 2 ? -1 : t; if (f < 2) { focoItem = f ? i1 : i0; focoOp = TELA[focoItem].op; }
          for (q = 0; q < 150; q++) {
            quadro(); ajCenaTrocaAtualizar(1.0f / 60); gfx_cor((GfxRect){ 0, 0, 1920, 1080 }, 0, 0.055f, 0.058f, 0.068f, 1);
            gfx_escala_sair(ajustes_tamanho_ajustes()); ajNuvDesenhar(); gfx_escala_sair(a);
            if (q == 149) ler(pix, 1920, 1080);
            SDL_GL_SwapWindow(janela); SDL_Delay(12);
          }
          { SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(pix, 1920, 1080, 32, 1920 * 4, SDL_PIXELFORMAT_RGBA32);
            snprintf(nome, sizeof nome, "%s/tela-%s-%d-%.*s-%d.png", dir, idioma_iso(l), ESC[e], (int)n, p, f); IMG_SavePNG(sf, nome); SDL_FreeSurface(sf); }
        }
        printf("[telas] %s %d%% %.*s: row %.0f, topic %.0f\n", idioma_iso(l), ESC[e], (int)n, p, nuvPagH, nuvTemaAltura(s));
      }
    }
  }
}
