// Casa (07/12/2026): Nuviofy settings screen, as in the approved preview
// (docs/anteprime/impostazioni.jpg, owner 06/12).
//
// Three columns on the same data and state as the v2 screen (TELA, secAtual,
// focoItem, focoIndice, maisAberto): the five groups on the left, the rows of the
// group in the middle (white pill on the focus, red switches, values with a
// chevron, greyed rows with the reason, "Per esperti" closed at the end) and the
// preview on the right. Only the drawing and the moves inside the group column
// are new: OK, the editors, the modals and the list moves are the v2 code.
// Included by ajustes_ux_ilha.inc, before ajDesenharTela.

// Casa (2026-12-18): Liquid Glass layout approved on 18/12 (owner: "guarda che brutte che sono le proporzioni
// delle Impostazioni"). Three glass panels from y 150 to 70 px above the bottom, 40 px apart, 80 px margins:
// groups 80..480, list 520..1200, preview 1240..1840. The X/W below are the INSIDE of each panel (24 px of
// padding, 32 on the preview), so the rows keep their old arithmetic.
#define NUV_PAN_Y     (150.0f - 0.05f * NUV_FALTA)
// Casa (2026-12-26): with the text enlarged (100% and above) everything has to be readable, at its size. Two things:
//  - above 100% the layout is NUV_FALTA px short of 1920. The preview used to pay for all of it (a strip at 110%,
//    nothing at 120%); now margins, gaps and the three columns share it, so the explanation is there up to 130%;
//  - from about 90% on (NUV_GRANDE) the texts of the rows wrap instead of being cut, and all the rows of a page take the
//    height of the tallest one, whatever its state (nuvPagAltura): nothing changes size or place from row to row.
// Below that, 85% included (the default), not a pixel changes.
#define NUV_FALTA     fmaxf(0.0f, 1920.0f - NV_VTELA_W)
#define NUV_GRANDE    (NV_VTELA_W < 2200.0f)
#define NUV_MARG      (80.0f - 0.12f * NUV_FALTA)
#define NUV_VAO       (40.0f - 0.05f * NUV_FALTA)
#define NUV_IDX_PW    (400.0f - 0.085f * NUV_FALTA)
#define NUV_LST_PX    (NUV_MARG + NUV_IDX_PW + NUV_VAO)
#define NUV_PAN_B     (NV_VTELA_H - 70.0f + 0.10f * NUV_FALTA)
#define NUV_PAD       24.0f
#define NUV_X0        (NUV_MARG + NUV_PAD)
#define NUV_IDX_W     (NUV_IDX_PW - 2.0f * NUV_PAD)   // Casa (2026-12-18): 400, so German group names still fit
#define NUV_LST_X     (NUV_LST_PX + NUV_PAD)
// Casa (2026-12-22): below 100% the layout is wider than 1920 (2400 at 80%) and the columns stopped at 1840, with the
// right quarter of the screen empty on the Mi Box. The room in excess goes half to the list and half to the preview;
// at 100% and above NUV_FOLGA is 0.
#define NUV_FOLGA     fmaxf(0.0f, NV_VTELA_W - 1920.0f)
#define NUV_LST_PW    (680.0f + 0.5f * NUV_FOLGA - 0.22f * NUV_FALTA)    // the list panel
#define NUV_PRV_PX    (NUV_LST_PX + NUV_LST_PW + NUV_VAO)   // the preview panel, after the list one
#define NUV_LST_W     (NUV_LST_PW - 2.0f * NUV_PAD)
#define NUV_PRV_X     (NUV_PRV_PX + 32.0f)
// Casa (2026-12-20, 26/12: at 120% it is there now, see NUV_FALTA): seen on the Mi Box with text at 120%: this screen is drawn under the text scale, so the layout is
// only 1920/1.2 = 1600 px wide and the preview panel (to 1840) ran off the right edge with its text cut. The preview
// takes what is left up to 80 px from the edge, and below NUV_PRV_MIN it is left out (as aj2TemInsp does on the v2
// screen at 120%): a preview squeezed to a strip shows nothing readable.
#define NUV_PRV_W     fminf(600.0f + 0.5f * NUV_FOLGA - 64.0f, NV_VTELA_W - NUV_MARG - NUV_PRV_PX - 64.0f)
#define NUV_PRV_MIN   360.0f
#define NUV_PRV_TEM   (NUV_PRV_W >= NUV_PRV_MIN)
#define NUV_CAB_Y     (NUV_PAN_Y + NUV_PAD)          // the list header: group title and the reset pill
#define NUV_CAB_ALT   64.0f
#define NUV_TOPO      (NUV_CAB_Y + NUV_CAB_ALT + 32.0f)   // first row is at NUV_TOPO - 10
#define NUV_IDX_LN    84.0f   // group row and its step
#define NUV_IDX_PASSO 94.0f
#define NUV_LN_H      80.0f   // row 76 tall + 4 of gap
#define NUV_TM_H      80.0f   // topic row: nine of them fit without scrolling
#define NUV_CAB_H     74.0f

static float nuvRolar, nuvRolarAlvo;

// Casa (07/12/2026): "Ripristina questo gruppo" (preview approved 06/12, as in
// notflix): one more row after the last row of the group, drawn and driven only
// here, so TELA and the v2 screen do not change. The first OK arms it, the second
// puts back the default of every option of the group, the expert ones too. "Tu"
// holds accounts and profiles and gets no such row; the Home layout and the
// settings layout are skipped, or the reset would leave this very screen.
static int nuvRepor;
// Casa (07/12/2026): "Cerca" on top of the group column; OK opens the same
// settings search as the v2 chip (uxPediuBusca, app.c spot_abrir_ajustes).
static int nuvBusca;
// Casa (2026-12-22): the sources guide on top of the group column while there is nothing to play from (approved
// preview). nuvGuia: 1 = the focus is on the entry, 2 = in its middle column (nuvGuiaLin: -1 the "Start" pill, 0..3 the
// steps). nuvGuiaVis: is the entry there; -1 = to be decided at the next state from app.c.
static int nuvGuia, nuvGuiaVis = -1, nuvGuiaLin = -1, nuvGuiaServ, nuvGuiaAdd;
static char nuvGuiaIdioma[48];
#define NUV_GUIA_TIT "Configurar as fontes"
static float nuvIdxPasso(void) {   // with one entry more the rows close up instead of leaving the screen at 120% text
  float p = NUV_IDX_PASSO, cabe = (NUV_PAN_B - NUV_PAD - (NUV_PAN_Y + NUV_PAD + 82.0f) + 10.0f) / (float)(nSecoes + (nuvGuiaVis > 0 ? 2 : 1));
  return cabe < p ? cabe : p;   // Casa (2026-12-26): with eight sections also without the guide's entry
}
static float nuvIdxLn(void) { return nuvIdxPasso() - (NUV_IDX_PASSO - NUV_IDX_LN); }

static int nuvReporTem(int s) { return secCat(s) != AJS_CONTAS; }
static int nuvReporPula(int op) { return op == AJ_HOME_LAYOUT || op == AJ_LAYOUT_AJUSTES; }

static int nuvReporContar(int s, int aplicar) {
  int n = 0;
  for (int i = secIni[s] + 1; i < secFim(s); i++) {
    int op = TELA[i].op;
    if (TELA[i].tipo != IT_OPC || nuvReporPula(op) || !ajOpcaoDisponivel(op) || !uxDiferente(op)) continue;
    if (ajLista(op)) {   // Casa (2026-12-26): each item of the list counts, and goes back, on its own
      int it[JT_MAX], k, q = ajListaItens(op, it);
      for (k = 0; k < q; k++) if (uxDiferente(it[k])) {
        int era = uxValorAtual(it[k]);
        if (!aplicar) n++;
        else if (definirValorDireto(it[k], uxValorPadrao(it[k]))) { riscoNotar(it[k], era); n++; }
      }
      continue;
    }
    if (!aplicar) { n++; continue; }
    int antes = uxValorAtual(op);
    if (definirValorDireto(op, uxValorPadrao(op))) { riscoNotar(op, antes); n++; }
  }
  return n;
}

// --- TOPICS -----------------------------------------------------------------------
// Casa (2026-12-13): the owner found "far too many rows at once" (Home alone had sixty). The middle
// column now shows the TOPICS of the group, at most nine, each with one line that says what is
// inside; OK opens one and only its rows are on screen, with its own "Avançadas" at the end, and
// Back returns to the topic. TELA[] does not change: a topic is a list of its ROT blocks, so the
// v2 screen, the search and the saved files are untouched. A block missing from this table would
// vanish from the screen: tests/ajustes_secoes.py checks every one.
typedef struct { signed char sec; const char *icone, *titulo, *sub, *blocos; } NuvTema;
static const NuvTema TEMAS[] = {
  { 0, "aj_user-round",         "Perfil",                    "Quem está assistindo e sincronização", "|Perfil|" },
  { 0, "aj_circle-check",       "Serviços conectados",       "Trakt, Simkl, Floppy, WeTrakr e Discord", "|Serviços conectados|" },
  { 0, "aj_bell",               "Avisos",                    "Gols, jogos e enquetes", "|Avisos|" },
  { 1, "aj_sliders-horizontal", "Configurações X",           "Cor da interface e fileiras do nuvioX", "|Configurações X|" },   // nuvioX: secao 1, entre Você e Início
  { 2, "aj_layout-dashboard",   "Estilo da tela inicial",    "Layout, fundo e barra do topo", "|Estilo da tela inicial|" },
  { 2, "aj_star",               "Destaque no topo",          "O título grande no alto da home", "|Destaque no topo|" },
  { 2, "aj_images",             "Cartazes das fileiras",     "Tamanho, cantos, títulos e selos", "|Cartazes das fileiras|" },
  { 2, "aj_image-plus",         "Cartaz em foco",            "O que acontece quando você para num cartaz", "|Cartaz em foco|" },
  { 2, "aj_rows-3",             "Fileiras",                  "Quais fileiras aparecem e em que ordem", "|Fileiras|" },
  { 2, "aj_rotate-ccw-clock",   "Continuar assistindo",      "A fileira para retomar de onde parou", "|Continuar assistindo|" },
  { 2, "aj_panel-left",         "Menu",                      "O que o menu mostra", "|Menu|" },
  { 3, "aj_monitor-play",       "Aspecto da página",         "Página completa, frases, selos e espaços", "|Aspecto da página|" },
  { 3, "aj_list-video",         "Episódios",                 "Tamanho, imagens e notas dos episódios", "|Episódios|" },
  { 3, "aj_star",               "Notas",                     "Quais notas ver e de onde vêm", "|Notas|" },
  { 3, "aj_database",           "Dados do título",           "De onde vêm sinopse, elenco e imagens", "|Dados do título|" },
  { 4, "aj_palette",            "Cores e vidro",             "Cor de destaque, fundo e vidro", "|Cores e vidro|" },
  { 4, "aj_type",               "Texto e tamanho",           "Fonte, tamanho dos textos e da interface", "|Texto e tamanho|" },
  { 4, "aj_clock",              "Relógio e protetor de tela", "A hora na tela e o que aparece em repouso", "|Relógio e protetor de tela|" },
  { 4, "aj_sparkles",           "Animações e abertura",      "Movimento, logo e entrada do app", "|Animações e abertura|" },
  { 5, "aj_languages",          "Idiomas",                   "Do app, do áudio e das legendas", "|Idiomas|" },
  { 5, "aj_captions",           "Aparência das legendas",    "Fonte, cores, tamanho e posição", "|Aparência das legendas|" },
  { 5, "aj_layers",             "Segunda legenda",           "Uma segunda língua na mesma tela", "|Segunda legenda|" },
  { 5, "aj_image",              "Qualidade da imagem",       "Resolução, HDR, Dolby Vision e proporção", "|Qualidade da imagem|" },
  { 5, "aj_audio-lines",        "Áudio",                     "Dolby Atmos, vozes, modo noite e atraso", "|Áudio|" },
  { 5, "aj_sliders-horizontal", "Comandos do player",        "Botões, relógio, miniaturas e estatísticas", "|Comandos do player|" },
  { 5, "aj_pause",              "Pausa",                     "O que aparece quando você pausa", "|Pausa|" },
  { 5, "aj_loader",             "Início e saída do vídeo",   "A tela de carregamento e o que fica ao sair", "|Início e saída do vídeo|" },
  { 5, "aj_list-video",         "Pular e próximo episódio",  "Aberturas, resumos, créditos e contagem", "|Pular e próximo episódio|" },
  { 5, "aj_film",               "Trailers",                  "Onde tocam sozinhos e com qual som", "|Trailers|" },
  { 6, "aj_link",               "Conectar as fontes",        "Guia, add-ons, plugins e debrid", "|Conectar as fontes|" },
  { 6, "aj_funnel",             "Como a fonte é escolhida",  "Automática ou manual, e o que preferir", "|Como a fonte é escolhida|" },
  { 6, "aj_list-ordered",       "Lista de fontes",           "Ordem, textos e selos da lista", "|Lista de fontes|" },
  { 6, "aj_zap",                "Início mais rápido",        "O que preparar antes de você dar play", "|Início mais rápido|" },
  { 6, "aj_rotate-cw",          "Se uma fonte não abre",     "O que tentar no lugar dela", "|Se uma fonte não abre|" },
  { 6, "aj_search",             "Busca de títulos",          "O estilo da busca e onde ela procura", "|Busca de títulos|" },
  { 6, "aj_server",             "Servidores pessoais",       "Jellyfin, Emby e Plex", "|Servidores pessoais|" },
  { 6, "aj_images",             "Imagens e cartazes",        "De onde vêm fundos, cartazes e logos", "|Imagens e cartazes|" },
  { 7, "aj_user-round",         "Contas e listas",           "Xtream, Stalker e listas M3U", "|Contas e listas|" },
  { 7, "aj_calendar",           "Guia de TV",                "Programação, categorias e ordem", "|Guia de TV|" },
  { 7, "aj_tv-minimal-play",    "Canais",                    "Troca de canal, espera e formato", "|Canais|" },
  { 8, "aj_life-buoy",          "Algum problema?",           "Escolha o que está acontecendo", "|Algum problema?|" },
  { 8, "aj_gauge",              "Desempenho e memória",      "Resolução, imagens e memória", "|Desempenho e memória|" },
  { 8, "aj_cpu",                "Motor do player",           "Player externo, buffer e mpv", "|Motor do player|" },
  { 8, "aj_info",               "Sobre e ajuda",             "Guia, novidades e versão", "|Sobre e ajuda|" },
  { 8, "aj_link",               "P2P",                       "Vídeos de torrent direto nesta TV", "|P2P|" },
};
#define NUV_NTEMAS ((int)(sizeof TEMAS / sizeof *TEMAS))
// nuvTema (ajustes.c): the open topic, -1 = the topic list. nuvTemaFoco: the row of that list.
static int nuvTemaFoco[AJ_MAX_SECOES];
static signed char nuvTemaItem[AJ_N_TELA];
static int nuvTemaPronto;
static float nuvDt;   // seconds since the previous frame: 24, 50 or 60 Hz move at the same speed
static float nuvPasso(float taxa) { return ajustes_animacoes_reduzidas() ? 1.0f : 1.0f - expf(-taxa * nuvDt); }
static float nuvEntra = 1.0f, nuvEntraDe;   // page change: a short slide, 0 to 1

