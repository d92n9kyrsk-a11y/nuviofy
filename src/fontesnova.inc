// Casa (2026-12-27): THE NEW SOURCES SCREEN (designs approved by the owner on 27/12: the list of the eighth round, the look
// "in boxes" of the eleventh). Films and episodes on
// the TV, from the title page and inside the player; live channels and phones keep the sheet of streams.c. Part of
// streams.c (included there): it needs the list, the notes and the panels of that file. What a source is worth, the
// filters and the order live in fontelista.c; here there is only what fills it, the keys and the drawing.
// Everything is laid out in REAL px on 1920x1080 (ESCALA_REAL): the sizes are the ones of the approved images.
#include "fontelista.h"
#include "dados.h"
#include "perfis.h"

enum { FN_Z_FILTROS, FN_Z_LISTA, FN_Z_ORDEM };
// What the right side shows: the list, which filter to take off, where to watch, nothing found, still looking.
enum { FN_M_LISTA, FN_M_TIRA, FN_M_ONDE, FN_M_SEM, FN_M_BUSCA };
enum { FN_AC_VALOR, FN_AC_ONDE, FN_AC_BUSCAR, FN_AC_FONTE, FN_AC_SDR };
#define FN_BARS 7            // six filters and "Clear"
#define FN_POP_ORDEM 6
#define FN_VOZES 132         // every add-on of the table, "all" and "Where to watch"
#define FN_POP_VIS 9         // rows of a window before it scrolls
#define FN_X 776.0f          // the list
#define FN_W 1048.0f
// Casa (2026-12-29): Reddit JuniorEmergency7687, "see the screen fill up with more sources". Compact (Settings, Source list): the
// same page and the same panel with lower rows and smaller words, and every row says more of the file. Read when the list opens
// (stream_folha_abrir), never while it is on the screen. Only the rows of the sources: the windows and the other lists stay.
static int fnDenso;
#define FN_LISTA_Y (fnDenso ? 450.0f : 532.0f)     // where the rows scroll: from here down
#define FN_PASSO 96.0f        // the rows of the other lists
#define FN_LINHA_H 88.0f
#define FN_L_PASSO (fnDenso ? 62.0f : FN_PASSO)    // the rows of the sources
#define FN_L_H (fnDenso ? 56.0f : FN_LINHA_H)
#define FN_L_RAIO (fnDenso ? 20.0f : 28.0f)
#define FN_L_TIT (fnDenso ? TXT_FN_33B : TXT_FN_38B)
#define FN_MELHOR_H (fnDenso ? 112.0f : 172.0f)
#define FN_CONTA_Y (fnDenso ? 412.0f : 490.0f)     // the middle of "28 other versions" and of the order
#define FN_ORDEM_H (fnDenso ? 56.0f : 68.0f)
#define PN_PASSO 120.0f        // the same inside the panel beside the film (fontespainel.inc)
#define PN_LINHA_H 112.0f
#define PN_L_PASSO (fnDenso ? 84.0f : PN_PASSO)
#define PN_L_H (fnDenso ? 76.0f : PN_LINHA_H)
#define PN_FICHA_H (fnDenso ? 208.0f : 256.0f)
// The colours of the approved images, one name each.
#define FN_COR_FUNDO 0.027f, 0.039f, 0.071f      // 070A12
#define FN_COR_TINTA 0.0145f, 0.0215f, 0.043f    // over the blurred art
#define FN_COR_VEU   0.020f, 0.027f, 0.055f      // over the page, under a window
#define FN_COR_POP   0.094f, 0.075f, 0.078f      // 181314
#define FN_COR_BRANCO 1.0f, 1.0f, 1.0f
#define FN_COR_SIM   0.482f, 0.890f, 0.612f      // 7BE39C, the tick
#define FN_COR_NAO   1.0f, 0.749f, 0.451f        // FFBF73, the "!"
#define FN_COR_CONTA 195, 200, 210               // C3C8D2
#define FN_COR_NOTA  196, 198, 203               // C4C6CB
#define FN_TROCOU_MS 600     // an OK pressed this soon after the page changed by itself was for what was there before
#define FN_VAZIO_MS 400      // the searches are over but the list may be one frame behind

typedef struct { char t[96]; int valor, conta, acao; } FnVoz;
static struct {
  int zona, bar, row, pop, popF, popN, popDes, ord, onde, perdeu;
  int pag, ficha;           // panel: the page of the filters is open; the card on top one was on last
  int pronta;               // the rows have been shown: from here on none of them moves (see fnDecidir)
  float espera, recarga;    // seconds since the first source; "Search again" still has to start
  int f[FL_F_N];
  float rol, velRol, popRol, popVel, redeA;   // redeA: how much the sentence of the connection is there
  unsigned versao;
  int ondeN, modo;
  int ondeAdd, ondeRow;     // where "Where to watch" was opened from: Back returns there
  uint64_t ondeSel;
  Uint32 vazioDesde;
  Uint32 trocou;            // when the rows took the place of the buttons on their own (fnRefazer)
  GfxJanela jan;
  FnVoz voz[FN_VOZES];
} nova;
static FlVoz *fnV;
static uint64_t *fnImp, *fnImpLin;      // fingerprint of each voice, and of each row as it was
static int *fnOrdem, *fnGrupo, *fnGrupoAnt, *fnVelha;
static char (*fnRel)[32];               // release group of each voice
static signed char *fnDif, *fnDifVoz;   // what a row says more than its twins (FN_D_*), by row and by voice
static float *fnY;
static int fnN, fnCap, fnLin, fnFixa = -1, fnTocando;
static uint64_t fnMelhorImp;
static unsigned fnGer;                  // the list the rows were made from, and how long it was
static int fnDeN;
static char fnLing[FL_LINGUAS][16], fnPref[16];
static int fnLingN, fnTemPref;
// Casa (2026-12-28): the panel beside the film (fnPainel, streams.c) has one or two cards on top instead of the best one alone:
// row 1 is then the version playing. fnFora: it is there although the filters leave it out, so it is not counted.
static int fnFichas = 1, fnFora;
static uint64_t fnUsoImp;               // the version playing, to notice when it changes under the open panel
// The add-ons of the sheet, with a number of their own. The columns of the old sheet (provedores[]) are renumbered when
// an add-on fails or answers with nothing, and there are only 12: a filter kept as a column ended up on another add-on.
#define FN_ADDONS 126        // FlVoz.addon is a signed char, 127 is "the others" in fontelista.c
static struct { char nome[96], chave[FONTEFALHA_CHAVE]; int ordem, espera, capo; } fnAdd[FN_ADDONS];   // espera: some source of it may have to be downloaded first
static int fnAddN;
static char fnArte[512], fnArteBase[512];   // the picture on the left (of the episode), and the one of the title
static char fnAlvoPag[64];                  // the target the header and the picture were made for
static int fnEpT, fnEpE;                    // season and episode of the header, 0 = a film

// ---------------------------------------------------------------- the words
static const char *const FN_QUAL[FL_Q_N] = { "4K Dolby Vision", "4K HDR", "4K", "1080p", "720p", "SD", "Qualidade não informada" };
static const char *const FN_AUD[FL_A_N] = { "Dolby Atmos", "DTS:X", "Dolby TrueHD", "DTS-HD", "FLAC", "Dolby Digital+", "DTS",
  "Dolby Digital", "AAC", "Opus", "Surround 5.1", "Estéreo", "Não informado" };
static const char *const FN_ORD[FL_ORD_N] = { "Qualidade", "Maiores primeiro", "Menores primeiro", "Idioma", "Áudio", "Fonte" };
static const char *const FN_TIT[FL_T_N] = {
  "Você está assistindo a esta", "A melhor para você", "A melhor entre estas", "A melhor que há", "Parece ser outro filme",
  "É só uma amostra", "Filmada no cinema", "Melhor escolher outra", "Linda, mas pesada", "Só em %s",
  "Boa, mas precisa baixar antes", "Boa, mas em estéreo", "Boa, mas pouco compartilhada", "Nesta TV ela rende menos",
  "Versão estendida", "Em IMAX", "Como a melhor, só em %s", "Mesma qualidade, idioma não informado",
  "Como a melhor, mais leve", "Como a melhor, mais pesada", "Mesma qualidade", "Mesmo 4K, sem Dolby Vision",
  "Mesmo 4K, com Dolby Vision", "Mesmo 4K, sem HDR", "Mesmo 4K, com HDR", "Menos detalhes, mais leve",
  "Menos detalhes, arquivo maior", "Menos detalhes", "Mais detalhes, idioma não informado", "Mais detalhes, mais leve",
  "Mais detalhes, arquivo maior", "Mais detalhes", "Mais leve", "Mais pesada", "Outra versão" };
// The four places on the left, one text for each case of fl_quadro.
// Casa (2026-12-29, the owner: "what does that line of the connection mean?", "as understandable as possible"): what will
// happen, not how much of the line it takes. No bar, no share, no Mbps. Nothing known = nothing written.
static const char *const FN_REDE[4] = { NULL, "Roda sem travar", "Pode travar de vez em quando", "Pesada demais para a sua conexão" };
static const char *const FN_TV[FL_TV_N] = { "Não funciona nesta TV", "Cores erradas nesta TV", "A sua TV não tem HDR",
  "Você vê em Dolby Vision", "A sua TV mostra em HDR", "Em Dolby Vision", "Qualidade não informada", "Você vê em %s HDR",
  "Em %s HDR", "Você vê em %s", "Você vê em %s" };
static const char *const FN_INICIO[5] = { "Não abriu", "Precisa baixar", "Início lento", "Começa na hora", "Talvez precise baixar" };

// Name of a language inside a sentence: the Romance languages write it with a small letter.
// Casa (2026-12-27): first letter to lower case, for the alphabets of the 30 tables (Latin with accents, Cyrillic).
static void fnMinuscola(char *s) {
  unsigned char *u = (unsigned char *)s;
  const int c = u[0], d = c ? u[1] : 0;
  if (c >= 'A' && c <= 'Z') u[0] = (unsigned char)(c + 32);
  else if (c == 0xC3 && d >= 0x80 && d <= 0x9E && d != 0x97) u[1] = (unsigned char)(d + 0x20);
  else if ((c == 0xC4 && d >= 0x80 && d <= 0xB7) || (c == 0xC5 && d >= 0x8A && d <= 0xB7)) u[1] = (unsigned char)(d | 1);
  else if ((c == 0xC4 && d >= 0xB9 && d <= 0xBD && (d & 1)) || (c == 0xC5 && ((d >= 0x81 && d <= 0x87) || (d >= 0xB9 && d <= 0xBD)) && (d & 1)))
    u[1] = (unsigned char)(d + 1);
  else if (c == 0xD0 && d >= 0x80 && d <= 0x8F) { u[0] = 0xD1; u[1] = (unsigned char)(d + 0x10); }
  else if (c == 0xD0 && d >= 0x90 && d <= 0x9F) u[1] = (unsigned char)(d + 0x20);
  else if (c == 0xD0 && d >= 0xA0 && d <= 0xAF) { u[0] = 0xD1; u[1] = (unsigned char)(d - 0x20); }
}
static int fnIdiomaEm(const char *lista) { return strstr(lista, idioma_iso(ajustes_idioma())) != NULL; }
// `meio`: inside a sentence. English, German, Dutch, Turkish, Greek, Indonesian and Vietnamese keep the capital there.
static void fnNomeLing(const char *cod, int meio, char *out, size_t tam) {
  snprintf(out, tam, "%s", cod && cod[0] ? i18n(ling_nome(cod)) : "");
  if (meio && !fnIdiomaEm("en de nl tr el id vi")) fnMinuscola(out);
}
static int fnBits(uint32_t l, int *b, int max) {
  int k = 0;
  for (int i = 0; i < fnLingN; i++) if (l & FL_BIT(i)) { if (k < max) b[k] = i; k++; }
  return k;
}
// "Italian", "Italian and English", "Italian, English and French", "Italian, English and 2 more".
static void fnTextoLing(uint32_t l, char *out, size_t tam) {
  int b[3], k = fnBits(l, b, 3);
  char n0[48], n1[48], n2[48], dois[112];
  if (!k) { snprintf(out, tam, "%s", i18n("Idioma não informado")); return; }
  fnNomeLing(fnLing[b[0]], 0, n0, sizeof n0);
  if (k == 1) { snprintf(out, tam, "%s", n0); return; }
  fnNomeLing(fnLing[b[1]], 1, n1, sizeof n1);
  if (k == 2) { snprintf(out, tam, i18n("%s e %s"), n0, n1); return; }
  snprintf(dois, sizeof dois, "%s, %s", n0, n1);
  if (k == 3) { fnNomeLing(fnLing[b[2]], 1, n2, sizeof n2); snprintf(out, tam, i18n("%s e %s"), dois, n2); }
  else snprintf(out, tam, i18n("%s e mais %d"), dois, k - 2);
}
// Casa (2026-12-29): one size for the lines side by side. A text is "whole" at its size, or a hair under it; past FN_CABE_MIN
// it would lose its end.
#define FN_CABE_MIN 0.72f
static int fnInteira(TxtEstilo e, const char *s, float maxW) { return txt_largura(e, s) * 0.92f <= maxW; }
// The same for a column: three languages and more shorten to "Italian and 3 more" when the names do not fit.
static void fnTextoLingCol(uint32_t l, TxtEstilo e, float maxW, char *out, size_t tam) {
  int b[3];
  const int k = fnBits(l, b, 3);
  char n0[48];
  fnTextoLing(l, out, tam);
  if (k == 2 && txt_largura_fixa(e, out) > maxW) {              // "English, Spanish": both names, before giving up on one
    char n1[48];
    fnNomeLing(fnLing[b[0]], 0, n0, sizeof n0); fnNomeLing(fnLing[b[1]], 1, n1, sizeof n1);
    snprintf(out, tam, "%s, %s", n0, n1);
    if (!fnInteira(e, out, maxW)) snprintf(out, tam, "%s +1", n0);
    return;
  }
  if (k < 3 || txt_largura_fixa(e, out) <= maxW) return;
  fnNomeLing(fnLing[b[0]], 0, n0, sizeof n0);
  snprintf(out, tam, i18n("%s e mais %d"), n0, k - 1);
}
static void fnTextoFonte(int addon, char *out, size_t tam) {
  out[0] = 0;
  if (addon >= 0 && addon < fnAddN) nv_limpar_texto(fnAdd[addon].nome, out, tam, NV_LIMPA_UMA_LINHA);
}
static void fnTextoGrupo(int g, uint32_t l, char *out, size_t tam) {
  int b[3], k;
  out[0] = 0;
  if (g == FL_G_ULTIMA) snprintf(out, tam, "%s", i18n(fnTocando && !fnPainel ? "Você está assistindo a esta" : "A última que você escolheu"));
  else if (g == FL_G_EVITAR) snprintf(out, tam, "%s", i18n("Melhor evitar"));
  else if (g == FL_G_NADA) snprintf(out, tam, "%s", i18n("Outras"));   // by weight, below "The last one you chose": the rest is not part of it
  else if (g >= FL_G_LINGUA) {
    k = fnBits(l, b, 3);
    if (k > 1 && !(l & 1)) snprintf(out, tam, "%s", i18n("Outros idiomas"));
    else if (k > 2) { char n0[48]; fnNomeLing(fnLing[0], 0, n0, sizeof n0); snprintf(out, tam, i18n("%s e outros idiomas"), n0); }
    else fnTextoLing(l, out, tam);
  }
  else if (g >= FL_G_ADDON) {
    fnTextoFonte(g - FL_G_ADDON, out, tam);
    if (!out[0]) snprintf(out, tam, "%s", i18n("Outros"));
  }
  else if (g >= FL_G_AUDIO) snprintf(out, tam, "%s", i18n(g - FL_G_AUDIO == FL_A_NADA ? "Áudio não informado" : FN_AUD[g - FL_G_AUDIO]));
  else if (g >= FL_G_QUAL) snprintf(out, tam, "%s", i18n(FN_QUAL[g - FL_G_QUAL]));
}
static void fnTextoGB(int mb, char *out, size_t tam) {
  out[0] = 0;
  if (mb <= 0) return;
  snprintf(out, tam, mb >= 102400 ? "%.0f" : "%.1f", mb / 1024.0);
  plrui_decimal(out);
  { size_t k = strlen(out); snprintf(out + k, tam - k, " GB"); }
}
// The audio of a source: its format, and "5.1" when the add-on says that too ("AAC 5.1").
static int fnSurround(const FlVoz *v) { return v->audio >= FL_A_TRUEHD && v->audio <= FL_A_AAC && (v->sons & FL_BIT(FL_A_SURR)); }
static void fnTextoAudio(const FlVoz *v, char *out, size_t tam) {
  out[0] = 0;
  if (v->audio != FL_A_NADA) snprintf(out, tam, "%s%s", i18n(FN_AUD[v->audio]), fnSurround(v) ? " 5.1" : "");
}
// The middle column under a quality title. Never blank: the audio, else where the file comes from, else its codec, else who
// found it. fnCentro says the same as a number, to tell the twins without writing any text.
static int fnCentro(const FlVoz *v) {
  return v->audio != FL_A_NADA ? 1000 + v->audio * 2 + fnSurround(v) : v->origem >= 0 ? 2000 + v->origem :
         v->codec >= 0 ? 3000 + v->codec : 4000 + v->addon;
}
static void fnTextoCentro(const FlVoz *v, char *out, size_t tam) {
  if (v->audio != FL_A_NADA) fnTextoAudio(v, out, tam);
  else if (v->origem >= 0) snprintf(out, tam, "%s", fontefiltro_opcao(FONTEFILTRO_QUALIDADE, v->origem));
  else if (v->codec >= 0) snprintf(out, tam, "%s", fontefiltro_opcao(FONTEFILTRO_ENCODE, v->codec));
  else fnTextoFonte(v->addon, out, tam);
}
static void fnTextoVersoes(int k, char *out, size_t tam) {
  if (k == 1) snprintf(out, tam, "%s", i18n("1 versão"));
  else snprintf(out, tam, i18n("%d versões"), k);
}

