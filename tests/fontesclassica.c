// Casa (2026-12-29): THE CLASSIC LIST OF VERSIONS (Settings, "Style of the source list"): the sheet of streams.c for films
// and episodes on the TV, with the name of the file, the release group and the badges on every row. Same harness as the
// new page (tests/fontesnova.c, included: its main is not run), with the player told to be open when asked.
//   bash tests/fontesclassica.sh [folder]
#include "../src/player.h"
#include "../src/plrilha.h"
#include "../src/ilha.h"
static int guardando;
#define player_aberto() guardando
#define player_com_video() guardando
#define main fontesnova_main
#include "fontesnova.c"
#undef main

static const char *arte;               // a picture under the list, for the images only
static int conRelogio;                // with the clock on, the list over the title page grows out of it (folhaRelogio)
static void cena(int q) {
  for (int i = 0; i < q; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    stream_folha_atualizar(1.f / 60, relogio);
    if (conRelogio) SDL_Delay(8);                      // the spring of the island moves on the real clock
    else if (!saida || i + 40 < q) continue;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0.025f, 0.025f, 0.03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    if (arte) { GLuint t = tex_obter_larg(arte, 1920); gfx_tex_aspect_atual = 0; if (t) gfx_rect((GfxRect){ 0, 0, LW, LH }, t, GFX_TEXTO, 0, 0, 0, 0, .8f, .8f, .8f, 1); }
    stream_folha_desenhar(relogio);
    if (guardando) plrilha_desenhar(relogio);          // as app.c: the list grows out of the clock of the player
    if (conRelogio) { ilha_relogio_visivel(!stream_folha_aberta()); ilha_posicionar(1); ilha_desenhar(relogio); }
  }
}
static Stream *vera(const char *prov, const char *arq, const char *descr, const char *lingue, double gb, int pronta) {
  Stream *s = fonte(prov, arq, lingue, gb, pronta);
  if (descr) { snprintf(s->descricao, sizeof s->descricao, "%s", descr); s->arquivo[0] = 0; }
  return s;
}
static void listaVera(void) {
  nv = 0;
  vera("Comet", "Interstellar.2014.2160p.UHD.BluRay.REMUX.DV.HDR10.HEVC.TrueHD.7.1.Atmos-FraMeSToR.mkv", NULL, "it,en", 71.8, 1);
  vera("Comet", "Interstellar.2014.IMAX.2160p.WEB-DL.DV.HDR10.DDP5.1.Atmos.H.265-FLUX.mkv", NULL, "it,en", 24.3, 1);
  vera("Torrentio", "Interstellar.2014.IMAX.2160p.BluRay.HDR10.DTS-HD.MA.5.1.x265-CtrlHD.mkv", NULL, "en", 32.6, 1);
  vera("Torrentio", "Torrentio 4k", "Interstellar.2014.2160p.WEB-DL.DDP5.1.HDR10.x265-NTb.mkv\n\xF0\x9F\x91\xA4 84 \xF0\x9F\x92\xBE 17.4 GB", "en", 17.4, 1);
  vera("MediaFusion", "Interstellar.2014.iTA-ENG.Bluray.1080p.x264-CYBER.mkv", NULL, "it,en", 11.7, 1);
  vera("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H.264-PSA.mp4", NULL, "it", 6.4, 0);
  vera("MediaFusion", "Interstellar.2014.1080p.x265.10bit.AAC5.1-Tigole.mkv", NULL, "en,es,de,fr", 4.8, 1);
  vera("Torrentio", "Interstellar.2014.720p.BluRay.x264.YIFY.mp4", NULL, "", 1.4, 1);
}
static void abrirCl(int noPlayer, int emUso) {
  guardando = noPlayer;
  stream_folha_quer_painel(noPlayer);
  stream_definir_alvo("tt0816692"); stream_definir_lista(v, nv);
  stream_folha_nome("Interstellar"); stream_folha_contexto("Interstellar"); stream_folha_item(0);
  atual = emUso;
  stream_folha_abrir();
  assert(aberta && !folhaNova && folhaClassica);
  cena(90);
}
static void fecharCl(void) { for (int i = 0; i < 4 && aberta; i++) tecla(SDLK_ESCAPE); assert(!aberta); cena(60); (void)stream_folha_fechou_voltar(); }
static int clRiga(const char *p) { for (int r = 0; r < nOrdem; r++) if (ordem[r] >= 0 && (strstr(lista[ordem[r]].arquivo, p) || strstr(lista[ordem[r]].descricao, p))) return r; return -1; }