static void nuvTemaMontar(void) {
  int t, i, atual = -1;
  if (nuvTemaPronto) return;
  montarTela();
  for (i = 0; i < AJ_N_TELA; i++) {
    const Item *it = &TELA[i];
    if (it->tipo == IT_SEC) atual = -1;
    else if (it->tipo == IT_ROT) {
      char k[120];
      snprintf(k, sizeof k, "|%s|", it->titulo);
      for (atual = -1, t = 0; t < NUV_NTEMAS; t++) {
        if (TEMAS[t].sec != secDoItem[i]) continue;
        if (strstr(TEMAS[t].blocos, k)) { atual = t; break; }
      }
      if (atual < 0) printf("ajustes: bloco sem tema: %s\n", it->titulo);
    }
    nuvTemaItem[i] = (signed char)(it->tipo == IT_MAIS ? -1 : atual);
  }
  nuvTemaPronto = 1;
}
// Is the item outside the open topic? Asked by visivel() and maisContar() (ajustes.c).
static int ajNuvAtivo(void);
// Casa (2026-12-27): for the blue dot (novidades_ajustes.inc): the topic of an item, and the option in focus on either layout.
static int novTemaDe(int i) { nuvTemaMontar(); return nuvTemaItem[i]; }
static int novFocoOp(void) {
  if (focoIndice || focoOp < 0) return -1;
  if (ajNuvAtivo()) return nuvRepor || nuvGuia || nuvTema < 0 ? -1 : focoOp;
  return uxIndice >= 2 && uxTopo < 0 ? focoOp : -1;
}
static int nuvFora(int i) {
  // Another Home layout picked from inside a topic: the usual screen has no topics to filter by.
  if (nuvTema < 0 || !ajNuvAtivo()) return 0;
  nuvTemaMontar();
  return TELA[i].tipo != IT_MAIS && nuvTemaItem[i] != nuvTema;
}
static int nuvOpcaoVale(int i) {
  int op = TELA[i].op;
  return TELA[i].tipo == IT_OPC && ajOpcaoDisponivel(op) && ajIptvLinhaVisivel(op);
}
// First option of the topic, an everyday one if it has any. *avancada: the topic is only technical.
static int nuvTemaPrimeira(int t, int *avancada) {
  int i, adv = -1;
  nuvTemaMontar();
  for (i = 0; i < AJ_N_TELA; i++) {
    if (nuvTemaItem[i] != t || !nuvOpcaoVale(i)) continue;
    if (!uxAvancada(TELA[i].op)) { if (avancada) *avancada = 0; return i; }
    if (adv < 0) adv = i;
  }
  if (avancada) *avancada = 1;
  return adv;
}
static int nuvTemaSoAvancado(void) { int so; if (!ajNuvAtivo()) return 0; nuvTemaPrimeira(nuvTema, &so); return so; }
// The n-th topic of the section with something inside, -1 past the end.
static int nuvTemaGuia(int t) { return t >= 0 && !strcmp(TEMAS[t].blocos, "|" NUV_GUIA_TIT "|"); }
static int nuvTemaN(int s, int n) {
  for (int t = 0; t < NUV_NTEMAS; t++)
    if (TEMAS[t].sec == s && !(nuvGuiaVis > 0 && nuvTemaGuia(t)) && nuvTemaPrimeira(t, NULL) >= 0 && n-- == 0) return t;
  return -1;
}
static int nuvTemasQuantos(int s) { int n = 0; while (nuvTemaN(s, n) >= 0) n++; return n; }
static void nuvDeslizar(float de) { nuvEntra = 0.0f; nuvEntraDe = de; }
static void nuvPorTema(int t) {
  int s = TEMAS[t].sec, so;
  nuvTemaPrimeira(t, &so);
  nuvTema = t; maisAberto[s] = so;
  for (int n = 0; nuvTemaN(s, n) >= 0; n++) if (nuvTemaN(s, n) == t) nuvTemaFoco[s] = n;
  nuvRolar = nuvRolarAlvo = 0.0f;
  nuvRepor = nuvBusca = nuvGuia = 0;
}
// The focus moved to `i` from outside (search, shortcuts, a requirement): open its topic.
static void nuvSeguir(int i) {
  if (!ajNuvAtivo()) return;
  nuvTemaMontar();
  if (nuvTemaItem[i] >= 0 && nuvTemaItem[i] != nuvTema) nuvPorTema(nuvTemaItem[i]);
}
static void nuvAbrirTema(int t) {
  int i = t < 0 ? -1 : nuvTemaPrimeira(t, NULL);
  if (i < 0) return;
  if (nuvTemaGuia(t)) { pediuGuiaFontes = 1; return; }   // Casa (2026-12-22): one action, no page of its own
  nuvPorTema(t);
  if (!focavel(i)) for (i = secIni[TEMAS[t].sec] + 1; i < secFim(TEMAS[t].sec) && !focavel(i); ) i++;
  focar(i); focoIndice = 0;
  nuvDeslizar(36.0f);
}
static void nuvFecharTema(void) {
  if (nuvTema < 0) return;
  nuvTema = -1; nuvRolar = nuvRolarAlvo = 0.0f;
  nuvRepor = 0;
  nuvDeslizar(-36.0f);
}

static int ajNuvAtivo(void) {
  return ajustes_home_nuviofy() && !ajRetrato() && !layout_modo_mobile() && !guiaAberto;
}

// Section of the left column for uxIndice (0 and 1 are the v2 search and
// "different from default" pages, not shown here).
static int nuvSecao(void) {
  int s = uxIndice - 2;
  return s < 0 ? (secAtual >= 0 ? secAtual : 0) : s >= nSecoes ? nSecoes - 1 : s;
}

// Has the header at `i` any visible row before the next header/section?
static int nuvCabTemLinhas(int i) {
  int s = secDoItem[i];
  for (int k = i + 1; k < secFim(s); k++) {
    if (TELA[k].tipo == IT_ROT || TELA[k].tipo == IT_MAIS) return 0;
    if (focavel(k)) return 1;
  }
  return 0;
}

static float nuvPagH = NUV_LN_H;   // the height of every row of the open page (nuvPagAltura, once per frame)

// Casa (2026-12-12): a row has ONE height, focused, being edited or switched off. It used to grow
// while a value was picked, pushing everything below it (the owner does not want sizes that change).
static float nuvAltura(int i) {
  const Item *it = &TELA[i];
  // A topic made of one block already has its name on top.
  if (it->tipo == IT_ROT && nuvTema >= 0 && !strchr(strchr(TEMAS[nuvTema].blocos + 1, '|') + 1, '|')) return 0.0f;
  // Nor does a first block that only repeats the topic name ("Immagine e suono" twice in a row).
  if (it->tipo == IT_ROT && nuvTema >= 0 && it->titulo && !strcmp(it->titulo, TEMAS[nuvTema].titulo)) return 0.0f;
  if (it->tipo == IT_ROT) return nuvCabTemLinhas(i) && it->titulo && it->titulo[0] ? NUV_CAB_H : 0.0f;
  if (!focavel(i)) return 0.0f;
  if (it->tipo == IT_MAIS) return fmaxf(NUV_LN_H + 12.0f, nuvPagH);
  return nuvPagH;
}

// Casa (2026-12-19): with glass on, the switch is Liquid Glass UI's own Switch at the row's 36 px height (their
// 137 x 60 track, springs and lens). Returns the width it took.
// Casa (2026-12-27): on = the accent, as everywhere else in the app. It was Netflix red typed in as numbers, whatever the
// accent (the owner, White accent: "why does Settings turn red when I press?").
static float nuvInterruptor(int op, float xDir, float yc, int ligado, float a) {
  float ar, ag, ab, cr, cg, cb, k = ajTinta() / 255.0f;
  ajAcentoTrilho(&ar, &ag, &ab);
  if (ajustes_vidro()) {
    float th = 36.0f, tw = th * 137.0f / 60.0f;
    if (gfx_lg_interruptor(op, (GfxRect){ xDir - tw, yc - th * 0.5f, tw, th }, ligado, 0, ar, ag, ab, a))
      return tw;
  }
  // An almost white accent was turned to grey (the focused row is a white plate: a white track vanished on it): white knob.
  ajustes_acento(&cr, &cg, &cb);
  if (cr != ar) k = 1.0f;
  GfxRect t = { xDir - 64.0f, yc - 18.0f, 64.0f, 36.0f };
  if (ligado) gfx_cor(t, 0.5f, ar, ag, ab, a);
  else gfx_cor(t, 0.5f, 0.30f, 0.31f, 0.33f, a);
  gfx_cor((GfxRect){ ligado ? t.x + 31.0f : t.x + 3.0f, yc - 15.0f, 30.0f, 30.0f }, 0.5f,
          ligado ? k : 0.62f, ligado ? k : 0.62f, ligado ? k : 0.64f, a);
  return 64.0f;
}

// Middle of a line of text whose block starts at `y`.
static float nuvLinhaMeio(TxtEstilo e, float y) { return y + txt_linha(e, "Ag", 0, 0, 0, 255).h * 0.5f; }
static void nuvIcone(const char *nome, float x, float y, float lado, int escuro, float a) {
  float c = escuro ? 0.08f : 0.953f;
  if (nome && nome[0]) gfx_icone((GfxRect){ x, y, lado, lado }, nome, c, c, c, a);
}

// Casa (2026-12-18): the focus of a row/pill on this screen. Glass on: the Liquid Glass lens, white ink
// (`halo` 0 inside a clipped list, where the halo would end on a hard edge). Glass off: the old white plate.
static int nuvVidro(void) { return ajustes_vidro(); }
// Casa (2026-12-19): the approved preview (Settings, three columns) marks focus with the white plate and dark ink
// with glass too, so the lens is gone here: one focus for both.
// Casa (2026-12-26): the drawing itself is nuvFocoCru; nuvFoco first asks the list's liquid selection (gfx_foco_grupo,
// gfx.c). The owner: "the drop movement though will have to be everywhere, also when one goes up and down through the
// settings". This screen is the one he sees (ajNuvDesenhar), and its focus is on or off, no fade: inside a list that
// has a selection the row only says where its focus is, and the selection is drawn by the list in the box it is in
// on its way from row to row. The row, its text and its icon stay where they are.
static void nuvFocoCru(GfxRect r, float raioPx, float f, float a) {
  const float raio = raioPx / r.h;
  // Casa (2026-12-20): the white plate in glass: Liquid Glass UI's white tinted GlassButton (no swell, the lists
  // clip it), with the same dark ink. Without their shader the plate as before.
  if (nuvVidro() && gfx_lg_lente_ok()) gfx_vidro_botao_lente(r, raio, 1.0f, f * a);
  else gfx_cor(r, raio, 0.96f, 0.96f, 0.97f, f * a);
  gfx_vidro_foco_visto(r, raio, f * a);   // Casa (2026-12-19): the OK press pulse starts here
}
static void nuvFoco(GfxRect r, float raio, int halo, float a) {
  (void)halo;
  if (gfx_foco_viaja(r, raio * r.h, 1.0f, a, nuvFocoCru)) return;
  nuvFocoCru(r, raio * r.h, 1.0f, a);
}
// Ink over the focus: dark over the white plate.
// Casa (2026-12-20): on the glass focus (tinted in the accent) the accent's contrast ink, as gfx_vidro_tinta.
static int nuvEscuro(int foco) {
  if (foco && nuvVidro() && gfx_lg_lente_ok()) return gfx_vidro_tinta(1.0f) == 20;
  return foco;
}
// One of the three panels: the glass material, or the dark translucent plate with glass off.
static void nuvPainel(float x, float w) {
  GfxRect r = { x, NUV_PAN_Y, w, NUV_PAN_B - NUV_PAN_Y };
  // Casa (2026-12-19): with glass the navigation card hugs its rows, as the approved preview's GlassCard does,
  // instead of running empty to the bottom of the screen.
  if (nuvVidro() && x < 100.0f) {
    float fim = NUV_PAN_Y + NUV_PAD + 6.0f + 50.0f + 26.0f + (nSecoes + (nuvGuiaVis > 0)) * nuvIdxPasso() + nuvIdxLn() + NUV_PAD;
    if (fim < r.y + r.h) r.h = fim - r.y;
  }
  float raio = 40.0f / r.h;
  if (nuvVidro()) gfx_vidro_material(r, raio, GFX_VIDRO_DENS, 1.0f);
  else gfx_cor(r, raio, 0.06f, 0.06f, 0.07f, 0.55f);
}