// ---------------------------------------------------------------- the data
static int fnReservar(int q) {
  int cap = fnCap ? fnCap : 64;
  if (q <= fnCap) return 1;
  while (cap < q) cap *= 2;
#define FN_CRESCE(p) do { void *r_ = realloc(p, sizeof *(p) * (size_t)cap); if (!r_) return 0; (p) = r_; } while (0)
  FN_CRESCE(fnV); FN_CRESCE(fnImp); FN_CRESCE(fnImpLin); FN_CRESCE(fnOrdem); FN_CRESCE(fnGrupo); FN_CRESCE(fnGrupoAnt);
  FN_CRESCE(fnVelha); FN_CRESCE(fnY); FN_CRESCE(fnRel); FN_CRESCE(fnDif); FN_CRESCE(fnDifVoz);
#undef FN_CRESCE
  fnCap = cap;
  return 1;
}
// The same source in two versions of the list, as a number: the rows are remembered by it. A torrent gets its link while
// the screen is open (the automatic choice resolves it), so there the hash of the file stands for the link.
static uint64_t fnHash(const Stream *s) {
  uint64_t h = 1469598103934665603ull;
  const char *campo[5] = { s->addonChave[0] ? s->addonChave : s->provedor, s->infoHash[0] ? "" : s->url, s->infoHash, s->rotulo, NULL };
  char num[24];
  snprintf(num, sizeof num, "%d", s->fileIdx);
  campo[4] = num;
  for (int k = 0; k < 5; k++) {
    for (const unsigned char *p = (const unsigned char *)campo[k]; *p; p++) h = (h ^ *p) * 1099511628211ull;
    h = (h ^ 0xffu) * 1099511628211ull;
  }
  return h ? h : 1;
}
static void fnPreferencia(void) {
  const char *a = ling_audio(), *p;
  const int tem = a[0] && a[0] != '*' && a[0] != '~' && strcasecmp(a, "none") && strcasecmp(a, "original");
  fnTemPref = tem && ajustes_fonte_idioma_audio();   // with the setting off the language decides nothing, the label included
  p = tem ? a : idiomaPreferidoFonte();
  if (p[0] == '*' || p[0] == '~' || !strcasecmp(p, "none") || !strcasecmp(p, "original")) p = "";
  if (!p[0]) p = idioma_iso(ajustes_idioma());   // nothing asked for: the language of the app is only the one named first
  if (strcmp(p, fnPref) || !fnLingN) {      // the bits belong to this preference: another one starts the table again
    snprintf(fnPref, sizeof fnPref, "%s", p);
    memset(fnLing, 0, sizeof fnLing);
    snprintf(fnLing[0], sizeof fnLing[0], "%s", fnPref);
    fnLingN = 1;
    nova.f[FL_F_LINGUA] = 0;
  }
}
// Casa (2026-12-27): the two Spanish and the one that does not say are three names in the list. With a preference for plain
// "Spanish" they are all the preferred one, and with Spain a plain "Spanish" is it too (fontenota.c, espanhois).
static uint32_t fnBitLing(const char *cod) {
  if (!cod || !cod[0]) return 0;
  if (fnPref[0] && ling_casa(cod, fnPref)) {
    const int v = ling_variante_nota(cod, fnPref);
    if (v == 0 || v == 3 || (v == 2 && ling_variante(fnPref) == 'E')) return 1;
  }
  for (int b = 1; b < fnLingN; b++) if (ling_casa(cod, fnLing[b]) && ling_variante(cod) == ling_variante(fnLing[b])) return FL_BIT(b);
  if (fnLingN >= FL_LINGUAS) return 0;
  snprintf(fnLing[fnLingN], sizeof fnLing[0], "%s", cod);
  return FL_BIT(fnLingN++);
}
// The languages of fontefiltro.c, in the order of its bits.
static const char *const FN_LING_NOME[13] = { "en", "hi", "it", "es", "fr", "de", "pt", "pl", "cs", "es-419", "ja", "ko", "zh" };
static uint32_t fnBitsNome(uint32_t nome) {
  uint32_t l = 0;
  for (int b = 0; b < 13; b++) if (nome & (1u << b)) l |= fnBitLing(FN_LING_NOME[b]);
  return l;
}
// Languages of the audio: what the add-on declares and what the name of the release says. An add-on often declares only
// the one it was asked for ("🇮🇹" on "iTA-ENG").
static uint32_t fnLinguasDe(const Stream *s, const FonteFiltroDados *d, int pedido) {
  const char *p = s->audioIdiomas, *fim = p + strnlen(p, sizeof s->audioIdiomas);
  uint32_t l = 0;
  while (p < fim) {
    const char *f = memchr(p, ',', (size_t)(fim - p)), *ate = f ? f : fim, *cod;
    char raw[sizeof s->audioIdiomas + 1], codigo[32];
    size_t len;
    while (p < ate && isspace((unsigned char)*p)) p++;
    while (ate > p && isspace((unsigned char)ate[-1])) ate--;
    len = (size_t)(ate - p);
    memcpy(raw, p, len); raw[len] = 0;
    if (faixaIdiomaInformado(raw, len)) {
      cod = faixaIdiomaDoNome(raw);
      if (!cod && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      l |= fnBitLing(cod);
    }
    p = f ? f + 1 : fim;
  }
  if (!l) l = fnBitsNome((uint32_t)d->tela[FONTEFILTRO_LINGUAS]);
  l |= fnBitsNome(d->linguasNome);
  // Casa (2026-12-28): the add-on says only "Spanish" and the name says which one: one language, not two.
  for (int b = 1; b < fnLingN; b++) if ((l & FL_BIT(b)) && ling_casa(fnLing[b], "es") && !ling_variante(fnLing[b]))
    for (int o = 0; o < fnLingN; o++) if ((l & FL_BIT(o)) && ling_variante(fnLing[o])) { l &= ~FL_BIT(b); break; }
  if (pedido == FN_PEDIDO_CERTO) l |= 1;    // the rule of the automatic choice has the last word on the preferred one
  else if (pedido == FN_PEDIDO_OUTRO) l &= ~1u;
  return l;
}
// Casa (2026-12-27): two installs of one add-on, whose names differ only by an emoji (IlCorsaroViola), read the same here:
// they are one source for the person. The first of them (`capo`) stands for all; `espera` stays of each one.
static void fnAcharCapo(int k) {
  char a[96], b[96];
  fnAdd[k].capo = k;
  fnTextoFonte(k, a, sizeof a);
  for (int j = 0; j < k && a[0]; j++) { fnTextoFonte(j, b, sizeof b); if (!strcasecmp(a, b)) { fnAdd[k].capo = j; return; } }
}
static int fnAddonDe(int i) {
  const Stream *s = &lista[i];
  for (int k = 0; k < fnAddN; k++)
    if (s->addonChave[0] || fnAdd[k].chave[0] ? !strcmp(s->addonChave, fnAdd[k].chave) : !strcmp(s->provedor, fnAdd[k].nome)) return k;
  if (fnAddN >= FN_ADDONS) return -1;
  snprintf(fnAdd[fnAddN].nome, sizeof fnAdd[0].nome, "%s", s->provedor);
  snprintf(fnAdd[fnAddN].chave, sizeof fnAdd[0].chave, "%s", s->addonChave);
  fnAdd[fnAddN].ordem = stream_ordem_addon(i); fnAdd[fnAddN].espera = 0;
  fnAddN++;
  fnAcharCapo(fnAddN - 1);
  return fnAddN - 1;
}
// The add-ons in the order the person gave them. Only when the rows are made from scratch: while they are kept, their
// groups are remembered by number and a new add-on just takes the next one.
static void fnOrdenarAddons(void) {
  int era = nova.f[FL_F_ADDON] - 1, onde = nova.ondeAdd - 1;
  for (int i = 0; i < n; i++) if (!ehInformativa(&lista[i])) fnAddonDe(i);
  for (int a = 1; a < fnAddN; a++)
    for (int b = a; b > 0 && fnAdd[b].ordem < fnAdd[b - 1].ordem; b--) {
      const __typeof__(fnAdd[0]) t = fnAdd[b]; fnAdd[b] = fnAdd[b - 1]; fnAdd[b - 1] = t;
      if (era == b) era = b - 1; else if (era == b - 1) era = b;
      if (onde == b) onde = b - 1; else if (onde == b - 1) onde = b;
    }
  for (int k = 0; k < fnAddN; k++) fnAcharCapo(k);
  nova.f[FL_F_ADDON] = (era >= 0 ? fnAdd[era].capo : era) + 1;
  nova.ondeAdd = (onde >= 0 ? fnAdd[onde].capo : onde) + 1;
}
// One choice of a category of fontefiltro.c; -1 = not said.
static int fnOpcao(const FonteFiltroDados *d, int cat) {
  const int ult = fontefiltro_opcoes_n(cat) - 1;
  for (int k = 0; k < ult; k++) if (d->tela[cat] & fontefiltro_bit(cat, k)) return k;
  return -1;
}
// The marks of an add-on that speaks of torrents: there a source without "ready" may have to be downloaded first.
static int fnPodeEsperar(const Stream *s) {
  return s->infoHash[0] || s->hashTorrent[0] || s->urlP2P || s->emCache || s->foraCache || s->cacheNegado || s->prontaDita || s->temSemeadores;
}
// Casa (2026-12-29): HOW IT WILL PLAY. Most add-ons write the weight in the text and give no exact bytes: with the line
// measured, 11 rows of 19 still said "not measured yet". For a sentence the written weight is enough (the add-ons round it to
// 1 %); streamfit and the automatic choice go on asking for the exact bytes. The measure of that very server comes first.
static void fnPesoNaRede(int i, FlVoz *v) {
  const Stream *s = &lista[i];
  const int meu = !strcmp(alvoLista, fitFotoAlvo);
  const double seg = !meu ? 0.0 : fitFotoSeg >= 1 ? fitFotoSeg : fitFotoAprox;
  const double bytes = s->tamanhoBytes ? (double)s->tamanhoBytes : (double)v->mb * 1048576.0;
  v->rede = FL_R_NADA;
  if (i < fitN && fitClasses && fitResultados) {
    const StreamfitResultado *f = &fitResultados[i];
    if (fitPesada(i)) { v->rede = FL_R_PESADA; return; }
    if (f->razao == SF_BITRATE_ESTIMADO) { v->rede = (unsigned char)fl_rede(f->necessarioKbps, f->otimoKbps, 0, 0); return; }
  }
  v->rede = (unsigned char)fl_rede(fl_pede(bytes, seg, v->qual), fitLinha.uteis, fitLinha.minimo, fitFotoSeg < 1);
}
static void fnVoz(int i, FlVoz *v, char rel[32]) {
  const Stream *s = &lista[i];
  const int r = grupoRes(s), res = r / 2, hdr = ehHdr(s), sus = suspeitaDe(i);
  const int add = fnAddonDe(i);
  // Casa (2026-12-27): a plain link of an add-on that never speaks of torrents (the sites of the plugins) starts at once.
  const int pronta = cacheConfirmado(s) || (s->prontaDita && !s->cacheNegado && !s->foraCache && !s->naoVideo) ||
                     (s->url[0] && add >= 0 && !fnAdd[add].espera && !fnPodeEsperar(s) && !s->naoVideo);
  const int morta = fontesmortas_tipo(s), enganosa = fontecanais_enganosa(s);
  const char *leg = ling_legenda();
  FonteFiltroDados d;
  FonteNota nt;
  unsigned c = 0, p = 0;
  memset(v, 0, sizeof *v);
  memset(&d, 0, sizeof d);
  stream_filtro_dados(s, &d);
  notaDe(s, &nt);
  v->id = i;
  v->gemea = s->gemea;
  v->mb = s->tamanhoMB > 0 ? (int)s->tamanhoMB : 0;
  v->hdr = hdr || s->dolbyVision;
  v->qual = res == 0 ? (s->dolbyVision ? FL_Q_4K_DV : hdr ? FL_Q_4K_HDR : FL_Q_4K) : res == 1 ? FL_Q_1080 : res == 2 ? FL_Q_720 :
            s->altura > 0 ? FL_Q_SD : FL_Q_NADA;
  v->sons = fl_sons(d.tela[FONTEFILTRO_AUDIO], d.tela[FONTEFILTRO_CANAIS], s->dolbyAtmos, enganosa, &v->audio);
  v->linguas = fnLinguasDe(s, &d, nt.pedido);
  v->incerta = fnTemPref && nt.pedido == FN_PEDIDO_INCERTO && !(v->linguas & 1);
  // Casa (2026-12-27): it says "Spanish", only not which one: that is not "language not informed".
  if (v->incerta && ling_variante(fnPref))
    for (int b = 1; b < fnLingN; b++) if ((v->linguas & FL_BIT(b)) && ling_casa(fnLing[b], fnPref)) v->incerta = 0;
  v->mp4 = s->mp4;
  v->addon = (signed char)(add >= 0 ? fnAdd[add].capo : add);
  v->dv = !s->dolbyVision ? FL_DV_NAO : perfil5(s) ? FL_DV_5 : perfil8(s) ? FL_DV_8 : FL_DV_SIM;
  v->hdr10p = badges_fonte_hdr_marca(s->badges) == FMT_HDR10P;
  v->origem = (signed char)fnOpcao(&d, FONTEFILTRO_QUALIDADE);
  v->codec = (signed char)fnOpcao(&d, FONTEFILTRO_ENCODE);
  if (v->qual == FL_Q_NADA && (d.tela[FONTEFILTRO_QUALIDADE] & fontefiltro_bit(FONTEFILTRO_QUALIDADE, 6))) v->qual = FL_Q_SD;   // a DVD has no other
  { size_t t = strnlen(d.grupoTela, 31); while (t && ((unsigned char)d.grupoTela[t] & 0xC0) == 0x80) t--; memcpy(rel, d.grupoTela, t); rel[t] = 0; }
  fnPesoNaRede(i, v);

  if (stream_vod_falhou_ha(i) >= 0 && morta != FM_FORA_CACHE) c |= FL_BIT(FL_C_FALHOU);
  if (excedeDecoder(s)) c |= FL_BIT(FL_C_FORMATO);
  if (sus & SUS_TITULO) c |= FL_BIT(FL_C_OUTRO);
  if (sus & SUS_AMOSTRA) c |= FL_BIT(FL_C_AMOSTRA);
  if (v->rede == FL_R_PESADA) c |= FL_BIT(FL_C_PESADA);
  if (sus & SUS_CAM) c |= FL_BIT(FL_C_CAM);
  if ((s->foraCache && !pronta) || morta == FM_FORA_CACHE || sabidaFora(s)) c |= FL_BIT(FL_C_BAIXAR);
  if (fnTemPref && nt.pedido == FN_PEDIDO_OUTRO) c |= FL_BIT(FL_C_IDIOMA);
  if (enganosa) c |= FL_BIT(FL_C_ESTEREO);
  if (s->infoHash[0] && !s->url[0] && s->temSemeadores && s->semeadores < 5) c |= FL_BIT(FL_C_POUCOS);
  v->contra = c;                             // fl_tv reads FL_C_FORMATO
  c = v->contra |= fl_tv_contra(fl_tv(v, telaHdr, telaDv, ajustes_fonte_hdr() == 2));

  v->ja = pronta && !(c & (FL_BIT(FL_C_FALHOU) | FL_BIT(FL_C_FORMATO) | FL_BIT(FL_C_BAIXAR)));
  if (fl_estendida(s->arquivo[0] ? s->arquivo : s->rotulo, nomeFolha)) p |= FL_BIT(FL_P_ESTENDIDA);
  if (s->badges & (badges_bit("v-imax") | badges_bit("v-imax-enhanced"))) p |= FL_BIT(FL_P_IMAX);
  if (leg[0] && strcasecmp(leg, "none") && s->legendaIdiomas[0]) {
    const char *q = s->legendaIdiomas, *fim = q + strnlen(q, sizeof s->legendaIdiomas);
    while (q < fim) {
      const char *f = memchr(q, ',', (size_t)(fim - q)), *ate = f ? f : fim, *cod;
      char raw[sizeof s->legendaIdiomas + 1], codigo[32];
      while (q < ate && isspace((unsigned char)*q)) q++;
      while (ate > q && isspace((unsigned char)ate[-1])) ate--;
      memcpy(raw, q, (size_t)(ate - q)); raw[ate - q] = 0;
      cod = raw[0] ? faixaIdiomaDoNome(raw) : NULL;
      if (!cod && raw[0] && faixaIdiomaEtiqueta(raw, codigo, sizeof codigo)) cod = codigo;
      if (cod && ling_casa(cod, leg)) { p |= FL_BIT(FL_P_LEG); break; }
      q = f ? f + 1 : fim;
    }
  }
  // Casa (2026-12-27): the ones after "Sub" in the name of the release.
  if (leg[0] && strcasecmp(leg, "none") && d.legendasNome)
    for (int b = 0; b < 13; b++) if (d.legendasNome & (1u << b) && ling_casa(FN_LING_NOME[b], leg)) { p |= FL_BIT(FL_P_LEG); break; }
  v->pro = p;
}

static int fnAcharImp(uint64_t h) {
  if (h) for (int k = 0; k < fnN; k++) if (fnImp[k] == h) return k;
  return -1;
}
// The place of each source for the automatic choice, to name a best one when the filters leave the automatic one out.
typedef struct { int k, rota, fora, sem, grupo, posto; long pts; } FnMerito;
static int fnCmpMerito(const void *a, const void *b) {
  const FnMerito *x = a, *y = b;
  if (x->rota != y->rota) return x->rota - y->rota;
  if (x->fora != y->fora) return x->fora - y->fora;
  if (x->sem != y->sem) return x->sem - y->sem;
  if (x->grupo != y->grupo) return x->grupo < y->grupo ? -1 : 1;
  if (x->pts != y->pts) return x->pts > y->pts ? -1 : 1;
  return x->posto - y->posto;
}
static int fnEncher(void) {
  const int comoVem = ajustes_fonte_primeira() || ordemDoAddon();
  int *posto = NULL;
  FnMerito *m = NULL;
  fnN = 0; fnGer = listaGeracao; fnDeN = n;
  fnPreferencia();
  if (n <= 0) return 1;
  if (!fnReservar(n)) return 0;
  posto = malloc(sizeof *posto * (size_t)n);
  m = malloc(sizeof *m * (size_t)n);
  if (!posto || !m) { free(posto); free(m); return 0; }
  for (int k = 0; k < fnAddN; k++) fnAdd[k].espera = 0;
  for (int i = 0; i < n; i++) {
    int k;
    posto[i] = nOrdem + i;
    if (!ehInformativa(&lista[i]) && fnPodeEsperar(&lista[i]) && (k = fnAddonDe(i)) >= 0) fnAdd[k].espera = 1;
  }
  for (int r = 0; r < nOrdem; r++) if (ordem[r] >= 0 && ordem[r] < n) posto[ordem[r]] = r;
  for (int i = 0; i < n; i++) {
    if (ehInformativa(&lista[i]) || lista[i].naoVideo || !stream_filtro_permite(&lista[i])) continue;
    fnVoz(i, &fnV[fnN], fnRel[fnN]);
    fnV[fnN].posto = posto[i];
    fnImp[fnN] = fnHash(&lista[i]);
    while (fnAcharImp(fnImp[fnN]) >= 0) fnImp[fnN]++;   // two rows of the same file: still two rows
    { int g = grupoDe(i);
      m[fnN] = (FnMerito){ fnN, fl_rota(&fnV[fnN]), comoVem ? 0 : foraDoAuto(i) || sabidaFora(&lista[i]), !comoVem && g < 0, comoVem ? 0 : g, posto[i],
                           comoVem ? 0 : pontos(&lista[i]) }; }
    fnN++;
  }
  qsort(m, (size_t)fnN, sizeof *m, fnCmpMerito);
  for (int k = 0; k < fnN; k++) fnV[m[k].k].merito = k;
  { uint32_t *h = malloc(sizeof *h * 2 * (size_t)(fnN ? fnN : 1));       // the same file from several add-ons: one row
    if (h) {
      for (int k = 0; k < fnN; k++) {
        const char *a = lista[fnV[k].id].arquivo;
        h[k] = fl_arquivo_chave(a, 0); h[fnN + k] = fl_arquivo_chave(a, 1);
      }
      fl_juntar(fnV, fnN, h, h + fnN);
      free(h);
    } }
  free(posto); free(m);
  return 1;
}

// Only the filters that give at least one version back when taken off alone; the last row takes them all off.
// Casa (2026-12-27): a filter none of whose voices leaves anything out ("Not stated" for all 38) is of no use: grey, and
// OK does not open it. A filter in use stays usable, and so do the two windows that hold actions.
static int fnUteis[FL_F_N];
static void fnVerUteis(void) {
  static const int TUDO[FL_F_N];
  static const int MAX[FL_F_N] = { FL_V_N, FL_LINGUAS + 2, FL_A_N + 1, 4, FN_ADDONS + 1, 0 };
  const int todas = fl_conta(fnV, fnN, TUDO, FL_F_VIDEO, 0);
  for (int k = 0; k < FL_F_N; k++) {
    const int ate = k == FL_F_ADDON ? fnAddN + 1 : MAX[k];
    fnUteis[k] = k == FL_F_OUTRO;
    for (int i = 1; i < ate && !fnUteis[k]; i++) { const int c = fl_conta(fnV, fnN, TUDO, k, i); fnUteis[k] = c > 0 && c < todas; }
  }
}
static int fnUtil(int k) {
  if (k == FL_F_ADDON && (nova.onde || nova.ondeN)) return 1;
  return nova.pronta || !fnN ? fnUteis[k] || nova.f[k] : k == FL_F_OUTRO;   // nothing to filter while the rows are not there yet
}
static int fnTiraVale(int k) { return nova.f[k] && fl_conta(fnV, fnN, nova.f, k, 0) > 0; }
static int fnTiraN(void) { int c = 1; for (int k = 0; k < FL_F_N; k++) c += fnTiraVale(k); return c; }
static int fnTiraFiltro(int row) {          // row of "Take a filter off" -> filter, -1 = all of them
  for (int k = 0; k < FL_F_N; k++) if (fnTiraVale(k) && row-- == 0) return k;
  return -1;
}
static int fnLinhas(void) {
  switch (nova.modo) {
    case FN_M_LISTA: return fnLin;
    case FN_M_TIRA:  return fnTiraN();
    case FN_M_ONDE:  return nova.ondeN;
    case FN_M_SEM:   return 1 + (nova.ondeN > 0);
    default:         return 0;
  }
}
static float fnLinhaY(int r) { return nova.modo == FN_M_LISTA ? fnY[r] : r * FN_PASSO; }
// Is there a title above this row? (the rows after the cards; the first one starts the first group)
static int fnTemTit(int r) { return r >= fnFichas && fnGrupo[r] != (r == fnFichas ? fnGrupo[0] : fnGrupo[r - 1]); }
// The scroll of the panel: 0 with the cards on top, otherwise they are gone whole and the title of the group stays under
// the header. It stops only where a row begins right there (y 180 under a title, 120 without): never one cut in two under
// the header. A scroll already past its stop by a few px (the spring) does not go for the next one.
static float pnAlvo(void) {
  const int nl = fnLinhas(), r = nova.row, lst = nova.modo == FN_M_LISTA, f = lst ? fnFichas : 0;
  const float cabe = lst ? 560.0f - PN_L_H : 396.0f;  // the last y of a whole row
  float top, fim, para = 0.0f;
  int tit = 0;
  if (nl <= 0 || r < f) return 0.0f;
#define PN_ROL(q) (lst ? fnY[q] : (q) * PN_PASSO)
  if (lst && PN_ROL(r) + PN_L_H <= 560.0f && nova.rol < (fnDenso ? 114.0f : 138.0f)) return 0.0f;
  top = nova.rol - 40.0f; fim = PN_ROL(nl - 1) - cabe;
  if (top > fim) top = fim;
  if (top < PN_ROL(r) - cabe) top = PN_ROL(r) - cabe;
  for (int q = f; q <= r; q++) {
    if (lst) tit |= fnTemTit(q);
    para = PN_ROL(q) + (lst ? tit ? -52.0f : 8.0f : 0.0f);
    if (para >= top - 0.5f) break;
  }
#undef PN_ROL
  return para;
}
static float fnAlvo(void) {
  const int nl = fnLinhas(), lst = nova.modo == FN_M_LISTA;
  const float H = lst ? 982.0f - FN_LISTA_Y : 657.0f;     // above the fade at the bottom
  float fim, nx, pv, top = nova.rol;
  if (fnPainel) return pnAlvo();
  if (nl <= 0 || nova.row <= (lst ? 1 : 0)) return 0.0f;
  fim = fnLinhaY(nl - 1) + (lst ? FN_L_H : FN_LINHA_H);
  nx = nova.row < nl - 1 ? fnLinhaY(nova.row + 1) + 40.0f : fim;
  if (nx - top > H) top = nx - H;
  pv = fnLinhaY(nova.row) - (lst && fnDenso ? 50.0f : 66.0f);           // with the title of its group
  if (pv < top) top = pv;
  if (top > fim - H) top = fim - H;
  return top < 0.0f ? 0.0f : top;
}
#define FN_TIT_Y (fnDenso ? 25.0f : 31.0f)       // middle of a group title, above its first row
static void fnMedir(void) {
  float y = 0.0f;
  for (int r = 0; r < fnLin; r++) {
    const int tit = fnTemTit(r);
    if (r < fnFichas) { fnY[r] = 0.0f; continue; }
    if (fnPainel) {
      y = r == fnFichas ? PN_FICHA_H + (tit ? 72.0f : 12.0f) - (fnDenso ? 12.0f * tit : 0.0f) : y + PN_L_PASSO + (tit ? fnDenso ? 54.0f : 64.0f : 0.0f);
      fnY[r] = y;
      continue;
    }
    y += r == 1 ? (tit ? fnDenso ? 50.0f : 66.0f : 12.0f) : FN_L_PASSO + (tit ? fnDenso ? 50.0f : 68.0f : 0.0f);
    fnY[r] = y;
  }
}
// The first row that begins below what one sees, now or at the end of the scroll under way: a source that arrives may only
// take a place from there on.
static int fnParado(void) {
  const float alvo = fnAlvo(), rol = nova.rol > alvo ? nova.rol : alvo;
  for (int r = fnFichas; r < fnLin; r++)
    if (fnY[r] - (fnTemTit(r) ? fnDenso ? 44.0f : 54.0f : 0.0f) - rol >= (fnPainel ? 584.0f : NV_LAYOUT_REAL_H - FN_LISTA_Y)) return r;
  return fnLin;
}
// ROWS THAT READ THE SAME. Two of them with the same words and weight are no choice at all, so each says one thing more, the
// one that fewest of its twins say too. A row already shown keeps what it says.
enum { FN_D_NADA, FN_D_AUDIO, FN_D_ORIGEM, FN_D_EDICAO, FN_D_GRUPO, FN_D_FONTE, FN_D_PALAVRA, FN_D_N };
#define FN_EDICOES (FL_BIT(FL_P_ESTENDIDA) | FL_BIT(FL_P_IMAX))
// The last word of the add-on's own label ("FHD, Cinejoy (Nebula)"): two mirrors of one site often differ only there.
// A word with accents is skipped whole; an emoji is not part of a word.
static void fnUltimaPalavra(const char *p, size_t len, char out[24]) {
  size_t i = 0;
  out[0] = 0;
  while (i < len) {
    const size_t ini = i;
    int letras = 1;
    for (;;) {
      const unsigned char c = i < len ? (unsigned char)p[i] : 0;
      if (isalnum(c)) { letras &= isalpha(c) != 0; i++; }
      else if (c >= 0xC3 && c < 0xE0) { letras = 0; for (i++; i < len && ((unsigned char)p[i] & 0xC0) == 0x80; i++) {} }
      else break;
    }
    if (letras && i - ini > 3 && i - ini < 20) { memcpy(out, p + ini, i - ini); out[i - ini] = 0; }
    if (i == ini) i++;
  }
}
// The label of some add-ons is only "4K UHD": there the word is the one the file name ends with (the site it comes from).
static void fnPalavra(int k, char out[24]) {
  const Stream *s = &lista[fnV[k].id];
  fnUltimaPalavra(s->rotulo, strlen(s->rotulo), out);
  if (!out[0]) {
    const char *ext = strrchr(s->arquivo, '.');            // ".webm" is not where it comes from
    fnUltimaPalavra(s->arquivo, ext && strlen(ext) <= 5 ? (size_t)(ext - s->arquivo) : strlen(s->arquivo), out);
  }
}
static int fnMostraCentro(int g) { return nova.ord == FL_ORD_QUALIDADE && g >= FL_G_QUAL && g < FL_G_AUDIO; }
static int fnVeCentro(int g) { return fnPainel || fnMostraCentro(g); }   // the panel always writes the audio
static long fnGB10(const FlVoz *v) { return v->mb >= 102400 ? lround(v->mb / 1024.0) * 10 : lround(v->mb / 102.4); }
static int fnIgualNaTela(int r, int q) {
  const FlVoz *a = &fnV[fnOrdem[r]], *b = &fnV[fnOrdem[q]];
  return a->qual == b->qual && a->linguas == b->linguas && fnGB10(a) == fnGB10(b) && (q < fnFichas || fnGrupo[r] == fnGrupo[q]) &&
         (!fnVeCentro(fnGrupo[r]) || fnCentro(a) == fnCentro(b));
}
static int fnDiz(int k, int d) {              // does this voice have something to say there?
  const FlVoz *v = &fnV[k];
  return d == FN_D_AUDIO ? v->audio != FL_A_NADA : d == FN_D_ORIGEM ? v->origem >= 0 : d == FN_D_GRUPO ? fnRel[k][0] != 0 :
         d == FN_D_EDICAO ? (v->pro & FN_EDICOES) != 0 : d == FN_D_FONTE ? v->addon >= 0 : 1;
}
static int fnDizIgual(int k, int j, int d) {
  const FlVoz *a = &fnV[k], *b = &fnV[j];
  if (d == FN_D_EDICAO) return (a->pro & FN_EDICOES) == (b->pro & FN_EDICOES);
  if (d == FN_D_PALAVRA) { char x[24], y[24]; fnPalavra(k, x); fnPalavra(j, y); return !x[0] || !strcasecmp(x, y); }
  return d == FN_D_AUDIO ? a->audio == b->audio && fnSurround(a) == fnSurround(b) : d == FN_D_ORIGEM ? a->origem == b->origem :
         d == FN_D_GRUPO ? !strcasecmp(fnRel[k], fnRel[j]) : a->addon == b->addon;
}
static void fnDistinguir(void) {
  for (int r = 0; r < fnLin; r++) {
    const int k = fnOrdem[r];
    fnDif[r] = fnDifVoz[k] > 0 ? fnDifVoz[k] : FN_D_NADA;
    if (r < fnFichas || fnDifVoz[k] >= 0) continue;
    int gemeas = 0, menos;
    for (int q = 0; q < fnLin; q++) gemeas += q != r && fnIgualNaTela(r, q);
    menos = gemeas;
    for (int d = FN_D_AUDIO; d < FN_D_N && menos; d++) {
      int c = 0;
      if (!fnDiz(k, d) || (fnVeCentro(fnGrupo[r]) && (d == FN_D_AUDIO || (d == FN_D_ORIGEM && fnV[k].audio == FL_A_NADA)))) continue;
      for (int q = 0; q < fnLin; q++) c += q != r && fnIgualNaTela(r, q) && fnDizIgual(k, fnOrdem[q], d);
      if (c < menos) { menos = c; fnDif[r] = (signed char)d; }
    }
  }
}
static int fnBuscando(void) { return addons_estado() == ADD_BUSCANDO || addons_ocupado(); }
static void fnModo(void) {
  const Uint32 agora = SDL_GetTicks();
  nova.ondeN = ondever_n(alvoPedido);
  if (nova.onde && !nova.ondeN) nova.onde = 0;
  if (fnN || nova.recarga > 0.0f || fnBuscando()) nova.vazioDesde = 0;
  else if (!nova.vazioDesde) nova.vazioDesde = agora ? agora : 1;
  nova.modo = nova.onde ? FN_M_ONDE : !nova.pronta && fnN ? FN_M_BUSCA : fnLin ? FN_M_LISTA : fnN ? FN_M_TIRA :
              nova.vazioDesde && agora - nova.vazioDesde >= FN_VAZIO_MS ? FN_M_SEM : FN_M_BUSCA;
  { const int nl = fnLinhas();
    if (nova.row >= nl) nova.row = nl ? nl - 1 : 0; }
}
// The one the automatic start would play: the remembered source of the title comes first there, so it does here. A source
// picked by hand has its own group ("The last one you chose") and the place on top stays with the choice of the app.
// The other conditions are the ones stream_primeira_boa_sessao puts on the remembered source.
static int fnAutomatica(void) {
  const FonteRegraCfg cfg = regraCfg();
  const int a = automaticaDaFolha();
  if (a < 0 || a != preferida) return a;
  return preferidaPessoa || foraDoAuto(a) || sabidaFora(&lista[a]) || !fonteregra_no_escopo(&cfg, ehPlugin(&lista[a])) ||
         (ajustes_fonte_prioridade() != 1 && fitPesadaAutoAlvo(&lista[a], NULL)) ? automaticoDaFolhaModo() : a;
}
// Casa (2026-12-28): the version playing never turns into its ready copy while it plays: it is a card of its own in the panel.
static int fnFerma(int id) { return id == fnFixa || (fnPainel && fnTocando && id == atual); }
// THE CARDS OF THE PANEL. The version playing goes to row 1, out of the list; when it is also the recommended one (or the
// same file) there is one card. Its rows are taken out wherever they are, so no version is there twice.
static void fnPorUso(void) {
  int uso = -1, m = 1, mesma;
  fnFichas = 1; fnFora = 0;
  if (!fnPainel || !fnTocando || !fnLin) return;
  for (int j = 0; j < fnN && uso < 0; j++) if (fnV[j].id == atual) uso = j;
  if (uso < 0) return;
#define PN_MESMA(j) ((j) == uso || (fnV[uso].arq && fnV[j].arq == fnV[uso].arq))
  mesma = PN_MESMA(fnOrdem[0]);
  for (int r = 1; r < fnLin; r++) if (!PN_MESMA(fnOrdem[r])) { fnOrdem[m] = fnOrdem[r]; fnGrupo[m++] = fnGrupo[r]; }
#undef PN_MESMA
  fnLin = m;
  if (mesma) { fnOrdem[0] = uso; return; }
  for (int r = fnLin++; r > 1; r--) { fnOrdem[r] = fnOrdem[r - 1]; fnGrupo[r] = fnGrupo[r - 1]; }
  fnOrdem[1] = uso; fnGrupo[1] = FL_G_USO;
  fnFichas = 2;
  fnFora = !fl_passa(&fnV[uso], nova.f);
}
// The rows again. `manter`: only sources arrived, so nothing the person is looking at moves; otherwise (a filter, another
// order, the sheet just opened) the list is made from scratch around the same best one.
static void fnRefazer(int manter) {
  uint64_t sel = nova.modo == FN_M_LISTA && nova.row < fnLin ? fnImpLin[nova.row] : 0;
  const float selY = sel ? fnY[nova.row] : 0.0f;
  const int nv = fnLin, eraRow = nova.row, eraModo = nova.modo, parado = manter ? fnParado() : 0;
  int melhor, k;
  if (nova.pop != FL_F_ADDON && (!manter || !nova.pronta || !nv)) fnOrdenarAddons();   // never under an open add-on window
  if (!fnEncher()) { fnN = fnLin = 0; fnPorUso(); fnVerUteis(); fnModo(); return; }
  fnVerUteis();
  fnTocando = atual >= 0 && atual < n && player_aberto();   // `atual` outlives the player: back on the title page nothing is playing
  fnFixa = fnTocando && !fnPainel ? atual : preferida >= 0 && preferida < n && preferidaPessoa ? preferida : -1;
  if (fnPainel) {
    if (fnTocando && fnFixa == atual) fnFixa = -1;    // it has its card: no group for it alone
    fnUsoImp = fnTocando ? fnHash(&lista[atual]) : 0;
  }
  // Once shown the best one stays: it is the row under the eyes, whatever arrives later.
  k = nova.pronta ? fnAcharImp(fnMelhorImp) : -1;
  if (k >= 0 && !fnFerma(fnV[k].id)) k = fl_copia_pronta(fnV, fnN, nova.f, k);
  melhor = k >= 0 ? fnV[k].id : fnAutomatica();
  k = -1;
  for (int j = 0; j < fnN; j++) if (fnV[j].id == melhor) { k = j; break; }
  fnMelhorImp = k >= 0 ? fnImp[k] : 0;
  for (int j = 0; j < fnN; j++) fnDifVoz[j] = -1;
  if (manter && nova.pronta && nv > 0 && fnN) {
    const int fora = fnFichas == 2 ? 1 : -1;           // the card of the version playing is not a row of the list
    int m = 0;
    for (int r = 0; r < nv; r++) {
      // A row is a file: when its ready copy arrives after the torrent the row stays where it is and OK plays the ready one.
      const int era = fnAcharImp(fnImpLin[r]), ora = era < 0 || fnFerma(fnV[era].id) ? era : fl_copia_pronta(fnV, fnN, nova.f, era);
      if (ora != era && sel == fnImpLin[r]) sel = fnImp[ora];
      if (r == fora) continue;
      fnVelha[m] = ora; fnGrupoAnt[m++] = fnGrupo[r];
      if (ora >= 0) fnDifVoz[ora] = fnDif[r];
    }
    fnLin = fl_manter(fnV, fnN, nova.f, nova.ord, melhor, fnFixa, fnVelha, fnGrupoAnt, m,
                      parado - (fora > 0 && parado > 1), fnOrdem, fnGrupo);
  } else fnLin = fnN ? fl_montar(fnV, fnN, nova.f, nova.ord, melhor, fnFixa, fnOrdem, fnGrupo) : 0;
  fnPorUso();
  for (int r = 0; r < fnLin; r++) fnImpLin[r] = fnImp[fnOrdem[r]];
  fnDistinguir();
  fnMedir();
  if (manter && nova.pronta && sel) {
    nova.perdeu = 1;
    for (int r = 0; r < fnLin; r++) if (fnImpLin[r] == sel) {
      nova.perdeu = 0;
      nova.row = r;
      if (fnPainel ? r >= fnFichas && nova.rol >= 138.0f : r > 1 && eraRow > 0) nova.rol += fnY[r] - selY;   // it stays where it is on the screen
      break;
    }
  } else if (!nova.pronta && !nova.onde) { nova.row = 0; nova.rol = nova.velRol = 0.0f; }
  fnModo();
  // A source that arrives turns "Take a filter off" or "Search again" into the list: the OK on its way was for them, and it
  // would play the first row.
  if (nova.modo == FN_M_LISTA && (eraModo == FN_M_TIRA || eraModo == FN_M_SEM)) {
    nova.trocou = manter ? chegada_agora(SDL_GetTicks()) : 0;
    nova.row = 0; nova.rol = nova.velRol = 0.0f;
  }
}
// WHEN THE ROWS APPEAR. Showing them while the search goes on meant another best one and another order under the eyes of the
// person. They wait, drawn as placeholders, for the end of the search, but not for long: 2 s after the first source if the
// best one is already a good answer, 4 s otherwise. From then on nothing moves (fl_manter). An empty list starts again.
static void fnDecidir(float dt) {
  if (nova.recarga > 0.0f) nova.recarga = fnBuscando() || !fnN ? 0.0f : nova.recarga - dt;
  if (!fnN) { nova.pronta = 0; nova.espera = 0.0f; return; }
  if (nova.pronta || nova.recarga > 0.0f) return;
  nova.espera += dt;
  if (fnBuscando() && nova.espera < (fnLin && fl_consigliata(&fnV[fnOrdem[0]], fnTemPref) ? 2.0f : 4.0f)) return;
  if (!nova.onde) { nova.row = 0; nova.rol = nova.velRol = 0.0f; }
  fnRefazer(0);
  nova.pronta = 1;
  if (fnPainel && !nova.onde) nova.row = nova.ficha = fnFichas == 2;   // it opens on the version playing
  fnModo();
}

// ---------------------------------------------------------------- the order, remembered per profile
static const char *fnArquivo(void) {
  static char nome[48];
  int p = perfis_ativo();
  snprintf(nome, sizeof nome, "fontes-ordem-p%d.txt", p > 0 ? p : 1);
  return nome;
}
static void fnLerOrdem(void) {
  char *t = dados_ler(fnArquivo());
  int v = 0;
  if (t && sscanf(t, "ordem\t%d", &v) != 1) v = 0;
  free(t);
  nova.ord = v < 0 || v >= FL_ORD_N ? FL_ORD_QUALIDADE : v;
}
static void fnGravarOrdem(void) {
  char b[32];
  snprintf(b, sizeof b, "ordem\t%d\n", nova.ord);
  dados_gravar(fnArquivo(), b);
}

// ---------------------------------------------------------------- the windows
static void fnPor(const char *t, int valor, int conta, int acao) {
  FnVoz *v;
  if (nova.popN >= FN_VOZES) return;
  v = &nova.voz[nova.popN++];
  snprintf(v->t, sizeof v->t, "%s", t);
  v->valor = valor; v->conta = conta; v->acao = acao;
}
// One value of a filter: only if some source of the whole list has it; the count is what would be left.
static void fnPorFiltro(int k, int valor, const char *t) {
  static const int TUDO[FL_F_N];
  if (valor && (!nova.pronta || !fl_conta(fnV, fnN, TUDO, k, valor))) return;
  fnPor(t, valor, fl_conta(fnV, fnN, nova.f, k, valor), FN_AC_VALOR);
}
static void fnTextoFiltro(int k, int valor, int curto, char *out, size_t tam) {
  static const char *const VIDEO[FL_V_N] = { "Todos", "Todo o 4K", "4K Dolby Vision", "4K HDR", "1080p", "720p" };
  static const char *const VIDEOC[FL_V_N] = { "Todos", "4K", "Dolby Vision", "4K HDR", "1080p", "720p" };
  static const char *const OUTRO[FL_O_N] = { "Nenhum outro filtro", "Sem pontos fracos", "Começa na hora", "Só arquivos MP4", "Sem HDR" };
  static const char *const OUTROC[FL_O_N] = { "Nenhum", "Sem defeitos", "Começa na hora", "Só MP4", "Sem HDR" };
  out[0] = 0;
  switch (k) {
    case FL_F_VIDEO: snprintf(out, tam, "%s", i18n((curto ? VIDEOC : VIDEO)[valor])); break;
    case FL_F_LINGUA:
      if (!valor) snprintf(out, tam, "%s", i18n("Todos os idiomas"));
      else if (valor == FL_LINGUA_NADA) snprintf(out, tam, "%s", i18n("Não indicado"));
      else fnNomeLing(fnLing[valor - 1], 0, out, tam);
      break;
    case FL_F_AUDIO: snprintf(out, tam, "%s", !valor ? i18n("Todos") : curto && valor - 1 == FL_A_SURR ? "5.1" : i18n(FN_AUD[valor - 1])); break;
    case FL_F_PESO: if (!valor) snprintf(out, tam, "%s", i18n("Todos")); else snprintf(out, tam, i18n("Até %d GB"), FL_PESO_GB[valor]); break;
    case FL_F_ADDON:
      if (nova.onde && curto) snprintf(out, tam, "%s", i18n("Onde ver"));
      else if (!valor) snprintf(out, tam, "%s", i18n("Todas elas"));
      else fnTextoFonte(valor - 1, out, tam);
      break;
    default: snprintf(out, tam, "%s", i18n((curto ? OUTROC : OUTRO)[valor])); break;
  }
}
static void fnVozes(int pop) {
  static const int MAX[FL_F_N] = { FL_V_N, 0, FL_A_N + 1, 4, 0, FL_O_N };
  char t[96];
  nova.popN = 0;
  if (pop == FN_POP_ORDEM) {
    for (int k = 0; k < FL_ORD_N; k++) fnPor(i18n(FN_ORD[k]), k, -1, FN_AC_VALOR);
    return;
  }
  { const int ate = pop == FL_F_LINGUA ? fnLingN + 1 : pop == FL_F_ADDON ? fnAddN + 1 : MAX[pop];
    for (int k = 0; k < ate; k++) { fnTextoFiltro(pop, k, 0, t, sizeof t); if (t[0]) fnPorFiltro(pop, k, t); } }
  if (pop == FL_F_LINGUA) { fnTextoFiltro(pop, FL_LINGUA_NADA, 0, t, sizeof t); fnPorFiltro(pop, FL_LINGUA_NADA, t); }
  if (pop == FL_F_ADDON && nova.ondeN > 0) fnPor(i18n("Onde ver"), -1, nova.ondeN, FN_AC_ONDE);
  if (pop == FL_F_OUTRO) {
    fnPor(i18n("Buscar de novo"), -1, -1, FN_AC_BUSCAR);
    if (recarregarFonteContexto && recarregarFontePode()) fnPor(i18n("Recarregar só esta fonte"), -1, -1, FN_AC_FONTE);
    if (video_pode_forcar_sdr()) fnPor(i18n("Assistir sem HDR"), -1, -1, FN_AC_SDR);
  }
}
static int fnAtiva(const FnVoz *v) {
  if (nova.popDes == FN_POP_ORDEM) return v->valor == nova.ord;
  if (nova.popDes == FL_F_ADDON && nova.onde) return v->acao == FN_AC_ONDE;
  return v->acao == FN_AC_VALOR && v->valor == nova.f[nova.popDes];
}
static int fnPopVis(void) {                  // rows of the window before it scrolls: in the panel, as many as fit there
  static const int V[FL_F_N + 1] = { 9, 8, 6, 5, 6, 8, 6 };
  return fnPainel ? V[nova.popDes] : FN_POP_VIS;
}
static float fnPopAlvo(void) {
  const int vis = fnPopVis();
  float top = nova.popRol, y = nova.popF * 82.0f, max = (nova.popN - vis) * 82.0f;
  if (y < top) top = y;
  if (y + 82.0f > top + vis * 82.0f) top = y + 82.0f - vis * 82.0f;
  if (top > max) top = max;
  return top < 0.0f ? 0.0f : top;
}
static void fnAbrirPop(int pop) {
  nova.pop = nova.popDes = pop;
  memset(&nova.jan, 0, sizeof nova.jan);
  fnVozes(pop);
  nova.popF = 0;
  for (int k = 0; k < nova.popN; k++) if (fnAtiva(&nova.voz[k])) { nova.popF = k; break; }
  nova.popRol = nova.popVel = 0.0f; nova.popRol = fnPopAlvo();
}
// Sources came in while a window is open: its voices stay the ones it was opened with, only the counts are redone.
static void fnPopRefazer(void) {
  if (nova.pop < 0 || nova.pop == FN_POP_ORDEM) return;
  for (int k = 0; k < nova.popN; k++) {
    FnVoz *v = &nova.voz[k];
    if (v->acao == FN_AC_VALOR) v->conta = fl_conta(fnV, fnN, nova.f, nova.pop, v->valor);
    else if (v->acao == FN_AC_ONDE) v->conta = nova.ondeN;
  }
}

// The list can be replaced after the rows were made and before they are drawn or chosen (the countdown of the next episode
// starts another search): their ids would point past its end. The rows are redone, and if the selected source is gone
// `perdeu` keeps the press under way from playing the one that took its place.
static void novaEmDia(void) {
  uint64_t era;
  if (fnGer == listaGeracao && fnDeN <= n) return;
  era = nova.modo == FN_M_LISTA && nova.row < fnLin ? fnImpLin[nova.row] : 0;
  montar(automaticaDaFolha());
  nova.versao = folhaDadosVersao;
  fnRefazer(1);
  fnPopRefazer();
  if (era && (nova.modo != FN_M_LISTA || nova.row >= fnLin || fnImpLin[nova.row] != era)) nova.perdeu = 1;
}

// ---------------------------------------------------------------- keys
static void novaTecla(const SDL_Event *e) {   // every key passes here first
  if (e->type == SDL_KEYDOWN && !e->key.repeat) nova.perdeu = 0;
  novaEmDia();
}
static int novaTrocouAgora(void) { return nova.trocou && SDL_GetTicks() - nova.trocou < FN_TROCOU_MS; }
static int novaSel(void) {
  novaEmDia();
  if (nova.perdeu) return -1;
  return nova.zona == FN_Z_LISTA && nova.pop < 0 && nova.modo == FN_M_LISTA && nova.row < fnLin ? fnV[fnOrdem[nova.row]].id : -1;
}
// The voice "Reload only this source" has the focus: the reload itself happens when OK is let go (streams.c).
static int novaRecarregarFoco(void) {
  return nova.pop == FL_F_OUTRO && nova.popF < nova.popN && nova.voz[nova.popF].acao == FN_AC_FONTE;
}
static void fnInicioLista(void) { nova.row = 0; nova.rol = nova.velRol = 0.0f; }
static void fnTirar(int k) {                 // k = filter, -1 = all
  if (k >= 0) nova.f[k] = 0; else memset(nova.f, 0, sizeof nova.f);
  nova.onde = 0;
  fnInicioLista();
  fnRefazer(0);
}
// Casa (2026-12-27): "Back" goes back to where one came from, with the selection where it was: "Where to watch" remembers
// the add-on filter it takes the place of and the row (by fingerprint: sources may arrive meanwhile).
static void fnAbrirOnde(void) {
  if (!nova.onde) {
    nova.ondeAdd = nova.f[FL_F_ADDON];
    nova.ondeRow = nova.row;
    nova.ondeSel = nova.modo == FN_M_LISTA && nova.row < fnLin ? fnImpLin[nova.row] : 0;
  }
  nova.onde = 1; nova.f[FL_F_ADDON] = 0; nova.pag = 0;
  nova.zona = FN_Z_LISTA;                    // from the add-on window too: the first Back returns to the versions
  fnInicioLista();
  fnRefazer(0);
}
static void fnFecharOnde(void) {
  nova.onde = 0; nova.f[FL_F_ADDON] = nova.ondeAdd;
  fnInicioLista();
  fnRefazer(0);
  nova.row = nova.ondeSel || nova.modo != FN_M_LISTA ? nova.ondeRow : 0;   // the versions came meanwhile: the best one
  if (nova.modo == FN_M_LISTA)
    for (int r = 0; r < fnLin; r++) if (fnImpLin[r] == nova.ondeSel) { nova.row = r; break; }
  fnModo();                                  // keeps the row inside the list
  nova.rol = fnAlvo();
}
static void fnBuscarDeNovo(void) {
  recarregar = 1;
  nova.pronta = 0; nova.espera = 0.0f; nova.recarga = 1.0f; nova.onde = 0; nova.pop = -1; nova.vazioDesde = 0; nova.pag = 0;
  memset(nova.f, 0, sizeof nova.f);
  nova.zona = FN_Z_LISTA;
  fnInicioLista();
}
static void fnConfirmarPop(const SDL_Event *e) {
  const FnVoz v = nova.popF < nova.popN ? nova.voz[nova.popF] : (FnVoz){ "", 0, 0, -1 };
  if (nova.pop == FN_POP_ORDEM) {
    nova.pop = -1;
    if (v.valor == nova.ord) return;         // the one already in use: nothing moves
    nova.ord = v.valor; fnGravarOrdem(); fnRefazer(0);
    fnInicioLista();
    return;
  }
  switch (v.acao) {
    case FN_AC_BUSCAR: fnBuscarDeNovo(); return;
    case FN_AC_FONTE:
      if (!recarregarFonteConfirmacao && recarregarFontePode()) recarregarFonteConfirmacao = e->key.keysym.sym;
      return;
    case FN_AC_SDR: video_forcar_sdr(); aberta = 0; return;
    case FN_AC_ONDE: nova.pop = -1; if (!nova.onde) fnAbrirOnde(); return;
    case FN_AC_VALOR:
      if (nova.f[nova.pop] == v.valor && !(nova.onde && nova.pop == FL_F_ADDON)) { nova.pop = -1; return; }
      nova.onde = 0; nova.f[nova.pop] = v.valor; break;      // the add-on filter "Where to watch" replaced stays off: the counts say so
    default: nova.pop = -1; return;
  }
  nova.pop = -1;
  fnInicioLista();
  fnRefazer(0);
}
static void fnOkLista(const SDL_Event *e) {
  switch (nova.modo) {
    case FN_M_LISTA:
      if (novaTrocouAgora()) return;
      okNaLinha(); return;
    case FN_M_TIRA: fnTirar(fnTiraFiltro(nova.row)); return;
    case FN_M_ONDE: {
      OndeVer o;
      if (!e->key.repeat && ondever_item(alvoPedido, nova.row, &o)) ondever_abrir_titulo(alvoPedido, o.nome);
      return; }
    case FN_M_SEM:
      if (!nova.row) fnBuscarDeNovo(); else fnAbrirOnde();
      return;
    default: return;
  }
}
static int fnTemOrdem(void) { return nova.modo == FN_M_LISTA && fnLin > (fnPainel ? fnFichas : 1); }
static int fnTemFiltros(void) { return nova.onde || fl_filtrando(nova.f); }
static void pnEvento(SDL_Keycode k, int volta, int ok, const SDL_Event *e);
static int pnTemFiltros(void);
static void pnDesenhar(Uint32 agora, float veu, float peso, int ptr, int pag);
static void novaEvento(const SDL_Event *e) {
  const SDL_Keycode k = e->key.keysym.sym;
  const int volta = k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE;
  // A held OK never repeats here: the press that opened the screen, or a window, must not confirm the next thing.
  const int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat;
  if (nova.pop >= 0) {
    if (volta || k == SDLK_LEFT || k == SDLK_RIGHT) { if (volta) nova.pop = -1; return; }
    if (k == SDLK_UP && nova.popF > 0) nova.popF--;
    if (k == SDLK_DOWN && nova.popF < nova.popN - 1) nova.popF++;
    if (ok) fnConfirmarPop(e);
    return;
  }
  if (k == SDLK_r) { fnBuscarDeNovo(); return; }
  if (fnPainel) { pnEvento(k, volta, ok, e); return; }   // Casa (2026-12-28)
  if (nova.zona == FN_Z_FILTROS) {
    if (k == SDLK_LEFT && nova.bar > 0) nova.bar--;
    else if (k == SDLK_RIGHT && nova.bar < FN_BARS - 1) nova.bar++;
    else if (k == SDLK_DOWN) { nova.zona = FN_Z_LISTA; fnInicioLista(); }
    else if (volta) { nova.zona = FN_Z_LISTA; fnInicioLista(); }   // Back: the best one, like Down
    else if (ok && nova.bar < FL_F_N) { if (fnUtil(nova.bar)) fnAbrirPop(nova.bar); }
    else if (ok && fnTemFiltros()) { fnTirar(-1); nova.zona = FN_Z_LISTA; }
    return;
  }
  if (nova.zona == FN_Z_ORDEM) {
    if (k == SDLK_UP || volta) { nova.zona = FN_Z_LISTA; fnInicioLista(); }
    else if (k == SDLK_DOWN) { nova.zona = FN_Z_LISTA; nova.row = 1; }
    else if (k == SDLK_LEFT) { nova.zona = FN_Z_FILTROS; nova.bar = 0; }
    else if (ok) fnAbrirPop(FN_POP_ORDEM);
    return;
  }
  if (volta && nova.onde) { fnFecharOnde(); return; }
  if (volta) { aberta = 0; fechouVoltar = 1; return; }
  if (stream_detalhe_tecla_abre(e)) { const int i = novaSel(); if (i >= 0) detalheAbrir(&lista[i]); return; }
  if (k == SDLK_LEFT || (k == SDLK_UP && !nova.row)) nova.zona = FN_Z_FILTROS;
  else if (fnTemOrdem() && (k == SDLK_RIGHT || (k == SDLK_DOWN && !nova.row) || (k == SDLK_UP && nova.row == 1))) nova.zona = FN_Z_ORDEM;
  else if (k == SDLK_UP) nova.row--;
  else if (k == SDLK_DOWN) { if (nova.row < fnLinhas() - 1) nova.row++; }
  else if (ok) fnOkLista(e);
}

// ---------------------------------------------------------------- opening, one frame
// Which episode the sheet is for: the one the page lists under the id the sources were asked with, else what the id says.
// Anime ids ("kitsu:41370:5") say no season: there the header is the title alone.
static const CatEp *fnEpisodio(int *t, int *e) {
  const char *p = strchr(alvoPedido, ':');
  const int q = itemFolha >= 0 ? cat_n_episodios(itemFolha) : 0;
  *t = *e = 0;
  if (!p) return NULL;
  for (int i = 0; i < q; i++) {
    const CatEp *c = cat_episodio(itemFolha, i);
    if (c && c->vid[0] && !strcmp(c->vid, alvoPedido)) { *t = c->temporada; *e = c->episodio; return c; }
  }
  if (strncmp(alvoPedido, "tt", 2) || sscanf(p, ":%d:%d", t, e) != 2 || *e <= 0) { *t = *e = 0; return NULL; }
  for (int i = 0; i < q; i++) {
    const CatEp *c = cat_episodio(itemFolha, i);
    if (c && c->temporada == *t && c->episodio == *e) return c;
  }
  return NULL;
}
// The header and the picture: again only if the target changes (the next episode, with the sheet open in the player).
static void fnPagina(void) {
  const CatItem *c = itemFolha >= 0 ? cat_item(itemFolha) : NULL;
  const CatEp *ep = fnEpisodio(&fnEpT, &fnEpE);
  snprintf(fnAlvoPag, sizeof fnAlvoPag, "%s", alvoPedido);
  snprintf(fnArteBase, sizeof fnArteBase, "%s", !c ? "" : c->backdrop[0] ? c->backdrop : c->poster);
  // Who hides the pictures of the episodes not seen yet does not find them here either.
  snprintf(fnArte, sizeof fnArte, "%s", ep && ep->thumb[0] && !ajustes_desfocar_nao_assistidos() ? ep->thumb : fnArteBase);
}
static void novaAbrir(void) {
  memset(&nova, 0, sizeof nova);
  nova.pop = -1; nova.zona = FN_Z_LISTA;
  fnLin = 0; fnLingN = 0; fnAddN = 0; fnMelhorImp = 0;
  fnFichas = 1; fnFora = 0; fnUsoImp = 0;
  fnDenso = ajustes_fonte_compacta();   // Casa (2026-12-29)
  fnPainel = painelQuer && player_aberto(); painelQuer = 0;   // Casa (2026-12-28): see stream_folha_quer_painel
  fnPagina();
  fnLerOrdem();
  grupo = 1; foco = 0; filtro = 0; folhaRelogio = 0;
  montar(automaticaDaFolha());
  nova.versao = folhaDadosVersao;
  fnRefazer(0);
  fnDecidir(0.0f);
}
static void novaAtualizar(float dt) {
  float alvo;
  const int red = ajustes_animacoes_reduzidas();
  // The sheet underneath stays on "all the sources": its order is today's order, and folhaDadosVersao says when it changed.
  grupo = 1; foco = 0; filtro = 0; focoFixo = -1;
  novaEmDia();
  montar(automaticaDaFolha());
  if (strcmp(fnAlvoPag, alvoPedido)) fnPagina();
  if (nova.versao != folhaDadosVersao) { nova.versao = folhaDadosVersao; fnRefazer(1); fnPopRefazer(); }
  else fnModo();
  if (fnPainel && nova.pronta && fnUsoImp != (atual >= 0 && atual < n && player_aberto() ? fnHash(&lista[atual]) : 0)) {
    fnRefazer(0);                            // another source is playing now: the cards again, around it
    if (nova.modo == FN_M_LISTA) { nova.row = nova.ficha = fnFichas == 2; nova.rol = nova.velRol = 0.0f; }
  }
  fnDecidir(dt);
  // Casa (2026-12-29): the line was measured with the sheet open: the sentence appears, everything else stays where it is.
  if ((!fitLinha.uteis || fitLinha.minimo) && fitLinhaFonte) {
    RedeVel l;
    if (fitLinhaFonte(&l) && l.uteis > 0 && (!fitLinha.uteis || !l.minimo)) { fitLinha = l; if (fnN) fnRefazer(1); }
  }
  if (fnPainel && nova.zona == FN_Z_FILTROS && !nova.pag && !pnTemFiltros()) nova.zona = FN_Z_LISTA;
  if (nova.zona == FN_Z_ORDEM && !fnTemOrdem()) { nova.zona = FN_Z_LISTA; if (nova.pop == FN_POP_ORDEM) nova.pop = -1; }
  // The sentence of the connection comes and goes softly in a place of its own, the last one: nothing moves for it.
  alvo = nova.modo == FN_M_LISTA && fnV[fnOrdem[nova.row < fnLin ? nova.row : 0]].rede != FL_R_NADA ? 1.0f : 0.0f;
  nova.redeA = red ? alvo : anim_mola(nova.redeA, alvo, dt, 24.0f);
  alvo = fnAlvo();
  nova.rol = red ? alvo : anim_mola2(&nova.velRol, nova.rol, alvo, dt, NV_MOLA2_SCROLL);
  if (nova.pop >= 0) {
    alvo = fnPopAlvo();
    nova.popRol = red ? alvo : anim_mola2(&nova.popVel, nova.popRol, alvo, dt, NV_MOLA2_SCROLL);
  }
}

// ---------------------------------------------------------------- mouse and touch
static void fnPontLinha(int r, int b) { (void)b; nova.zona = FN_Z_LISTA; nova.row = r; }
static void fnPontBar(int k, int b) { (void)b; nova.zona = FN_Z_FILTROS; nova.bar = k; }
static void fnPontOrdem(int a, int b) { (void)a; (void)b; if (fnTemOrdem()) nova.zona = FN_Z_ORDEM; }
static void fnPontVoz(int k, int b) { (void)b; if (nova.pop >= 0 && k < nova.popN) nova.popF = k; }
static void fnPontFora(int a, int b) { (void)a; (void)b; nova.pop = -1; }
static void fnPontVoltar(int a, int b) { (void)a; (void)b; aberta = 0; fechouVoltar = 1; }

// ---------------------------------------------------------------- drawing
// One line with its middle at yc. al: 0 left, 1 centre, 2 right of x.
static float fnTxt(TxtEstilo e, const char *s, float x, float yc, float maxW, int r, int g, int b, float a, int al) {
  TxtLinha l;
  if (!s || !s[0] || a <= 0.003f) return 0.0f;
  l = txt_linha_corta(e, s, r, g, b, 255, maxW);
  txt_desenhar_alpha(l, al == 2 ? x - l.w : al ? x - l.w * 0.5f : x, floorf(yc - l.h * 0.5f), a);
  return (float)l.w;
}
// The same, for the boxes that cannot grow. c: a grey, or the ink of the green labels.
// Casa (2026-12-29): Reddit rustyjame5, "the scaling and the size of the fonts look super weird". A long text shrank down
// to 78 % and lost its end as well, so every line had a size of its own next to one of the full size. The sizes are now
// the ones in which the common texts fit whole; a rare one shrinks as long as it stays whole, or keeps its size and
// loses its end: never both.
#define FN_TINTA_SIM -1         // 06240F
static void fnTxtCabe(TxtEstilo e, const char *s, float x, float yc, float maxW, int c, float a, int centro) {
  TxtLinha l;
  float f;
  if (!s || !s[0] || a <= 0.003f) return;
  { const int cr = c < 0 ? 6 : c, cg = c < 0 ? 36 : c, cb = c < 0 ? 15 : c;
  l = txt_linha(e, s, cr, cg, cb, 255);
  if (l.w > maxW) {
    f = maxW / (float)l.w;
    if (f < FN_CABE_MIN) { f = 1.0f; l = txt_linha_corta(e, s, cr, cg, cb, 255, maxW); }
    l.w = (int)(l.w * f); l.h = (int)(l.h * f); l.pw = (int)(l.pw * f); l.ph = (int)(l.ph * f);
  } }
  txt_desenhar_alpha(l, centro ? x - l.w * 0.5f : x, floorf(yc - l.h * 0.5f), a);
}
// Casa (2026-12-29): A SHORT PLACE THAT NEVER CUTS A WORD ("Starts right…", "Language…"): what does not fit in one line goes
// on two, around the same middle. Split where the longer half is the shortest. 1 = it comes out whole.
static int fnDuasLinhas(const char *s, float maxW, char *l1, size_t tam, const char **l2) {
  float melhor = 1e9f;
  *l2 = NULL;
  for (const char *p = s + 1; *p && *s; p++) {
    const int cjk = !strncmp(p, "\xEF\xBC\x88", 3);               // a wide "(": there are no spaces around it
    float w, w2;
    if ((*p != ' ' && !cjk) || (size_t)(p - s) >= tam) continue;
    memcpy(l1, s, (size_t)(p - s)); l1[p - s] = 0;
    w = (float)txt_largura(TXT_FN_33B, l1); w2 = (float)txt_largura(TXT_FN_33B, p + !cjk);
    if (w2 > w) w = w2;
    if (w < melhor) { melhor = w; *l2 = p + !cjk; }
  }
  if (!*l2) return 0;
  { const size_t n1 = (size_t)(*l2 - s); memcpy(l1, s, n1); l1[n1] = 0; if (n1 && l1[n1 - 1] == ' ') l1[n1 - 1] = 0; }
  return fnInteira(TXT_FN_33B, l1, maxW) && fnInteira(TXT_FN_33B, *l2, maxW);
}
static int fnCabeCurto(const char *s, float maxW) {
  char l1[160]; const char *l2;
  return fnInteira(TXT_FN_33B, s, maxW) || fnDuasLinhas(s, maxW, l1, sizeof l1, &l2);
}
static void fnTxtCurto(const char *s, float x, float yc, float maxW, float a) {
  char l1[160]; const char *l2;
  if (fnInteira(TXT_FN_33B, s, maxW) || (fnDuasLinhas(s, maxW, l1, sizeof l1, &l2), !l2)) { fnTxtCabe(TXT_FN_33B, s, x, yc, maxW, 255, a, 0); return; }
  fnTxtCabe(TXT_FN_33B, l1, x, yc - 18.0f, maxW, 255, a, 0);
  fnTxtCabe(TXT_FN_33B, l2, x, yc + 18.0f, maxW, 255, a, 0);
}
static void fnFundo(float a) {   // Casa (2026-12-28): the panel has a ground of its own (pnFundo)
  const GfxRect tela = { 0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H };
  GLuint tb = 0;
  if (player_aberto()) { gfx_cor(tela, 0, FN_COR_FUNDO, 0.80f * a); return; }   // the video goes on behind
  if (fnArteBase[0]) {
    GLuint t = tex_obter_larg(fnArteBase, 480);
    if (t) tb = gfx_desfocado(t, fnArteBase);
  }
  if (!tb) { gfx_cor(tela, 0, FN_COR_FUNDO, a); return; }
  gfx_rect(tela, tb, GFX_SNAP, 0.82f, 2.0f, 0, 0, FN_COR_TINTA, a);
  gfx_veu_css_base(tela, 0, 0.0f, 1.0f, 0.48f * a, 0.0f);
}
// The page is one of its own: where one goes back to, and what these are the versions of.
static void fnCabecalho(float a, int ptr) {
  char t[300], ep[96];
  float w, we = 0.0f;
  ep[0] = 0;
  if (fnEpE > 0) { snprintf(ep, sizeof ep, i18n("Temporada %d, episódio %d"), fnEpT, fnEpE); we = 28.0f + txt_largura(TXT_FN_38, ep); }
  if (nomeFolha[0]) snprintf(t, sizeof t, i18n("Versões de %s"), nomeFolha);
  else snprintf(t, sizeof t, "%s", i18n("Fontes"));
  gfx_icone((GfxRect){ 88, 48, 44, 44 }, "pl_chevron-left", FN_COR_BRANCO, a);
  w = fnTxt(TXT_FN_44B, t, 150.0f, 70.0f, 1824.0f - 150.0f - we, 255, 255, 255, a, 0);
  if (ep[0]) fnTxt(TXT_FN_38, ep, 150.0f + w + 28.0f, 72.0f, 1000.0f, 255, 255, 255, 0.76f * a, 0);
  if (ptr) ponteiro_alvo(88, 40, 62.0f + w, 60, NULL, fnPontVoltar, 0, 0);
}
static void fnBarra(float a, int ptr) {
  static const char *const NOME[FL_F_N] = { "Vídeo", "Idioma", "Áudio", "Peso do arquivo", "Fontes", "Outros" };
  const int tinta = plrui_linha_foco_tinta(), tem = fnTemFiltros();
  char t[96];
  // A value too long for the larger size takes the whole bar to the smaller one: six windows, one size.
  TxtEstilo ev = TXT_FN_35B;
  for (int k = 0; k < FL_F_N; k++) { fnTextoFiltro(k, nova.f[k], 1, t, sizeof t); if (txt_largura_fixa(TXT_FN_35B, t) > 216.0f) ev = TXT_FN_28B; }
  gfx_foco_grupo(GFX_FOCO_FN_FILTROS, 0, 0);
  for (int k = 0; k < FN_BARS; k++) {
    const GfxRect r = { 96.0f + k * 270.0f, 124.0f, k < FL_F_N ? 256.0f : 108.0f, 104.0f };
    const int sel = nova.zona == FN_Z_FILTROS && nova.bar == k;
    const int ativo = k < FL_F_N && (nova.f[k] || (k == FL_F_ADDON && nova.onde));
    const int c = sel ? tinta : 255;
    const float f = k < FL_F_N && !fnUtil(k) ? 0.45f : 1.0f;
    gfx_cor(r, 30.0f / r.h, FN_COR_BRANCO, (ativo ? 0.27f : 0.10f) * a);
    if (sel) plrui_linha_foco(r, 30.0f, a);
    if (k < FL_F_N) {
      fnTextoFiltro(k, nova.f[k], 1, t, sizeof t);
      fnTxt(TXT_FN_28, i18n(NOME[k]), r.x + 26.0f, r.y + 32.0f, r.w - 44.0f, c, c, c, (sel ? 0.92f : 0.76f) * f * a, 0);
      fnTxtCabe(ev, t, r.x + 26.0f, r.y + 70.0f, r.w - 40.0f,
                c, (sel || ativo ? 1.0f : 0.88f) * f * a, 0);
    } else fnTxtCabe(TXT_FN_28B, i18n("Zerar"), r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w - 24.0f, c, (tem ? 1.0f : 0.45f) * a, 1);
    if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontBar, NULL, k, 0);
  }
  gfx_foco_grupo_fim();
}
static void fnConta(float a) {
  char t[96];
  if (nova.modo == FN_M_BUSCA) snprintf(t, sizeof t, "%s", i18n("Ainda procurando"));
  else if (fnLin < 2) snprintf(t, sizeof t, "%s", i18n("Nenhuma outra versão"));
  else if (fnLin == 2) snprintf(t, sizeof t, "%s", i18n("Outra versão"));
  else snprintf(t, sizeof t, i18n("Outras %d versões"), fnLin - 1);
  fnTxt(fnDenso ? TXT_FN_33B : TXT_GF_36M, t, FN_X + 34.0f, FN_CONTA_Y, 520.0f, FN_COR_CONTA, a, 0);
}
static void fnOrdenar(float a, int ptr) {
  const GfxRect r = { 1354.0f, FN_CONTA_Y - FN_ORDEM_H * 0.5f, 470.0f, FN_ORDEM_H };
  const int sel = nova.zona == FN_Z_ORDEM && fnTemOrdem(), c = sel ? plrui_linha_foco_tinta() : 255;
  char t[128], nome[64];
  const float f = fnTemOrdem() ? 1.0f : 0.45f;    // always in its place, dim when there is nothing to put in order
  snprintf(nome, sizeof nome, "%s", i18n(FN_ORD[nova.ord]));
  if (!fnIdiomaEm("de tr el")) fnMinuscola(nome);   // inside the sentence
  snprintf(t, sizeof t, i18n("Ordenar: %s"), nome);
  gfx_foco_grupo(GFX_FOCO_FN_ORDEM, 0, 0);
  gfx_cor(r, 0.5f, FN_COR_BRANCO, 0.10f * a);
  if (sel) plrui_linha_foco(r, r.h * 0.5f, a);
  gfx_foco_grupo_fim();
  fnTxtCabe(fnDenso ? TXT_FN_33B : TXT_GF_36M, t, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w - 44.0f, c, f * a, 1);
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontOrdem, NULL, 0, 0);
}
// What a row says more than its twins (fnDistinguir).
static void fnTextoDif(int k, int d, char *out, size_t tam) {
  const FlVoz *v = &fnV[k];
  out[0] = 0;
  if (d == FN_D_AUDIO) fnTextoAudio(v, out, tam);
  else if (d == FN_D_ORIGEM && v->origem >= 0) snprintf(out, tam, "%s", fontefiltro_opcao(FONTEFILTRO_QUALIDADE, v->origem));
  else if (d == FN_D_GRUPO) snprintf(out, tam, "%s", fnRel[k]);
  else if (d == FN_D_FONTE) fnTextoFonte(v->addon, out, tam);
  else if (d == FN_D_EDICAO) snprintf(out, tam, "%s", v->pro & FL_BIT(FL_P_ESTENDIDA) ? i18n("Versão estendida") : "IMAX");
  else if (d == FN_D_PALAVRA) { char w[24]; fnPalavra(k, w); snprintf(out, tam, "%s", w); }
}
// Compact: what else is known of the file, after what the row says already, as long as it fits whole. The file first, where it
// comes from last.
static void fnMaisDetalhes(int k, int dif, char *b, size_t tam, float w) {
  static const int QUAIS[4] = { FN_D_ORIGEM, FN_D_EDICAO, FN_D_GRUPO, FN_D_FONTE };
  char t[96];
  if (!fnDenso) return;
  for (int i = 0; i < 4; i++) {
    const size_t q = strlen(b);
    if (QUAIS[i] == dif || !fnDiz(k, QUAIS[i])) continue;
    fnTextoDif(k, QUAIS[i], t, sizeof t);
    if (!t[0] || strstr(b, t) || q + strlen(t) + 3 > tam) continue;
    snprintf(b + q, tam - q, "%s%s", q ? ", " : "", t);
    if ((float)txt_largura(TXT_R_PAINEL, b) > w) b[q] = 0;
  }
}
static void fnLinhaTexto(int r, int sel, float yc, float a) {
  const int k = fnOrdem[r], c = sel ? plrui_linha_foco_tinta() : 255;
  const FlVoz *v = &fnV[k];
  const float f = sel || !v->contra ? 1.0f : 0.64f;
  const TxtEstilo e0 = fnDenso ? TXT_FN_33B : TXT_FN_40B;
  const float col = fnDenso ? 380.0f : 446.0f;
  char b0[160], b1[200], dif[96], gb[24];
  float w1;
  fnTextoGB(v->mb, gb, sizeof gb);
  w1 = fnTxt(fnDenso ? TXT_FN_32 : TXT_FN_37, gb, FN_X + FN_W - 34.0f, yc, 240.0f, c, c, c, f * a, 2);
  w1 = FN_W - 34.0f - col - 34.0f - (w1 > (fnDenso ? 124.0f : 150.0f) ? w1 : fnDenso ? 124.0f : 150.0f) - 16.0f;
  // Under a quality title the quality is already written: the row says language and audio. Everywhere else, quality first.
  if (fnMostraCentro(fnGrupo[r])) {
    fnTextoLingCol(v->linguas, e0, col - 32.0f, b0, sizeof b0);
    fnTextoCentro(v, b1, sizeof b1);
  } else {
    snprintf(b0, sizeof b0, "%s", i18n(FN_QUAL[v->qual]));
    fnTextoLingCol(v->linguas, TXT_R_PAINEL, w1, b1, sizeof b1);
  }
  fnTextoDif(k, fnDif[r], dif, sizeof dif);
  if (dif[0]) {
    const size_t q = strlen(b1);
    snprintf(b1 + q, sizeof b1 - q, "%s%s", q ? ", " : "", dif);
    if (txt_largura(TXT_R_PAINEL, b1) * FN_CABE_MIN > w1) snprintf(b1, sizeof b1, "%s", dif);   // the part that sets it apart is the one to keep
  }
  fnMaisDetalhes(k, fnDif[r], b1, sizeof b1, w1);
  fnTxtCabe(e0, b0, FN_X + 34.0f, yc, col - 32.0f, c, f * a, 0);
  fnTxtCabe(TXT_R_PAINEL, b1, FN_X + 34.0f + col, yc, w1, c, (sel ? 1.0f : 0.76f) * f * a, 0);
}
// The best one, apart from the others: the quality large, the language with the audio under it.
static void fnDesenharMelhor(float a, int ptr) {
  const GfxRect r = { FN_X, 260.0f, FN_W, FN_MELHOR_H };
  const FlVoz *v = &fnV[fnOrdem[0]];
  const int sel = nova.zona == FN_Z_LISTA && nova.row == 0, c = sel ? plrui_linha_foco_tinta() : 255;
  const char *q = i18n(FN_QUAL[v->qual]);
  const float col = fnDenso ? 380.0f : 446.0f, meio = r.h * 0.5f;
  char t[200], u[96], gb[24];
  float w;
  gfx_foco_grupo(GFX_FOCO_FN_MELHOR, 0, 0);
  gfx_cor(r, (fnDenso ? 30.0f : 36.0f) / r.h, FN_COR_BRANCO, 0.17f * a);
  if (sel) plrui_linha_foco(r, fnDenso ? 30.0f : 36.0f, a);
  gfx_foco_grupo_fim();
  fnTxt(fnDenso ? TXT_FN_28 : TXT_FN_32, i18n(fl_consigliata(v, fnTemPref) ? "Recomendada" : "A melhor que há"), r.x + 34.0f, r.y + (fnDenso ? 32.0f : 48.0f), col - 16.0f,
        c, c, c, (sel ? 1.0f : 0.8f) * a, 0);
  fnTxtCabe(fnDenso ? txt_largura(TXT_FN_46B, q) > col - 16.0f ? TXT_FN_38B : TXT_FN_46B : txt_largura(TXT_FN_62B, q) > 430 ? TXT_FN_50B : TXT_FN_62B,
            q, r.x + 34.0f, r.y + (fnDenso ? 74.0f : 106.0f), col - 16.0f, c, a, 0);
  fnTextoGB(v->mb, gb, sizeof gb);
  w = fnTxt(fnDenso ? TXT_FN_37 : TXT_FN_40B, gb, r.x + r.w - 34.0f, r.y + meio, 260.0f, c, c, c, a, 2);
  w = r.w - 34.0f - col - 34.0f - (w > 0.0f ? w + 24.0f : 0.0f);
  t[0] = 0;
  if (v->audio != FL_A_NADA || v->origem >= 0 || v->codec >= 0) fnTextoCentro(v, t, sizeof t);
  if (v->pro & (FL_BIT(FL_P_ESTENDIDA) | FL_BIT(FL_P_IMAX))) {
    const size_t k = strlen(t);
    snprintf(u, sizeof u, "%s", v->pro & FL_BIT(FL_P_ESTENDIDA) ? i18n("Versão estendida") : "IMAX");
    if (k && v->pro & FL_BIT(FL_P_ESTENDIDA) && !fnIdiomaEm("de")) fnMinuscola(u);
    snprintf(t + k, sizeof t - k, "%s%s", k ? ", " : "", u);
  }
  fnMaisDetalhes(fnOrdem[0], FN_D_EDICAO, t, sizeof t, w);
  fnTextoLing(v->linguas, u, sizeof u);
  { char l1[96]; const char *l2 = NULL;                          // the names in two lines, before giving up with "and 2 more"
    const int duas = !fnDenso && txt_largura(TXT_FN_35B, u) > w && fnDuasLinhas(u, w, l1, sizeof l1, &l2);
    const float x = r.x + 34.0f + col, y = r.y + (t[0] ? fnDenso ? 35.0f : 63.0f : meio);
    if (duas) {
      fnTxtCabe(TXT_FN_33B, l1, x, y - 18.0f, w, c, a, 0);
      fnTxtCabe(TXT_FN_33B, l2, x, y + 18.0f, w, c, a, 0);
    } else {
      fnTextoLingCol(v->linguas, fnDenso ? TXT_FN_33B : TXT_FN_35B, w, u, sizeof u);
      fnTxtCabe(fnDenso ? TXT_FN_33B : TXT_FN_35B, u, x, y, w, c, a, 0);
    }
    fnTxtCabe(TXT_R_PAINEL, t, x, r.y + (fnDenso ? 76.0f : duas ? 124.0f : 111.0f), w, c, (sel ? 1.0f : 0.8f) * a, 0); }
  if (ptr) ponteiro_alvo(r.x, r.y, r.w, r.h, fnPontLinha, NULL, 0, 0);
}
static float fnVisivel(float y, float topo) {   // fades in the 12 px under the top edge, whole below
  float v = (y - topo + 12.0f) / 24.0f;
  return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}
