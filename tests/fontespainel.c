// Casa (2026-12-28): THE SOURCES BESIDE THE FILM (src/fontespainel.inc): the panel that opens inside the player. Same
// harness as the page (tests/fontesnova.c, included: its main is not run), with the player told to be open.
//   bash tests/fontespainel.sh [folder]
#include "../src/player.h"
static int guardando = 1;
#define player_aberto() guardando
#define player_com_video() guardando
// The files of a pack (TorBox) as the test wants them, without the network.
#include "../src/partes.h"
#include "../src/debrid.h"
static PartesLista pacote;
static int comPacote;
#define partes_resultado(l) (!comPacote ? partes_resultado(l) : (l) && !partes_lista_copiar((l), &pacote) ? PARTES_ERRO : pacote.estado)
#define debrid_tb_disponivel() (comPacote ? 1 : debrid_tb_disponivel())
#define main fontesnova_main
#include "fontesnova.c"
#undef main

static float parado(void) { return stream_folha_painel(); }
static void abrirPainel(int emUso) {
  stream_folha_quer_painel(1);
  stream_definir_alvo("tt0816692");
  stream_definir_lista(v, nv);
  stream_folha_nome("Interstellar"); stream_folha_contexto("Interstellar"); stream_folha_item(0);
  atual = emUso;
  stream_folha_abrir();
  assert(folhaNova && fnPainel);
  quadros(60);
  assert(parado() == 1.0f);
}
static void fechar(void) {
  for (int i = 0; i < 5 && aberta; i++) tecla(SDLK_ESCAPE);
  assert(!aberta); quadros(60); (void)stream_folha_fechou_voltar();
}
// The film: not one pixel of it changes, whatever the panel shows.
static void filmeIntacto(int linha) {
  int ruins = 0;
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, quadro);
  for (int y = 0; y < LH; y += 3) for (int x = 0; x < (int)PN_X - 2; x += 3) {
    const unsigned char *p = quadro + ((size_t)y * LW + (size_t)x) * 4;
    if (abs(p[0] - 66) > 2 || abs(p[1] - 43) > 2 || abs(p[2] - 31) > 2) ruins++;
  }
  if (ruins) { falhas++; printf("FAIL %d: %d pixel del film toccati\n", linha, ruins); }
}
#define FILME() filmeIntacto(__LINE__)

