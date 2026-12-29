// Casa (2026-12-27): THE NEW LIST OF VERSIONS (src/fontesnova.inc), driven with the keys of the remote on a hidden
// window. streams.c is included, so the state of the screen can be read. With a folder as argument it also saves the
// images the owner compares with the approved design; without it only the checks run.
//   bash tests/fontesnova.sh [folder]
#include "../src/partes.h"
// "The files of this source" (OK held) exists only on Samsung: switched on here for the check of the press under way.
static int comPartes;
#define partes_disponivel() comPartes
#define partes_pedir_cedo(fonte, titulo) ((void)(fonte), (void)(titulo))
// The search of the add-ons, on and off by hand.
#include "../src/addons.h"
static int cercando;
#define addons_estado() (cercando ? ADD_BUSCANDO : ADD_PRONTO)
#define addons_ocupado() cercando
#include "../src/streams.c"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "idioma.h"
#include "badges.h"
#include "linguas.h"
#include <SDL2/SDL_image.h>
#undef NDEBUG
#include <assert.h>

enum { LW = 1920, LH = 1080 };
// Every wrong line is told, not only the first one: a run is long.
static int falhas;
#undef assert
#define assert(x) do { if (!(x)) { falhas++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
static GLuint fbo, fboTex;
static const char *saida;
static unsigned char quadro[LW * LH * 4];
static Uint32 relogio = 100000;

static void salvar(const char *id) {
  SDL_Surface *s;
  char nome[700];
  if (!saida) return;
  s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, quadro);   // GLES reads RGBA only
  for (int y = 0; y < LH; y++)
    for (int x = 0; x < LW; x++)
      memcpy((unsigned char *)s->pixels + y * s->pitch + x * 3, quadro + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4, 3);
  snprintf(nome, sizeof nome, "%s/%s.png", saida, id);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
}
static int fermo;                    // 1 = keys only move the state: a picture costs half a second without a GPU
static void quadros(int q) {
  for (int i = 0; i < q; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    stream_folha_atualizar(1.f / 60, relogio);
    if (fermo || i + (saida ? 6 : 2) < q) continue;   // the checks need the state, not every picture
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
    glClearColor(0.025f, 0.025f, 0.03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, .26f, .17f, .12f, 1);
    stream_folha_desenhar(relogio);
  }
}
static void evento(Uint32 tipo, SDL_Keycode k, int rep) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = tipo; e.key.keysym.sym = k; e.key.repeat = (Uint8)rep;
  stream_folha_evento(&e);
}
static void tecla(SDL_Keycode k) { fermo = 1; evento(SDL_KEYDOWN, k, 0); quadros(2); evento(SDL_KEYUP, k, 0); quadros(2); fermo = 0; }
static void teclas(SDL_Keycode k, int q) { while (q-- > 0) tecla(k); }