static void fnDesenharLista(float a, int ptr) {
  const float topo = FN_LISTA_Y, base = topo - nova.rol;
  int antes[5], ini = 1, fim;
  char t[128];
  while (ini < fnLin && base + fnY[ini] + FN_L_H < topo) ini++;
  for (fim = ini; fim < fnLin && base + fnY[fim] - 60.0f < NV_LAYOUT_REAL_H; fim++) ;
  // Casa (2026-12-27): not scrolled, the selection may be coming down from the order or the best one: it is not cut at
  // the list's top edge on its way (nothing of the list is above it then).
  if (nova.rol < 0.5f) gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);
  gfx_recorte_dentro((GfxRect){ FN_X - 24.0f, topo, FN_W + 48.0f, NV_LAYOUT_REAL_H - topo }, antes);
  if (nova.rol >= 0.5f) gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);
  for (int r = ini; r < fim; r++) {
    const GfxRect lr = { FN_X, base + fnY[r], FN_W, FN_L_H };
    const float ra = a * fnVisivel(lr.y + FN_L_H * 0.5f, topo);
    gfx_cor(lr, FN_L_RAIO / lr.h, FN_COR_BRANCO, 0.08f * ra);
    if (nova.zona == FN_Z_LISTA && nova.row == r) plrui_linha_foco(lr, FN_L_RAIO, a);
    if (ptr) ponteiro_alvo_faixa(lr.x, lr.y, lr.w, lr.h, topo, NV_LAYOUT_REAL_H, fnPontLinha, NULL, r, 0);
  }
  gfx_foco_grupo_fim();
  for (int r = ini; r < fim; r++) {
    const float y = base + fnY[r];
    const FlVoz *v = &fnV[fnOrdem[r]];
    if (fnTemTit(r)) {
      fnTextoGrupo(fnGrupo[r], v->linguas, t, sizeof t);
      fnTxt(FN_L_TIT, t, FN_X + 34.0f, y - FN_TIT_Y, FN_W - 68.0f, 255, 255, 255, a * fnVisivel(y - FN_TIT_Y, topo), 0);
    }
    fnLinhaTexto(r, nova.zona == FN_Z_LISTA && nova.row == r, y + FN_L_H * 0.5f,
                 a * fnVisivel(y + FN_L_H * 0.5f, topo));
  }
  gfx_recorte_volta(antes);
}
static const char *fnAcaoServico(const OndeVer *o) {
  switch (ondever_estado(o->nome)) {
    case ONDE_ABRIR: return ondever_titulo(alvoPedido, o->nome) ? "Abrir o título" : "Abrir app";
    case ONDE_LOJA: return "Ver na loja";
    case ONDE_PROCURAR: return "Procurar na loja";
    default: return "Disponível neste serviço";
  }
}
// Casa (2026-12-28): the words of the other lists, for the page and for the panel. v: what is on the right (or under, in
// the panel). 0 = nothing to write.
static void fnTituloOutras(char *out, size_t tam) {
  snprintf(out, tam, "%s", nova.modo == FN_M_TIRA ? i18n("Tire um filtro") : nova.modo == FN_M_ONDE ? nomeFolha : i18n("O que você pode fazer"));
}
static int fnTextoOutras(int r, char *t, size_t tam, char *v, size_t vtam, char *logo, size_t ltam) {
  char nome[96];
  t[0] = v[0] = logo[0] = 0;
  if (nova.modo == FN_M_TIRA) {
    const int k = fnTiraFiltro(r);
    if (k < 0) { snprintf(t, tam, "%s", i18n("Limpar todos os filtros")); fnTextoVersoes(fnN, v, vtam); }
    else {
      fnTextoFiltro(k, nova.f[k], 1, nome, sizeof nome);
      snprintf(t, tam, i18n("Tirar %s"), nome);
      fnTextoVersoes(fl_conta(fnV, fnN, nova.f, k, 0), v, vtam);
    }
  } else if (nova.modo == FN_M_ONDE) {
    OndeVer o;
    if (!ondever_item(alvoPedido, r, &o)) return 0;
    snprintf(t, tam, "%s", o.nome);
    snprintf(v, vtam, "%s", i18n(fnAcaoServico(&o)));
    snprintf(logo, ltam, "%s", o.logo);
  } else snprintf(t, tam, "%s", i18n(r ? "Onde ver" : "Buscar de novo"));
  return 1;
}
static void fnLogoServico(const char *logo, float x, float yc, float a) {
  const GLuint tex = logo[0] ? tex_obter_larg(logo, 56) : 0;
  if (!tex) return;
  gfx_tex_aspect_atual = tex_aspecto(logo);
  gfx_rect((GfxRect){ x, yc - 28.0f, 56, 56 }, tex, GFX_CARD, 0, 0, 0, 0.25f, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0;
}
// The other lists of the right side: which filter to take off, the services, what to do with nothing found.
static void fnDesenharOutras(float a, int ptr) {
  const float topo = 312.0f, base = 324.0f - nova.rol;
  const int nl = fnLinhas();
  int antes[5];
  char t[160], v[96], logo[sizeof ((OndeVer *)0)->logo];
  fnTituloOutras(t, sizeof t);
  fnTxt(TXT_FN_42B, t, FN_X + 34.0f, 286.0f, FN_W - 68.0f, 255, 255, 255, a, 0);
  if (nova.rol < 0.5f) gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);   // Casa (2026-12-27): as in fnDesenharLista
  gfx_recorte_dentro((GfxRect){ FN_X - 24.0f, topo, FN_W + 48.0f, NV_LAYOUT_REAL_H - topo }, antes);
  if (nova.rol >= 0.5f) gfx_foco_grupo(GFX_FOCO_FN_LISTA, 0, base);
  for (int r = 0; r < nl; r++) {
    const GfxRect lr = { FN_X, base + r * FN_PASSO, FN_W, FN_LINHA_H };
    if (lr.y > NV_LAYOUT_REAL_H || lr.y + lr.h < topo) continue;
    gfx_cor(lr, 28.0f / lr.h, FN_COR_BRANCO, 0.08f * a);
    if (nova.zona == FN_Z_LISTA && nova.row == r) plrui_linha_foco(lr, 28.0f, a);
    if (ptr) ponteiro_alvo_faixa(lr.x, lr.y, lr.w, lr.h, topo, NV_LAYOUT_REAL_H, fnPontLinha, NULL, r, 0);
  }
  gfx_foco_grupo_fim();
  for (int r = 0; r < nl; r++) {
    const float y = base + r * FN_PASSO, yc = y + FN_LINHA_H * 0.5f;
    const int sel = nova.zona == FN_Z_LISTA && nova.row == r, c = sel ? plrui_linha_foco_tinta() : 255;
    float x = FN_X + 34.0f, w;
    if (y > NV_LAYOUT_REAL_H || y + FN_LINHA_H < topo) continue;
    if (!fnTextoOutras(r, t, sizeof t, v, sizeof v, logo, sizeof logo)) continue;
    if (nova.modo == FN_M_ONDE) { fnLogoServico(logo, x, yc, a); x += 80.0f; }
    // The right side takes what the name leaves free ("Available on this service" is long), never less than 470.
    w = FN_X + FN_W - 32.0f - 24.0f - x - (t[0] ? (float)txt_largura(TXT_FN_40B, t) : 0.0f);
    w = fnTxt(TXT_FN_37, v, FN_X + FN_W - 32.0f, yc, w > 470.0f ? w : 470.0f, c, c, c, (sel ? 1.0f : 0.76f) * a, 2);
    fnTxt(TXT_FN_40B, t, x, yc, FN_X + FN_W - 32.0f - w - 24.0f - x, c, c, c, a, 0);
  }
  gfx_recorte_volta(antes);
}
// Everything where it will be: the pieces take the place of these shapes, nothing moves.
static void fnSagoma(float x, float y, float w, float h, float raio, float a) {
  gfx_esqueleto((GfxRect){ x, y, w, h }, raio / h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}
static void fnDesenharBusca(float a) {
  const int grupos = nova.ord != FL_ORD_GRANDES && nova.ord != FL_ORD_LEVES;
  fnSagoma(96.0f, 584.0f, 620.0f, 134.0f, 34.0f, a);
  fnSagoma(96.0f, 732.0f, 620.0f, 150.0f, 34.0f, a);
  fnSagoma(122.0f, 896.0f, 380.0f, 38.0f, 12.0f, a);
  fnSagoma(186.0f, 941.0f, 300.0f, 32.0f, 12.0f, a);
  fnSagoma(FN_X, 260.0f, FN_W, FN_MELHOR_H, fnDenso ? 30.0f : 36.0f, a);
  if (grupos) fnSagoma(FN_X + 34.0f, FN_LISTA_Y + (fnDenso ? 10.0f : 18.0f), 190.0f, fnDenso ? 30.0f : 34.0f, 12.0f, a);
  for (float y = FN_LISTA_Y + (!grupos ? 12.0f : fnDenso ? 50.0f : 66.0f); y < NV_LAYOUT_REAL_H; y += FN_L_PASSO) fnSagoma(FN_X, y, FN_W, FN_L_H, FN_L_RAIO, a);
}

// ---------------------------------------------------------------- the left side
static void fnSinal(float x, float yc, int s, float a) {   // in a box of 42
  if (s == FL_S_SIM) gfx_icone((GfxRect){ x + 3.0f, yc - 18.0f, 36.0f, 36.0f }, "aj_check", FN_COR_SIM, a);
  else if (s == FL_S_NADA) gfx_cor((GfxRect){ x + 10.0f, yc - 2.3f, 22.0f, 4.6f }, 0.5f, FN_COR_BRANCO, 0.55f * a);
  else {
    gfx_cor((GfxRect){ x + 18.0f, yc - 15.5f, 6.0f, 20.0f }, 0.5f, FN_COR_NAO, a);
    gfx_cor((GfxRect){ x + 17.5f, yc + 8.5f, 7.0f, 7.0f }, 0.5f, FN_COR_NAO, a);
  }
}
static void fnTextoTitulo(const FlVoz *v, char *out, size_t tam) {
  const int t = fl_titulo(v, &fnV[fnOrdem[0]], !fnPainel && fnTocando && v->id == atual, fnTemFiltros(), fnTemPref);   // the panel says it on the card
  char nome[48];
  int b[3];
  if (t == FL_T_SO_LINGUA) {
    if (fnBits(v->linguas, b, 3) != 1) { snprintf(out, tam, "%s", i18n("Só em outros idiomas")); return; }
    fnNomeLing(fnLing[b[0]], 1, nome, sizeof nome);
  } else if (t == FL_T_IGUAL_SO_PREF) fnNomeLing(fnPref, 1, nome, sizeof nome);
  else { snprintf(out, tam, "%s", i18n(t == FL_T_OUTRO && strchr(alvoPedido, ':') ? "Parece ser outro episódio" : FN_TIT[t])); return; }
  snprintf(out, tam, i18n(fnPainel && t == FL_T_IGUAL_SO_PREF ? "Como a melhor, em %s" : FN_TIT[t]), nome);   // the long one does not fit in the panel
}
// Why there is nothing, with the words the sheet always had.
static void fnCausa(char *out, size_t tam) {
  char causa[200];
  int p2p, semDebrid;
  for (int i = 0; i < n; i++) if (ehInformativa(&lista[i])) {   // the add-on itself says why
    nv_limpar_texto(lista[i].descricao[0] ? lista[i].descricao : lista[i].rotulo, out, tam, NV_LIMPA_UMA_LINHA);
    if (out[0]) return;
  }
  if (n > 0) { snprintf(out, tam, "%s", i18n("Nenhuma fonte passa pelos filtros")); return; }
  p2p = stream_torrents_para_p2p();
  semDebrid = descartadosSemDebrid - descartadosP2P;
  if (p2p > 0) snprintf(out, tam, "%s. %s", i18n("As fontes desta lista são P2P (torrent)"), i18n("Ligue o P2P em Ajustes ou conecte uma conta de debrid."));
  else if (semDebrid > 0 && !debrid_ativo()) {
    snprintf(causa, sizeof causa, i18n("%d fontes precisam de uma conta de debrid, e nenhuma está ligada"), semDebrid);
    snprintf(out, tam, "%s. %s", causa, i18n("Conecte uma conta de debrid."));
  } else if (addons_motivo_vazio(causa, sizeof causa)) snprintf(out, tam, "%s", causa);
  else snprintf(out, tam, "%s", i18n("Nenhuma fonte tem este título agora."));
}
// On the picture, the last line always at the same height. Two lines come out about as long as each other: the narrowest
// width that still gives two (a single word alone on the second line was what one saw first).
static void fnTitulo(const char *t, float a) {
  static char feito[200];
  static TxtEstilo e;
  static float larg, passo, h;
  if (!t[0]) return;
  if (strcmp(feito, t)) {
    float lo = 180.0f, hi = 564.0f;
    snprintf(feito, sizeof feito, "%s", t);
    e = TXT_FN_52B; passo = 54.0f;
    h = txt_bloco(e, t, 255, 255, 255, 126, 0, hi, passo, 0, 4);
    if (h > passo * 2.5f) { e = TXT_FN_44B; passo = 46.0f; h = txt_bloco(e, t, 255, 255, 255, 126, 0, hi, passo, 0, 4); }
    if (h > passo * 1.5f && h < passo * 2.5f)
      while (hi - lo > 6.0f) {
        const float m = (lo + hi) * 0.5f;
        if (txt_bloco(e, t, 255, 255, 255, 126, 0, m, passo, 0, 4) < passo * 2.5f && txt_largura(e, t) < m * 2.0f) hi = m; else lo = m;
      }
    larg = hi;
    if (h > passo * 2.5f) h = passo * 2.0f;
  }
  txt_bloco(e, t, 255, 255, 255, 126, 546.0f - h, larg, passo, a, 2);
}
// Casa (2026-12-28): the pieces of the explanation, shared by the page and by the panel.
static const char *fnResolucao(const FlVoz *v) {
  return v->qual <= FL_Q_4K ? "4K" : v->qual == FL_Q_1080 ? "1080p" : v->qual == FL_Q_720 ? "720p" : v->qual == FL_Q_SD ? "SD" : "–";
}
// Lines of the explanation, each with its sign.
static void fnFraseRede(const FlVoz *v, int sinal, float xs, float yc, float w, float a) {
  if (v->rede == FL_R_NADA) return;
  fnSinal(xs, yc, sinal, nova.redeA * a);
  fnTxtCurto(i18n(FN_REDE[v->rede]), xs + 64.0f, yc, w, nova.redeA * a);
}
static void fnEtiquetas(const char *res, const FlQuadro *q, const float EX[3], const float EW[3], float y, float a) {
  const char *etq[3] = { res, "HDR", "Dolby Vision" };
  for (int k = 0; k < 3; k++) {
    const GfxRect r = { EX[k], y, EW[k], 56 };
    const int s = q->etq[k];
    if (s == FL_E_SIM) gfx_cor(r, 18.0f / 56.0f, FN_COR_SIM, a);
    else gfx_cor(r, 18.0f / 56.0f, FN_COR_BRANCO, (s == FL_E_TALVEZ ? 0.17f : 0.07f) * a);
    fnTxtCabe(TXT_FN_33B, etq[k], r.x + r.w * 0.5f, r.y + 28.0f, r.w - 20.0f, s == FL_E_SIM ? FN_TINTA_SIM : 255, (s == FL_E_SEM ? 0.45f : s == FL_E_NAO ? 0.7f : 1.0f) * a, 1);
    if (s == FL_E_NAO) {
      const float w = txt_largura(TXT_FN_33B, etq[k]) + 8.0f;
      gfx_cor((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + 27.0f, w, 2.5f }, 0.5f, FN_COR_BRANCO, 0.6f * a);
    }
  }
}
// ALL the languages of the version, the preferred one first ("Italian and 2 more" did not say which): "In Italian, English and
// French". Without the preferred one: "Only in English and Spanish". What does not fit in two lines ends in "and 3 more".
static void fnTextoQuadroLing(const FlVoz *v, const FlQuadro *q, float maxW, char *t, size_t tam) {
  int b[FL_LINGUAS];
  const int k = fnBits(v->linguas, b, FL_LINGUAS);
  const char *frase = i18n(q->lingua == FL_L_OUTRA ? "Só em %s" : "Áudio em %s");
  if (q->lingua == FL_L_NADA) { snprintf(t, tam, "%s", i18n("Idioma não informado")); return; }
  if (q->lingua == FL_L_OUTRAS || k < 1) { snprintf(t, tam, "%s", i18n("Outros idiomas")); return; }
  for (int m = k < 8 ? k : 8; m > 0; m--) {
    char l[320] = "", nome[64], d[400];
    for (int i = 0; i < m; i++) {
      fnNomeLing(fnLing[b[i]], 1, nome, sizeof nome);
      if (i && i == m - 1 && m == k) { snprintf(d, sizeof d, i18n("%s e %s"), l, nome); snprintf(l, sizeof l, "%s", d); }
      else { const size_t n0 = strlen(l); snprintf(l + n0, sizeof l - n0, "%s%s", i ? ", " : "", nome); }
    }
    if (m < k) { snprintf(d, sizeof d, i18n("%s e mais %d"), l, k - m); snprintf(l, sizeof l, "%s", d); }
    snprintf(t, tam, frase, l);
    if (fnCabeCurto(t, maxW)) return;
  }
}
// What the audio is, and the subtitles.
static void fnTextoQuadroAudio(const FlVoz *v, char *t, size_t tam) {
  char leg[96];
  t[0] = 0;
  if (v->audio != FL_A_NADA) fnTextoAudio(v, t, tam);
  if (!(v->pro & FL_BIT(FL_P_LEG))) { if (!t[0]) snprintf(t, tam, "%s", i18n("Tipo de áudio não informado")); return; }
  snprintf(leg, sizeof leg, "%s", i18n("Com legendas"));
  if (!t[0]) { snprintf(t, tam, "%s", leg); return; }
  if (!fnIdiomaEm("de")) fnMinuscola(leg);
  { const size_t k = strlen(t); snprintf(t + k, tam - k, ", %s", leg); }
}
// WHAT ONE GETS WITH THIS VERSION: the languages, the picture, then what happens when it is chosen. Always in the same spot.
static void fnQuadros(const FlVoz *v, float a) {
  const char *res = fnResolucao(v);
  static const float EX[3] = { 126, 268, 392 }, EW[3] = { 132, 114, 248 };
  FlQuadro q;
  char t[420], nome[64];
  fl_quadro(v, telaHdr, telaDv, ajustes_fonte_hdr() == 2, &q);
  gfx_cor((GfxRect){ 96, 584, 620, 134 }, 34.0f / 134.0f, FN_COR_BRANCO, 0.09f * a);
  gfx_cor((GfxRect){ 96, 732, 620, 150 }, 34.0f / 150.0f, FN_COR_BRANCO, 0.09f * a);
  fnTextoQuadroLing(v, &q, 516.0f, t, sizeof t);
  { const int duas = !fnInteira(TXT_FN_33B, t, 516.0f);          // two lines of languages: a little higher, to leave room below
    fnSinal(122.0f, 624.0f, q.sinal[2], a);
    fnTxtCurto(t, 186.0f, duas ? 629.0f : 626.0f, 516.0f, a);
    fnTextoQuadroAudio(v, t, sizeof t);
    fnTxtCabe(TXT_FN_32, t, 186.0f, duas ? 686.0f : 676.0f, 516.0f, 200, a, 0); }
  fnSinal(122.0f, 766.0f, q.sinal[1], a);
  snprintf(t, sizeof t, i18n(FN_TV[q.tv]), res);
  fnTxtCabe(TXT_FN_33B, t, 186.0f, 768.0f, 516.0f, 255, a, 0);
  fnEtiquetas(res, &q, EX, EW, 804.0f, a);
  fnSinal(122.0f, 913.0f, q.sinal[3], a);
  fnTxtCabe(TXT_FN_33B, i18n(FN_INICIO[q.inicio]), 186.0f, 915.0f, 530.0f, 255, a, 0);
  nv_limpar_texto(lista[v->id].provedor, nome, sizeof nome, NV_LIMPA_UMA_LINHA);
  if (nome[0]) { snprintf(t, sizeof t, i18n("Fonte: %s"), nome); fnTxtCabe(TXT_FN_32, t, 186.0f, 955.0f, 530.0f, 200, a, 0); }
  fnFraseRede(v, q.sinal[0], 122.0f, 1019.0f, 530.0f, a);
}
// Casa (2026-12-29): the badges of the user's own pack (B81, B83), on the picture of the version one is on. The rows
// have no room for them without losing the audio, so this is the one place of the list that shows them. Only with a
// pack of the user: everybody else keeps the picture clean. They come as the pack made them, white logos included, so
// they stand on a dark plate that keeps them readable on a bright picture. At most two rows: the title below takes the
// last 108 px and never touches them. Nothing shows until every image has come (or failed), so the plate never grows.
#define FN_SELO_H 40.0f
#define FN_SELO_W 560.0f
static void fnSelos(const FlVoz *v, float a) {
  Stream *s = &lista[v->id];
  int k, l = 0, tot, corte = 0, linhas, falta = 0;
  float w[2] = { 0, 0 };
  GfxRect p;
  if (selospacote_ativo() < 0 || !selosPacoteVisiveis(s)) return;
  tot = (int)s->nSelosPacote;
  // Every badge is measured once, and asked for even when another one is still missing: they download together.
  // The first row takes what fits, the second one the rest.
  for (k = 0; k < tot; k++) {
    const SeloFiltro *f = selospacote_filtro(s->selosPacote[k]);
    const int img = f && f->imagem[0] && tex_obter_larg(f->imagem, 128);
    float m;
    if (!f) continue;
    if (!img && f->imagem[0] && !seloSemImagem(f->imagem)) { falta = 1; continue; }
    m = selosDesenhar(s->selosPacote + k, 1, 0, 0, FN_SELO_W, FN_SELO_H, 0, 1, 0, 1);
    if (!img && m < 19.0f && f->nome[0]) { falta = 1; continue; }     // a name whose letters are not drawn yet: only its margins
    if (!l && w[0] > 0.0f && w[0] + 8.0f + m > FN_SELO_W) { l = 1; corte = k; }
    if (l && w[1] > 0.0f && w[1] + 8.0f + m > FN_SELO_W) { tot = k; break; }
    w[l] += (w[l] > 0.0f ? 8.0f : 0.0f) + m;
  }
  if (falta) return;
  if (!l) corte = tot;
  linhas = w[1] > 0.0f ? 2 : 1;
  if (w[0] <= 0.0f) return;
  p = (GfxRect){ 112, 276, (w[0] > w[1] ? w[0] : w[1]) + 28.0f, linhas * FN_SELO_H + (linhas - 1) * 12.0f + 20.0f };
  gfx_cor(p, 16.0f / p.h, 0.06f, 0.07f, 0.08f, 0.82f * a);
  for (l = 0; l < linhas; l++)
    selosDesenhar(s->selosPacote + (l ? corte : 0), l ? tot - corte : corte, p.x + 14.0f, p.y + 10.0f + l * (FN_SELO_H + 12.0f),
                  FN_SELO_W + 1.0f, FN_SELO_H, a, 1.0f, 0, 0);
}
static void fnEsquerda(float a) {
  const GfxRect img = { 96, 260, 620, 308 };
  const char *arte = fnArte;
  GLuint tex;
  char t[420];
  if (fnArteBase[0] && (!arte[0] || tex_falhou(arte))) arte = fnArteBase;   // no picture of this episode: the one of the series
  tex = arte[0] ? tex_obter_larg(arte, 620) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_card_forcar_cover_atual = 1.0f;      // the frame is wider than the art: fill it, no bars at the sides
    gfx_veu_card_limpar(); gfx_veu_card_por(0.58f, 0.6f); gfx_veu_card_por(0.25f, 0.7f);   // for the title: 0 at the middle, 60 % at three quarters
    gfx_rect(img, tex, GFX_CARD, 0, 0, 0, 36.0f / img.h, 0, 0, 0, a);
    gfx_veu_card_limpar();
    gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0;
  } else fnSagoma(img.x, img.y, img.w, img.h, 36.0f, a);
  switch (nova.modo) {
    case FN_M_BUSCA: fnTitulo(i18n("Procurando as versões"), a); return;
    case FN_M_ONDE:
      fnTitulo(i18n("Onde ver"), a);
      txt_bloco(TXT_R_PAINEL, i18n("Disponibilidade: TMDB / JustWatch."), FN_COR_NOTA, 96, 604, 620, 46, a, 3);
      return;
    case FN_M_TIRA:
      fnTitulo(i18n("Nenhuma versão assim"), a);
      txt_bloco(TXT_FN_37, i18n("À direita você vê quantas encontra tirando um filtro de cada vez."), 255, 255, 255, 96, 604, 620, 50, 0.84f * a, 4);
      return;
    case FN_M_SEM:
      fnTitulo(i18n("Nenhuma versão encontrada"), a);
      fnCausa(t, sizeof t);
      txt_bloco(TXT_FN_37, t, 255, 255, 255, 96, 604, 620, 50, 0.84f * a, 8);
      return;
    default: break;
  }
  { const FlVoz *v = &fnV[fnOrdem[nova.row < fnLin ? nova.row : 0]];
    fnTextoTitulo(v, t, sizeof t);
    fnTitulo(t, a);
    fnSelos(v, a);
    fnQuadros(v, a); }
}