int main(int argc, char **argv) {
  const char *li = getenv("NUVIO_SHOT_IDIOMA");
  static const int kbLento[8] = { 60000, 60000, 60000, 60000, 60000, 60000, 60000, 60000 };
  CatItem c;
  int esc = -1, uso, melhor;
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
  SDL_Window *w = SDL_CreateWindow("painel", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GLContext gl = SDL_GL_CreateContext(w); SDL_GL_SetSwapInterval(0);
  if (!w || !gl) { printf("FAIL: no window\n"); return 1; }
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, LW, LH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, LW, LH); gfx_tamanho_alvo(LW, LH); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art"); dados_iniciar("deploy/app/art");
  ajustar(li ? atoi(li) : IDIOMA_IT, "fonteHdrLocal 0\n");      // "Prefer", so the plain 4K playing is not the recommended one
  ling_local_audio("it"); ling_local_legenda("it");
  stream_definir_tela(1, 1);
  memset(&c, 0, sizeof c);
  snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "Interstellar");
  snprintf(c.backdrop, sizeof c.backdrop, "%s", getenv("NUVIO_SHOT_ARTE") ? getenv("NUVIO_SHOT_ARTE") : "deploy/app/art/19.jpg");
  cat_definir(&c, 1);
  stream_folha_nova(1); streamfit_rede(7);
  streamfit_diagnostico(7, "https://exemplo.invalido/x", kbLento, 8, streamfit_agora_ms());
  stream_fit_duracao("tt0816692", 10140, SF_DUR_METADATA);
  stream_titulos_acrescentar("tt0816692", "Interstellar");

  // 1. It opens on the version playing; the recommended one is beside it. The film keeps every pixel.
  lista17(); uso = 7; abrirPainel(uso);
  imprimir("p1-aperto"); salvar("p1-aperto"); FILME();
  assert(fnFichas == 2 && fnLin == 17 && nova.row == 1 && novaSel() == uso && fnV[fnOrdem[1]].id == uso && fnTocando);
  assert(pnConta() == 17);
  { int vezes = 0;                                       // once in the list, never repeated among the rows
    for (int r = 0; r < fnLin; r++) if (fnV[fnOrdem[r]].id == uso) vezes++;
    assert(vezes == 1); }
  tecla(SDLK_RIGHT); assert(nova.row == 0 && nova.zona == FN_Z_LISTA); melhor = novaSel();
  assert(melhor == automaticoDaFolhaModo()); quadros(20); salvar("p2-consigliata");
  tecla(SDLK_LEFT); assert(nova.row == 1);

  // 2. The keys, one by one: up from the cards, across the header, back where one was.
  tecla(SDLK_UP); assert(nova.zona == FN_Z_FILTROS); tecla(SDLK_RIGHT); assert(nova.zona == FN_Z_ORDEM);
  tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS); tecla(SDLK_DOWN); assert(nova.zona == FN_Z_LISTA && nova.row == 1);
  tecla(SDLK_RIGHT); tecla(SDLK_UP); assert(nova.zona == FN_Z_ORDEM); tecla(SDLK_DOWN); assert(nova.row == 0);
  tecla(SDLK_LEFT); tecla(SDLK_DOWN); assert(nova.row == 2); tecla(SDLK_UP); assert(nova.row == 1);       // the card one came from
  teclas(SDLK_DOWN, 2); assert(nova.row == 3); quadros(40); salvar("p3-riga-3");
  teclas(SDLK_DOWN, 4); quadros(40); imprimir("p4-scorso"); salvar("p4-scorso"); FILME();
  teclas(SDLK_DOWN, 30); assert(nova.row == fnLin - 1); quadros(40); salvar("p5-fondo");
  for (int r = fnFichas; r < fnLin; r++) assert(fnY[r] > (r > fnFichas ? fnY[r - 1] : 0.0f) + (r > fnFichas ? PN_LINHA_H : 0.0f));
  assert(128.0f - nova.rol + fnY[nova.row] + PN_LINHA_H <= PN_FIM + 1.0f);              // the row one is on is whole
  // Wherever it stops, down and up, no row is cut under the header.
  for (int k = 0; k < 40; k++) {
    tecla(k < 20 ? SDLK_UP : SDLK_DOWN); quadros(60);
    if (nova.zona != FN_Z_LISTA) { tecla(SDLK_DOWN); quadros(60); }
    int tit = 0;
    for (int r = fnFichas; r < fnLin; r++) {
      const float y = 128.0f - nova.rol + fnY[r];
      tit |= fnTemTit(r);
      if (y + PN_LINHA_H > (tit ? 173.0f : 113.0f) && y < (tit ? 179.0f : 119.0f)) { falhas++; printf("FAIL: riga %d tagliata a y %.1f, fuoco %d\n", r, y, nova.row); }
    }
    assert(nova.row < fnFichas || 128.0f - nova.rol + fnY[nova.row] + PN_LINHA_H <= 689.0f);
  }
  tecla(SDLK_RIGHT); assert(nova.zona == FN_Z_ORDEM); tecla(SDLK_ESCAPE); assert(aberta && nova.zona == FN_Z_LISTA);

  // 3. The page of the filters, one row each, and "Show N versions" at the bottom.
  tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS); tecla(SDLK_RETURN); assert(nova.pag == 1 && nova.bar == 0);
  quadros(20); salvar("p6-filtri"); FILME();
  tecla(SDLK_RETURN); assert(nova.pop == FL_F_VIDEO); quadros(40); salvar("p7-video-aperta"); FILME();
  tecla(SDLK_ESCAPE); assert(nova.pop < 0 && nova.pag == 1);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.pop == FL_F_LINGUA); teclas(SDLK_DOWN, 1); quadros(40); salvar("p8-lingua-aperta");
  { const int conta = nova.voz[nova.popF].conta;
    tecla(SDLK_RETURN); assert(nova.pop < 0 && nova.pag == 1 && nova.f[FL_F_LINGUA] && pnConta() == conta); }
  teclas(SDLK_DOWN, 8); assert(nova.bar == PN_MOSTRAR); quadros(20); salvar("p9-filtri-scelti");
  tecla(SDLK_RETURN); assert(!nova.pag && nova.zona == FN_Z_LISTA && aberta); quadros(20); salvar("p10-filtrata");
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); assert(nova.zona == FN_Z_FILTROS);
  tecla(SDLK_RETURN); tecla(SDLK_UP); assert(nova.bar == PN_AZERAR); tecla(SDLK_RETURN); assert(!fnTemFiltros() && pnConta() == 17);
  tecla(SDLK_ESCAPE); assert(aberta && !nova.pag); fechar(); assert(parado() == 0.0f);

  // 4. The version playing stays on top even when the filters leave it out, and does not count.
  uso = 4; abrirPainel(uso);                             // English only
  { int it = 0;
    tecla(SDLK_UP); tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    for (int j = 0; j < nova.popN; j++) if (strstr(nova.voz[j].t, "taliano")) it = j;
    if (it) { while (nova.popF < it) tecla(SDLK_DOWN);
      const int conta = nova.voz[it].conta;
      tecla(SDLK_RETURN); assert(fnFora == 1 && pnConta() == conta && fnLin == conta + 1 && fnV[fnOrdem[1]].id == uso); }
    tecla(SDLK_ESCAPE); quadros(20); imprimir("p11-in-uso-fuori"); salvar("p11-in-uso-fuori"); }
  fechar();

  // 5. The one playing is the recommended one: one card.
  abrirPainel(melhor); assert(fnFichas == 1 && nova.row == 0 && novaSel() == melhor && fnLin == 17); salvar("p12-una-scheda");
  tecla(SDLK_DOWN); assert(nova.row == 1); tecla(SDLK_UP); assert(nova.row == 0);
  // OK on the one playing closes and changes nothing.
  tecla(SDLK_RETURN); assert(!aberta && !stream_folha_escolheu(&esc)); quadros(60);

  // 6. OK on another one asks for it and closes.
  uso = 7; abrirPainel(uso); teclas(SDLK_DOWN, 3);
  { const int i = novaSel(); assert(i != uso); tecla(SDLK_RETURN); assert(!aberta && stream_folha_escolheu(&esc) && esc == i); }
  quadros(60);

  // 7. Sorting: the window hangs from its button and stays in the panel; the two cards do not move.
  uso = 7; abrirPainel(uso); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); assert(nova.zona == FN_Z_ORDEM);
  tecla(SDLK_RETURN); assert(nova.pop == FN_POP_ORDEM); quadros(40); salvar("p13-ordina"); FILME();
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_GRANDES && fnV[fnOrdem[1]].id == uso && fnV[fnOrdem[0]].id == melhor);
  tecla(SDLK_DOWN); teclas(SDLK_DOWN, 3); quadros(40); imprimir("p14-grandi"); salvar("p14-grandi");
  // The source changes while the panel is up (the next episode, a fall back): the cards follow.
  atual = 8; quadros(4); assert(fnV[fnOrdem[1]].id == 8 && fnLin == 17);
  while (nova.zona != FN_Z_ORDEM) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); teclas(SDLK_UP, 6); tecla(SDLK_RETURN); assert(nova.ord == FL_ORD_QUALIDADE); fechar();

  // 8. Sources that arrive: the row one is reading stays where it is.
  uso = 7; abrirPainel(uso); teclas(SDLK_DOWN, 6); quadros(60);
  { const uint64_t sel = fnImpLin[nova.row];
    const float y = fnY[nova.row] - nova.rol;
    fonte("Nuovo", "Interstellar.2014.2160p.WEB-DL.DV.HDR10.DDP5.1.H265.mkv", "it", 21.0, 1);
    fonte("Nuovo", "Interstellar.2014.1080p.WEB-DL.DDP5.1.H264.mkv", "it", 5.0, 1);
    stream_definir_lista(v, nv); atual = uso; quadros(3);
    assert(fnLin == 19 && fnImpLin[nova.row] == sel && fabsf(fnY[nova.row] - nova.rol - y) < 1.0f); }
  // The size chosen for the interface does not touch the panel.
  { const float y = fnY[nova.row]; gfx_escala_ui_definir(1.2f); quadros(10); assert(fnY[nova.row] == y); salvar("p15-interfaccia-120"); FILME();
    detalheAbrir(&lista[novaSel()]); quadros(60); salvar("p16-dettagli-120"); FILME(); tecla(SDLK_ESCAPE); quadros(40);
    gfx_escala_ui_definir(1.0f); }
  detalheAbrir(&lista[novaSel()]); quadros(60); salvar("p17-dettagli"); FILME(); tecla(SDLK_ESCAPE); quadros(40);
  fechar();

  // 9. Searching, nothing with these filters, one version, none.
  cercando = 1; lista17(); { const int n = nv; nv = 0; uso = -1; abrirPainel(-1); assert(nova.modo == FN_M_BUSCA); salvar("p18-cerca"); FILME(); nv = n; }
  cercando = 0; stream_definir_lista(v, nv); atual = 7; quadros(3); assert(nova.modo == FN_M_LISTA && fnFichas == 2); fechar();
  abrirPainel(7); nova.f[FL_F_VIDEO] = FL_V_DV; nova.f[FL_F_PESO] = 1; fnRefazer(0); quadros(30);
  assert(nova.modo == FN_M_TIRA); salvar("p19-togli"); FILME(); fechar();
  nv = 1; abrirPainel(0); assert(fnLin == 1 && fnFichas == 1 && !pnTemFiltros()); quadros(10); salvar("p20-una-sola");
  tecla(SDLK_UP); assert(nova.zona == FN_Z_LISTA); tecla(SDLK_LEFT); assert(nova.zona == FN_Z_LISTA); fechar();
  nv = 0; abrirPainel(-1); SDL_Delay(FN_VAZIO_MS + 50); quadros(10); assert(nova.modo == FN_M_SEM); salvar("p21-nessuna"); FILME(); fechar();

  // The list changed between OK and the next frame: it opens again as the panel, never the whole page on the film.
  lista17(); abrirPainel(7); { int esc = -1; escolha = 0; escolhaGeracao = listaGeracao - 1; aberta = 0;
    assert(!stream_folha_escolheu(&esc) && aberta && folhaNova && fnPainel); quadros(30); fechar(); }

  // 10. It comes in from the right, whole, and leaves the same way; the page of the title is still the whole page.
  lista17(); stream_folha_quer_painel(1); stream_definir_lista(v, nv); atual = 7; stream_folha_abrir(); quadros(9);
  assert(parado() > 0.0f && parado() < 1.0f); salvar("p22-entra"); fechar();
  guardando = 0; stream_definir_lista(v, nv); atual = 7; stream_folha_abrir(); quadros(60);
  assert(folhaNova && !fnPainel && parado() == 0.0f && stream_folha_cobre()); fechar();
  // A window without the player: the wish does not stay for the next opening.
  guardando = 0; stream_folha_quer_painel(1); stream_folha_abrir(); quadros(30); assert(!fnPainel); fechar();
  guardando = 1; stream_folha_abrir(); quadros(30); assert(!fnPainel); fechar();

  // 10b. The details: a file name with no spaces is broken into lines that stay inside, and nothing of it is lost.
  { static const char *const NOME = "Interstellar.2014.IMAX.2160p.UHD.BluRay.REMUX.DV.HDR10P.HEVC.TrueHD.7.1.Atmos.MULTi.ITA.ENG.SPA.FRE-GRUPPOLUNGHISSIMOSENZAPUNTIEANCORAPIULUNGO.mkv";
    char junto[600]; Stream s = lista[7]; size_t k = 0; int linhas = 0;
    lista17(); abrirPainel(7);
    snprintf(s.arquivo, sizeof s.arquivo, "%s", NOME); snprintf(s.rotulo, sizeof s.rotulo, "%s", NOME);
    detalheAbrir(&s); quadros(60); salvar("p23-nome-lungo"); FILME(); assert(detLarg > 300.0f);
    for (int q = 0; q < 2; q++) { const char *p = q ? detTit : detArq; k = 0; linhas = 0;
      while (*p) { char l[512]; size_t c = strcspn(p, "\n"); snprintf(l, sizeof l, "%.*s", (int)c, p); linhas++;
        if (txt_largura_crua(q ? TXT_PAINEL_ITEM : TXT_R_APOIO, l) > detLarg) { falhas++; printf("FAIL %d: riga fuori dal bordo: %s\n", __LINE__, l); }
        memcpy(junto + k, l, c); k += c; p += c; if (*p) p++; }
      junto[k] = 0; if (strcmp(junto, NOME) || linhas < 3) { falhas++; printf("FAIL %d: %d righe, %s\n", __LINE__, linhas, junto); } }
    fechar(); }

  // 10c. The files of a pack and the copies of the title: every text readable from the sofa, the rows where they were.
  { static ParteArq arq[5]; int copia;
    for (int i = 0; i < 5; i++) { arq[i].id = i + 1; arq[i].bytes = (uint64_t)(i == 4 ? 1.4e9 : 58.3e9 + i * 7e9); arq[i].tipo = i == 4 ? PARTE_EXTRA : PARTE_EP;
      arq[i].episodio = i + 1; snprintf(arq[i].nome, sizeof arq[i].nome, "Interstellar.2014.CD%d.IMAX.2160p.UHD.BluRay.REMUX.DV.HDR10P.HEVC.TrueHD.7.1.Atmos.mkv", i + 1); }
    lista17();
    for (int q = 0; q < 4; q++) {   // 0 the files, 1 its copies, 2 not in the account, 3 a message
      memset(&pacote, 0, sizeof pacote);
      pacote.estado = q == 2 ? PARTES_ESCOLHER : q == 3 ? PARTES_SEM_CHAVE : PARTES_PRONTO; pacote.item = q == 2 ? -1 : 11; pacote.atual = 1;
      if (q < 2) { pacote.arq = arq; pacote.n = 5; }
      if (q < 3) for (pacote.nCopias = 0; pacote.nCopias < 4; pacote.nCopias++) { ParteCopia *c = &pacote.copias[pacote.nCopias]; copia = pacote.nCopias;
        c->item = 11 + copia; c->nArq = 1 + copia; c->epBytes = (uint64_t)(copia == 3 ? 112e9 : 58.3e9); c->tamanho = copia < 2 ? 2 : 0; c->grupo = copia != 2; c->temporada = copia == 3 ? 2 : 0;
        snprintf(c->porque, sizeof c->porque, "%s", copia == 2 ? "2160p, HEVC, TrueHD Atmos" : "1080p, x264, FLAC");
        snprintf(c->nome, sizeof c->nome, "Interstellar.2014.IMAX.2160p.UHD.BluRay.REMUX.DV.HDR10P.HEVC.TrueHD.7.1-GRUPPO%d", copia); }
      abrirPainel(7); comPacote = 1; partesAbrirPainel(7); quadros(3); assert(ptAberto && ptL.estado == pacote.estado);
      if (q == 0) { snprintf(ptAirMsg, sizeof ptAirMsg, "%s", "Não foi possível agora. Tente novamente."); assert(ptNLinhas >= 6 && ptLinhas[0].tipo == PR_AIRLOCK && ptLinhas[0].h == 64.0f); ptFoco = 0; }
      if (q == 1) { ptFoco = 1; tecla(SDLK_RETURN); assert(ptCopias && ptNLinhas == 4 && ptLinhas[1].y == PT_LINHA_H); }
      quadros(60); salvar(q == 0 ? "p24-file" : q == 1 ? "p25-copie" : q == 2 ? "p26-scegli-copia" : "p27-messaggio"); FILME();
      if (q == 0) { teclas(SDLK_DOWN, 4); quadros(60); salvar("p24b-file-giu"); FILME(); }
      ptAberto = 0; quadros(60); comPacote = 0; fechar();
    }
    // Nothing in the window is written with the small styles any more.
    { static char st[1 << 20]; FILE *f = fopen("src/streams.c", "r"); size_t l = f ? fread(st, 1, sizeof st - 1, f) : 0; char *p, *fim;
      if (f) fclose(f);
      assert(l > 0 && l < sizeof st - 1); st[l] = 0;
      p = strstr(st, "static float ptRotulo("); fim = p ? strstr(p, "#include \"fontesnova.inc\"") : NULL; assert(p && fim); *fim = 0;
      assert(!strstr(p, "TXT_PG_FIM") && !strstr(p, "TXT_MINI") && !strstr(p, "caixaAlta(\"") && !strstr(p, "plrui_kicker(")); } }

  // 11. The film ends, or the next episode starts, with the panel open: it closes, whatever is open in it, and it is not a Back.
  // Leaving the film it slides out; when the player is gone it goes at once. The page of the title is never closed by this.
  lista17();
  for (int ja = 0; ja < 2; ja++) for (int come = 0; come < 3; come++) {
    abrirPainel(7);
    if (come == 1) { detalheAbrir(&lista[7]); quadros(20); assert(detAberto); }
    if (come == 2) { fnAbrirPop(FN_POP_ORDEM); quadros(20); assert(nova.pop >= 0); }
    stream_folha_fechar_painel(ja); assert(!stream_folha_aberta() && !stream_folha_fechou_voltar());
    { int e = -1; assert(!stream_folha_escolheu(&e)); }
    if (ja) assert(parado() == 0.0f); else { assert(parado() == 1.0f); quadros(3); assert(parado() > 0.0f && parado() < 1.0f); stream_folha_fechar_painel(1); assert(parado() == 0.0f); }
    quadros(3); assert(!detAberto && parado() == 0.0f); FILME();
  }
  abrirPainel(7); assert(nova.pop < 0); fechar();
  guardando = 0; stream_folha_abrir(); quadros(30); stream_folha_fechar_painel(1); assert(stream_folha_aberta() && !fnPainel); fechar(); guardando = 1;
  // Going elsewhere (a link, "Report a problem") closes the whole page as well, at once.
  guardando = 0; stream_folha_abrir(); quadros(30); stream_folha_fechar(1); assert(!stream_folha_aberta() && !stream_folha_fechou_voltar() && stream_folha_anim() == 0.0f); quadros(3); guardando = 1;
  // app.c: every opening while the film plays asks for the panel first, and the frame closes it when the player goes.
  { static char app[1 << 20]; FILE *f = fopen("src/app.c", "r"); size_t l = f ? fread(app, 1, sizeof app - 1, f) : 0; const char *p, *q; int pedidos = 0;
    if (f) fclose(f);
    assert(l > 0 && l < sizeof app - 1); app[l] = 0;
    p = strstr(app, "int pedido = player_pediu_proxima_fonte();"); q = p ? strstr(p, "renovarVodInterrompido();") : NULL; assert(p && q);
    while ((p = strstr(p, "stream_folha_abrir();")) && p < q) { const char *k = p; while (strncmp(k, "nomeParaFolha();", 16)) k--;
      const char *o = strstr(k, "stream_folha_quer_painel(player_com_video());"); assert(o && o < p); pedidos++; p++; }
    assert(pedidos == 2);
    p = strstr(app, "static void atualizarFolha("); assert(p); q = strstr(p, "stream_folha_fechar_painel(!player_aberto());"); assert(q && q < strstr(p, "stream_folha_atualizar(dt, agora);"));
    p = strstr(app, "static void sairDeTudo("); assert(p); q = strstr(p, "\n}\n"); assert(q);
    { const char *a = strstr(p, "stream_folha_fechar(1); folhaParaTocar = folhaDoErro = 0;"), *b = strstr(p, "faixas_fechar();"); assert(a && a < q && b && b < q); }
    p = strstr(app, "static void abrirProximoEpisodio("); while (p && *(strchr(p, '\n') - 1) == ';') p = strstr(p + 1, "static void abrirProximoEpisodio(");
    assert(p); q = strstr(p, "stream_folha_fechar_painel(1);"); assert(q && q < strstr(p, "  player_encerrar();")); }

  printf(falhas ? "fontespainel: %d errori\n" : "fontespainel: OK\n", falhas);
  return falhas != 0;
}