static void nuvRotulo(const char *t, int c, float x, float yc, float max, float a);
static void nuvRotuloPonto(const char *t, float x, float yc, float max, int tom, float a);

static void nuvDesenharIndice(int s) {
  TxtLinha t = txt_linha(TXT_TITULO2, i18n("Ajustes"), 246, 246, 248, 255);
  // Casa (2026-12-18): the title sits inside the glass panel now; a long one ("Einstellungen") takes the smaller title size.
  if (t.w > NUV_IDX_W - 24.0f) t = txt_linha(TXT_TITULO3, i18n("Ajustes"), 246, 246, 248, 255);
  if (t.w > NUV_IDX_W) t = txt_linha(TXT_LOG_T34, i18n("Ajustes"), 246, 246, 248, 255);   // Casa (2026-12-26): Ukrainian, enlarged
  float y = NUV_PAN_Y + NUV_PAD + 6.0f + 50.0f + 26.0f, ih = nuvIdxLn(), io = (ih - 28.0f) * 0.5f, passo = nuvIdxPasso();
  txt_desenhar(t, NUV_X0 + 12.0f, NUV_PAN_Y + NUV_PAD + 6.0f);
  gfx_foco_grupo(GFX_FOCO_NUV_INDICE, NUV_X0, y);   // Casa (2026-12-26): one liquid selection for the index (nuvFoco)
  if (nuvGuiaVis > 0) {   // Casa (2026-12-22): the sources guide, with a dot until there is something to play from
    GfxRect r = { NUV_X0, y, NUV_IDX_W, ih };
    int foco = nuvGuia == 1 && !menu_aberto(), esc = nuvEscuro(foco);
    if (foco) nuvFoco(r, 0.5f, 1, 1);
    else if (nuvGuia == 2) { if (nuvVidro()) gfx_vidro_botao_sel(r, 0.5f, 1.0f, 1); else gfx_cor(r, 0.5f, 1, 1, 1, 0.12f); }
    nuvIcone("aj_link", r.x + 26.0f, r.y + io, 28.0f, esc, nuvGuia ? 1.0f : 0.7f);
    gfx_cor((GfxRect){ r.x + 44.0f, r.y + io - 8.0f, 16.0f, 16.0f }, 0.5f, 0.898f, 0.035f, 0.078f, 1);   // red: something is missing, it asks for attention
    nuvRotulo(i18n(NUV_GUIA_TIT), esc ? 20 : (nuvGuia ? 255 : 243), r.x + 74.0f, r.y + r.h * 0.5f, r.w - 92.0f, nuvGuia ? 1.0f : 0.7f);
    y += passo;
  }
  { GfxRect r = { NUV_X0, y, NUV_IDX_W, ih };
    // Casa (2026-12-19): while the top bar is open it holds the focus: one lit thing on screen at a time.
    int foco = focoIndice && nuvBusca && !menu_aberto(), esc = nuvEscuro(foco), c = esc ? 20 : (foco ? 255 : 243);
    if (foco) nuvFoco(r, 0.5f, 1, 1);
    nuvIcone("aj_search", r.x + 26.0f, r.y + io, 28.0f, esc, foco ? 1.0f : 0.7f);
    TxtLinha l = txt_linha_corta(TXT_V3_LN, i18n("Buscar"), c, c, c + (c < 250 ? 4 : 0), 255, r.w - 100.0f);
    txt_desenhar_alpha(l, r.x + 74.0f, r.y + (r.h - l.h) * 0.5f, foco ? 1.0f : 0.7f);
    y += passo; }
  for (int j = 0; j < nSecoes; j++) {
    int sel = j == s && !nuvGuia, foco = sel && focoIndice && !nuvBusca && !menu_aberto(), esc = nuvEscuro(foco);
    GfxRect r = { NUV_X0, y, NUV_IDX_W, ih };
    int c = esc ? 20 : (foco || (sel && nuvVidro()) ? 255 : 243);
    if (foco) nuvFoco(r, 0.5f, 1, 1);
    else if (sel) { if (nuvVidro()) gfx_vidro_botao_sel(r, 0.5f, 1.0f, 1); else gfx_cor(r, 0.5f, 1, 1, 1, 0.12f); }
    nuvIcone(TELA[secIni[j]].icone, r.x + 26.0f, r.y + io, 28.0f, esc, sel ? 1.0f : 0.7f);
    // Casa (2026-12-18): a long group name goes on two lines instead of ending in "..." (nuvRotulo).
    // Casa (2026-12-27): the blue dot of a group with something new inside; its room is always free, so the name never moves.
    { const float max = r.w - 92.0f - novVaoSec(j);
      nuvRotulo(i18n(TELA[secIni[j]].titulo), c, r.x + 74.0f, r.y + r.h * 0.5f, max, sel ? 1.0f : 0.7f);
      nuvRotuloPonto(TELA[secIni[j]].titulo, r.x + 74.0f, r.y + r.h * 0.5f, max, novTom(foco, esc), novASec(j)); }
    y += passo;
  }
  gfx_foco_grupo_fim();
}

// Casa (2026-12-12): the width the value column of a row needs, from ALL its options and not from the
// current one: the label, the value and the arrows stay where they are while the value changes.
// Casa (2026-12-27): really all of them. A long list (languages, sizes) was sampled at its ends, so a wide value in the
// middle could move the value under the name. Measured once per option, language and text size.
static float nuvValorLargura(int op, const char *agora) {
  static struct { unsigned k; float w; } guardada[AJ_N];
  int n = ajTipo(op) == AJL_ACAO ? 0 : nValores(op), i;
  float w = 0.0f, l = agora && agora[0] ? (float)txt_largura(TXT_V3_VAL, agora) : 0.0f;
  unsigned k = 2166136261u;
  char b[160];
  if (n > 12) {
    k = (k ^ (unsigned)n) * 16777619u; k = (k ^ (unsigned)ajustes_idioma()) * 16777619u;
    k = (k ^ (unsigned)NV_VTELA_W) * 16777619u; k = (k ^ (unsigned)txt_fonte_interface()) * 16777619u;
    if (guardada[op].k == k) return fmaxf(guardada[op].w, l);
  }
  for (i = 0; i < n; i++) {
    uxValorTexto(op, ajOrdemValor(op, i), b, sizeof b);   // Casa (2026-12-18): positions, see ajOrdemValor
    w = fmaxf(w, (float)txt_largura(TXT_V3_VAL, b));
  }
  if (n > 12 && w > 0.0f) { guardada[op].k = k; guardada[op].w = w; }
  return fmaxf(w, l);
}
// Casa (2026-12-27): does the value go under the name? One answer for every text size, the same at rest, while it is being
// changed and with any of its values: the arrows have their room from the start. A choice stays on the right, in line with
// its neighbours, whenever the two fit side by side; it used to drop below at 240 px even with room to spare ("Sfondo").
// A status keeps that limit: its text changes by itself.
static int nuvValorSotto(int op, const char *v, float *vw) {
  int acao = ajTipo(op) == AJL_ACAO;
  *vw = nuvValorLargura(op, v);
  return (acao && *vw > 240.0f) || txt_largura(TXT_V3_LN, i18n(rotuloOpcao(op))) > NUV_LST_W - 98.0f - novVaoOp(op) - *vw - (acao ? 8.0f : 46.0f);
}

// Casa (2026-12-12): the owner wants no cut names. A label that is too wide for its row goes
// on two smaller lines instead of ending in "...".
static void nuvRotulo(const char *t, int c, float x, float yc, float max, float a) {
  TxtLinha l = txt_linha(TXT_V3_LN, t, c, c, c, 255);
  if (l.w <= max) { txt_desenhar_alpha(l, x, yc - l.h * 0.5f, a); return; }
  { float h = txt_bloco_corta(TXT_V2_26, t, c, c, c, 0, 0, max, 31.0f, 0.0f, 2);
    txt_bloco_corta(TXT_V2_26, t, c, c, c, x, yc - h * 0.5f, max, 31.0f, a, 2); }
}
// Casa (2026-12-27): the blue dot after a name drawn by nuvRotulo with the same x, yc and max.
static void nuvRotuloPonto(const char *t, float x, float yc, float max, int tom, float a) {
  int n; float w;
  if (a <= 0.004f) return;
  t = i18n(t);
  w = (float)txt_largura(TXT_V3_LN, t);
  if (w <= max) { novPonto(x + w, yc, tom, a); return; }
  w = novUltimaLinha(TXT_V2_26, t, max, 2, &n);
  novPonto(x + w, nuvLinhaMeio(TXT_V2_26, yc - n * 15.5f + (n - 1) * 31.0f), tom, a);
}