static void fnDesenharPop(float a, int ptr) {
  const int ord = nova.popDes == FN_POP_ORDEM, nl = nova.popN, vis = nl < fnPopVis() ? nl : fnPopVis();
  const float w = fnPainel ? 536.0f : 520.0f, h = 32.0f + vis * 82.0f;
  float x = ord ? 1304.0f : 96.0f + nova.popDes * 270.0f, ini, pa = 0.0f;
  float y = ord ? FN_CONTA_Y + FN_ORDEM_H * 0.5f + 12.0f : 244.0f, ox = ord ? 1589.0f : 96.0f + nova.popDes * 270.0f + 128.0f, oy = ord ? FN_CONTA_Y + FN_ORDEM_H * 0.5f : 228.0f;
  int antes[5], tinta = plrui_linha_foco_tinta();
  char t[16];
  if (x > 1304.0f) x = 1304.0f;
  if (fnPainel) {                            // aligned to the right; the last three filters open upwards
    const float ry = 128.0f + nova.popDes * PN_PASSO;
    const int cima = !ord && nova.popDes >= 3;
    x = 1352.0f; ox = ord ? 1738.0f : 1620.0f;
    y = ord ? 120.0f : cima ? ry - 8.0f - h : ry + PN_PASSO;
    oy = ord ? 108.0f : cima ? ry : ry + PN_LINHA_H;
  }
  ini = gfx_submenu_ini(&nova.jan, ox, oy, nova.pop >= 0, &pa);
  if (!ini) return;
  pa *= a;
  { const GfxRect r = { x, y, w, h };
    gfx_rect((GfxRect){ x - 60, y - 20, w + 120, h + 140 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.4f * pa);
    gfx_cor(r, 38.0f / (h < w ? h : w), FN_COR_POP, pa);
    gfx_anel(r, 38.0f / (h < w ? h : w), 1.5f, FN_COR_BRANCO, 0.17f * pa); }
  gfx_recorte_dentro((GfxRect){ x + 4.0f, y + 16.0f, w - 8.0f, vis * 82.0f }, antes);
  { const float peso = gfx_lg_foco_peso(1.0f);
    gfx_foco_grupo(GFX_FOCO_FN_POP, x, y + 16.0f - nova.popRol);
    for (int k = 0; k < nl; k++) {
      const GfxRect r = { x + 16.0f, y + 16.0f + k * 82.0f - nova.popRol, w - 32.0f, 82.0f };
      if (r.y + r.h < y || r.y > y + h) continue;
      if (k == nova.popF) plrui_linha_foco(r, 26.0f, pa);
      if (ptr && nova.pop >= 0) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y + 16.0f, y + 16.0f + vis * 82.0f, fnPontVoz, NULL, k, 0);
    }
    gfx_foco_grupo_fim();
    gfx_lg_foco_peso(peso); }
  for (int k = 0; k < nl; k++) {
    const FnVoz *v = &nova.voz[k];
    const float ry = y + 16.0f + k * 82.0f - nova.popRol, yc = ry + 41.0f, rx = x + 40.0f, rd = x + w - 40.0f;
    const int sel = k == nova.popF, c = sel ? tinta : 255;
    const float f = sel ? 1.0f : v->conta == 0 ? 0.5f : 1.0f;
    float cw = 0.0f;
    if (ry + 82.0f < y || ry > y + h) continue;
    if (fnAtiva(v)) gfx_icone((GfxRect){ rx + 3.0f, yc - 19.0f, 38.0f, 38.0f }, "aj_check", c / 255.0f, c / 255.0f, c / 255.0f, pa);
    if (v->conta >= 0) {
      snprintf(t, sizeof t, "%d", v->conta);
      fnTxt(TXT_R_PAINEL, t, rd, yc, 120.0f, c, c, c, (sel ? 1.0f : 0.72f) * f * pa, 2);
      cw = txt_largura_fixa(TXT_R_PAINEL, t) + 16.0f;
    }
    fnTxt(TXT_FN_38, v->t, rx + 58.0f, yc, rd - cw - rx - 58.0f, c, c, c, f * pa, 0);
  }
  gfx_recorte_volta(antes);
  gfx_janela_fim(ini);
}