int main(int argc, char **argv) {
  static const int kbLento[8] = { 60000, 60000, 60000, 60000, 60000, 60000, 60000, 60000 };
  const char *li = getenv("NUVIO_SHOT_IDIOMA");
  CatItem c;
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argc > 1 ? argv[1] : NULL;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef GL_ES_VERSION_2_0
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *w = SDL_CreateWindow("classica", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext gl = SDL_GL_CreateContext(w); SDL_GL_SetSwapInterval(0);
  if (!w || !gl) { printf("FAIL: no window\n"); return 1; }
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art"); selospacote_dir_embutidos("deploy/app/art"); dados_iniciar("deploy/app/art");
  ajustar(li ? atoi(li) : IDIOMA_IT, "");
  ling_local_audio("it"); ling_local_legenda("it");
  stream_definir_tela(1, 1);
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Interstellar");
  cat_definir(&c, 1);
  streamfit_rede(7);
  streamfit_diagnostico(7, "https://exemplo.invalido/x", kbLento, 8, streamfit_agora_ms());
  stream_fit_duracao("tt0816692", 10140, SF_DUR_METADATA);
  stream_titulos_acrescentar("tt0816692", "Interstellar");
  arte = getenv("NUVIO_SHOT_ARTE");
  stream_folha_nova(1);

  // 1. Guided is what everybody has: the setting is off and the new page opens.
  assert(!ajustes_fonte_classica() && stream_folha_nova_vale());
  listaVera(); guardando = 0; stream_definir_alvo("tt0816692"); stream_definir_lista(v, nv); stream_folha_nome("Interstellar");
  stream_folha_abrir(); assert(folhaNova && !folhaClassica); for (int i = 0; i < 4 && aberta; i++) tecla(SDLK_ESCAPE); cena(60);

  // 2. Classic, over the title page: whole name of the file, group, and nothing that moves with the focus.
  ajustar(li ? atoi(li) : IDIOMA_IT, "fonteElencoLocal 1\n");
  assert(ajustes_fonte_classica() && !stream_folha_nova_vale());
  listaVera(); abrirCl(0, -1); salvar("1-titolo");
  assert(nOrdem == nv);
  { static const char *const G[8] = { "FraMeSToR", "FLUX", "CtrlHD", "NTb", "CYBER", "PSA", "Tigole", NULL };
    for (int k = 0; k < 7; k++) { const ArqClassico *q = clArq(k); if (strcmp(q->grupo, G[k])) { falhas++; printf("FAIL gruppo %d: '%s' non '%s'\n", k, q->grupo, G[k]); } }
    for (int k = 0; k < nv; k++) {               // every letter of the name is there, on one line or on two
      const ArqClassico *q = clArq(k); char t[420];
      snprintf(t, sizeof t, "%s%s", q->l[0], q->l[1]);
      if (k != 3) assert(!strcmp(t, lista[k].arquivo)); else assert(!strcmp(t, "Interstellar.2014.2160p.WEB-DL.DDP5.1.HDR10.x265-NTb.mkv"));
      for (int x = 0; x < q->nl; x++) assert(txt_largura_crua(TXT_R_APOIO, q->l[x]) <= clTextoW() + 6.0f);
    } }
  { float y0[40], h0[40]; const float alta = alturaTotal;
    for (int r = 0; r < nOrdem; r++) { y0[r] = linhaTopo(r); h0[r] = linhaAltura(r); }
    for (int k = 0; k < nOrdem - 1; k++) {
      tecla(SDLK_DOWN);
      for (int r = 0; r < nOrdem; r++) assert(linhaTopo(r) == y0[r] && linhaAltura(r) == h0[r]);
      assert(alturaTotal == alta);
      if (k == 1) { cena(90); salvar("2-titolo-terza"); }
    } }
  cena(90); salvar("3-titolo-fondo");
  { int esc = -1; const int quer = filtrado(foco); tecla(SDLK_RETURN); assert(stream_folha_escolheu(&esc) && esc == quer); aberta = 0; cena(60); }

  // 3. Beside the film: the same rows, narrower, the version playing in focus.
  listaVera(); abrirCl(1, 1); salvar("4-lettore");
  assert(filtrado(foco) == 1 && FOLHA_W == 820.0f);
  tecla(SDLK_DOWN); cena(90); salvar("5-lettore-giu");
  fecharCl(); guardando = 0;

  // 4. The names as the add-on sends them (Settings, "Text of the sources") are still a choice here.
  ajustar(li ? atoi(li) : IDIOMA_IT, "fonteElencoLocal 1\nfonteTextoLocal 1\n");
  listaVera(); abrirCl(0, -1); salvar("6-testo-addon"); assert(clArq(1)->grupo[0]); fecharCl();

  // 5. A pack of badges of the person: every row that matches shows it.
  ajustar(li ? atoi(li) : IDIOMA_IT, "fonteElencoLocal 1\nfonteTextoLocal 0\n");
  { FILE *f = fopen("tests/selospacote_amostra.json", "rb"); static char json[200000]; size_t k = f ? fread(json, 1, sizeof json - 1, f) : 0; int com = 0;
    if (f) fclose(f);
    json[k] = 0; assert(k && selospacote_adicionar(json, "prova") == SELOS_OK); selospacote_escolher(selospacote_n() - 1);
    listaVera(); abrirCl(0, -1); cena(60);
    for (int i = 0; i < n; i++) com += selosPacoteVisiveis(&lista[i]) > 0;
    printf("badge personali su %d fonti di %d\n", com, n); assert(selospacote_ativo() >= 0 && com > 0);
    salvar("7-badge-personali"); fecharCl(); }

  // 5b. With the clock on: the island is the sheet, as wide as the sheet and with the rows in it.
  ajustar(li ? atoi(li) : IDIOMA_IT, "fonteElencoLocal 1\nfonteTextoLocal 0\nrelogioTelaLocal 0\n");
  conRelogio = 1; cena(40);
  listaVera(); abrirCl(0, -1); assert(folhaRelogio);
  { float x, y, w, h;
    ilha_rect(&x, &y, &w, &h);
    if (fabsf(w - FOLHA_CLASSICA_W) > 3.0f || x < 0 || x + w > LW) { printf("FAIL: island %.0f+%.0f\n", x, w); falhas++; } }
  salvar("8-titolo-orologio"); tecla(SDLK_DOWN); cena(30); assert(aberta && linhaAtual() >= 0); fecharCl(); conRelogio = 0;

  // 6. Live channels never take it.
  listaVera(); stream_folha_canal(1); stream_definir_lista(v, nv); stream_folha_abrir(); assert(!folhaNova && !folhaClassica && FOLHA_W == 820.0f); aberta = 0; stream_folha_canal(0);
  printf(falhas ? "FAIL: %d\n" : "PASS: elenco classico\n", falhas);
  return falhas != 0;
}