// Casa (2026-12-26): the rows with the text enlarged (NUV_GRANDE). Name and second line keep their size and wrap.
#define NUV_G_LN   37.0f   // one line of the name, one of the second text
#define NUV_G_SUB  34.0f
typedef struct { int nome, sob, embaixo; float max, vw; TxtEstilo e; } NuvLinhaG;   // lines of each, is the value under the name, room, value width
static int nuvLinhasDe(TxtEstilo e, const char *t, float w) { return t && t[0] ? (int)(txt_bloco(e, t, 0, 0, 0, 0, 0, w, 10.0f, 0.0f, 20) / 10.0f + 0.5f) : 0; }
// The widest single word: narrower than that, a block would have to cut it.
static float nuvPalavraMaior(TxtEstilo e, const char *t) {
  char p[200]; float m = 0.0f;
  while (t && *t) {
    size_t n = txt_token_tam(t);
    if (n >= sizeof p) n = sizeof p - 1;
    memcpy(p, t, n); p[n] = 0; m = fmaxf(m, (float)txt_largura(e, p));
    for (t += n; *t == ' ' || *t == '\n'; ) t++;
  }
  return m;
}
static float nuvBlocoG(int nome, int sob) { return nome <= 1 && sob <= 1 ? NUV_LN_H - 4.0f : nome * NUV_G_LN + sob * NUV_G_SUB + 24.0f; }
static float nuvInterruptorLarg(void) { return ajustes_vidro() ? 36.0f * 137.0f / 60.0f : 64.0f; }
static void nuvDependeDe(int op, char *b, size_t n) { snprintf(b, n, i18n("Depende de: %s"), i18n(rotuloOpcao(uxRequisito(op)))); }
// `dep`: the row is off and says what it waits for. `v`: the value it shows otherwise.
static NuvLinhaG nuvMedirG(int op, int dep, const char *v) {
  NuvLinhaG g = { 1, 0, 0, NUV_LST_W - 52.0f - 16.0f, 0.0f, TXT_V3_LN };
  const char *rot = i18n(rotuloOpcao(op));
  int tipo = ajTipo(op);
  g.max -= novVaoOp(op);   // Casa (2026-12-27): the room of the blue dot
  if (tipo == AJL_TOG) g.max -= nuvInterruptorLarg();
  if (dep) { char b[300]; nuvDependeDe(op, b, sizeof b); g.sob = nuvLinhasDe(TXT_V3_SUB, b, g.max); }
  else if (tipo != AJL_TOG) {
    float extra = tipo == AJL_ACAO ? 8.0f : 46.0f;
    g.max -= 30.0f;
    if (v && v[0]) {
      g.embaixo = nuvValorSotto(op, v, &g.vw);
      if (!g.embaixo) g.max -= g.vw + extra;
      else { if (tipo != AJL_ACAO) g.max -= 34.0f; g.sob = nuvLinhasDe(TXT_V3_SUB, v, g.max); }
    }
  }
  // One single word wider than the row (German compounds at 130%): the smaller face, as nuvRotulo does, not a cut.
  if (nuvPalavraMaior(TXT_V3_LN, rot) > g.max) g.e = TXT_V2_26;
  g.nome = nuvLinhasDe(g.e, rot, g.max);
  return g;
}
// The tallest that row can get: with any of its values, and off.
static float nuvLinhaAltG(int op) {
  int tipo = ajTipo(op), n = tipo == AJL_TOG || tipo == AJL_ACAO ? 0 : nValores(op), i;
  char b[256]; const char *v = tipo == AJL_TOG ? NULL : tipo == AJL_ACAO ? ajEstadoAcao(op) : textoValor(op);
  NuvLinhaG g;
  float h;
  snprintf(b, sizeof b, "%s", v ? v : "");
  g = nuvMedirG(op, 0, b); h = nuvBlocoG(g.nome, g.sob);
  // A status can be empty now and arrive with the page open: its line is kept.
  if (tipo != AJL_TOG && !b[0]) { g = nuvMedirG(op, 0, i18n("Vinculado")); h = fmaxf(h, nuvBlocoG(g.nome, g.sob > 1 ? g.sob : 1)); }
  if (n > 12) {   // a long list (languages, sizes): its widest value speaks for all
    int maior = 0; float w = 0.0f, l;
    for (i = 0; i < n; i++) { uxValorTexto(op, i, b, sizeof b); l = (float)txt_largura(TXT_V3_SUB, b); if (l > w) { w = l; maior = i; } }
    uxValorTexto(op, maior, b, sizeof b);
    g = nuvMedirG(op, 0, b); h = fmaxf(h, nuvBlocoG(g.nome, g.sob));
  } else for (i = 0; i < n; i++) {
    uxValorTexto(op, ajOrdemValor(op, i), b, sizeof b);
    g = nuvMedirG(op, 0, b); h = fmaxf(h, nuvBlocoG(g.nome, g.sob));
  }
  if (uxRequisito(op) >= 0) { g = nuvMedirG(op, 1, NULL); h = fmaxf(h, nuvBlocoG(g.nome, g.sob)); }
  return h;
}
static unsigned nuvSoma(unsigned h, const char *t) { for (; t && *t; t++) h = (h ^ (unsigned char)*t) * 16777619u; return h; }
// Row height of the open page, step included: the tallest of its rows, the "Avançadas" ones too, so opening them moves
// nothing. Measured when the page, its rows, the language or the size change; within a page it never shrinks.
static float nuvPagAltura(int s) {
  static unsigned chave, pagina; static float h;
  unsigned k = 2166136261u, pg;
  int i;
  if (!NUV_GRANDE || nuvTema < 0) return NUV_LN_H;
  nuvTemaMontar();
  k = (k ^ (unsigned)nuvTema) * 16777619u; k = (k ^ (unsigned)NV_VTELA_W) * 16777619u;
  k = (k ^ (unsigned)txt_fonte_interface()) * 16777619u; k = (k ^ (unsigned)ajustes_vidro()) * 16777619u;
  k = nuvSoma(k, i18n("Depende de: %s"));
  pg = k;
  for (i = secIni[s] + 1; i < secFim(s); i++)
    if (nuvTemaItem[i] == nuvTema && nuvOpcaoVale(i)) { k = (k ^ (unsigned)TELA[i].op) * 16777619u; k = nuvSoma(k, i18n(rotuloOpcao(TELA[i].op))); }
  if (k == chave) return h;
  if (pg != pagina) h = NUV_LN_H;
  chave = k; pagina = pg;
  for (i = secIni[s] + 1; i < secFim(s); i++)
    if (nuvTemaItem[i] == nuvTema && nuvOpcaoVale(i)) h = fmaxf(h, nuvLinhaAltG(TELA[i].op) + 4.0f);
  return h;
}
// Lines of a block one under the other, each centred in its step.
static void nuvLinhasG(TxtEstilo e, const char *t, int r, int g, int b, float x, float y, float w, float passo, float a, int n) {
  txt_bloco_corta(e, t, r, g, b, x, y + (passo - txt_linha(e, "Ag", r, g, b, 255).h) * 0.5f, w, passo, a, n);
}
static void nuvDesenharLinhaG(int op, GfxRect r, int foco, float A) {
  int tipo = ajTipo(op), apagada = inativa(op), dep = apagada && uxRequisito(op) >= 0, ed = !dep && ajEditandoLinha(op);
  int esc = nuvEscuro(foco), c = esc ? 20 : (foco ? 255 : 243), c2 = esc ? 78 : (foco ? 225 : 170);
  float al = apagada ? A * 0.42f : A, tx = r.x + 26.0f, xDir = r.x + r.w - 26.0f, yc = r.y + r.h * 0.5f, y;
  char b[300];
  NuvLinhaG g;
  if (foco) nuvFoco(r, 24.0f / r.h, 0, A);
  b[0] = 0;
  if (dep) nuvDependeDe(op, b, sizeof b);
  else if (tipo != AJL_TOG && ed) uxValorTexto(op, uxPendente, b, sizeof b);
  else if (tipo != AJL_TOG) { const char *v = tipo == AJL_ACAO ? ajEstadoAcao(op) : textoValor(op); snprintf(b, sizeof b, "%s", v ? v : ""); }
  g = nuvMedirG(op, dep, b);
  if (tipo == AJL_TOG) nuvInterruptor(op, xDir, yc, !dep && !apagada && (ajEditandoLinha(op) ? uxPendente == 0 : lig(op)), al);
  else if (!dep && op != AJ_VERSAO_I) nuvIcone("aj_chevron-right", xDir - 22.0f, yc - 11.0f, 22.0f, esc, (foco ? 0.8f : 0.5f) * al);
  // A status longer than the room its row has (it changed while the page was open) drops whole pieces from the end.
  if (g.sob && !dep) {
    int cabe = (int)((r.h - 24.0f - g.nome * NUV_G_LN) / NUV_G_SUB + 0.01f);
    if (cabe < 1) cabe = 1;
    while (g.sob > cabe) {
      char *q, *ult = NULL;
      for (q = strstr(b, " \xC2\xB7 "); q; q = strstr(q + 1, " \xC2\xB7 ")) ult = q;
      if (!ult) { g.sob = cabe; break; }
      *ult = 0; g.sob = nuvLinhasDe(TXT_V3_SUB, b, g.max);
    }
  }
  if (g.nome <= 1 && g.sob <= 1) y = yc - (g.sob ? 14.0f : 0.0f) - NUV_G_LN * 0.5f;   // as in the other sizes
  else y = yc - (g.nome * NUV_G_LN + g.sob * NUV_G_SUB) * 0.5f;
  nuvLinhasG(g.e, rotuloOpcao(op), c, c, c, tx, y, g.max, NUV_G_LN, al, g.nome);
  if (novAOp(op) > 0.0f) {   // Casa (2026-12-27): the blue dot, on the last line of the name
    int n; float w = novUltimaLinha(g.e, i18n(rotuloOpcao(op)), g.max, g.nome, &n);
    novPonto(tx + w, y + (n - 0.5f) * NUV_G_LN, novTom(foco, esc), novAOp(op) * A);
  }
  if (g.sob) {
    y = g.nome <= 1 && g.sob <= 1 ? yc + 17.0f - NUV_G_SUB * 0.5f : y + g.nome * NUV_G_LN;
    nuvLinhasG(TXT_V3_SUB, b, c2, c2, c2 + 6, tx, y, g.max, NUV_G_SUB, al, g.sob);
    if (ed) nuvIcone("pl_chevron-left", xDir - 56.0f, yc - 11.0f, 22.0f, esc, 0.8f * al);
  } else if (b[0]) {
    TxtLinha vl = txt_linha(TXT_V3_VAL, b, c, c, c, 255);
    txt_desenhar_alpha(vl, xDir - 30.0f - vl.w, yc - vl.h * 0.5f, (foco ? 1.0f : 0.75f) * al);
    if (ed) nuvIcone("pl_chevron-left", xDir - 30.0f - g.vw - 32.0f, yc - 11.0f, 22.0f, esc, 0.8f * al);
  }
}

// `A` fades the rows cut by the top and bottom edges of the list.
static void nuvDesenharLinha(int i, float y, float h, int foco, float A) {
  const Item *it = &TELA[i];
  GfxRect r = { NUV_LST_X, y, NUV_LST_W, h - 4.0f };   // Casa (2026-12-18): 76 px rows, 4 px apart
  float xDir = r.x + r.w - 26.0f, tx = r.x + 26.0f, al = A;
  int escuro = nuvEscuro(foco);
  int c = escuro ? 20 : (foco ? 255 : 243), c2 = escuro ? 78 : (foco ? 225 : 170);
  float yc = r.y + r.h * 0.5f, cauda = 0.0f;
  int emDuas = 0;   // the value was drawn under the label
  if (it->tipo == IT_MAIS) {
    char b[96];
    snprintf(b, sizeof b, "%s (%d)", i18n("Avançadas"), maisContar(secDoItem[i], NULL, 0));
    if (foco) nuvFoco(r, 24.0f / r.h, 0, A);
    nuvIcone(maisAberto[secDoItem[i]] || lig(AJ_AVANCADAS) ? "aj_chevron-down" : "aj_chevron-right", tx - 4.0f, yc - 14.0f, 28.0f, escuro, 0.8f * A);   // Casa (2026-12-26): it says whether they are open
    TxtLinha l = txt_linha(TXT_V3_LN, b, c, c, c, 255);
    txt_desenhar_alpha(l, tx + 32.0f, yc - l.h * 0.5f, (foco ? 1.0f : 0.8f) * A);
    novPonto(tx + 32.0f + l.w, yc, novTom(foco, escuro), (nuvTema >= 0 ? novMaisTemaA[nuvTema] : 0.0f) * A);   // Casa (2026-12-27)
    return;
  }
  if (it->tipo == IT_GRP) {
    if (foco) nuvFoco(r, 24.0f / r.h, 0, A);
    TxtLinha l = txt_linha_corta(TXT_V3_LN, i18n(it->titulo), c, c, c, 255, r.w - 100.0f);
    txt_desenhar_alpha(l, tx, yc - l.h * 0.5f, A);
    nuvIcone("aj_chevron-right", xDir - 24.0f, yc - 12.0f, 24.0f, escuro, 0.7f * A);
    return;
  }
  if (NUV_GRANDE) { nuvDesenharLinhaG(it->op, r, foco, A); return; }
  { int op = it->op, tipo = ajTipo(op), apagada = inativa(op);
    if (apagada) al *= 0.42f;
    if (foco) nuvFoco(r, 24.0f / r.h, 0, A);
    int dep = apagada && uxRequisito(op) >= 0;
    if (dep) {
      char b[256];
      snprintf(b, sizeof b, i18n("Depende de: %s"), i18n(rotuloOpcao(uxRequisito(op))));
      emDuas = 1;
      cauda = tipo == AJL_TOG ? nuvInterruptor(op, xDir, yc, 0, al) : 0.0f;
      TxtLinha s = txt_linha_corta(TXT_V3_SUB, b, c2, c2, c2 + 6, 255, r.w - 52.0f - cauda - 16.0f);
      txt_desenhar_alpha(s, tx, yc + 17.0f - s.h * 0.5f, al);
    } else if (tipo == AJL_TOG) {
      int v = ajEditandoLinha(op) ? uxPendente == 0 : lig(op);
      cauda = nuvInterruptor(op, xDir, yc, v && !apagada, al);
    } else {
      const char *v = tipo == AJL_ACAO ? ajEstadoAcao(op) : textoValor(op);
      char vb[96];
      int ed = ajEditandoLinha(op);
      float vw = 0.0f;
      if (ed) { uxValorTexto(op, uxPendente, vb, sizeof vb); v = vb; }
      if (op != AJ_VERSAO_I)   // Casa (2026-12-27): the version row opens nothing: no arrow, the value keeps its column
        nuvIcone("aj_chevron-right", xDir - 22.0f, yc - 11.0f, 22.0f, escuro, (foco ? 0.8f : 0.5f) * al);
      cauda = 30.0f;
      // Casa (2026-12-12): label and value that do not fit side by side used to lose both
      // ends; the value moves to a line of its own under the label. The left arrow of the
      // editing counts from the start, so OK does not reflow the row.
      if (v && v[0]) emDuas = nuvValorSotto(op, v, &vw);
      if (emDuas) {
        if (tipo != AJL_ACAO) cauda += 34.0f;
        if (ed) nuvIcone("pl_chevron-left", xDir - 56.0f, yc - 11.0f, 22.0f, escuro, 0.8f * al);
        // Casa (2026-12-12): a status made of " · " pieces (Sync) drops whole pieces from the
        // end until it fits, instead of stopping in the middle of a number.
        char pt[256]; char *q; float vmax = r.w - 52.0f - cauda - 16.0f;
        snprintf(pt, sizeof pt, "%s", v);
        while (txt_linha(TXT_V3_SUB, pt, c2, c2, c2 + 6, 255).w > vmax) {
          char *ult = NULL;
          for (q = strstr(pt, " \xC2\xB7 "); q; q = strstr(q + 1, " \xC2\xB7 ")) ult = q;
          if (!ult) break;
          *ult = 0;
        }
        TxtLinha vl = txt_linha_corta(TXT_V3_SUB, pt, c2, c2, c2 + 6, 255, vmax);
        txt_desenhar_alpha(vl, tx, yc + 17.0f - vl.h * 0.5f, al);
      } else if (v && v[0]) {
        // Casa (2026-12-27): being changed, the value keeps its ink and its place; the arrow that appears on its left says it.
        TxtLinha vl = txt_linha(TXT_V3_VAL, v, c, c, c, 255);
        txt_desenhar_alpha(vl, xDir - 30.0f - vl.w, yc - vl.h * 0.5f, (foco ? 1.0f : 0.75f) * al);
        cauda += vw + (tipo == AJL_ACAO ? 8.0f : 46.0f);
        if (ed) nuvIcone("pl_chevron-left", xDir - 30.0f - vw - 32.0f, yc - 11.0f, 22.0f, escuro, 0.8f * al);
      }
    }
    { float max = r.w - 52.0f - cauda - 16.0f - novVaoOp(op);   // Casa (2026-12-27): the room of the blue dot
      if (emDuas) {   // one line only: the other one is taken
        TxtLinha l = txt_linha_corta(TXT_V3_LN, rotuloOpcao(op), c, c, c, 255, max);
        TxtLinha t = txt_linha(TXT_V3_LN, rotuloOpcao(op), c, c, c, 255);
        if (t.w > max) l = txt_linha_corta(TXT_V2_26, rotuloOpcao(op), c, c, c, 255, max);
        txt_desenhar_alpha(l, tx, yc - 14.0f - l.h * 0.5f, al);
        novPonto(tx + l.w, yc - 14.0f, novTom(foco, escuro), novAOp(op) * A);
      } else {
        nuvRotulo(rotuloOpcao(op), c, tx, yc, max, al);
        nuvRotuloPonto(rotuloOpcao(op), tx, yc, max, novTom(foco, escuro), novAOp(op) * A);
      } } }
}

