// Casa (2026-12-29): WHAT THE LIST SAYS ABOUT A SOURCE, with twenty names as ten add-ons really write them (fixtures/fonti_vere.json).
// The photo of rustyjame5 (2.1.8, 29/12) said "Connection not measured yet" on a file whose weight was on the screen, and cut
// "Starts right…". Here: with the line known every row whose weight and length are known says how it will play, without it
// nothing is said and nothing moves when it comes, the languages are all written with the preferred one first, the automatic
// choice does not change with the measure, and in the 31 languages no word of the left side is cut.
//   bash tests/fontesinfo.sh [folder]
#define main fontesnova_main
#include "fontesnova.c"
#undef main
#include "../src/js.h"

static int uteis, minimo;
static int linha(RedeVel *r) {
  memset(r, 0, sizeof *r);
  if (uteis) *r = (RedeVel){ REDEVEL_PROVA, uteis * 100 / 60, uteis, minimo, 1000 };
  return uteis > 0;
}
static double quase(const char *alvo) { (void)alvo; return 6180; }

static void folha(void) {
  static Stream todas[64];
  static char b[1 << 16], uno[1 << 14];
  static int numero;
  char alvo[32];
  int nt = 0;
  FILE *f = fopen("tests/fixtures/fonti_vere.json", "rb");
  assert(f); if (!f) exit(1);
  b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f);
  for (const char *p = strchr(strchr(b, '['), '{'); p; p = js_prox(js_fim(p))) {
    const char *fim = js_fim(p);
    char ad[96] = "";
    Stream *x = NULL;
    int k;
    if (!fim) break;
    js_texto(p, fim, "addon", ad, sizeof ad);
    snprintf(uno, sizeof uno, "{\"streams\":[%.*s]}", (int)(fim - p), p);
    k = stream_extrair(uno, ad, &x);
    for (int i = 0; i < k && nt < 64; i++) {
      snprintf(x[i].provedor, sizeof x[i].provedor, "%s", ad); snprintf(x[i].addonChave, sizeof x[i].addonChave, "%s", ad);
      todas[nt++] = x[i];
    }
    free(x);
  }
  if (aberta) { tecla(SDLK_ESCAPE); quadros(60); (void)stream_folha_fechou_voltar(); }
  snprintf(alvo, sizeof alvo, "tt%07d", 373469 + numero++);      // a title of its own each time: nothing of the one before
  stream_titulos_acrescentar(alvo, "Kiss Kiss Bang Bang");
  stream_definir_alvo(alvo);
  if (!getenv("SEM_DUR")) stream_fit_duracao(alvo, 6180, SF_DUR_METADATA);
  stream_definir_lista(todas, nt);
  stream_folha_nome("Kiss Kiss Bang Bang"); stream_folha_contexto("Kiss Kiss Bang Bang"); stream_folha_item(0);
  stream_folha_abrir(); quadros(60);
}
static const FlVoz *di(const char *pezzo) { const int r = rigaDi(pezzo); assert(r >= 0); return &fnV[fnOrdem[r < 0 ? 0 : r]]; }
static int conta(int rede) { int k = 0; for (int r = 0; r < fnLin; r++) k += fnV[fnOrdem[r]].rede == rede; return k; }
static void foto(const char *nome) { if (saida) { quadros(30); salvar(nome); } }

