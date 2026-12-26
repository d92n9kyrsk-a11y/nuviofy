// R69: the channel groups the user picks by hand (guia_meus.inc, guia_meus_ui.inc).
// The first half is the promise that matters most: with NO group, rows, names, channels and channel zapping are exactly the
// ones the guide had before, checked against a copy of the old functions.
#include <SDL2/SDL.h>
static Uint32 now = 5000;
static Uint32 guideTicks(void) { return now; }
#define SDL_GetTicks guideTicks
#include "../src/guia.c"
#undef SDL_GetTicks
#include <assert.h>

typedef struct { const char *fonte, *grupo, *nome; } Ch;
static const Ch C[] = {
  { "FrostView", "Abertos", "Globo" }, { "FrostView", "Abertos", "GNT" }, { "FrostView", "Abertos", "Cartoon" },
  { "FrostView", "Esportes", "SporTV" }, { "FrostView", "Esportes", "GE TV" },
  { "Xtream", "Esportes", "ESPN" }, { "Xtream", "Esportes", "Premiere" }, { "Xtream", "Filmes", "Telecine" },
};
#define NC ((int)(sizeof C / sizeof C[0]))
static void semear(int n) {
  int i;
  stagingZerar(); sTeto = 30000;
  for (i = 0; i < n; i++) {
    int fl = sFonte(LTV_ADDON, C[i].fonte, C[i].fonte, "");
    char id[32]; GCru c;
    snprintf(id, sizeof id, "c%d", i);
    memset(&c, 0, sizeof c);
    c.id = id; c.nome = C[i].nome; c.grupo = C[i].grupo; c.numero = i + 1;
    c.logo = c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
    sGrupoInfo(fl, C[i].grupo, 1); sCanalAdd(fl, &c); sLtvF[fl].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO;
}
static GCanal *canal(const char *nome) {
  for (int i = 0; i < nCanais; i++) if (!strcmp(canais[i].nome, nome)) return &canais[i];
  assert(!"channel"); return NULL;
}
static int linhaDe(const char *nome) {
  for (int l = 0; l < nLinhas(); l++) if (!strcmp(linhaNome(l), nome)) return l;
  return -1;
}
static void tecla(SDL_Keycode k, Uint32 passo) {
  SDL_Event e = {0};
  now += passo; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; guia_evento(&e);
}
static void nomear(const char *n) { gmNomePronto(n); gmTecla = 0; gmListaAbrir(gmGrupo); }

// The functions as they were before R69.
static int vN(void) { return nVis + (mostraFav() ? 1 : 0); }
static int vCat(int l) { return linhaEhFav(l) ? -1 : vis[l - (mostraFav() ? 1 : 0)]; }
static GCanal *vItem(int l, int c) { return linhaEhFav(l) ? &canais[favOrd[c]] : &canais[catIni[vCat(l)] + c]; }
static void igualAntes(void) {
  assert(nLinhas() == vN() && gmNVis == 0);
  for (int l = 0; l < nLinhas(); l++) {
    int n = linhaEhFav(l) ? nFavOrd : catN[vCat(l)];
    assert(linhaCatDe(l) == vCat(l) && linhaN(l) == n && !linhaItem(l, n));
    for (int c = 0; c < n; c++) assert(linhaItem(l, c) == vItem(l, c));
  }
}

int main(void) {
  char arq[48], *t; int antes, zap, l;
  dados_iniciar("deploy/app/art");
  semear(NC);
  aberta = modoLista = 1;

  // 1. NOTHING CREATED: identical under every filter, with and without favorites, and no file appears.
  for (int f = 0; f < 2; f++) {
    for (int q = G_FILTRO_FAV; q < nLtvF; q++) { filtroDefinir(q); assert(filtro == q); igualAntes(); }
    filtroDefinir(G_FILTRO_TODAS);
    if (!f) favAlternar(canal("GNT"));
  }
  igualAntes();
  arquivoPerfil("ltv-grupos", arq, sizeof arq);
  assert(!dados_ler(arq));
  antes = nLinhas(); zap = nZapL;

  // 2. THE WAY IN: the last item of the channel's options; OK still held does not act on the card that just opened.
  fopCanalAbrir(canal("SporTV")); assert(fopItens() == 3);
  fopFoco = 2; fopCanalOk();
  assert(gmModo() && gmLinhas() == 1);
  tecla(SDLK_RETURN, 40); assert(!gmTecla);
  tecla(SDLK_RETURN, 500); assert(gmTecla == 1 && !fopAberto && guiaCamadaAberta());
  // BACK on the keyboard: nothing is created and the card returns.
  tecla(SDLK_ESCAPE, 500); gmAtualizar(0.016f, now);
  assert(!gmTecla && gmModo() && gmQ == 0 && fopCanal == canal("SporTV") && nLinhas() == antes);

  // 3. CREATE: the row comes right after Favorites, and the focus stays on the row it was on.
  focoLin = 1; focoCol = 0; l = linhaCatDe(1);
  tecla(SDLK_RETURN, 500); nomear("  Domingo \n ");
  assert(gmQ == 1 && !strcmp(gmNome[0], "Domingo") && nLinhas() == antes + 1);
  assert(linhaDe("Domingo") == 1 && linhaN(1) == 1 && linhaItem(1, 0) == canal("SporTV"));
  assert(linhaCatDe(focoLin) == l && focoLin == 2);
  assert(nZapL == zap);   // CH+/- keeps its order
  // The same name again adds to that group; an empty name does nothing.
  fopCanal = canal("Telecine"); gmTeclado(1); nomear("Domingo");
  assert(gmQ == 1 && gmN[0] == 2 && linhaItem(1, 1) == canal("Telecine"));
  gmTeclado(1); nomear("   "); assert(gmQ == 1 && gmConta(0) == 2);

  // 4. OK puts in and takes out; a channel may be in two groups, and an empty group keeps its place on the card, not a row.
  fopCanal = canal("ESPN"); gmTeclado(1); nomear("Calcio e \xc3\xa8 tutto");
  assert(gmQ == 2 && gmLinhas() == 3 && fopFoco == 1);
  tecla(SDLK_UP, 500); tecla(SDLK_RETURN, 500);
  assert(gmN[0] == 3 && gmN[1] == 1 && linhaItem(1, 2) == canal("ESPN"));
  tecla(SDLK_RETURN, 60); assert(gmN[0] == 3);   // a repeat
  tecla(SDLK_RETURN, 500); assert(gmN[0] == 2);
  tecla(SDLK_DOWN, 500); tecla(SDLK_RETURN, 500);
  assert(gmQ == 2 && gmN[1] == 0 && linhaDe("Calcio e \xc3\xa8 tutto") < 0 && nLinhas() == antes + 1);
  tecla(SDLK_RETURN, 500); assert(linhaDe("Calcio e \xc3\xa8 tutto") == 2);

  // 5. SAVED AND READ AGAIN; a channel that left the list waits in the file and comes back with it.
  gmZerar(); vistaMontar();
  assert(gmQ == 2 && gmN[0] == 2 && gmN[1] == 1);
  semear(5); assert(gmN[0] == 1 && gmN[1] == 0 && gmConta(1) == 1);
  semear(NC); assert(gmN[0] == 2 && gmN[1] == 1 && linhaItem(1, 0) == canal("SporTV"));

  // The focus asked by channel lands on the category, as before, unless it is already on a group that holds the channel.
  focoLin = nLinhas() - 1; focoCol = 0; guia_focar_id("c3");
  assert(linhaCatDe(focoLin) >= 0 && linhaItem(focoLin, focoCol) == canal("SporTV"));
  focoLin = 1; focoCol = 1; guia_focar_id("c3"); assert(focoLin == 1 && focoCol == 0);
  guia_focar_id("c4"); assert(linhaCatDe(focoLin) >= 0 && linhaItem(focoLin, focoCol) == canal("GE TV"));

  // 6. ONLY UNDER "ALL": the source filters and the favorites are as before.
  filtroDefinir(0); assert(!gmNVis && nLinhas() == vN());
  filtroDefinir(G_FILTRO_FAV); assert(!gmNVis && nLinhas() == vN());
  filtroDefinir(G_FILTRO_TODAS); assert(gmNVis == 2);

  // 7. RENAME, then DELETE with two OKs; the focus on another row does not move, the channels stay.
  gmListaAbrir(0); fopCanal = canal("SporTV");
  tecla(SDLK_RIGHT, 500); assert(fopModo == FOP_MEU && gmLinhas() == 2);
  tecla(SDLK_RETURN, 500); assert(gmTecla == 2 && !strcmp(teclado_texto(), "Domingo"));
  nomear("Domenica"); assert(linhaDe("Domenica") == 1 && linhaDe("Domingo") < 0 && gmN[0] == 2);
  tecla(SDLK_RIGHT, 500); gmTeclado(2); nomear("Calcio e \xc3\xa8 tutto");
  assert(!strcmp(gmNome[0], "Domenica"));   // the name of another group is refused
  gmGrupo = 0; focoLin = nLinhas() - 1; l = linhaCatDe(focoLin);
  gmListaAbrir(0); tecla(SDLK_RIGHT, 500); tecla(SDLK_DOWN, 500);
  tecla(SDLK_RETURN, 500); assert(gmQ == 2 && gmCerteza);
  tecla(SDLK_UP, 500); assert(!gmCerteza); tecla(SDLK_DOWN, 500);
  tecla(SDLK_RETURN, 500); tecla(SDLK_RETURN, 500);
  assert(gmQ == 1 && nCanais == NC && !strcmp(gmNome[0], "Calcio e \xc3\xa8 tutto") && gmN[0] == 1);
  assert(linhaItem(1, 0) == canal("ESPN") && linhaCatDe(focoLin) == l && fopModo == FOP_MEUS);
  tecla(SDLK_RIGHT, 500); tecla(SDLK_DOWN, 500); tecla(SDLK_RETURN, 500); tecla(SDLK_RETURN, 500);
  assert(gmQ == 0 && nLinhas() == antes); igualAntes();
  tecla(SDLK_ESCAPE, 500); assert(!fopAberto && aberta);

  // 8. LIMITS: ten groups, 300 channels each, and a long name cut between characters.
  fopCanal = canal("Globo");
  for (int i = 0; i < 12; i++) { char n[16]; snprintf(n, sizeof n, "G%d", i); gmTeclado(1); nomear(n); }
  assert(gmQ == GM_MAX && gmLinhas() == GM_MAX);
  for (int i = 0; i < 400; i++) { char id[16]; snprintf(id, sizeof id, "x%d", i); gmGuardar(3, "k", id); }
  assert(gmConta(3) == GM_CANAIS);
  fopCanal = canal("Telecine"); gmListaAbrir(3); tecla(SDLK_RETURN, 500);
  assert(gmCheio && gmConta(3) == GM_CANAIS);
  { char longo[100]; int i; for (i = 0; i < 49; i++) memcpy(longo + 2 * i, "\xc3\xa8", 2); longo[98] = 0;
    gmGrupo = 0; gmTeclado(2); nomear(longo);
    assert(strlen(gmNome[0]) == 62); }
  // 9. ANOTHER PROFILE'S SESSION starts clean, and a damaged file does not break anything.
  dados_gravar(arq, "c1\tsolto\n#\t\n\tz\n#\tBom\nlixo\n"); gmZerar(); vistaMontar();
  assert(gmQ <= 2 && gmNVis == 0);
  // With the keyboard open: it closes too, or it would keep the keys of the other screens.
  fopCanal = canal("Globo"); gmTeclado(1); assert(teclado_aberto());
  guia_abrir_sessao(); assert(!gmQ && !gmLido && !gmTecla && !teclado_aberto());
  t = dados_ler(arq); free(t);
  puts("PASS: no groups = same guide; create, add, remove, rename, delete, save, filters, limits");
  return 0;
}