// Casa (2026-12-26): with the text enlarged the line that says what is inside wraps; one height for the whole group.
#define NUV_TM_MAX (NUV_LST_W - 78.0f - 64.0f)
static float nuvTemaAltura(int s) {
  static unsigned chave; static float h;   // measured when the group, the language or the size change, not every frame
  unsigned k = 2166136261u; int t;
  if (!NUV_GRANDE) return NUV_TM_H;
  k = (k ^ (unsigned)(s + 1)) * 16777619u; k = (k ^ (unsigned)NV_VTELA_W) * 16777619u; k = (k ^ (unsigned)txt_fonte_interface()) * 16777619u;
  for (t = 0; t < NUV_NTEMAS; t++) if (TEMAS[t].sec == s) k = nuvSoma(nuvSoma(k, i18n(TEMAS[t].titulo)), i18n(TEMAS[t].sub));
  if (k == chave) return h;
  chave = k; h = NUV_TM_H;
  for (t = 0; t < NUV_NTEMAS; t++)
    if (TEMAS[t].sec == s) h = fmaxf(h, 4.0f + nuvBlocoG(nuvLinhasDe(TXT_V3_LN, i18n(TEMAS[t].titulo), NUV_TM_MAX - novVaoTema(t)), nuvLinhasDe(TXT_V3_SUB, i18n(TEMAS[t].sub), NUV_TM_MAX)));
  return h;
}
// One topic row: icon, name and what is inside, always the same height.
static void nuvDesenharTema(int t, float y, float alt, int foco, float a) {
  GfxRect r = { NUV_LST_X, y, NUV_LST_W, alt - 4.0f };
  int esc = nuvEscuro(foco), c = esc ? 20 : (foco ? 255 : 243), c2 = esc ? 78 : (foco ? 225 : 170);
  float tx = r.x + 78.0f, max = NUV_TM_MAX, yc = r.y + r.h * 0.5f;
  const float maxT = max - novVaoTema(t), pt = novATema(t) * a;   // Casa (2026-12-27): the room of the blue dot after the name
  if (foco) nuvFoco(r, 24.0f / r.h, 0, a);
  nuvIcone(TEMAS[t].icone, r.x + 26.0f, yc - 15.0f, 30.0f, esc, (foco ? 1.0f : 0.75f) * a);
  nuvIcone("aj_chevron-right", r.x + r.w - 48.0f, yc - 11.0f, 22.0f, esc, (foco ? 0.8f : 0.5f) * a);
  if (NUV_GRANDE) {
    int n = nuvLinhasDe(TXT_V3_LN, i18n(TEMAS[t].titulo), maxT), m = nuvLinhasDe(TXT_V3_SUB, i18n(TEMAS[t].sub), max);
    if (n > 1 || m > 1) {
      float yt = yc - (n * NUV_G_LN + m * NUV_G_SUB) * 0.5f;
      nuvLinhasG(TXT_V3_LN, TEMAS[t].titulo, c, c, c, tx, yt, maxT, NUV_G_LN, a, n);
      if (pt > 0.0f) {
        int k; float w = novUltimaLinha(TXT_V3_LN, i18n(TEMAS[t].titulo), maxT, n, &k);
        novPonto(tx + w, yt + (k - 0.5f) * NUV_G_LN, novTom(foco, esc), pt);
      }
      nuvLinhasG(TXT_V3_SUB, TEMAS[t].sub, c2, c2, c2 + 6, tx, yt + n * NUV_G_LN, max, NUV_G_SUB, a, m);
      return;
    }
  }
  TxtLinha l = txt_linha_corta(TXT_V3_LN, i18n(TEMAS[t].titulo), c, c, c, 255, maxT);
  TxtLinha d = txt_linha_corta(TXT_V3_SUB, i18n(TEMAS[t].sub), c2, c2, c2 + 6, 255, max);
  txt_desenhar_alpha(l, tx, yc - 15.0f - l.h * 0.5f, a);
  txt_desenhar_alpha(d, tx, yc + 16.0f - d.h * 0.5f, a);
  novPonto(tx + l.w, yc - 15.0f, novTom(foco, esc), pt);
}

static void nuvDesenharRepor(int s, float y, float a);
static float nuvReporTxtLarg(int *duas);
// The topics of the group; the reset row closes the list.
static void nuvDesenharTemas(int s) {
  float topo = NUV_TOPO - 20.0f, base = NUV_PAN_B - NUV_PAD, y, alt = nuvTemaAltura(s);
  int n = nuvTemasQuantos(s), k;
  if (n && nuvTemaFoco[s] >= n) nuvTemaFoco[s] = n - 1;   // a topic can empty itself (last IPTV account removed)
  // Casa (2026-12-18): the reset is now the pill in the list header (nuvDesenharRepor), not a row after the last topic.
  float total = n * alt;
  float yf = nuvRepor ? 0.0f : nuvTemaFoco[s] * alt, hf = alt;
  if (!focoIndice) {
    if (yf < nuvRolarAlvo) nuvRolarAlvo = yf;
    if (yf + hf - nuvRolarAlvo > base - topo - 10.0f) nuvRolarAlvo = yf + hf - (base - topo) + 10.0f;
  }
  nuvRolarAlvo = anim_clamp(nuvRolarAlvo, 0.0f, fmaxf(0.0f, total - (base - topo) + 10.0f));
  nuvRolar += (nuvRolarAlvo - nuvRolar) * nuvPasso(17.0f);
  // Casa (2026-12-26): the cut lay 10 px beside the rows and the selection's glow ended there on a straight edge
  // (the owner: "a rectangle around the selected thing"). It is now the inside of the list's panel, 2 px from its
  // edge, and what is left of the glow fades to nothing before it (lgBolhaCorte, gfx_lg.inc).
  gfx_recorte(NUV_LST_X - (NUV_PAD - 2.0f), topo, NUV_LST_W + 2.0f * (NUV_PAD - 2.0f), base - topo);
  y = topo + 10.0f - nuvRolar;
  // Casa (2026-12-26): one liquid selection for the topics, kept from a point that scrolls with them (nuvFoco).
  gfx_foco_grupo(GFX_FOCO_NUV_TEMAS, NUV_LST_X, y);
  for (k = 0; k < n; k++, y += alt) {
    float a = fminf(anim_clamp((base - y - alt * 0.35f) / (alt * 0.65f), 0.0f, 1.0f),
                    anim_clamp((y + alt - topo - alt * 0.35f) / (alt * 0.65f), 0.0f, 1.0f));
    if (a > 0.0f) nuvDesenharTema(nuvTemaN(s, k), y, alt, !focoIndice && !nuvRepor && nuvTemaFoco[s] == k, a);
  }
  gfx_foco_grupo_fim();
  gfx_sem_recorte();
  if (nuvReporTem(s)) nuvDesenharRepor(s, 0.0f, 1.0f);
}

static void nuvDesenharLista(int s) {
  float topo = NUV_TOPO - 20.0f, base = NUV_PAN_B - NUV_PAD, y, yFoco = -1.0f, hFoco = 0.0f, total = 0.0f;
  nuvPagH = nuvPagAltura(s);
  // Measure: where the focused row sits, for the scroll.
  for (int i = secIni[s] + 1; i < secFim(s); i++) {
    int foco = !focoIndice && !nuvRepor && i == focoItem;
    float h = nuvAltura(i);
    if (foco) { yFoco = total; hFoco = h; }
    total += h;
  }
  if (yFoco >= 0.0f) {
    float vis = base - topo;
    if (yFoco - nuvRolarAlvo < 90.0f) nuvRolarAlvo = yFoco - 90.0f;
    if (yFoco + hFoco - nuvRolarAlvo > vis - 120.0f) nuvRolarAlvo = yFoco + hFoco - vis + 120.0f;
  }
  nuvRolarAlvo = anim_clamp(nuvRolarAlvo, 0.0f, fmaxf(0.0f, total - (base - topo) + 40.0f));
  nuvRolar += (nuvRolarAlvo - nuvRolar) * nuvPasso(17.0f);
  // Casa (2026-12-26): the cut lay 10 px beside the rows and the selection's glow ended there on a straight edge
  // (the owner: "a rectangle around the selected thing"). It is now the inside of the list's panel, 2 px from its
  // edge, and what is left of the glow fades to nothing before it (lgBolhaCorte, gfx_lg.inc).
  gfx_recorte(NUV_LST_X - (NUV_PAD - 2.0f), topo, NUV_LST_W + 2.0f * (NUV_PAD - 2.0f), base - topo);
  y = topo + 10.0f - nuvRolar;
  // Casa (2026-12-26): one liquid selection for the rows, kept from a point that scrolls with them (nuvFoco): it
  // goes on travelling while the list scrolls under the same key.
  gfx_foco_grupo(GFX_FOCO_NUV_LISTA, NUV_LST_X, y);
  for (int i = secIni[s] + 1; i < secFim(s); i++) {
    int foco = !focoIndice && !nuvRepor && i == focoItem && !menu_aberto();   // Casa (2026-12-19): the open top bar has the focus
    float h = nuvAltura(i);
    if (h <= 0.0f) continue;
    if (y + h > topo - 10.0f && y < base + 10.0f) {
      // Full alpha while the row is whole; a row cut by an edge fades with it.
      float a = fminf(anim_clamp((base - y - h * 0.35f) / (h * 0.65f), 0.0f, 1.0f),
                      anim_clamp((y + h - topo - h * 0.35f) / (h * 0.65f), 0.0f, 1.0f));
      if (TELA[i].tipo == IT_ROT && NUV_GRANDE && ajCapsRGB(TXT_AJ_SECAO, TELA[i].titulo, 2.4f, -1.0f, 0, 0, 220, 220, 226) > NUV_LST_W) {
        char up[200];   // Casa (2026-12-26): too long for one line: two, inside the same height
        idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(TELA[i].titulo));
        nuvLinhasG(TXT_AJ_SECAO, up, 220, 220, 226, NUV_LST_X, y + 13.0f, NUV_LST_W, 28.0f, 0.62f * a, 2);
      } else if (TELA[i].tipo == IT_ROT) ajCapsRGB(TXT_AJ_SECAO, TELA[i].titulo, 2.4f, NUV_LST_X, y + 34.0f, 0.62f * a, 220, 220, 226);
      else nuvDesenharLinha(i, y, h, foco, a);
    }
    y += h;
  }
  gfx_foco_grupo_fim();
  gfx_sem_recorte();
}

// Casa (2026-12-18): "Restore this group" as the glass pill on the right of the list header (approved layout).
// Up from the first topic reaches it, Down goes back. The count moved to the
// preview panel (nuvReporTexto), so the pill keeps one size.
static void nuvReporTexto(int s, char *b, size_t nb) {
  int n = nuvReporContar(s, 0);
  // Casa (2026-12-16): singular for one, the TV read "1 impostazioni diverse"
  if (n == 1) snprintf(b, nb, "%s", i18n("1 ajuste diferente do padrão"));
  else if (n) snprintf(b, nb, i18n("%d ajustes diferentes do padrão"), n);
  else snprintf(b, nb, "%s", i18n("Tudo já está no padrão."));
}
// Casa (2026-12-26): the width of the pill's text. Enlarged, a text over half the column goes on two lines, in the
// narrowest width that holds them (measured once per text and size).
static float nuvReporTxtLarg(int *duas) {
  static unsigned chave; static float guardada;
  const char *t = i18n("Restaurar este grupo");
  float w = (float)txt_largura(TXT_V2_26, t), teto = NUV_LST_W * 0.5f;
  if (duas) *duas = NUV_GRANDE && w > teto * 0.75f;
  if (!NUV_GRANDE || w <= teto * 0.75f) return fminf(w, teto);
  { unsigned k = nuvSoma(2166136261u ^ (unsigned)NV_VTELA_W ^ ((unsigned)txt_fonte_interface() << 16), t);
    if (k != chave) {
      chave = k;
      for (guardada = w * 0.5f; guardada < teto && (nuvLinhasDe(TXT_V2_26, t, guardada) > 2 || nuvPalavraMaior(TXT_V2_26, t) > guardada); ) guardada += 6.0f;
    } }
  return guardada;
}
static void nuvDesenharRepor(int s, float y, float a) {
  int duas; const float tw = nuvReporTxtLarg(&duas), h = duas ? 68.0f : 52.0f, ic = 24.0f;
  int foco = nuvRepor && !menu_aberto(), esc = nuvEscuro(foco), c = esc ? 20 : 255;
  TxtLinha l = txt_linha_corta(TXT_V2_26, i18n("Restaurar este grupo"), c, c, c, 255, NUV_LST_W * 0.5f);
  float w = (duas ? tw : l.w) + ic + 12.0f + 44.0f;
  GfxRect r = { NUV_LST_X + NUV_LST_W - w, NUV_CAB_Y + (NUV_CAB_ALT - h) * 0.5f, w, h };
  (void)y; (void)s;
  if (nuvVidro()) gfx_vidro_painel(r, 0.5f, 0.55f, a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.10f * a);
  if (foco) nuvFoco(r, 0.5f, 0, a);   // no halo: it would cross the panel edge
  nuvIcone("aj_rotate-ccw-clock", r.x + 22.0f, r.y + (h - ic) * 0.5f, ic, esc, (nuvRepor ? 1.0f : 0.8f) * a);
  if (duas) { nuvLinhasG(TXT_V2_26, "Restaurar este grupo", c, c, c, r.x + 22.0f + ic + 12.0f, r.y + 5.0f, tw + 1.0f, 29.0f, (nuvRepor ? 1.0f : 0.85f) * a, 2); return; }
  txt_desenhar_alpha(l, r.x + 22.0f + ic + 12.0f, r.y + (h - l.h) * 0.5f, (nuvRepor ? 1.0f : 0.85f) * a);
}

