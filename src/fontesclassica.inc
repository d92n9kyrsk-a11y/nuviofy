// Casa (2026-12-29): THE CLASSIC LIST OF VERSIONS. Reddit rustyjame5 and StretchAware9600 want the sheet of before 2.1.8
// back, elking81 wants to read which release a source is, as in the other forks. It is that sheet (streams.c) for films
// and episodes on the TV, chosen in Settings (AJ_FONTE_ELENCO); channels and phones keep the sheet as it was.
// What changes from the old one: every row says the whole name of the file and the release group, not only the one in
// focus; the badges have a line to themselves; nothing opens or moves with the focus; no text under 24 px.
// Part of streams.c (included there, after the badges).
#define CL_PAD    16.0f
#define CL_MARCA  34.0f   // "Best for this TV", "Playing now"
#define CL_TIT    42.0f
#define CL_ARQ    32.0f   // each line of the file name
#define CL_SELO_H 28.0f
#define CL_SELOS  42.0f   // the line of the badges
#define CL_FAIXA  33.0f   // group and audio; subtitles

// Name of the file and group of each source, read once: folhaClassicaLimpar when the list is another one or the width
// changes. The lines are broken with the width of the single letters (clLetra), so a list of 500 measures nothing.
typedef struct { char l[2][200], grupo[48], todo[400]; unsigned char nl; } ArqClassico;
static ArqClassico *arqCl;
static int arqClN, arqClCap;
static float clLetra[128];
static void folhaClassicaLimpar(void) { free(arqCl); arqCl = NULL; arqClN = arqClCap = 0; }
static void clMedir(void) {
  char b[17];
  for (int c = 32; c < 127; c++) { memset(b, c, 16); b[16] = 0; clLetra[c] = (float)txt_largura_crua(TXT_R_APOIO, b) / 16.0f; }
}
static float clLargura(const char *p, size_t len) {
  float w = 0;
  for (size_t i = 0; i < len; i++) {
    const unsigned char c = (unsigned char)p[i];
    if ((c & 0xC0) != 0x80) w += c < 128 ? clLetra[c] : clLetra['M'];
  }
  return w;
}
// Some add-ons write the name of the file only in the description. A line counts as one when it ends like a video or is
// written the way releases are (words tied by dots).
static int clPareceArquivo(const char *t) {
  static const char *const EXT[] = { ".mkv", ".mp4", ".avi", ".ts", ".m2ts", ".webm" };
  size_t k = strlen(t);
  int pontos = 0;
  for (size_t e = 0; e < sizeof EXT / sizeof *EXT; e++) if (k > strlen(EXT[e]) + 3 && !strcasecmp(t + k - strlen(EXT[e]), EXT[e])) return 1;
  if (strstr(t, "://")) return 0;
  for (const char *p = t; *p; p++) {
    if (*p == ' ') return 0;
    pontos += *p == '.' && p > t && isalnum((unsigned char)p[-1]) && isalnum((unsigned char)p[1]);
  }
  return pontos >= 3;
}
static void clArquivo(const Stream *s, char *out, size_t tam) {
  const char *const onde[2] = { s->descricao, s->rotulo };
  out[0] = 0;
  if (s->arquivo[0]) {
    const char *b = strrchr(s->arquivo, '/');
    nv_limpar_texto(b && b[1] ? b + 1 : s->arquivo, out, tam, NV_LIMPA_UMA_LINHA);
    return;
  }
  for (int k = 0; k < 2; k++)
    for (const char *p = onde[k], *f; *p; p = f + 1) {
      char cru[1024], t[1024];
      f = strchr(p, '\n');
      linhaLimpa(cru, sizeof cru, p, f ? (size_t)(f - p) : strlen(p));
      nv_limpar_texto(cru, t, sizeof t, NV_LIMPA_UMA_LINHA);
      if (clPareceArquivo(t)) { snprintf(out, tam, "%s", t); return; }
      if (!f) break;
    }
}
// Casa (2026-12-29): the same name for the title page (app.c). A source that declares none gives the first line of its label.
void stream_nome_arquivo(const Stream *s, char *out, size_t tam) {
  clArquivo(s, out, tam);
  if (!out[0]) {
    char cru[1024];
    const char *f = strchr(s->rotulo, '\n');
    linhaLimpa(cru, sizeof cru, s->rotulo, f ? (size_t)(f - s->rotulo) : strlen(s->rotulo));
    nv_limpar_texto(cru, out, tam, NV_LIMPA_UMA_LINHA);
  }
}
// What Play would take from this list right now: the one the sheet marks as the automatic one. -1 = none.
int stream_auto_prevista(void) { return canalFolha || n < 1 ? -1 : automaticaDaFolha(); }
static void clPartir(const char *t, float w, ArqClassico *a) {
  const size_t len = strlen(t);
  size_t k = 0, corte = 0;
  float x = 0;
  a->nl = len > 0;
  if (clLargura(t, len) <= w) { snprintf(a->l[0], sizeof a->l[0], "%s", t); return; }
  while (k < len && k + 4 < sizeof a->l[0]) {
    size_t c = 1;
    while (k + c < len && ((unsigned char)t[k + c] & 0xC0) == 0x80) c++;
    x += clLargura(t + k, c);
    if (x > w) break;
    k += c;
    if (strchr(".-_ )]", t[k - 1]) && !(k > 1 && isdigit((unsigned char)t[k - 2]) && isdigit((unsigned char)t[k]))) corte = k;   // never inside "5.1"
  }
  if (k < len && corte > k / 2) k = corte;
  snprintf(a->l[0], sizeof a->l[0], "%.*s", (int)k, t);
  snprintf(a->l[1], sizeof a->l[1], "%s", t + k);
  a->nl = 2;
}
static float clTextoW(void) { return FOLHA_W - FOLHA_PAD_E - FOLHA_PAD_D - 2.0f * FOLHA_TXT; }
static const ArqClassico *clArq(int i) {
  static ArqClassico vazio;
  if (arqClCap < n) {
    ArqClassico *t = realloc(arqCl, (size_t)n * sizeof *t);
    if (!t) { memset(&vazio, 0, sizeof vazio); return &vazio; }
    arqCl = t; arqClCap = n;
  }
  if (!arqClN) clMedir();
  while (arqClN <= i) {
    ArqClassico *a = &arqCl[arqClN];
    const Stream *s = &lista[arqClN];
    char nome[1024];
    FonteFiltroDados d;
    memset(a, 0, sizeof *a);
    clArquivo(s, nome, sizeof nome);
    clPartir(nome, clTextoW(), a);
    snprintf(a->todo, sizeof a->todo, "%s%s", a->l[0], a->l[1]);
    stream_filtro_dados(s, &d);
    if (strchr(d.grupoTela, '.')) d.grupoTela[0] = 0;   // Casa (2026-12-29): "WEB-DL.DV.DDP5.1" with no group at the end is not a group
    { size_t t = strnlen(d.grupoTela, sizeof a->grupo - 1); while (t && ((unsigned char)d.grupoTela[t] & 0xC0) == 0x80) t--; memcpy(a->grupo, d.grupoTela, t); }
    arqClN++;
  }
  return &arqCl[i];
}
// Group and audio share a line, the declared subtitles have their own.
static int clTemAudio(const Stream *s, int legendas) {
  char t[256];
  return (legendas ? s->legendaIdiomas[0] : s->audioIdiomas[0]) && stream_faixas_texto(s, legendas, t, sizeof t) > 0;
}
static int clFaixas(int i) { return (clArq(i)->grupo[0] || clTemAudio(&lista[i], 0)) + clTemAudio(&lista[i], 1); }
// "From the addon": the name of the file is written once, whole, in the place it always has. The lines (and the title) of
// the add-on that say only that are left out.
static int clRepete(int i, const LinhaAddon *L) { return L->n == 1 && clArq(i)->nl && !strcmp(L->tx[0], clArq(i)->todo); }
static int clAddonLinhas(int i) {
  const TextoAddon *t = textoAddonDa(i);
  int nl = 0;
  for (int k = 0; k < t->nl; k++) nl += !clRepete(i, &t->linhas[k]);
  return nl;
}
// Casa (2026-12-29): Reddit JuniorEmergency7687, "see the screen fill up with more sources". Compact (AJ_FONTE_DENSO): two lines a
// row at the same size of letters, the name of the file with its weight, then quality, badges and where it comes from. The title,
// the same in every row, is not written; the languages and the subtitles are in the details (Info key).
#define CL_D_PAD   9.0f
#define CL_D_LIN   35.0f
static int clDensa(void) { return ajustes_fonte_compacta(); }
static float clAltura(int i, int automatica) {
  if (clDensa())
    return 2.0f * CL_D_PAD + (temMarca(i, automatica) ? CL_MARCA : 0.0f) + CL_D_LIN + (ajustes_fonte_texto_addon() ? clAddonLinhas(i) * CL_ARQ : CL_D_LIN);
  float h = 2.0f * CL_PAD + (temMarca(i, automatica) ? CL_MARCA : 0.0f) + CL_TIT + clFaixas(i) * CL_FAIXA;
  return h + clArq(i)->nl * CL_ARQ + (ajustes_fonte_texto_addon() ? clAddonLinhas(i) * CL_ARQ : CL_SELOS);
}