// ---- the words
static const char *lingua;
static int tagliati, piccoli;
static void largo(TxtEstilo e, const char *s, float max) {
  piccoli += !fnInteira(e, s, max);
  if (txt_largura(e, s) * FN_CABE_MIN > max) { tagliati++; printf("cut, %s: %.0f px in %.0f: %s\n", lingua, (double)txt_largura(e, s), (double)max, s); }
}
static void curto(const char *s, float max) { if (!fnCabeCurto(s, max)) { tagliati++; printf("cut, %s: in %.0f: %s\n", lingua, (double)max, s); } }
static void parole(void) {
  static const char *const LG[] = { "pt", "en", "ro", "uk", "ru", "fr", "de", "es", "it", "nl", "pl", "tr", "ptpt", "sv", "da", "no", "cs",
    "sk", "sl", "hu", "lt", "bs", "sr", "bg", "el", "id", "vi", "ja", "zhcn", "zhtw", "ar" };
  static const char *const LL[] = { "en", "it", "es", "es-419", "pt", "pt-BR", "fr", "de", "nl", "pl", "tr", "ro", "uk", "ru", "ja", "ko",
    "zh", "hi", "ar", "el", "hu", "cs", "sv", "da" };
  static const int FAM[] = { TXT_FAMILIA_MONTSERRAT, TXT_FAMILIA_INTER, TXT_FAMILIA_ATKINSON, TXT_FAMILIA_ROBOTO };
  for (int l = 0; l < (int)(sizeof LG / sizeof LG[0]); l++) {
    ajustar(l, ""); lingua = LG[l];
    for (int k = 0; k < 4; k++) {
      char t[300], q[96];
      txt_definir_fonte_interface(FAM[k]);
      fnLingN = FL_LINGUAS;
      for (int i = 0; i < FL_LINGUAS; i++) snprintf(fnLing[i], sizeof fnLing[i], "%s", LL[i]);
      for (int i = 0; i < FL_LINGUAS; i++) {                      // one, two, and all of them: page and panel beside the film
        FlVoz v; FlQuadro w;
        memset(&v, 0, sizeof v); memset(&w, 0, sizeof w);
        for (int m = 0; m < 3; m++) for (int o = 0; o < 2; o++) {
          v.linguas = m == 2 ? 0xFFFFFFFFu >> (32 - FL_LINGUAS) : FL_BIT(i) | (m ? FL_BIT((i + 1) % FL_LINGUAS) : 0);
          w.lingua = o ? FL_L_OUTRA : FL_L_PREF;
          fnTextoQuadroLing(&v, &w, 516.0f, t, sizeof t); curto(t, 516.0f);
        }
      }
      curto(i18n("Idioma não informado"), 516.0f); curto(i18n("Outros idiomas"), 516.0f);
      for (int i = 0; i < 5; i++) largo(TXT_FN_33B, i18n(FN_INICIO[i]), 530.0f);
      for (int i = 1; i < 4; i++) curto(i18n(FN_REDE[i]), 530.0f);
      largo(TXT_FN_32, i18n("Tipo de áudio não informado"), 516.0f); largo(TXT_FN_32, i18n("Com legendas"), 516.0f);
      for (int i = 0; i < FL_TV_N; i++) { snprintf(t, sizeof t, i18n(FN_TV[i]), "1080p"); largo(TXT_FN_33B, t, 516.0f); }
      largo(TXT_FN_40B, i18n("Idioma não informado"), 414.0f);
      fnTextoLingCol(FL_BIT(0) | FL_BIT(2), TXT_FN_35B, 340.0f, q, sizeof q); largo(TXT_FN_35B, q, 340.0f);
      fnTextoLingCol(FL_BIT(0) | FL_BIT(6), TXT_FN_40B, 414.0f, q, sizeof q); largo(TXT_FN_40B, q, 414.0f);
    }
  }
  if (getenv("NUVIO_PICCOLI")) printf("a hair smaller: %d\n", piccoli);
  assert(!tagliati);
}