// Casa (2026-12-26): how wide the scene is. At 100% and below the whole column, as always. Above, the text has the
// first say: the scene takes the height left over by the longest explanation, and with too little of it (120%) it is
// left out. It depends on the text size alone, never on the row, so nothing changes place.
static float nuvCenaLarg(float w) {
  float livre = NUV_PAN_B - NUV_PAN_Y - 64.0f - 172.0f - 33.0f * ceilf(5000.0f / w), h = w * 9.0f / 16.0f;
  if (NUV_FALTA <= 0.0f || livre >= h) return w;
  return livre < 140.0f ? 0.0f : livre * 16.0f / 9.0f;
}

// Lines kept for the name above the text: three where there is no scene, the column is narrow there; at 130% two again
// (a longer name steps down, as always), the text needs the room.
static int nuvNomeLinhas(float w) { return nuvCenaLarg(w) > 0.0f || NUV_FALTA > 380.0f ? 2 : 3; }

// Casa (2026-12-27): the blue dot and what changed, in the second line kept for the name: only when the name leaves it
// free, so the text below never moves. `m` holds one %s at most, the version.
static void nuvPreviaNova(const char *m, int versao, float x, float y, float w, int livre, float a) {
  const float d = NOV_D, vao = NOV_VAO * 0.75f;
  char b[200];
  TxtLinha l;
  if (!livre || a <= 0.004f) return;
  snprintf(b, sizeof b, i18n(m), novVersaoTexto(versao));
  l = txt_linha_corta(TXT_R_CORPO, b, 214, 214, 217, 255, w - d - vao);
  novPonto(x - NOV_VAO, y + 22.0f, NOV_REPOUSO, a);
  txt_desenhar_alpha(l, x + d + vao, y + 22.0f - l.h * 0.5f, a);
}
// A topic in focus: its name, the scene of its first option and the names of what is inside.
static void nuvPreviaTema(int t, float x, float y, float w) {
  char nomes[600]; size_t u = 0;
  int i, k = 0, p = nuvTemaPrimeira(t, NULL);
  if (t < 0 || p < 0) return;
  // Casa (2026-12-13): the topic of the colours shows the colours, not its first option (TV or phone).
  for (i = secIni[TEMAS[t].sec]; i < secFim(TEMAS[t].sec); i++)
    if (nuvTemaItem[i] == t && TELA[i].op == AJ_TEMA) { p = i; break; }
  // Casa (2026-12-18): approved glass layout: the "Preview" label and the scene first, then the name and the text.
  { float cw = nuvCenaLarg(w);
    if (cw > 0.0f) {
      ajCapsRGB(TXT_AJ_SECAO, "Prévia", 2.4f, x, y, 0.62f, 220, 220, 226);
      y += 40.0f;
      gfx_recorte(x, y, w, NUV_PAN_B - 32.0f - y);
      y += fmaxf(ajCenaTroca(AJ_TROCA_INSPETOR, secDoItem[p], TELA[p].op, x, y, cw, 0), cw * 9.0f / 16.0f);
      gfx_sem_recorte();
      y += 32.0f;
    } }
  { const int nl = nuvNomeLinhas(w);
    const float hn = txt_bloco(TXT_LOG_T34, i18n(TEMAS[t].titulo), 245, 245, 248, x, y, w, 44.0f, 1.0f, nl);
    nuvPreviaNova("Novidades na %s", t < NOV_TEMAS ? novTemaVer[t] : 0, x, y + 44.0f, w, hn <= 45.0f, novATema(t));   // Casa (2026-12-27)
    y += nl * 44.0f + 12.0f; }
  nomes[0] = 0;
  for (i = secIni[TEMAS[t].sec]; i < secFim(TEMAS[t].sec) && k < 7; i++) {
    const char *r;
    if (nuvTemaItem[i] != t || !nuvOpcaoVale(i)) continue;
    r = i18n(rotuloOpcao(TELA[i].op));
    if (u + strlen(r) + 8 >= sizeof nomes) break;
    u += (size_t)snprintf(nomes + u, sizeof nomes - u, "%s%s", k++ ? " \xC2\xB7 " : "", r);
  }
  // Casa (2026-12-26): enlarged, the names that do not fit go whole, instead of stopping in the middle of one.
  if (NUV_GRANDE) for (char *q, *ult; nuvLinhasDe(TXT_V2_26, nomes, w) > (int)((NUV_PAN_B - 32.0f - y) / 36.0f); *ult = 0) {
    for (ult = NULL, q = strstr(nomes, " \xC2\xB7 "); q; q = strstr(q + 1, " \xC2\xB7 ")) ult = q;
    if (!ult) break;
  }
  txt_bloco_corta(TXT_V2_26, nomes, 210, 212, 220, x, y, w, 36.0f, 1.0f, (int)((NUV_PAN_B - 32.0f - y) / 36.0f));
}

// Casa (2026-12-22): the middle column of the guide entry: "Start" and the four steps with where each one stands.
static float nuvGuiaPilula(int desenha) {
  const float h = 60.0f, ic = 26.0f;
  int foco = nuvGuia == 2 && nuvGuiaLin < 0 && !menu_aberto(), esc = nuvEscuro(foco), c = esc ? 20 : 255;
  TxtLinha l = txt_linha_corta(TXT_V3_LN, i18n("Começar"), c, c, c, 255, NUV_LST_W * 0.5f);
  float w = l.w + ic + 12.0f + 56.0f;
  if (!desenha) return w;
  { GfxRect r = { NUV_LST_X + NUV_LST_W - w, NUV_CAB_Y + (NUV_CAB_ALT - h) * 0.5f, w, h };
    if (foco) nuvFoco(r, 0.5f, 0, 1);
    else if (nuvVidro()) gfx_vidro_painel(r, 0.5f, 0.55f, 1);
    else gfx_cor(r, 0.5f, 1, 1, 1, 0.10f);
    nuvIcone("aj_play", r.x + 28.0f, r.y + (h - ic) * 0.5f, ic, esc, 1);
    txt_desenhar(l, r.x + 28.0f + ic + 12.0f, r.y + (h - l.h) * 0.5f); }
  return w;
}
static const char *const NUV_GUIA_PASSO[4] = { "Idioma do áudio", "Serviço", "Add-on", "Teste das fontes" };
static const char *nuvGuiaValor(int i) {
  return i == 0 ? nuvGuiaIdioma : i == 1 ? i18n(nuvGuiaServ ? "Vinculado" : "Falta conectar")
       : i == 2 ? i18n(nuvGuiaAdd ? "Adicionado" : "Falta adicionar") : i18n("Falta fazer");
}
// Casa (2026-12-26): the four steps with the text enlarged: name and state wrap, one height for all.
static float nuvGuiaAlt(void) {
  float h = 88.0f, w = NUV_LST_W - 78.0f - 70.0f; int i;
  if (NUV_GRANDE) for (i = 0; i < 4; i++) {
    int n = nuvLinhasDe(TXT_V3_LN, i18n(NUV_GUIA_PASSO[i]), w), m = nuvLinhasDe(TXT_SINOPSE_29, nuvGuiaValor(i), w);
    if (n > 1 || m > 1) h = fmaxf(h, nuvBlocoG(n, m));
  }
  return h;
}
static void nuvGuiaLista(void) {
  static const char *const IC[4] = { "aj_languages", "aj_cloud", "aj_puzzle", "aj_search" };
  const float alt = nuvGuiaAlt();
  nuvGuiaPilula(1);
  gfx_foco_grupo(GFX_FOCO_NUV_GUIA, NUV_LST_X, NUV_TOPO - 10.0f);   // Casa (2026-12-26): one liquid selection (nuvFoco)
  for (int i = 0; i < 4; i++) {
    GfxRect r = { NUV_LST_X, NUV_TOPO - 10.0f + i * (alt + 8.0f), NUV_LST_W, alt };
    int foco = nuvGuia == 2 && nuvGuiaLin == i && !menu_aberto(), esc = nuvEscuro(foco), c = esc ? 20 : 255, c2 = esc ? 78 : 169;
    int feito = i == 0 || (i == 1 && nuvGuiaServ) || (i == 2 && nuvGuiaAdd);
    const char *v = nuvGuiaValor(i);
    const float max = r.w - 78.0f - 70.0f, yc = r.y + alt * 0.5f;
    int n = NUV_GRANDE ? nuvLinhasDe(TXT_V3_LN, i18n(NUV_GUIA_PASSO[i]), max) : 1, m = NUV_GRANDE ? nuvLinhasDe(TXT_SINOPSE_29, v, max) : 1;
    if (foco) nuvFoco(r, 24.0f / r.h, 0, 1);
    nuvIcone(IC[i], r.x + 26.0f, yc - 15.0f, 30.0f, esc, foco ? 1.0f : 0.8f);
    if (n > 1 || m > 1) {
      float yt = yc - (n * NUV_G_LN + m * NUV_G_SUB) * 0.5f;
      nuvLinhasG(TXT_V3_LN, NUV_GUIA_PASSO[i], c, c, c, r.x + 78.0f, yt, max, NUV_G_LN, 1.0f, n);
      nuvLinhasG(TXT_SINOPSE_29, v, c2, c2, c2 + 4, r.x + 78.0f, yt + n * NUV_G_LN, max, NUV_G_SUB, 1.0f, m);
    } else {
      TxtLinha l = txt_linha_corta(TXT_V3_LN, i18n(NUV_GUIA_PASSO[i]), c, c, c, 255, max);
      TxtLinha d = txt_linha_corta(TXT_SINOPSE_29, v, c2, c2, c2 + 4, 255, max);
      txt_desenhar(l, r.x + 78.0f, yc - 17.0f - l.h * 0.5f);
      txt_desenhar(d, r.x + 78.0f, yc + 17.0f - d.h * 0.5f);
    }
    if (feito) gfx_icone((GfxRect){ r.x + r.w - 54.0f, yc - 14.0f, 28.0f, 28.0f }, "aj_check", 0.298f, 0.765f, 0.541f, 1);
    else nuvIcone("aj_chevron-right", r.x + r.w - 54.0f, yc - 14.0f, 28.0f, esc, foco ? 0.8f : 0.5f);
  }
  gfx_foco_grupo_fim();
}
static void nuvGuiaPrevia(int s, float x, float y, float w) {
  { float cw = nuvCenaLarg(w);
    if (cw > 0.0f) {
      ajCapsRGB(TXT_AJ_SECAO, "Prévia", 2.4f, x, y, 0.62f, 220, 220, 226);
      y += 40.0f;
      gfx_recorte(x, y, w, NUV_PAN_B - 32.0f - y);
      y += fmaxf(ajCenaTroca(AJ_TROCA_INSPETOR, s, AJ_GUIA_FONTES, x, y, cw, 0), cw * 9.0f / 16.0f);
      gfx_sem_recorte();
      y += 32.0f;
    } }
  { const int nl = nuvNomeLinhas(w);
    txt_bloco(TXT_LOG_T34, i18n("Quatro passos com o celular"), 245, 245, 248, x, y, w, 44.0f, 1.0f, nl);
    y += nl * 44.0f + 12.0f; }
  { const float livre = NUV_PAN_B - 32.0f - y;   // Casa (2026-12-26): too long for the room: the face the other explanations step to
    if (nuvLinhasDe(TXT_V2_28, i18n(NUV_GUIA_TXT), w) > (int)(livre / 40.0f)) txt_bloco_corta(TXT_V2_24, i18n(NUV_GUIA_TXT), 214, 214, 217, x, y, w, 33.0f, 1.0f, (int)(livre / 33.0f));
    else txt_bloco_corta(TXT_V2_28, i18n(NUV_GUIA_TXT), 214, 214, 217, x, y, w, 40.0f, 1.0f, (int)(livre / 40.0f)); }
}
void ajustes_guia_estado(int faltam, const char *idioma, int servico, int addon) {
  snprintf(nuvGuiaIdioma, sizeof nuvGuiaIdioma, "%s", idioma ? idioma : "");
  nuvGuiaServ = servico; nuvGuiaAdd = addon;
  if (nuvGuiaVis >= 0) return;
  nuvGuiaVis = faltam && ajNuvAtivo() && !edPerfil;
  if (!nuvGuiaVis && nuvGuia) {   // the entry moved into "Sources and add-ons": the focus goes with it
    nuvGuia = 0; nuvTema = -1;
    for (int s = 0; s < nSecoes; s++) if (secCat(s) == AJS_FONTES) { focarSecao(s); focoIndice = 1; break; }
  }
}
void ajustes_guia_voltou(void) { nuvGuiaVis = -1; }