// The marks of a row, one after the other while they fit; the first ones are the ones that matter most. White words with
// a dot of the colours of the guided list: green for the good ones, amber for a warning. Never the accent, which can be red.
#define CL_SIM 0.482f, 0.890f, 0.612f
#define CL_NAO 1.0f, 0.749f, 0.451f
typedef struct { float x, fim, y, a; } ClMarcas;
static float clMarca(ClMarcas *m, const char *t, int sim) {
  TxtLinha l = txt_linha(TXT_R_APOIO_B, t, 255, 255, 253, 255);
  const GfxRect p = { m->x, m->y + (l.h - 10.0f) * .5f, 10, 10 };
  if (m->x + 20.0f + l.w > m->fim) return 0;
  if (sim) gfx_cor(p, .5f, CL_SIM, m->a); else gfx_cor(p, .5f, CL_NAO, m->a);
  txt_desenhar_alpha(l, m->x + 20.0f, m->y, m->a);
  m->x += l.w + 48.0f;
  return l.w;
}
static void clMarcas(int i, int automatica, int melhor, float x, float fim, float y, float a) {
  const Stream *s = &lista[i];
  const int falhou = stream_vod_falhou_ha(i) >= 0, sus = suspeitaDe(i);
  ClMarcas m = { x, fim, y, a };
  if (i == atual && !falhou) clMarca(&m, "Reproduzindo agora", 1);
  else if (i == preferida) clMarca(&m, i == automatica ? "Sua escolha anterior · automática" : "Sua escolha anterior", 1);
  if (i == melhor && nOrdem > 1) clMarca(&m, fitPesada(i) ? "Escolha automática" : "Melhor para esta TV", 1);
  if (fitPesada(i)) clMarca(&m, "Acima da conexão", 0);
  if (falhou) {
    char t[80];
    snprintf(t, sizeof t, i18n(fontesmortas_tipo(s) == FM_FORA_CACHE ? "fora do cache há %d min" : "falhou há %d min"), (int)(stream_vod_falhou_ha(i) / 60));
    clMarca(&m, t, 0);
  }
  if (s->foraCache && !cacheConfirmado(s) && !(falhou && fontesmortas_tipo(s) == FM_FORA_CACHE)) clMarca(&m, "Fora do cache", 0);
  if (fontecanais_enganosa(s)) clMarca(&m, "Áudio estéreo", 0);
  if (sus & SUS_CAM) clMarca(&m, "CAM", 0);
  if (sus & SUS_AMOSTRA) clMarca(&m, "Amostra", 0);
  if (sus & SUS_TITULO) clMarca(&m, "Outro título?", 0);
}
// The right end of the first line: size, and before it where it comes from. Returns how wide it is.
static float clDireita(const Stream *s, float tr, float y, int sel, float a) {
  char t[160], gb[24] = "";
  float x = tr;
  const int c = sel ? 235 : 184;
  if (s->tamanhoMB && !ajustes_fonte_texto_addon()) {
    TxtLinha l;
    snprintf(gb, sizeof gb, s->tamanhoMB >= 102400 ? "%.0f" : "%.1f", s->tamanhoMB / 1024.0); plrui_decimal(gb);
    snprintf(t, sizeof t, "%s GB", gb);
    l = txt_linha_crua(TXT_R_CORPO_B, t, 255, 255, 253, 255);
    x -= l.w;
    txt_desenhar_tom(l, x, y, sel ? 1.0f : .86f, sel ? 1.0f : .86f, sel ? 1.0f : .86f, a);
    x -= 26.0f;
  }
  legendaProvedor(s, t, sizeof t, nProvedores > 2 && filtro <= 0);
  if (t[0]) {
    TxtLinha l = txt_linha_corta(TXT_R_APOIO, t, c, c, c, 255, clTextoW() * .36f);
    x -= l.w;
    txt_desenhar_alpha(l, x, y + 4.0f, a);
    // The Info key opens the details: said on the row in focus only, in a place of its own.
    x -= 34.0f;
    if (sel) gfx_icone((GfxRect){ x, y + 6.0f, 24, 24 }, "aj_info", .85f, .85f, .85f, a);
  }
  return tr - x;
}
static void clTitulo(int i, const Stream *s, float x, float y, float w, int sel, float a) {
  char nome[160], ep[64] = "";
  const int apagada = s->naoVideo || stream_vod_falhou_ha(i) >= 0;
  const float t = apagada ? (sel ? .72f : .55f) : sel ? 1.0f : .88f;
  const float cache = desenharCache(s, x, y + 3.0f, a * (sel ? 1.0f : .85f));
  float aNome = 1.0f, aLogo = 0.0f, fim;
  if (ajustes_fonte_texto_addon() && strcmp(textoAddonDa(i)->titulo, clArq(i)->todo)) snprintf(nome, sizeof nome, "%s", textoAddonDa(i)->titulo);
  else tituloConteudo(s, nome, sizeof nome, ep, sizeof ep);
  x += cache; w -= cache;
  TxtLinha l = txt_linha_corta_crua(TXT_R_CORPO_B, nome, 255, 255, 253, 255, w);
  // The logo of the title in the place of its name, when that is what the text of the sources is set to.
  const CatItem *ci = ajustes_fonte_texto_logo() && itemFolha >= 0 ? cat_item(itemFolha) : NULL;
  const char *lu = ci ? logotitulo_url(ci, FOLHA_LOGO_W) : NULL;
  const GLuint lt = lu ? tex_obter_larg_qualquer(lu, FOLHA_LOGO_W) : 0;
  const float la = lt ? tex_aspecto(lu) : 0.0f;
  if (ci) logotitulo_passo(ci, lu, FOLHA_LOGO_W, la > .01f, &aNome, &aLogo);
  if (aNome > 0.0f) txt_desenhar_tom(l, x, y, t, t, t, a * aNome);
  fim = x + l.w;
  if (la > .01f) {
    float lh = FOLHA_LOGO_H, lw = lh * la;
    if (lw > FOLHA_LOGO_W) { lw = FOLHA_LOGO_W; lh = lw / la; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ x, floorf(y + (36.0f - lh) * .5f), lw, lh }, lt, tex_marca_escura(lu) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a * t * aLogo);
    fim = x + lw;
  }
  if (ep[0]) {
    const int c = sel ? 225 : 184;
    TxtLinha e = txt_linha_crua(TXT_R_APOIO, ep, c, c, c, 255);
    if (fim + 16.0f + e.w <= x + w) txt_desenhar_alpha(e, fim + 16.0f, y + 4.0f, a * fminf(1.0f, aNome + aLogo));
  }
}
static void clAddon(int i, float x, float y, float w, int sel, float a) {
  const TextoAddon *t = textoAddonDa(i);
  for (int k = 0; k < t->nl; k++) {
    const LinhaAddon *L = &t->linhas[k];
    if (clRepete(i, L)) continue;
    const int c = sel ? 225 : 184;
    float px = x;
    for (int p = 0; p < L->n && x + w - px > 34.0f; p++) {
      if (L->ic[p]) { gfx_icone((GfxRect){ px, y + 3.0f, 24, 24 }, L->ic[p], c / 255.0f, c / 255.0f, c / 255.0f, a); px += 32.0f; }
      if (L->tx[p][0] && x + w - px > 34.0f) {
        TxtLinha l = txt_linha_corta_crua(TXT_R_APOIO, L->tx[p], c, c, c, 255, x + w - px);
        txt_desenhar_alpha(l, px, y, a);
        px += l.w + 20.0f;
      }
    }
    y += CL_ARQ;
  }
}
// "4K · HDR10", then the badges: the pack of the person when there is one, the app's own otherwise.
static void clSelos(const Stream *s, float x, float y, float w, int sel, float a) {
  char rs[16], fx[16], q[40];
  int hdr;
  const float t = sel ? 1.0f : .80f, fim = x + w, h = CL_SELO_H;
  const char *id = idiomaDa(s), *outros[3] = { NULL, NULL, NULL };
  float lw = 0;
  rotuloQualidade(s, rs, sizeof rs, fx, sizeof fx, &hdr);
  snprintf(q, sizeof q, "%s · %s", rs, fx);
  TxtLinha l = txt_linha_crua(TXT_R_APOIO_B, q, 255, 255, 253, 255);
  txt_desenhar_tom(l, x, y + (h - l.h) * .5f, sel ? 1.0f : .88f, sel ? 1.0f : .88f, sel ? 1.0f : .88f, a);
  x += l.w + 26.0f;
  if (!strcmp(containerDa(s), "MP4")) outros[0] = "MP4";
  if (id && !clTemAudio(s, 0)) outros[1] = id;      // the declared languages are on their own line
  if (s->naoVideo) outros[2] = "Não é vídeo";
  float reserva = 0;
  for (int k = 0; k < 3; k++) if (outros[k]) reserva += (float)txt_linha(TXT_R_APOIO_B, outros[k], 255, 255, 253, 255).w + 20.0f;
  const float cabe = fim - x - reserva;
  if (selosPacoteVisiveis((Stream *)s)) lw = desenharSelosPacote(s, x, y, cabe, h, a * (sel ? 1.0f : .9f), t, 1);
  else {
    const uint64_t logos = logosDa(s, 0);
    if (logos) lw = ajustes_selos_coloridos() ? badges_desenhar_selos(logos, x, y, cabe, h, a * (sel ? 1.0f : .9f)) : badges_desenhar_tom(logos, x, y, cabe, h, t, t, t, a);
  }
  if (lw > 0) x += lw + 20.0f;
  for (int k = 0; k < 3; k++) if (outros[k]) {
    l = txt_linha(TXT_R_APOIO_B, outros[k], 255, 255, 253, 255);
    if (x + l.w > fim) break;
    txt_desenhar_tom(l, x, y + (h - l.h) * .5f, t, t, t, a);
    x += l.w + 20.0f;
  }
}
static void clLinhaDensa(int i, float tx, float tr, float y, int sel, int automatica, int melhor, float a) {
  const Stream *s = &lista[i];
  const ArqClassico *q = clArq(i);
  const int apagada = s->naoVideo || stream_vod_falhou_ha(i) >= 0, c = sel ? 235 : 184;
  const float k = apagada ? (sel ? .72f : .55f) : sel ? 1.0f : .88f;
  char t[160], ep[64] = "";
  float fim = tr;
  y += CL_D_PAD;
  if (temMarca(i, automatica)) { clMarcas(i, automatica, melhor, tx, tr, y, a); y += CL_MARCA; }
  if (s->tamanhoMB) {
    char gb[24];
    TxtLinha l;
    snprintf(gb, sizeof gb, s->tamanhoMB >= 102400 ? "%.0f" : "%.1f", s->tamanhoMB / 1024.0); plrui_decimal(gb);
    snprintf(t, sizeof t, "%s GB", gb);
    l = txt_linha_crua(TXT_R_APOIO_B, t, 255, 255, 253, 255);
    fim -= l.w;
    txt_desenhar_tom(l, fim, y, k, k, k, a);
    fim -= 24.0f;
  }
  if (!q->todo[0]) tituloConteudo(s, t, sizeof t, ep, sizeof ep);   // no file name declared: what there is
  txt_desenhar_tom(txt_linha_corta_crua(TXT_R_APOIO_B, q->todo[0] ? q->todo : t, 255, 255, 253, 255, fim - tx), tx, y, k, k, k, a);
  y += CL_D_LIN;
  if (ajustes_fonte_texto_addon()) { clAddon(i, tx, y, tr - tx, sel, a); return; }
  { const float cache = desenharCache(s, tx, y + 1.0f, a * (sel ? 1.0f : .85f));
    fim = tr;
    if (cacheConfirmado(s)) snprintf(t, sizeof t, "%s", nProvedores > 2 && filtro <= 0 ? s->provedor : "");   // the bolt says it is ready
    else legendaProvedor(s, t, sizeof t, nProvedores > 2 && filtro <= 0);
    if (t[0]) {
      TxtLinha l = txt_linha_corta(TXT_R_APOIO, t, c, c, c, 255, clTextoW() * .34f);
      fim -= l.w;
      txt_desenhar_alpha(l, fim, y, a);
      fim -= 34.0f;
      if (sel) gfx_icone((GfxRect){ fim, y + 2.0f, 24, 24 }, "aj_info", .85f, .85f, .85f, a);
      fim -= 16.0f;
    }
    clSelos(s, tx + cache, y, fim - tx - cache, sel, a); }
}
static void clLinha(int i, float tx, float tr, float y, int sel, int automatica, int melhor, float a) {
  if (clDensa()) { clLinhaDensa(i, tx, tr, y, sel, automatica, melhor, a); return; }
  const Stream *s = &lista[i];
  const ArqClassico *q = clArq(i);
  const int c = sel ? 235 : 190;
  y += CL_PAD;
  if (temMarca(i, automatica)) { clMarcas(i, automatica, melhor, tx, tr, y, a); y += CL_MARCA; }
  clTitulo(i, s, tx, y, tr - tx - clDireita(s, tr, y, sel, a) - 20.0f, sel, a);
  y += CL_TIT;
  for (int k = 0; k < q->nl; k++, y += CL_ARQ) txt_desenhar_alpha(txt_linha_corta_crua(TXT_R_APOIO, q->l[k], c, c, c, 255, tr - tx + 6.0f), tx, y, a);
  if (ajustes_fonte_texto_addon()) { clAddon(i, tx, y, tr - tx, sel, a); y += clAddonLinhas(i) * CL_ARQ; }
  else { clSelos(s, tx, y + 6.0f, tr - tx, sel, a); y += CL_SELOS; }
  { char idiomas[1024], t[1200];
    float x = tx;
    const int f = sel ? 215 : 170;
    if (q->grupo[0]) {
      TxtLinha l = txt_linha_corta(TXT_R_APOIO, "Grupo de lançamento", f, f, f, 255, (tr - tx) * .45f);
      txt_desenhar_alpha(l, x, y, a); x += l.w + 10.0f;
      l = txt_linha_corta_crua(TXT_R_APOIO_B, q->grupo, 255, 255, 253, 255, (tr - tx) * .3f);
      txt_desenhar_tom(l, x, y, sel ? 1.0f : .88f, sel ? 1.0f : .88f, sel ? 1.0f : .88f, a); x += l.w + 30.0f;
    }
    if (clTemAudio(s, 0)) {
      stream_faixas_texto(s, 0, idiomas, sizeof idiomas);
      snprintf(t, sizeof t, "%s: %s", i18n("Áudio"), idiomas);
      txt_desenhar_alpha(txt_linha_corta_crua(TXT_R_APOIO, t, f, f, f, 255, tr - x), x, y, a);
    }
    if (q->grupo[0] || x > tx || clTemAudio(s, 0)) y += CL_FAIXA;
    if (clTemAudio(s, 1)) {
      stream_faixas_texto(s, 1, idiomas, sizeof idiomas);
      snprintf(t, sizeof t, "%s: %s", i18n("Legendas"), idiomas);
      txt_desenhar_alpha(txt_linha_corta_crua(TXT_R_APOIO, t, f, f, f, 255, tr - tx), tx, y, a);
    } }
}