static Stream v[40];
static int nv;
static Stream *fonte(const char *prov, const char *arq, const char *lingue, double gb, int pronta) {
  Stream *s = &v[nv++];
  memset(s, 0, sizeof *s);
  snprintf(s->provedor, sizeof s->provedor, "%s", prov);
  snprintf(s->addonChave, sizeof s->addonChave, "%s", prov);
  snprintf(s->rotulo, sizeof s->rotulo, "%s", arq);
  snprintf(s->descricao, sizeof s->descricao, "%s", arq);
  snprintf(s->arquivo, sizeof s->arquivo, "%s", arq);
  snprintf(s->audioIdiomas, sizeof s->audioIdiomas, "%s", lingue);
  snprintf(s->url, sizeof s->url, "https://exemplo.invalido/%d.mkv", nv);
  s->altura = strstr(arq, "2160p") ? 2160 : strstr(arq, "1080p") ? 1080 : strstr(arq, "720p") ? 720 : 0;
  s->dolbyVision = strstr(arq, ".DV.") != NULL; s->dolbyAtmos = strstr(arq, "Atmos") != NULL;
  s->mp4 = strstr(arq, ".mp4") != NULL; s->fileIdx = -1;
  s->tamanhoMB = (long)(gb * 1024); s->tamanhoBytes = (uint64_t)(gb * 1073741824.0);
  s->emCache = pronta; s->foraCache = !pronta;
  s->badges = badges_detectar(arq);
  return s;
}
static void lista17(void) {
  nv = 0;
  fonte("Comet", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.Atmos.mkv", "it,en", 24.3, 1);
  fonte("Comet", "Interstellar.2014.2160p.BluRay.REMUX.DV.HDR10.Atmos.mkv", "it,en", 71.8, 1);
  fonte("Torrentio", "Interstellar.2014.2160p.WEB.DV.HDR10.DDP5.1.mkv", "en", 22.1, 1);
  fonte("Comet", "Interstellar.2014.Extended.2160p.HDR10.DDP5.1.mkv", "it,en", 19.6, 1);
  fonte("Torrentio", "Interstellar.2014.2160p.HDR10.TrueHD.Atmos.mkv", "en", 58.2, 1);
  fonte("MediaFusion", "Interstellar.2014.2160p.HDR10.DDP5.1.mkv", "", 17.4, 1);
  fonte("Comet", "Interstellar.2014.2160p.HDR10.AAC2.0.mkv", "it", 14.2, 0);
  fonte("Torrentio", "Interstellar.2014.2160p.WEB-DL.DDP5.1.mkv", "it,en,fr", 15.9, 1);
  fonte("Comet", "Interstellar.2014.1080p.BluRay.DTS.5.1.mkv", "it,en", 11.7, 1);
  fonte("Comet", "Interstellar.2014.IMAX.1080p.WEB-DL.DDP5.1.mkv", "it", 6.4, 1);
  fonte("Torrentio", "Interstellar.2014.1080p.WEB-DL.AAC2.0.mp4", "it", 3.2, 1);
  fonte("MediaFusion", "Interstellar.2014.1080p.x265.DDP5.1.mkv", "en,es,de,fr", 4.8, 1);
  fonte("Torrentio", "Interstellar.2014.1080p.x265.AAC2.0.mkv", "", 2.1, 1);
  fonte("Torrentio", "Interstellar.2014.720p.WEB.AAC2.0.mp4", "it", 1.4, 1);
  fonte("MediaFusion", "Interstellar.2014.720p.x264.mkv", "en", 0.9, 1);
  fonte("Torrentio", "Interstellar.2014.HDCAM.1080p.mkv", "it", 2.6, 1);
  fonte("MediaFusion", "Oppenheimer.2023.2160p.HDR10.mkv", "it", 20.5, 1);
}
static int lembrada = -1, daPessoa;         // the remembered source of the title, as app.c gives it after the list
void ondever_shot(const char *imdb, const OndeVer *l, int n);
static void abrir(void) {
  stream_definir_alvo("tt0816692");
  stream_definir_lista(v, nv);
  if (lembrada >= 0) { preferida = lembrada; preferidaPessoa = daPessoa; }
  stream_folha_nome("Interstellar");
  stream_folha_contexto("Interstellar");
  stream_folha_item(0);
  stream_folha_abrir();
  assert(folhaNova);
  quadros(60);
}
static int rigaDi(const char *pedaco) {
  for (int r = 0; r < fnLin; r++) if (strstr(lista[fnV[fnOrdem[r]].id].arquivo, pedaco)) return r;
  return -1;
}
static void imprimir(const char *id) {
  char t[420];
  const int era = nova.row;
  if (!saida) return;
  printf("== %s (modo %d, %d righe, zona %d, riga %d)\n", id, nova.modo, fnLin, nova.zona, nova.row);
  if (nova.modo != FN_M_LISTA) return;
  for (int r = 0; r < fnLin; r++) {
    const FlVoz *w = &fnV[fnOrdem[r]];
    FlQuadro q;
    char lg[96];
    fl_quadro(w, telaHdr, telaDv, ajustes_fonte_hdr() == 2, &q);
    if (r && fnGrupo[r] != fnGrupo[r - 1]) { fnTextoGrupo(fnGrupo[r], w->linguas, t, sizeof t); printf("  [%s]\n", t); }
    fnTextoTitulo(w, t, sizeof t);
    printf("  %2d %-58.58s | %s | %c %s", r, lista[w->id].arquivo, t, "sn-"[q.sinal[0]], w->rede ? i18n(FN_REDE[w->rede]) : "");
    snprintf(t, sizeof t, i18n(FN_TV[q.tv]), "4K"); fnTextoLing(w->linguas, lg, sizeof lg);
    printf(" | %c %s | %c %s | %c %s", "sn-"[q.sinal[1]], t, "sn-"[q.sinal[2]], lg, "sn-"[q.sinal[3]], i18n(FN_INICIO[q.inicio]));
    fnTextoCentro(w, t, sizeof t); fnTextoDif(fnOrdem[r], fnDif[r], lg, sizeof lg);
    printf(" | %s | %s | %s\n", t, lg, lista[w->id].provedor);
  }
  nova.row = era;
}
static void ajustar(int idioma, const char *extra) {
  char caminho[700]; FILE *f;
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  f = fopen(caminho, "w"); assert(f);
  fprintf(f, "idioma %d\nselected_theme 2\nvidroLocal 0\nfonteInterface %d\n%s%s", idioma, TXT_FAMILIA_MONTSERRAT, extra,
          getenv("NUVIO_FONTE_DENSA") ? "fonteDensoLocal 1\n" : "");   // Casa (2026-12-29): everything here must hold in the compact list too
  fclose(f);
  ajustes_dir(getenv("NUVIO_DADOS"));
  ajustes_iniciar();
}

int main(int argc, char **argv) {
  static const int kbLento[8] = { 60000, 60000, 60000, 60000, 60000, 60000, 60000, 60000 };
  int esc = -1, antes;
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
  SDL_Window *w = SDL_CreateWindow("fontes", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w);
  SDL_GLContext gl = SDL_GL_CreateContext(w); assert(gl); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  badges_carregar("deploy/app/art");
  dados_iniciar("deploy/app/art");           // the order is remembered in a file
  ajustar(li ? atoi(li) : IDIOMA_IT, "");
  ling_local_audio("it"); ling_local_legenda("it");
  stream_definir_tela(1, 1);
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Interstellar");
  snprintf(c.backdrop, sizeof c.backdrop, "%s", getenv("NUVIO_SHOT_ARTE") ? getenv("NUVIO_SHOT_ARTE") : "deploy/app/art/19.jpg");
  cat_definir(&c, 1);
  stream_folha_nova(1);
  streamfit_rede(7);
  streamfit_diagnostico(7, "https://exemplo.invalido/x", kbLento, 8, streamfit_agora_ms());
  stream_fit_duracao("tt0816692", 10140, SF_DUR_METADATA);

  // 1. It opens on the best one, and the best one is the automatic choice.
  stream_titulos_acrescentar("tt0816692", "Interstellar");   // as app.c does with the title of the page
  lista17(); abrir();
  imprimir("1-aberta"); salvar("1-aberta");
  assert(nova.modo == FN_M_LISTA && nova.zona == FN_Z_LISTA && nova.row == 0 && fnLin == 17);
  assert(novaSel() == automaticoDaFolhaModo());
  assert(strstr(lista[novaSel()].audioIdiomas, "it"));
  for (int r = 2; r < fnLin; r++) {             // one title each, never the same group twice
    if (fnGrupo[r] == fnGrupo[r - 1]) continue;
    for (int q = 1; q < r; q++) assert(fnGrupo[q] != fnGrupo[r]);
  }
  assert(rigaDi("HDCAM") >= fnLin - 2 && rigaDi("Oppenheimer") >= fnLin - 2);

  // 2. Down from the best one is "Sort by", down again the first row; up goes back the same way.
  tecla(SDLK_DOWN); assert(nova.zona == FN_Z_ORDEM);
  quadros(20); salvar("2-ordina-selezionato");
  tecla(SDLK_DOWN); assert(nova.zona == FN_Z_LISTA && nova.row == 1);
  quadros(20); salvar("3-riga-1");
  teclas(SDLK_DOWN, 5); assert(nova.row == 6);
  quadros(40); salvar("4-riga-6");
  teclas(SDLK_DOWN, 30); assert(nova.row == fnLin - 1);
  quadros(40); salvar("5-fondo");
  tecla(SDLK_RIGHT); assert(nova.zona == FN_Z_ORDEM);
  tecla(SDLK_ESCAPE); assert(nova.zona == FN_Z_LISTA && nova.row == 0 && aberta);     // Back: the best one, like Down from the filters
  tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS); tecla(SDLK_ESCAPE); assert(nova.zona == FN_Z_LISTA && nova.row == 0 && aberta);
  tecla(SDLK_DOWN); teclas(SDLK_DOWN, 30); assert(nova.row == fnLin - 1);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RETURN);                                  // the order already in use
  assert(nova.pop < 0 && nova.zona == FN_Z_ORDEM && nova.row == fnLin - 1);
  tecla(SDLK_LEFT); tecla(SDLK_RETURN); tecla(SDLK_RETURN); assert(nova.pop < 0 && nova.row == fnLin - 1);   // the same filter
  tecla(SDLK_DOWN); assert(nova.zona == FN_Z_LISTA && nova.row == 0);                         // Down: the best one

  // 3. The order: opens on the one in use, Back closes it, OK changes it and it is remembered.
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.pop == FN_POP_ORDEM && nova.popF == 0 && nova.popN == FL_ORD_N);
  quadros(40); salvar("6-ordina-aperta");
  evento(SDL_KEYDOWN, SDLK_RETURN, 1); assert(nova.pop == FN_POP_ORDEM);      // a held OK confirms nothing
  tecla(SDLK_ESCAPE); assert(nova.pop < 0 && aberta && nova.zona == FN_Z_ORDEM);
  antes = novaSel();
  tecla(SDLK_RETURN); teclas(SDLK_DOWN, 2); tecla(SDLK_RETURN);
  assert(nova.pop < 0 && nova.ord == FL_ORD_LEVES && antes == -1);
  for (int r = 2; r < fnLin; r++) assert(fnV[fnOrdem[r]].mb >= fnV[fnOrdem[r - 1]].mb || fnGrupo[r] == FL_G_EVITAR);   // that group keeps its own order
  tecla(SDLK_DOWN); quadros(30); imprimir("7-leggere"); salvar("7-leggere");
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); assert(nova.popF == 2); tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_LINGUA);
  tecla(SDLK_DOWN); quadros(30); imprimir("8-lingua"); salvar("8-lingua");
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_AUDIO); imprimir("ordine audio");
  tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_ADDON); imprimir("ordine add-on");
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
  assert(stream_folha_fechou_voltar());
  abrir(); assert(nova.ord == FL_ORD_ADDON);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); teclas(SDLK_UP, 6); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_QUALIDADE);

  // 4. The filters: left opens the bar, OK the window, the counts are what is left.
  tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS && nova.bar == 0);
  quadros(20); salvar("9-filtri");
  tecla(SDLK_RETURN); assert(nova.pop == FL_F_VIDEO && nova.popF == 0 && nova.voz[0].conta == 17);
  quadros(40); salvar("10-video-aperta");
  teclas(SDLK_DOWN, 2);
  { const int conta = nova.voz[nova.popF].conta, val = nova.voz[nova.popF].valor;
    tecla(SDLK_RETURN); assert(nova.pop < 0 && nova.f[FL_F_VIDEO] == val && fnLin == conta && nova.zona == FN_Z_FILTROS && nova.row == 0); }
  quadros(20); imprimir("11-video-scelto"); salvar("11-video-scelto");
  for (int k = 1; k < 6; k++) {
    char id[40];
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN); assert(nova.pop == k);
    quadros(40); snprintf(id, sizeof id, "12-finestra-%d", k); salvar(id);
    if (saida) for (int j = 0; j < nova.popN; j++) printf("  %d: %s (%d)\n", k, nova.voz[j].t, nova.voz[j].conta);
    tecla(SDLK_ESCAPE); assert(nova.pop < 0);
  }
  tecla(SDLK_RIGHT); assert(nova.bar == 6); tecla(SDLK_RETURN);
  assert(!fnTemFiltros() && fnLin == 17 && nova.zona == FN_Z_LISTA && nova.row == 0);

  // 5. Nothing left: which filter to take off.
  nova.f[FL_F_VIDEO] = FL_V_DV; nova.f[FL_F_PESO] = 1; fnRefazer(0); quadros(30);
  assert(nova.modo == FN_M_TIRA && fnLinhas() == 3);
  quadros(20); salvar("13-togli-un-filtro");
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.modo == FN_M_LISTA && !nova.f[FL_F_PESO] && nova.f[FL_F_VIDEO] == FL_V_DV && nova.row == 0);
  // 5b. Only the filters that bring something back are offered: here the weight or the add-on alone leave nothing.
  { int m = 0;
    for (int i = 0; i < fnAddN; i++) if (!strcmp(fnAdd[i].nome, "MediaFusion")) m = i + 1;
    assert(m);
    nova.f[FL_F_VIDEO] = FL_V_DV; nova.f[FL_F_PESO] = 1; nova.f[FL_F_ADDON] = m; fnRefazer(0); quadros(3);
    assert(nova.modo == FN_M_TIRA && fnLinhas() == 2 && fnTiraFiltro(0) == FL_F_VIDEO && fnTiraFiltro(1) < 0);
    nova.f[FL_F_PESO] = nova.f[FL_F_ADDON] = 0; fnRefazer(0); quadros(3); }
  // 5b'. A source that arrives turns that page into the list: the OK on its way was for "Take a filter off", it plays nothing.
  { const int era = nv;
    nova.f[FL_F_VIDEO] = FL_V_DV; nova.f[FL_F_PESO] = 1; fnRefazer(0); quadros(3); assert(nova.modo == FN_M_TIRA);
    fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.DDP5.1.H265.mkv", "it", 1.5, 1);
    stream_definir_lista(v, nv); quadros(2);
    assert(nova.modo == FN_M_LISTA && nova.trocou);
    nova.trocou = chegada_agora(SDL_GetTicks());           // a frame takes half a second here
    tecla(SDLK_RETURN); assert(aberta && nova.modo == FN_M_LISTA);
    nv = era; stream_definir_lista(v, nv); nova.f[FL_F_VIDEO] = nova.f[FL_F_PESO] = 0; fnRefazer(0); nova.trocou = 0; quadros(3);
    assert(fnLin == 17); }
  // 5c. The source of the last playback is not "the one you are watching" once the player is closed.
  { const int era = atual;
    atual = fnV[fnOrdem[0]].id; assert(!player_aberto());
    tecla(SDLK_ESCAPE); quadros(60); (void)stream_folha_fechou_voltar(); abrir(); assert(!fnTocando);
    atual = era; }
  // 5d. Names inside a sentence.
  { static const char *const P[][2] = { { "Italiano", "italiano" }, { "\xC3\x89tranger", "\xC3\xA9tranger" }, { "\xC4\x8C" "e\xC5\xA1tina", "\xC4\x8D" "e\xC5\xA1tina" },
      { "\xD0\x98\xD1\x82", "\xD0\xB8\xD1\x82" }, { "\xD0\xA4\xD1\x80", "\xD1\x84\xD1\x80" }, { "\xE6\x97\xA5", "\xE6\x97\xA5" }, { "", "" } };
    char b[24];
    for (size_t i = 0; i < sizeof P / sizeof *P; i++) { snprintf(b, sizeof b, "%s", P[i][0]); fnMinuscola(b); assert(!strcmp(b, P[i][1])); } }
  tecla(SDLK_ESCAPE); assert(!aberta); quadros(60); (void)stream_folha_fechou_voltar();
  abrir(); assert(!fnTemFiltros());                                          // a new opening starts without filters

  // 6. Sources that arrive while the person is reading: the row and its place on the screen do not move.
  teclas(SDLK_DOWN, 8); quadros(60);
  { const uint64_t sel = fnImpLin[nova.row];
    const float y = fnY[nova.row] - nova.rol;
    fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.DDP5.1.H265.mkv", "it", 21.0, 1);
    fonte("Nuovo", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "it", 5.0, 1);
    stream_definir_lista(v, nv); quadros(3);
    assert(fnLin == 19 && fnImpLin[nova.row] == sel);
    assert(fabsf(fnY[nova.row] - nova.rol - y) < 1.0f); }
  imprimir("dopo l'arrivo");
  // 6a. At the top too: whatever arrives, not one row of the ones on the screen moves, and none is lost.
  tecla(SDLK_ESCAPE); quadros(60); lista17(); abrir();
  { uint64_t era[40]; float yera[40];
    const int q = fnParado(), tot = fnLin;
    assert(q > 3 && q < tot);
    for (int r = 0; r < q; r++) { era[r] = fnImpLin[r]; yera[r] = fnY[r]; }
    fonte("Nuovo", "Interstellar.2014.2160p.BluRay.DV.HDR10.TrueHD.Atmos.H265.mkv", "it,en", 25.0, 1);
    fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.DDP5.1.H265.mkv", "it", 21.0, 1);
    fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.HDR10.DDP5.1.H265.mkv", "it", 18.0, 1);
    fonte("Nuovo", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "it", 5.0, 1);
    stream_definir_lista(v, nv); quadros(3);
    assert(fnLin == tot + 4 && nova.row == 0);
    for (int r = 0; r < q; r++) assert(fnImpLin[r] == era[r] && fnY[r] == yera[r]);
    imprimir("6a-arrivi-in-cima"); quadros(10); salvar("20-arrivi-in-cima");
    // Another interface size: the page is made in real pixels, so nothing of it changes, not even what one sees of the list.
    { const int p = fnParado();
      gfx_escala_ui_definir(1.2f); assert(fnParado() == p); quadros(10); salvar("21-interfaccia-120"); gfx_escala_ui_definir(1.0f); } }
  // Back to the list of the point before.
  tecla(SDLK_ESCAPE); quadros(60); lista17();
  fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.DDP5.1.H265.mkv", "it", 21.0, 1);
  fonte("Nuovo", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "it", 5.0, 1);
  abrir(); assert(fnLin == 19);

  // 6b. The filter of an add-on stays on that add-on when others come or go, and so do the groups of the order.
  { int f;
    char nome[96];
    for (f = 1; f <= fnAddN; f++) if (!strcmp(fnAdd[f - 1].nome, "MediaFusion")) break;
    assert(f <= fnAddN);
    nova.f[FL_F_ADDON] = f; nova.row = 0; fnRefazer(0); quadros(2);
    assert(fnLin == 4);
    { int m = 0;
      for (int i = 0; i < nv; i++) if (strcmp(v[i].provedor, "Comet")) { if (m != i) v[m] = v[i]; m++; }
      nv = m; }
    stream_definir_lista(v, nv); quadros(3);                                  // Comet, before it, is gone
    assert(fnLin == 4);
    for (int r = 0; r < fnLin; r++) assert(!strcmp(lista[fnV[fnOrdem[r]].id].provedor, "MediaFusion"));
    fnTextoFiltro(FL_F_ADDON, nova.f[FL_F_ADDON], 1, nome, sizeof nome); assert(!strcmp(nome, "MediaFusion"));
    nova.ord = FL_ORD_ADDON; nova.f[FL_F_ADDON] = 0; fnRefazer(0); quadros(2);
    fonte("Ultimo", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H266.mkv", "it", 5.5, 1);
    stream_definir_lista(v, nv); quadros(3);
    for (int r = 1; r < fnLin; r++) {
      const Stream *s = &lista[fnV[fnOrdem[r]].id];
      if (fnGrupo[r] == FL_G_EVITAR || fnGrupo[r] == FL_G_ULTIMA) continue;
      fnTextoGrupo(fnGrupo[r], 0, nome, sizeof nome); assert(!strcmp(nome, s->provedor));
    }
    nova.ord = FL_ORD_QUALIDADE; fnRefazer(0); teclas(SDLK_DOWN, 3); quadros(4); }

  // 6c. An OK that is still down keeps its row, whatever arrives before it comes up. Opaque: nothing behind is drawn.
  tecla(SDLK_ESCAPE); quadros(60); abrir();
  assert(stream_folha_cobre() && nova.pronta);
  comPartes = 1; relogio = SDL_GetTicks();     // one clock for the key and for the frames: no long press here
  { const int i = novaSel();
    uint64_t era;
    evento(SDL_KEYDOWN, SDLK_RETURN, 0); assert(aberta);
    era = fnMelhorImp;
    fonte("Ultimo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.Atmos.DDP5.1.H265.mkv", "it,en", 23.0, 1);
    stream_lista_acrescentar(&v[nv - 1], 1, 9); quadros(2);
    assert(fnN == nv && fnMelhorImp == era && novaSel() == i);
    evento(SDL_KEYUP, SDLK_RETURN, 0);
    assert(!aberta && stream_folha_escolheu(&esc) && esc == i); }

  // 6d. The list replaced by another one between the update and the drawing, or while OK is down (the countdown of the
  // next episode): nothing is read past its end, and the press does not play the source that took the place.
  for (int caso = 0; caso < 8; caso++) {
    Stream outra[2];
    const int vazia = caso & 1, seguro = caso >= 2;
    comPartes = caso >= 4;
    lista17(); quadros(60); abrir(); teclas(SDLK_DOWN, 9); assert(novaSel() >= 0);
    outra[0] = v[10]; outra[1] = v[11];
    snprintf(outra[0].url, sizeof outra[0].url, "https://exemplo.invalido/altra-a.mkv");
    snprintf(outra[1].url, sizeof outra[1].url, "https://exemplo.invalido/altra-b.mkv");
    if (caso >= 4) { relogio = SDL_GetTicks(); evento(SDL_KEYDOWN, SDLK_RETURN, 0); }
    stream_definir_lista(outra, vazia ? 0 : 2);
    if (!seguro) {
      stream_folha_desenhar(relogio);
      assert(fnN == (vazia ? 0 : 2) && fnLin == fnN);
    } else {
      if (caso < 4) evento(SDL_KEYDOWN, SDLK_RETURN, 0);
      if (caso >= 6) quadros(2);                  // here the screen has already seen the new list
      evento(SDL_KEYUP, SDLK_RETURN, 0);
      assert(aberta && !stream_folha_escolheu(&esc));
    }
    quadros(3);
    if (!vazia) { while (nova.row || nova.zona != FN_Z_LISTA) tecla(nova.zona == FN_Z_FILTROS ? SDLK_DOWN : SDLK_UP);
      tecla(SDLK_RETURN); assert(!aberta && stream_folha_escolheu(&esc) && esc >= 0 && esc < 2); }
    else { tecla(SDLK_ESCAPE); if (aberta) tecla(SDLK_ESCAPE); assert(!aberta); }
  }
  comPartes = 0; quadros(60);

  // 6e. WHEN THE ROWS APPEAR. While the search goes on there are placeholders: whatever comes first, the best one is chosen
  // once and never replaced under the eyes. The end of the search, or 2 s with a good one, or 4 s without.
  cercando = 1; nv = 0; abrir(); assert(nova.modo == FN_M_BUSCA && !nova.pronta); salvar("21-cerca-vuota");
  tecla(SDLK_UP); tecla(SDLK_DOWN);
  fonte("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.mkv", "en", 6.3, 1); stream_lista_acrescentar(&v[0], 1, 0); quadros(3);
  assert(nova.modo == FN_M_BUSCA && novaSel() < 0); tecla(SDLK_RETURN); assert(aberta && !stream_folha_escolheu(&esc));
  fermo = 1; quadros(150); assert(nova.modo == FN_M_BUSCA);                    // 2.5 s: no source in the preferred language yet
  fonte("Torrentio", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "it", 6.1, 1); stream_lista_acrescentar(&v[1], 1, 1); quadros(3);
  assert(nova.pronta && nova.modo == FN_M_LISTA && fnLin == 2 && novaSel() == 1);   // now there is a good one, and more than 2 s are gone
  fonte("Torrentio", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.Atmos.H264.mkv", "it,en", 24.0, 1); stream_lista_acrescentar(&v[2], 1, 2); quadros(3);
  assert(fnLin == 3 && novaSel() == 1 && nova.row == 0);                      // a better one comes late: it is a row, the first stays
  cercando = 0; quadros(3); assert(fnLin == 3 && novaSel() == 1);
  tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
  cercando = 1; nv = 0; fonte("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.mkv", "it", 6.3, 1);
  abrir(); assert(!nova.pronta); fermo = 1; quadros(50); assert(!nova.pronta); quadros(15); assert(nova.pronta);        // 2 s
  tecla(SDLK_ESCAPE); fermo = 1; quadros(60);
  nv = 0; fonte("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.mkv", "en", 6.3, 1);
  abrir(); fermo = 1; quadros(170); assert(!nova.pronta); quadros(15); assert(nova.pronta);                            // 4 s
  tecla(SDLK_ESCAPE); fermo = 1; quadros(60);
  nv = 0; lista17(); abrir(); fermo = 1; assert(!nova.pronta && nova.modo == FN_M_BUSCA); cercando = 0; quadros(1); assert(nova.pronta && fnLin == 17);   // the end of the search
  // "Search again": the placeholders at once, never the old rows for one frame more.
  tecla(SDLK_DOWN); tecla(SDLK_r); assert(!nova.pronta && stream_folha_recarregar()); quadros(2); assert(nova.modo == FN_M_BUSCA);
  cercando = 1; quadros(3); assert(nova.modo == FN_M_BUSCA); cercando = 0; quadros(2); assert(nova.pronta && fnLin == 17 && nova.row == 0);
  fermo = 0; tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);

  // 6f. The remembered source: on top when the automatic start would play it, not when it is too heavy for the network or
  // was picked by hand (that one has its own group).
  lista17(); abrir();
  { const int melhor = novaSel(), leve = 9, pesada = 1;
    assert(melhor != leve && fitPesadaAutoAlvo(&lista[pesada], NULL) && !fitPesadaAutoAlvo(&lista[leve], NULL));
    tecla(SDLK_ESCAPE); quadros(60); lembrada = leve; abrir(); assert(novaSel() == leve);
    tecla(SDLK_ESCAPE); quadros(60); lembrada = pesada; abrir(); assert(novaSel() == melhor);
    tecla(SDLK_ESCAPE); quadros(60); lembrada = leve; daPessoa = 1; abrir();
    assert(novaSel() == melhor && fnGrupo[1] == FL_G_ULTIMA && fnV[fnOrdem[1]].id == leve);
    { const int o = nova.ord;                // by weight the rest has no group of its own: it still gets a title, "Others"
      char t[96];
      nova.ord = FL_ORD_LEVES; fnRefazer(0);
      assert(fnGrupo[1] == FL_G_ULTIMA && fnGrupo[2] == FL_G_NADA && fnY[2] - fnY[1] > FN_L_PASSO + (fnDenso ? 45.0f : 60.0f));
      fnTextoGrupo(fnGrupo[2], 0, t, sizeof t); assert(!strcmp(t, i18n("Outras")));
      quadros(30); salvar("19-leggere-ultima-scelta");
      nova.ord = o; fnRefazer(0); }
    tecla(SDLK_ESCAPE); quadros(60); lembrada = -1; daPessoa = 0; }
  lista17(); abrir(); tecla(SDLK_ESCAPE);
  quadros(60); abrir(); teclas(SDLK_DOWN, 3);

  // 7. OK on a row picks that source, on key up when it can be held.
  { const int i = novaSel();
    tecla(SDLK_RETURN); assert(!aberta && stream_folha_escolheu(&esc) && esc == i); }
  quadros(60);

  // 8. No source in the preferred language: the best one is there, but not "Recommended".
  nv = 0;
  fonte("Comet", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.Atmos.mkv", "en", 24.3, 1);
  fonte("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.mkv", "", 6.3, 1);
  fonte("Comet", "Interstellar.2014.720p.WEB-DL.DDP5.1.mkv", "en,fr", 1.3, 1);
  abrir(); imprimir("14-senza-lingua"); salvar("14-senza-lingua");
  assert(novaSel() == 1 && !fl_consigliata(&fnV[fnOrdem[0]], fnTemPref));
  tecla(SDLK_ESCAPE); quadros(60);

  // 9. Only one, and none.
  nv = 1; abrir(); assert(fnLin == 1); tecla(SDLK_DOWN); assert(nova.zona == FN_Z_LISTA && nova.row == 0); quadros(20); salvar("15-una-sola");
  tecla(SDLK_ESCAPE); quadros(60);
  nv = 0; abrir();
  SDL_Delay(FN_VAZIO_MS + 50); quadros(10);
  salvar("16-nessuna"); assert(nova.modo == FN_M_SEM);
  tecla(SDLK_UP); assert(nova.zona == FN_Z_FILTROS); tecla(SDLK_RETURN); assert(nova.pop < 0); tecla(SDLK_DOWN);
  tecla(SDLK_RETURN); assert(stream_folha_recarregar()); quadros(4);
  tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);

  // 9b. "Where to watch" and Back: the versions as they were, with the add-on filter and the row; from the empty screen, its
  // second row.
  { const OndeVer o[2] = { { "Netflix", "", 0 }, { "Prime Video", "", 0 } };
    int m = 0, q;
    uint64_t sel;
    ondever_shot("tt0816692", o, 2);
    lista17(); abrir();
    for (int i = 0; i < fnAddN; i++) if (!strcmp(fnAdd[i].nome, "MediaFusion")) m = i + 1;
    nova.f[FL_F_ADDON] = m; fnRefazer(0); q = fnLin; assert(m && q > 2 && q < 17);
    teclas(SDLK_DOWN, 3); assert(nova.row == 2); sel = fnImpLin[2];
    tecla(SDLK_LEFT); teclas(SDLK_RIGHT, FL_F_ADDON); tecla(SDLK_RETURN); assert(nova.pop == FL_F_ADDON);
    for (nova.popF = 0; nova.voz[nova.popF].acao != FN_AC_ONDE; nova.popF++) assert(nova.popF < nova.popN - 1);
    tecla(SDLK_RETURN); assert(nova.modo == FN_M_ONDE && nova.zona == FN_Z_LISTA && nova.row == 0 && fnLinhas() == 2);
    tecla(SDLK_ESCAPE); assert(aberta && nova.modo == FN_M_LISTA && fnLin == q && nova.row == 2 && fnImpLin[2] == sel);   // one Back is enough
    tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS); while (nova.bar < FL_F_ADDON) tecla(SDLK_RIGHT);
    tecla(SDLK_RETURN); assert(nova.pop == FL_F_ADDON);
    for (nova.popF = 0; nova.voz[nova.popF].acao != FN_AC_ONDE; nova.popF++) assert(nova.popF < nova.popN - 1);
    tecla(SDLK_RETURN); assert(nova.modo == FN_M_ONDE && nova.row == 0);
    quadros(30); salvar("18-dove-guardarlo");
    tecla(SDLK_DOWN); assert(nova.zona == FN_Z_LISTA && nova.row == 1);
    tecla(SDLK_ESCAPE);
    assert(aberta && nova.modo == FN_M_LISTA && nova.f[FL_F_ADDON] == m && fnLin == q && nova.row == 2 && fnImpLin[2] == sel);
    tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
    nv = 0; abrir(); SDL_Delay(FN_VAZIO_MS + 50); quadros(10);
    assert(nova.modo == FN_M_SEM && fnLinhas() == 2);
    tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.modo == FN_M_ONDE && nova.row == 0);
    tecla(SDLK_ESCAPE); assert(aberta && nova.modo == FN_M_SEM && nova.row == 1);
    tecla(SDLK_RETURN); assert(nova.modo == FN_M_ONDE);                      // and the versions come while one looks at it
    lista17(); stream_definir_lista(v, nv); quadros(3); assert(nova.modo == FN_M_ONDE);
    tecla(SDLK_ESCAPE); assert(nova.modo == FN_M_LISTA && fnLin == 17 && nova.row == 0);
    tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
    ondever_shot("tt0816692", o, 0); }

  // 9c. Two versions that read the same say what sets them apart; the header of an episode says which one it is.
  nv = 0;
  fonte("Comet", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.Atmos.mkv", "it,en", 24.3, 1);
  fonte("Comet", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264-AAA.mkv", "it", 6.4, 1);
  fonte("Torrentio", "Interstellar.2014.1080p.BluRay.DDP5.1.x264-BBB.mkv", "it", 6.4, 1);
  fonte("Torrentio", "Interstellar.2014.1080p.WEB-DL.DDP5.1.x264-CCC.mkv", "it", 6.4, 1);
  fonte("Torrentio", "Interstellar.2014.720p.WEB-DL.AAC.mkv", "it", 1.4, 1);
  abrir(); imprimir("22-gemelle"); salvar("22-gemelle");
  { char d[4][96]; int q = 0;
    for (int r = 1; r < fnLin && q < 4; r++) { fnTextoDif(fnOrdem[r], fnDif[r], d[q], sizeof d[q]); q++; }
    // The best one is one of the three 1080p: the two below it are both WEB-DL, so what tells them apart is the group.
    assert(q == 4 && !d[0][0] && !strcmp(d[1], "AAA") && !strcmp(d[2], "CCC") && !d[3][0]); }
  tecla(SDLK_ESCAPE); quadros(60);
  lista17(); stream_definir_alvo("tt0816692:2:7"); stream_definir_lista(v, nv); stream_folha_nome("Interstellar"); stream_folha_item(0); stream_folha_abrir(); quadros(60);
  assert(folhaNova && fnEpT == 2 && fnEpE == 7); salvar("23-episodio");
  tecla(SDLK_ESCAPE); quadros(60);

  // 9d. The texts of real add-ons (tests/fixtures/versioni_vere.json), as they come: the TV has HDR and no Dolby Vision, the
  // person asked for no HDR.
  { FILE *f = fopen("tests/fixtures/versioni_vere.json", "rb");
    char *b = calloc(1, 1 << 20);
    Stream *veri = NULL;
    int q, vuote = 0;
    if (f && fread(b, 1, (1 << 20) - 1, f)) {
      fclose(f);
      q = stream_extrair(b, "Fonte", &veri);
      for (int i = 0; i < q; i++) {
        const char *p = b;                      // the add-on of each one is written next to it
        for (int k = 0; k <= i && p; k++) { p = strstr(p, "\"addon\": \""); if (p) p += 10; }
        if (p) { snprintf(veri[i].provedor, sizeof veri[i].provedor, "%.*s", (int)strcspn(p, "\""), p); snprintf(veri[i].addonChave, sizeof veri[i].addonChave, "%s", veri[i].provedor); }
        if (!veri[i].url[0]) snprintf(veri[i].url, sizeof veri[i].url, "https://exemplo.invalido/v%d.mkv", i);
      }
      // The same file as a torrent and as a ready link (13 pairs, 7 of them from two add-ons): `prima` is the list as it was,
      // without any ready copy. Now they stay, tied to their torrent, and the choice may only move to one of them, never to
      // something it would have refused before.
      { Stream *prima = malloc(sizeof *prima * (size_t)q);
        int np = 0, legate = 0, cambiate = 0;
        for (int i = 0; i < q; i++) {
          int j = 0;
          while (j < i && !(veri[i].arquivo[0] && veri[i].tamanhoBytes && !strcmp(veri[i].arquivo, veri[j].arquivo) && veri[i].tamanhoBytes == veri[j].tamanhoBytes)) j++;
          if (j == i) prima[np++] = veri[i];
        }
        assert(np == 31);
        for (int hdr = 0; hdr < 3; hdr++) for (int pr = 0; pr < 4; pr++) {
          char aj[80], era[768]; int a; long pe;
          snprintf(aj, sizeof aj, "fonteHdrLocal %d\nfontePrioridadeLocal %d\n", hdr, pr);
          ajustar(li ? atoi(li) : IDIOMA_IT, aj); stream_definir_tela(1, 0);
          assert(ajustes_fonte_prioridade() == pr && ajustes_fonte_hdr() == hdr);
          stream_definir_lista(prima, np); assert(n == np); a = stream_automatico(); assert(a >= 0);
          snprintf(era, sizeof era, "%s%s, %s", lista[a].provedor, lista[a].infoHash[0] ? " (torrent)" : "", lista[a].arquivo[0] ? lista[a].arquivo : lista[a].rotulo);
          pe = pontos(&lista[a]);
          stream_definir_lista(veri, q); assert(n == np + 13); a = stream_automatico(); assert(a >= 0);
          legate = 0; for (int i = 0; i < n; i++) legate += lista[i].gemea && !lista[i].infoHash[0];
          assert(legate == 13);
          { char ora[768];
            snprintf(ora, sizeof ora, "%s%s, %s", lista[a].provedor, lista[a].infoHash[0] ? " (torrent)" : "", lista[a].arquivo[0] ? lista[a].arquivo : lista[a].rotulo);
            printf("  choice hdr %d priority %d: %s\n    -> %s\n", hdr, pr, era, strcmp(era, ora) ? ora : "the same");
            if (strcmp(era, ora)) {
              const uint32_t g = lista[a].gemea;
              int resta = 0;
              cambiate++;
              assert(g && !lista[a].infoHash[0] && pontos(&lista[a]) >= pe);
              stream_automatico_excluir(a);           // it does not open: its torrent is still there to be tried
              for (int i = 0; i < n; i++) resta += lista[i].gemea == g && lista[i].infoHash[0] && !automaticaExcluida(i);
              assert(resta == 1); } }
        }
        printf("  choices moved to a ready copy: %d of 12\n", cambiate);
        assert(cambiate == 9);                        // all but the quick start, which plays something without a twin
        // With the order of the add-ons the answer is the same file, ready, whoever answers first or last.
        ajustar(li ? atoi(li) : IDIOMA_IT, "fonteHdrLocal 2\nfontePrioridadeLocal 3\n"); stream_definir_tela(1, 0);
        { char atteso[256] = "";
          for (int giro = 0; giro < 2; giro++) {
            int ini[8], ng = 0, a;
            for (int i = 0; i < q; i++) if (!i || strcmp(veri[i].provedor, veri[i - 1].provedor)) { assert(ng < 7); ini[ng++] = i; }
            ini[ng] = q;
            stream_definir_lista(NULL, 0);
            for (int z = 0; z < ng; z++) { int g = giro ? ng - 1 - z : z; stream_lista_acrescentar(veri + ini[g], ini[g + 1] - ini[g], g); }
            assert(n == np + 13); a = stream_automatico(); assert(a >= 0);
            printf("  add-on order, arrival %d: %s%s, %s\n", giro, lista[a].provedor, lista[a].infoHash[0] ? " (torrent)" : "", lista[a].arquivo);
            assert(lista[a].gemea && !lista[a].infoHash[0]);
            if (!giro) snprintf(atteso, sizeof atteso, "%s", lista[a].arquivo); else assert(!strcmp(atteso, lista[a].arquivo));
            { FonteFalhaCandidata *c = NULL; Stream *copia = NULL; int nc = 0;   // the queue after a failure, and the next one by hand, say the same
              assert(falhaCandidatas(listaGeracao, -1, 1, &c, &copia, &nc) && nc > 20);
              assert(c[0].indice == a && copia[c[1].indice].gemea == lista[a].gemea && copia[c[1].indice].infoHash[0]);
              for (int x = 0; x < nc; x++) for (int y = 0; y < x; y++) assert(c[x].indice != c[y].indice);
              for (int x = 0; x < nc; x++) free((void *)c[x].identidade);
              free(c); free(copia); assert(stream_proxima_vod(-1) == a); }
            { const uint32_t g = lista[a].gemea; stream_automatico_excluir(a); a = stream_automatico(); assert(a >= 0 && lista[a].gemea == g && lista[a].infoHash[0]); }
          } }
        // The ready copy arrives when the list is already on the screen: no new row, and the row of its file plays it.
        for (int pr = 0; pr < 4; pr += 3) {
        ajustar(li ? atoi(li) : IDIOMA_IT, pr ? "fonteHdrLocal 2\nfontePrioridadeLocal 3\n" : "fonteHdrLocal 2\nfontePrioridadeLocal 0\n"); stream_definir_tela(1, 0);
        stream_definir_alvo("tt0816692"); stream_definir_lista(prima, np); stream_folha_nome("Un titolo di prova"); stream_folha_item(0); stream_folha_abrir(); quadros(60);
        assert(nova.pronta);
        int fatte = 0;
        for (int i = 0; i < q && fatte < 3; i++) {
          int r = 0, righe = fnLin;
          uint64_t giu;
          if (veri[i].infoHash[0]) continue;
          while (r < fnLin && !(lista[fnV[fnOrdem[r]].id].infoHash[0] && !strcmp(lista[fnV[fnOrdem[r]].id].arquivo, veri[i].arquivo) &&
                                lista[fnV[fnOrdem[r]].id].tamanhoBytes == veri[i].tamanhoBytes)) r++;
          if (r == fnLin || !veri[i].arquivo[0]) continue;
          nova.row = r; giu = r + 1 < fnLin ? fnImpLin[r + 1] : 0;
          stream_lista_acrescentar(&veri[i], 1, 9); quadros(40);
          printf("  late copy: row %d %s, rows %d -> %d\n", r, veri[i].arquivo, righe, fnLin);
          // The first file has a third link, ready and a few bytes apart: the row may play that one. Never the torrent, and the
          // one that just arrived has to be in that very row.
          { const FlVoz *v = &fnV[fnOrdem[r]]; int dentro = 0;
            for (int k = 0; k < fnN; k++) if (v->arq && fnV[k].arq == v->arq) {
              dentro += fnV[k].id == n - 1;
              printf("    %s %s%s: twin %d, ready %d, place %d, %lld bytes\n", &fnV[k] == v ? "*" : " ", lista[fnV[k].id].provedor,
                     lista[fnV[k].id].infoHash[0] ? " (torrent)" : "", lista[fnV[k].id].gemea != 0, fnV[k].ja, fnV[k].merito, (long long)lista[fnV[k].id].tamanhoBytes); }
            assert(fnLin == righe && nova.row == r && dentro == 1 && v->ja && !lista[v->id].infoHash[0]); }
          assert(!giu || fnImpLin[r + 1] == giu);
          fatte++;
          assert(novaSel() == fnV[fnOrdem[r]].id);
        }
        assert(fatte == 3);
        tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
        }
        free(prima); }
      ajustar(li ? atoi(li) : IDIOMA_IT, "fonteHdrLocal 2\nfontePrioridadeLocal 0\n"); stream_definir_tela(1, 0);
      stream_definir_alvo("tt0816692"); stream_definir_lista(veri, q); stream_folha_nome("Un titolo di prova"); stream_folha_item(0); stream_folha_abrir(); quadros(60);
      imprimir("24-testi-veri"); salvar("24-testi-veri");
      assert(fnN > 30 && fnLin > 15 && fnUteis[FL_F_AUDIO] && fnUteis[FL_F_ADDON] && fnAddN == 5);
      { int nomi = 0; for (int k = 0; k < fnAddN; k++) nomi += fnAdd[k].capo == k; assert(nomi == 4); }   // two of them read the same
      for (int k = 0; k < fnN; k++) {
        assert(fnV[k].addon < 0 || fnAdd[fnV[k].addon].capo == fnV[k].addon);
      }
      { char w[24];
        const char *const e[][2] = {{"T\xC3\xA9l\xC3\xA9" "charger", ""}, {"\xF0\x9F\x94\xA5" "Cinejoy", "Cinejoy"}, {"4K UHD", ""}, {"FHD, Cinejoy (Nebula)", "Nebula"}, {"\xC3\x89" "cole Vidfast 4K", "Vidfast"}};
        for (int k = 0; k < 5; k++) { fnUltimaPalavra(e[k][0], strlen(e[k][0]), w); assert(!strcmp(w, e[k][1])); } }
      for (int r = 1; r < fnLin; r++) {
        char t[160];
        fnTextoCentro(&fnV[fnOrdem[r]], t, sizeof t); vuote += !t[0];
        assert(!fnV[fnOrdem[r]].arq || fnV[fnOrdem[r]].arq != fnV[fnOrdem[0]].arq);   // the best one is not said again below
        for (int k = 1; k < r; k++) if (fnIgualNaTela(r, k)) {
          char x[96], y[96];
          fnTextoDif(fnOrdem[r], fnDif[r], x, sizeof x); fnTextoDif(fnOrdem[k], fnDif[k], y, sizeof y);
          if (!strcmp(x, y)) falhas++, printf("  twins: %d %d \"%s\" %s / %s\n", k, r, x, lista[fnV[fnOrdem[k]].id].arquivo, lista[fnV[fnOrdem[r]].id].arquivo);
        }
      }
      assert(!vuote);
      teclas(SDLK_DOWN, 6); quadros(40); salvar("25-testi-veri-giu");
      tecla(SDLK_LEFT); teclas(SDLK_RIGHT, FL_F_AUDIO); tecla(SDLK_RETURN); assert(nova.pop == FL_F_AUDIO && nova.popN >= 5); quadros(40); salvar("26-testi-veri-audio");
      if (saida) for (int j = 0; j < nova.popN; j++) printf("  audio: %s (%d)\n", nova.voz[j].t, nova.voz[j].conta);
      tecla(SDLK_ESCAPE); teclas(SDLK_RIGHT, FL_F_ADDON - FL_F_AUDIO); tecla(SDLK_RETURN); assert(nova.pop == FL_F_ADDON); quadros(40); salvar("27-testi-veri-fonti");
      for (int j = 0; j < nova.popN; j++) for (int k = 0; k < j; k++) assert(strcmp(nova.voz[j].t, nova.voz[k].t));
      tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); assert(!aberta); quadros(60);
      free(veri);
    } else assert(0 && "fixture");
    free(b);
    ajustar(li ? atoi(li) : IDIOMA_IT, ""); stream_definir_tela(1, 1); }

  // 9c. The two Spanish: who asked for the Latin one, then for Spain. The plain "es" of an add-on is not one more language
  // when the name says which one it is, and "Spanish" without saying which is not "language not informed".
  for (int es = 0; es < 2; es++) {
    static const char *const ARQ[4] = { "Interstellar.2014.1080p.WEB-DL.LATINO.DDP5.1.mkv", "Interstellar.2014.1080p.WEB-DL.CASTELLANO.DDP5.1.mkv",
      "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "Interstellar.2014.1080p.WEB-DL.AAC2.0.mkv" };
    ling_local_audio(es ? "es-ES" : "es-419");
    nv = 0;
    fonte("Comet", ARQ[0], "es", 6.1, 1); fonte("Comet", ARQ[1], "es", 6.2, 1); fonte("Torrentio", ARQ[2], "es", 6.3, 1); fonte("Torrentio", ARQ[3], "en", 6.4, 1);
    abrir(); imprimir(es ? "28-spagna" : "28-latino"); salvar(es ? "28-spagna" : "28-latino");
    assert(fnLin == 4);
    for (int k = 0; k < fnN; k++) {
      const FlVoz *x = &fnV[k];
      const int q = x->id, nl = __builtin_popcount(x->linguas);
      printf("  %s, source %d: languages %x, unsure %d\n", es ? "es-ES" : "es-419", q, (unsigned)x->linguas, x->incerta);
      if (nl != 1) falhas++, printf("FAIL %d: one language each\n", q);
      if (!!(x->linguas & 1) != (es ? q == 1 || q == 2 : q == 0)) falhas++, printf("FAIL %d: the preferred one\n", q);
      if (x->incerta && q < 3) falhas++, printf("FAIL %d: it does say Spanish\n", q);
    }
    if (lista[novaSel()].tamanhoMB != v[es ? 1 : 0].tamanhoMB && !(es && novaSel() == 2)) falhas++, printf("FAIL: the best one is %s\n", lista[novaSel()].arquivo);
    tecla(SDLK_ESCAPE); assert(!aberta); quadros(60); (void)stream_folha_fechou_voltar();
  }
  ling_local_audio("it");

  // 10. The live channels keep their sheet.
  lista17(); stream_folha_canal(1); stream_definir_lista(v, nv); stream_folha_abrir(); assert(!folhaNova); quadros(30);
  salvar("17-canale");
  printf(falhas ? "%d FAILED\n" : "PASS: nuovo elenco delle fonti, tasti, filtri, ordine, arrivi\n", falhas);
  fflush(stdout);
  _Exit(falhas != 0);
}