// Casa (2026-12-27): "Hero while you scroll" and "Poster in focus": the choices one under the other, each name standing out with its
// sentence below (approved drawing), then what holds for all of them.
static void nuvEscolhaAjuda(int op, float x, float y, float w, float livre) {
  const int n = ajEscolhaN(op);
  const char *nota = ajEscolhaNota(op);
  float passo = 40.0f, vao = 14.0f, h = (n - 1) * vao;
  int i, l[AJ_FOCO_N][2], ln = nota ? nuvLinhasDe(TXT_R_APOIO, nota, w) : 0;
  for (i = 0; i < n; i++) {
    l[i][0] = nuvLinhasDe(TXT_R_APOIO_B, ajEscolhaNome(op, i), w); l[i][1] = nuvLinhasDe(TXT_R_APOIO, ajEscolhaFrase(op, i), w);
    h += (l[i][0] + l[i][1]) * passo;
  }
  if (nota) h += vao + ln * passo;
  if (h > livre) { passo = 33.0f; vao = 10.0f; }   // long languages: closer lines, never smaller words
  for (i = 0; i < n; i++) {
    txt_bloco(TXT_R_APOIO_B, ajEscolhaNome(op, i), 245, 245, 248, x, y, w, passo, 1.0f, l[i][0]);
    y += l[i][0] * passo;
    txt_bloco(TXT_R_APOIO, ajEscolhaFrase(op, i), 210, 212, 220, x, y, w, passo, 1.0f, l[i][1]);
    y += l[i][1] * passo + vao;
  }
  if (nota) txt_bloco(TXT_R_APOIO, nota, 210, 212, 220, x, y, w, passo, 1.0f, ln);
}

static void nuvDesenharPrevia(int s) {
  float x = NUV_PRV_X, w = NUV_PRV_W, y = NUV_PAN_Y + 32.0f;
  int op = focoIndice || nuvRepor || focoOp < 0 ? -1 : focoOp;
  if (nuvGuia || (nuvTema < 0 && !focoIndice && !nuvRepor && nuvTemaGuia(nuvTemaN(s, nuvTemaFoco[s])))) { nuvGuiaPrevia(s, x, y, w); return; }
  if (nuvTema < 0) {
    op = -1;
    if (!focoIndice && !nuvRepor) { nuvPreviaTema(nuvTemaN(s, nuvTemaFoco[s]), x, y, w); return; }
  } else if (!focoIndice && !nuvRepor && op < 0) { nuvPreviaTema(nuvTema, x, y, w); return; }   // on "Avançadas"
  if (focoIndice && nuvBusca) {
    ajCapsRGB(TXT_AJ_SECAO, "Buscar", 2.4f, x, y, 0.62f, 220, 220, 226);
    txt_bloco(TXT_V2_28, i18n("Pelo nome ou pelo que quer mudar"), 210, 212, 220, x, y + 44.0f, w, 40.0f, 1.0f, 3);
    return;
  }
  // Casa (2026-12-18): approved glass layout: the "Preview" label and the scene on top, the name under it.
  // Casa (2026-12-26): in the place of "Preview", the value the scene is showing (the values take turns).
  float yRot = y, cw = nuvCenaLarg(w);
  if (cw > 0.0f) {
    y += 40.0f;
    int salvo[5], ed = op >= 0 && ajEditandoLinha(op) && op != AJ_FUNDO;
    if (ed) ajProvaPor(op, uxPendente, salvo);
    gfx_recorte(x, y, w, NUV_PAN_B - 32.0f - y);
    // At least a 16:9 step, so the text below stays still from one scene to the next.
    ajDemoPainel = 1;
    y += fmaxf(ajCenaTroca(AJ_TROCA_INSPETOR, s, op, x, y, cw, 0), cw * 9.0f / 16.0f);
    ajDemoPainel = 0;
    gfx_sem_recorte();
    ajDemoRotulo(op, x, yRot, w);
    if (ed) ajProvaTirar(op, salvo);
    y += 32.0f;
  }
  // Casa (2026-12-11): the full name of the focused option heads the text (owner: "Configurazione
  // del..." was cut in the list and nowhere written whole).
  const int nl = nuvNomeLinhas(w);
  if (op >= 0) {
    // Casa (2026-12-12): always the room of two lines, so the text below stays still while the focus
    // moves; a longer name steps down to a smaller size instead of pushing it.
    const char *rt = i18n(rotuloOpcao(op));
    const float hn = txt_bloco(TXT_LOG_T34, rt, 0, 0, 0, 0, 0, w, 44.0f, 0.0f, 6);
    const int nr = novRiga(op);   // Casa (2026-12-27)
    if (nr >= 0) nuvPreviaNova(NOV_AJUSTES[nr].texto ? NOV_AJUSTES[nr].texto : "Nova na %s", NOV_AJUSTES[nr].versao, x, y + 44.0f, w, hn <= 45.0f, novAOp(op));
    if (hn <= nl * 44.0f + 1.0f)
      txt_bloco(TXT_LOG_T34, rt, 245, 245, 248, x, y, w, 44.0f, 1.0f, nl);
    else txt_bloco_corta(TXT_V2_26, rt, 245, 245, 248, x, y, w, 31.0f, 1.0f, 3);
  } else   // Casa (2026-12-13): a group has its name there too, so nothing changes place
    txt_bloco(TXT_LOG_T34, i18n(nuvRepor ? "Restaurar este grupo" : TELA[secIni[s]].titulo), 245, 245, 248, x, y, w, 44.0f, 1.0f, nl);
  y += nl * 44.0f + 12.0f;
  // Casa (2026-12-18): the reset's state (how many differ) lives here now, above its help.
  if (nuvRepor) {
    char b[200];
    nuvReporTexto(s, b, sizeof b);
    if (NUV_GRANDE || txt_largura(TXT_V3_LN, b) > w) {
      int lin = cw > 0.0f ? 2 : 3;
      txt_bloco_corta(TXT_V3_LN, b, 255, 255, 255, x, y, w, 38.0f, 1.0f, lin);
      y += lin * 38.0f + 12.0f;
    } else
    { TxtLinha l = txt_linha_corta(TXT_V3_LN, b, 255, 255, 255, 255, w);
      txt_desenhar(l, x, y);
      y += l.h + 16.0f; }
  }
  { const char *d = op >= 0 ? ajudaOpcao(op) : nuvRepor ?
      "Volta ao padrão todas as opções deste grupo, inclusive as avançadas." : SECAO_AJUDA[s];
    // Casa (07/12/2026): 4 lines cut the longer help texts; the space below the preview is free.
    // Casa (2026-12-11): 17 px under the preview was too small for a TV (owner); 28 px, 6 lines.
    // Casa (2026-12-12): 6 lines still stopped "What Nuvio favours" mid-sentence. All the room
    // down to the screen edge is used, and a longer text steps down to the smaller size.
    if (op >= 0 && ajEscolhaN(op)) nuvEscolhaAjuda(op, x, y, w, NUV_PAN_B - 32.0f - y);   // Casa (2026-12-27)
    else if (d && d[0]) {
      float livre = NUV_PAN_B - 32.0f - y;
      const char *t = i18n(d);
      if (txt_bloco(TXT_V2_28, t, 0, 0, 0, 0, 0, w, 40.0f, 0.0f, 30) <= livre)
        txt_bloco(TXT_V2_28, t, 210, 212, 220, x, y, w, 40.0f, 1.0f, 30);
      else txt_bloco_corta(TXT_V2_24, t, 210, 212, 220, x, y, w, 33.0f, 1.0f, livre >= 66.0f ? (int)(livre / 33.0f) : 1);
    } }
}

// Casa (2026-12-11): every multiple choice opens the same see-through glass window (owner: one
// style, "a semi-transparent glass window to pick the entries"). Numbers, pickers with thumbnails,
// the guide categories and the IPTV managers keep the full v2 editor, which they need.
static int nuvVidroServe(int op) {
  if (op < 0 || OPCOES[op].tipo == OP_NUMERO || ajTipo(op) != AJL_ESC) return 0;
  if (op == AJ_GUIA_CATEGORIAS || op == AJ_ICONE_APP || op == AJ_LOGO_APP || op == AJ_P2P_DESTINO ||
      op == AJ_IPTV_CONTA || ajIptvMenu(op) || ajIptvGerenciador(op)) return 0;
  return nValores(op) >= 2;
}

#define NUV_VD_W     780.0f
#define NUV_VD_LN     74.0f
#define NUV_VD_VIS    7