// The whole screen is this one: app.c draws nothing underneath (the page of the title was a full layer thrown away).
int stream_folha_cobre(void) { return folhaNova && aberta && anim > 0.995f && !player_aberto(); }
static void novaDesenhar(Uint32 agora) {
  const float a = anim;
  const int ptr = aberta && ponteiro_ativo(), pag = ptr && !detAberto && !ptAberto && nova.pop < 0;
  const int ord = nova.popDes == FN_POP_ORDEM;
  static float veu;                 // of the page behind a window
  static Uint32 veuT;
  if (a < 0.005f) return;
  novaEmDia();
  { ESCALA_REAL_INI();
    const float dt = agora - veuT > 100 ? 0.1f : (agora - veuT) / 1000.0f;
    const float peso = gfx_lg_foco_peso(gfx_lg_foco_sob_janela(nova.pop >= 0 || detAberto || ptAberto));
    const int temLista = nova.modo == FN_M_LISTA, temConta = temLista || nova.modo == FN_M_BUSCA;
    veuT = agora;
    veu = ajustes_animacoes_reduzidas() ? (nova.pop >= 0) : anim_mola(veu, nova.pop >= 0 ? 1.0f : 0.0f, dt, 16.0f);
    if (fnPainel) { pnDesenhar(agora, veu, peso, ptr, pag); ESCALA_REAL_FIM(); return; }   // Casa (2026-12-28)
    if (ptr) ponteiro_camada();
    fnFundo(a);
    if (nova.modo == FN_M_BUSCA) fnDesenharBusca(a);
    else if (temLista) fnDesenharLista(a, pag);
    else fnDesenharOutras(a, pag);
    gfx_veu_css_base((GfxRect){ 0, 981, NV_LAYOUT_REAL_W, 99 }, 0, 0.0f, 1.0f, 0.9f * a, 0.0f);
    if (temLista) fnDesenharMelhor(a, pag);
    fnEsquerda(a);
    fnCabecalho(a, pag);
    if (veu > 0.004f) {
      // The row the window belongs to stays above the veil, as in the design.
      if (ord) fnBarra(a, 0);
      else if (temConta) { fnConta(a); fnOrdenar(a, 0); }
      gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H }, 0, FN_COR_VEU, 0.5f * veu * a);
      if (!ord) fnBarra(a, 0); else if (temConta) { fnConta(a); fnOrdenar(a, 0); }
    } else { fnBarra(a, pag); if (temConta) { fnConta(a); fnOrdenar(a, pag); } }
    gfx_lg_foco_peso(peso);
    if (ptr && nova.pop >= 0) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H, NULL, fnPontFora, 0, 0); }
    fnDesenharPop(a, ptr);
    ESCALA_REAL_FIM(); }
  if (detAnim > .01f || ptAnim > .01f) {
    ESCALA_INI();
    { const float w = 820.0f, x = (NV_TELA_W - w) * 0.5f;
      if (detAnim > .01f) desenhaDetalhe(x, w, ptr);
      if (ptAnim > .01f) desenhaPartes(x, w, ptr && ptAberto, agora); }
    ESCALA_FIM();
  }
}
#include "fontespainel.inc"   // Casa (2026-12-28): the same versions beside the film