int main(int argc, char **argv) {
  CatItem c;
  SDL_Window *w;
  int primo, ordine[64], linee;
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argc > 1 ? argv[1] : NULL;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(3);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  w = SDL_CreateWindow("fontesinfo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); assert(w);
  assert(SDL_GL_CreateContext(w)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");
  dados_iniciar("deploy/app/art");
  ajustar(1, "fonteHdrLocal 0\n");
  ling_local_audio("en"); ling_local_legenda("en");
  stream_definir_tela(1, 0);                                    // HDR, no Dolby Vision
  memset(&c, 0, sizeof c); snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Kiss Kiss Bang Bang");
  snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg"); cat_definir(&c, 1);
  stream_folha_nova(1); streamfit_rede(7);
  stream_fit_fonte_linha(linha);

  // 1. Nothing known about the line: nothing is said about it.
  folha(); primo = novaSel(); linee = fnLin;
  assert(fnLin == 19 && conta(FL_R_NADA) == 19 && nova.redeA < 0.01f);
  assert(di("aXXo")->qual == FL_Q_SD && di("DV.P5")->dv == FL_DV_5);
  { int k = 0; for (int r = 0; r < fnLin; r++) k += fnV[fnOrdem[r]].mb == 638 || fnV[fnOrdem[r]].mb == 1382; assert(k == 2); }   // "638.12 MiB", "1.35 GiB"
  { Stream s; memset(&s, 0, sizeof s);
    snprintf(s.arquivo, sizeof s.arquivo, "Film.2160p.DV.HDR.DD+P5.1.mkv"); assert(!perfil5(&s) && !perfil8(&s));
    snprintf(s.arquivo, sizeof s.arquivo, "Film.DDP5.1.2160p.DVP5.mkv"); assert(perfil5(&s));
    snprintf(s.arquivo, sizeof s.arquivo, "Film.2160p.DoVi.P8.1.DDP5.1.mkv"); assert(perfil8(&s) && !perfil5(&s)); }
  // Dolby Vision 5 on a TV without it is never the one that plays by itself, and "The best for you" never has wrong colours.
  assert(!perfil5(&lista[primo]) && fl_consigliata(&fnV[fnOrdem[0]], fnTemPref));
  { FlQuadro q; const FlVoz *v = di("DDP5.1.x264-EPSiLON");
    fl_quadro(v, telaHdr, telaDv, 0, &q); assert(q.etq[0] == FL_E_SIM && q.etq[1] == FL_E_SEM && q.etq[2] == FL_E_SEM); }
  foto("i1-senza-misura");

  // 2. The measure arrives with the sheet open: the sentence comes, the rows stay, what plays by itself is the same.
  for (int r = 0; r < fnLin; r++) ordine[r] = fnV[fnOrdem[r]].id;
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  { const int riga = nova.row;
    uteis = 40000; quadros(40);
    assert(nova.redeA > 0.95f && nova.row == riga && fnLin == linee && automaticaDaFolha() == primo);
    for (int r = 0; r < fnLin; r++) assert(ordine[r] == fnV[fnOrdem[r]].id); }
  assert(conta(FL_R_NADA) == 1 && di("EPSiLON")->rede == FL_R_CABE && di("UHD.BluRay.REMUX")->rede == FL_R_PESADA);
  foto("i2-misurata");
  uteis = 23000; folha(); assert(di("EPSiLON")->rede == FL_R_JUSTA);
  // A line known only as a floor proves that a file fits, never that it does not.
  uteis = 40000; minimo = 1; folha(); assert(di("EPSiLON")->rede == FL_R_CABE && di("UHD.BluRay.REMUX")->rede == FL_R_NADA); minimo = 0;

  // 3. No length: nothing. The length of its season: the same words, with stricter limits.
  setenv("SEM_DUR", "1", 1);
  folha(); assert(conta(FL_R_NADA) == 19); foto("i3-senza-durata");
  stream_fit_fonte_aproximada(quase); folha(); assert(di("EPSiLON")->rede == FL_R_CABE && di("UHD.BluRay.REMUX")->rede == FL_R_PESADA && !fitFotoSeg);
  uteis = 27500; folha(); assert(di("EPSiLON")->rede == FL_R_JUSTA);
  stream_fit_fonte_aproximada(NULL); unsetenv("SEM_DUR");

  // 4. Two short lines instead of a cut word, and no word cut anywhere.
  { FlVoz v; FlQuadro q; char t[420];                             // the preferred one first, whichever it is
    static const char *const LP[] = { "fr", "de", "it" }, *const E[] = { "In French, English and Italian", "In German, English and Italian", "In Italian and English" };
    for (int k = 0; k < 3; k++) {
      memset(&v, 0, sizeof v); memset(&q, 0, sizeof q); fnLingN = 3;
      snprintf(fnLing[0], sizeof fnLing[0], "%s", LP[k]); snprintf(fnLing[1], sizeof fnLing[1], "en"); snprintf(fnLing[2], sizeof fnLing[2], "it");
      v.linguas = k == 2 ? 3 : 7; q.lingua = FL_L_PREF; fnTextoQuadroLing(&v, &q, 516.0f, t, sizeof t); assert(!strcmp(t, E[k]));
    }
    v.linguas = 6; q.lingua = FL_L_OUTRA; fnTextoQuadroLing(&v, &q, 516.0f, t, sizeof t); assert(!strcmp(t, "Only in English and Italian")); }
  { const char *l2; char l1[160];
    assert(fnDuasLinhas("In Spanish (Latin America)", 280.0f, l1, sizeof l1, &l2) && !strcmp(l1, "In Spanish") && !strcmp(l2, "(Latin America)")); }
  parole();
  puts(falhas ? "fontesinfo: FAIL" : "fontesinfo: ok");
  return falhas != 0;
}