static void nuvDesenharVidro(float a) {
  int op = uxOp, n = nValores(op), i, vis = n < NUV_VD_VIS ? n : NUV_VD_VIS, primeiro;
  float w = NUV_VD_W, x = (NV_VTELA_W - w) * 0.5f, hT, hTit, h, y;
  const char *tit = i18n(rotuloOpcao(op));
  hTit = txt_bloco(TXT_LOG_T34, tit, 0, 0, 0, 0, 0, w - 96.0f, 44.0f, 0.0f, 2);
  hT = 40.0f + hTit + 26.0f;
  h = hT + vis * NUV_VD_LN + 28.0f + 56.0f;
  y = (NV_VTELA_H - h) * 0.5f;
  GfxRect r = { x, y, w, h };
  // Glass, a hairline rim and nothing else: the page behind stays readable through it.
  // Casa (2026-12-12): a dark base first: the white focused row of the page behind sat right under the title.
  gfx_cor(r, 32.0f / h, 0.05f, 0.05f, 0.06f, 0.66f * a);
  gfx_vidro_camada = 1;
  gfx_vidro_material(r, 32.0f / h, 0.58f, a);
  gfx_vidro_camada = 0;
  if (ajustes_vidro_contorno()) gfx_anel(r, 32.0f / h, 1.0f, 1.0f, 1.0f, 1.0f, 0.16f * a);   // Casa (2026-12-26): the glass outline setting rules here too
  txt_bloco(TXT_LOG_T34, tit, 248, 248, 250, x + 48.0f, y + 40.0f, w - 96.0f, 44.0f, a, 2);
  // Casa (2026-12-18): rows in screen order (ajOrdemPos/ajOrdemValor: Home layout lists Nuviofy and Opera first),
  // the same walk as the up/down keys.
  primeiro = ajOrdemPos(op, uxPendente) - vis / 2;
  if (primeiro + vis > n) primeiro = n - vis;
  if (primeiro < 0) primeiro = 0;
  float ly = y + hT;
  gfx_foco_grupo(GFX_FOCO_NUV_VIDRO, x + 24.0f, ly);   // Casa (2026-12-26): one liquid selection for the choices (nuvFoco)
  for (int pos = primeiro; pos < n && pos < primeiro + vis; pos++, ly += NUV_VD_LN) {
    char t[160];
    i = ajOrdemValor(op, pos);
    int foco = !uxRodape && i == uxPendente, salvo = i == uxOriginal, fv;
    GfxRect ln = { x + 24.0f, ly, w - 48.0f, NUV_VD_LN - 6.0f };
    int c = nuvEscuro(foco) ? 20 : (foco ? 255 : 240);
    if (foco) nuvFoco(ln, 0.5f, 0, a);   // Casa (2026-12-18): the glass lens with glass on
    uxValorTexto(op, i, t, sizeof t);
    fv = marcaDoValor(op, OPCOES[op].valores && i < OPCOES[op].n ? OPCOES[op].valores[i] : NULL);
    if (fv >= 0 && !foco) marca_formato((FormatoMarca)fv, ln.x + 28.0f, ln.y + (ln.h - 40.0f) * 0.5f, 40, 1, 1, 1, 0.85f * a);
    else {
      // Casa (2026-12-27): the blue dot of a new choice, its room free in the whole window.
      TxtLinha l = txt_linha_corta(TXT_V2_28, t, c, c, c, 255, ln.w - 104.0f - novVaoEscolha(op));
      txt_desenhar_alpha(l, ln.x + 28.0f, ln.y + (ln.h - l.h) * 0.5f, (foco ? 1.0f : 0.86f) * a);
      novPonto(ln.x + 28.0f + l.w, ln.y + ln.h * 0.5f, novTom(foco, nuvEscuro(foco)), novAEscolha(op, i) * a);
    }
    // The saved value: a check in the accent, as the switches; on the focused row the ink of the row.
    if (salvo) {
      float cr = c / 255.0f, cg = cr, cb = cr;
      if (!foco) ajustes_acento_marca(&cr, &cg, &cb);
      gfx_icone((GfxRect){ ln.x + ln.w - 56.0f, ln.y + (ln.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_check", cr, cg, cb, a);
    }
  }
  gfx_foco_grupo_fim();
  // Scroll hint when the list goes on below (the only chevron icon of that direction in the set).
  if (primeiro + vis < n) nuvIcone("aj_chevrons-down", x + w * 0.5f - 12.0f, ly, 24.0f, 0, 0.6f * a);
  { char b[160];
    snprintf(b, sizeof b, "\xE2\x86\x91 \xE2\x86\x93 %s  \xC2\xB7  OK %s  \xC2\xB7  %s", i18n("Escolher"), i18n("Confirmar"), i18n("Voltar"));
    TxtLinha k = txt_linha(TXT_V3_SUB, b, 180, 182, 190, 255);
    txt_desenhar_alpha(k, x + (w - k.w) * 0.5f, y + h - 30.0f - k.h * 0.5f, a); }
}

static int nuvUltSec = -1;
// Called by ajustes_iniciar: a new visit starts at the top of the list.
static void ajNuvReiniciar(void) {
  nuvRolar = nuvRolarAlvo = 0.0f; nuvUltSec = -1; nuvRepor = 0; nuvBusca = 0;
  nuvGuia = 0; nuvGuiaVis = -1; nuvGuiaLin = -1;   // Casa (2026-12-22)
  nuvTema = -1; nuvEntra = 1.0f; memset(nuvTemaFoco, 0, sizeof nuvTemaFoco);
  // Casa (07/12/2026): without this the first Right jumps back to the row of the last visit.
  memset(uxUltimoItem, 0, sizeof uxUltimoItem);
}

// nuvioX: OK na cor de destaque abre a grade de circulos nomeados por cima
// da tela. Antes, nesta lista, editar a cor era so ciclar com as setas na
// linha (a grade so existia na lista v2) — o dono nao via as cores.
static void nuvDesenharGradeCores(void) {
  float w = 900.0f, h = 40.0f + 44.0f + 26.0f + AJ_X_GRADE_H + 28.0f + 56.0f;
  float x = (NV_VTELA_W - w) * 0.5f, y = (NV_VTELA_H - h) * 0.5f;
  GfxRect r = { x, y, w, h };
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, 0, 0, 0, 0.45f);
  gfx_cor(r, 32.0f / h, 0.05f, 0.05f, 0.06f, 0.78f);
  gfx_vidro_camada = 1;
  gfx_vidro_material(r, 32.0f / h, 0.58f, 1.0f);
  gfx_vidro_camada = 0;
  if (ajustes_vidro_contorno()) gfx_anel(r, 32.0f / h, 1.0f, 1.0f, 1.0f, 1.0f, 0.16f);
  txt_bloco(TXT_LOG_T34, i18n(rotuloOpcao(AJ_TEMA)), 248, 248, 250, x + 48.0f, y + 40.0f, w - 96.0f, 44.0f, 1.0f, 1);
  aj2GradeCores((GfxRect){ x + 24.0f, y + 110.0f, w - 48.0f, AJ_X_GRADE_H }, y + 110.0f, 1.0f);
  { char b[160];
    snprintf(b, sizeof b, "\xE2\x86\x90 \xE2\x86\x91 \xE2\x86\x93 \xE2\x86\x92 %s  \xC2\xB7  OK %s  \xC2\xB7  %s",
             i18n("Escolher"), i18n("Confirmar"), i18n("Voltar"));
    TxtLinha k = txt_linha(TXT_V3_SUB, b, 180, 182, 190, 255);
    txt_desenhar_alpha(k, x + (w - k.w) * 0.5f, y + h - 30.0f - k.h * 0.5f, 1.0f); }
}

static void ajNuvDesenhar(void) {
  int s = nuvSecao();
  if (!focoIndice) nuvGuia = 0;   // Casa (2026-12-22): a shortcut or the search took the focus elsewhere
  if (s != nuvUltSec) { nuvRolar = nuvRolarAlvo = 0.0f; nuvUltSec = s; nuvRepor = 0; }
  // Casa (2026-12-18): the three panels of the approved glass layout, under everything and outside the slide.
  nuvPainel(NUV_MARG, NUV_IDX_PW);
  // Casa (2026-12-19): in the approved Liquid Glass preview only the navigation column is a glass card; the list and
  // the preview sit straight on the backdrop. Three big glass slabs on the TV read as grey frames, not as glass.
  if (!nuvVidro()) {
    nuvPainel(NUV_LST_PX, NUV_LST_PW);
    if (NUV_PRV_TEM) nuvPainel(NUV_PRV_PX, NUV_PRV_W + 64.0f);
  }
  nuvDesenharIndice(s);
  // Casa (2026-12-13): the column is headed by where one is: the group, or the open topic.
  { static Uint32 antes;
    Uint32 ag = SDL_GetTicks();
    nuvDt = fminf((ag - antes) * 0.001f, 0.05f); antes = ag; }
  nuvEntra += (1.0f - nuvEntra) * nuvPasso(13.0f);
  if (nuvEntra > 0.995f) nuvEntra = 1.0f;
  if (nuvTema >= 0 && TEMAS[nuvTema].sec != s) nuvTema = -1;
  if (nuvEntra < 1.0f) {
    gfx_opacidade_grupo = nuvEntra;
    gfx_transformar(0, 0, 1.0f, nuvEntraDe * (1.0f - nuvEntra), 0);
  }
  { const char *tit = nuvGuia ? NUV_GUIA_TIT : nuvTema >= 0 ? TEMAS[nuvTema].titulo : TELA[secIni[s]].titulo;
    const float cy = NUV_CAB_Y + NUV_CAB_ALT * 0.5f;
    float tx = NUV_LST_X + 16.0f, max = NUV_LST_W - (NUV_GRANDE ? 18.0f : 30.0f), vao = NUV_GRANDE ? 12.0f : 20.0f;
    // Casa (2026-12-18): in the topic list the reset pill shares the header row: the title leaves it room.
    if (nuvGuia) max -= nuvGuiaPilula(0) + vao;
    else if (nuvTema < 0 && nuvReporTem(s))
      max -= nuvReporTxtLarg(NULL) + 24.0f + 12.0f + 44.0f + vao;
    if (nuvTema >= 0 && !nuvGuia) { nuvIcone("pl_chevron-left", NUV_LST_X + 8.0f, cy - 14.0f, 28.0f, 0, 0.7f); tx += 40.0f; max -= 40.0f; }
    // Casa (2026-12-19): a group name that does not fit beside the reset pill ("Home e..." on the Mi Box) steps down
    // to the 26 px face instead of being cut; only a name too long even there keeps the ellipsis.
    TxtEstilo fT = txt_largura(TXT_LOG_T34, i18n(tit)) > (int)max ? TXT_V2_26 : TXT_LOG_T34;
    // Casa (2026-12-26): that smaller face takes two lines before any cut (text enlarged, and Greek at 85%).
    int n = fT == TXT_V2_26 ? nuvLinhasDe(fT, i18n(tit), max) : 1;
    if (n > 1) { if (n > 2) n = 2; nuvLinhasG(fT, tit, 245, 245, 248, tx, cy - n * 15.5f, max, 31.0f, 1.0f, n); }
    else {
      TxtLinha l = txt_linha_corta(fT, i18n(tit), 245, 245, 248, 255, max);
      txt_desenhar_alpha(l, tx, cy - l.h * 0.5f, 1.0f); } }
  if (nuvGuia) nuvGuiaLista(); else if (nuvTema >= 0) nuvDesenharLista(s); else nuvDesenharTemas(s);
  if (nuvEntra < 1.0f) { gfx_sem_transformar(); gfx_opacidade_grupo = 1.0f; }
  if (NUV_PRV_TEM) nuvDesenharPrevia(s);
  if (ajEditandoLinha(AJ_TEMA)) nuvDesenharGradeCores();   // nuvioX
}

// Casa (2026-12-27): the "yes" of the group's reset (confirma.h).
static void nuvReporSim(int s) {
  uxNotificar(i18n(nuvReporContar(s, 1) ? "Grupo restaurado ao padrão." : "Tudo já está no padrão."));
}

// Keys of the group column (the v2 screen shows a grid there, with other moves).
// Returns 1 when the key was handled here.
static int ajNuvEvento(SDL_Keycode k, int rep) {
  int s;
  if (!ajNuvAtivo() || ajModalAberto() || uxEditor || emEdicao || teclado_aberto() || filAberta) return 0;
  s = nuvSecao();
  if (!focoIndice) nuvGuia = 0;
  if (nuvGuia) {   // Casa (2026-12-22): the sources guide entry and its middle column
    int topo = ajustes_menu_topo() && !player_mini_ativo();
    if (nuvGuia == 2) {
      if (k == SDLK_LEFT || uxVoltar(k)) nuvGuia = 1;
      else if (k == SDLK_DOWN) { if (nuvGuiaLin < 3) nuvGuiaLin++; }
      else if (k == SDLK_UP) { if (nuvGuiaLin >= 0) nuvGuiaLin--; else if (topo && !rep) { nuvGuia = 1; sair = 1; } }
      else if (uxOk(k) && !rep) pediuGuiaFontes = 1 + (nuvGuiaLin < 0 ? 0 : nuvGuiaLin);
      return 1;
    }
    if (k == SDLK_DOWN) { nuvGuia = 0; nuvBusca = 1; }
    else if (k == SDLK_UP) { if (topo) sair = 1; }
    else if (k == SDLK_RIGHT || uxOk(k)) { if (!rep) { nuvGuia = 2; nuvGuiaLin = -1; } }
    else if (k == SDLK_LEFT || uxVoltar(k)) sair = 1;
    return 1;
  }
  if (nuvRepor) {
    if (k == SDLK_LEFT || uxVoltar(k)) { nuvRepor = 0; focoIndice = 1; return 1; }
    // Casa (2026-12-18): the pill sits above the list now: Down returns to the topics.
    if (k == SDLK_DOWN) { nuvRepor = 0; return 1; }
    // Casa (2026-12-19): the reset pill is the top of the topic column: Up goes on to the top bar when it is in use.
    if (k == SDLK_UP) { if (ajustes_menu_topo() && !player_mini_ativo()) { nuvRepor = 0; sair = 1; } return 1; }
    if (uxOk(k)) {
      // Casa (07/12/2026): a held OK opens the question once.
      if (rep) return 1;
      // Casa (2026-12-27): the one confirmation window (confirma.h) instead of a second OK on a pill turned red.
      if (!nuvReporContar(s, 0)) uxNotificar(i18n("Tudo já está no padrão."));
      else confirma_abrir(TELA[secIni[s]].titulo, "Restaurar este grupo?",
             "Volta ao padrão todas as opções deste grupo, inclusive as avançadas.", "Restaurar", nuvReporSim, s);
    }
    return 1;
  }
  if (!focoIndice && nuvTema < 0) {   // the topic list
    int n = nuvTemasQuantos(s);
    // Casa (2026-12-18): Up from the first topic reaches the reset pill of the header.
    if (k == SDLK_UP) {
      if (nuvTemaFoco[s] > 0) nuvTemaFoco[s]--;
      else if (nuvReporTem(s)) { nuvRepor = 1; }
      return 1;
    }
    if (k == SDLK_DOWN) { if (nuvTemaFoco[s] < n - 1) nuvTemaFoco[s]++; return 1; }
    if (k == SDLK_RIGHT || uxOk(k)) { if (!rep) nuvAbrirTema(nuvTemaN(s, nuvTemaFoco[s])); return 1; }
    if (k == SDLK_LEFT || uxVoltar(k)) { focoIndice = 1; return 1; }
    if (k != SDLK_PAGEUP && k != SDLK_PAGEDOWN) return 0;
  }
  if (!focoIndice) {
    // Channel up/down: the next group, from its topics.
    if (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
      int d = s + (k == SDLK_PAGEDOWN ? 1 : -1);
      if (d >= 0 && d < nSecoes && !iptvForm.tipo) { nuvTema = -1; focarSecao(d); focoIndice = 0; }
      return 1;
    }
    // Back (and Left) close the topic; a search, a requirement or the account form go first.
    if (k != SDLK_LEFT && !uxVoltar(k)) return 0;
    if (iptvForm.tipo) { ajIptvVoltar(); return 1; }
    if (uxVoltar(k) && (uxVeioBusca || uxRetornarOp >= 0)) return 0;
    uxRetornarOp = -1; uxVeioBusca = 0;
    nuvFecharTema();
    return 1;
  }
  if (nuvBusca) {
    if (k == SDLK_DOWN) { nuvBusca = 0; return 1; }
    if (k == SDLK_RIGHT || uxOk(k)) { uxVeioBusca = 0; uxPediuBusca = 1; return 1; }
    if (k == SDLK_LEFT) { sair = 1; return 1; }
    if (k == SDLK_UP && nuvGuiaVis > 0) { nuvBusca = 0; nuvGuia = 1; return 1; }   // Casa (2026-12-22)
    // Casa (2026-12-19): with the top bar, Up from the search field (the top of the list) reaches the bar, like every other screen.
    if (k == SDLK_UP) { if (ajustes_menu_topo() && !player_mini_ativo()) sair = 1; return 1; }   // a minimised channel keeps the bar shut (app.c sidebar_permitida): Up must not close Settings then
    return 0;
  }
  if (k == SDLK_UP) { if (s > 0) { focarSecao(s - 1); focoIndice = 1; } else nuvBusca = 1; return 1; }
  if (k == SDLK_DOWN) { if (s < nSecoes - 1) { focarSecao(s + 1); focoIndice = 1; } return 1; }
  if (k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_KP_ENTER) { focarSecao(s); focoIndice = 0; return 1; }
  if (k == SDLK_LEFT || uxVoltar(k)) { sair = 1; return 1; }
  return 0;
}

// After a v2 key in the list: the header targets of v2 (search, layout switch,
// profile chip) do not exist on this screen, so the focus never parks there.
static void ajNuvDepois(void) {
  if (!ajNuvAtivo()) return;
  uxTopo = -1; uxCabLayout = 0;
  if (focoIndice) nuvTema = -1;
  if (uxIndice < 2) { uxIndice = secAtual + 2; focoIndice = 1; }
}
