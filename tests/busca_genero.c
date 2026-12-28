// Casa (2026-12-22): see tests/busca_genero.sh.
#include "descoberta.h"
#include "addons.h"
#include "detail.h"
#include "vertudo.h"
#include "generocat.h"
#include "js.h"

static int tN(void);
static const char *tBase(int i);
static const char *tNome(int i);
static int tAtivo(int i);
static unsigned tVersao(void);
static void tFiltro(const char *b, const char *t, const char *c, const char *g);
static int tE(const char *b, const char *t, const char *c, const char *g);
static int tVtN(void);
static int tVtItem(int i, CatItem *d);
static unsigned tRev(void);
static int tCarregando(void);
static int tFim(void);
static int tErro(void);
static void tMais(void);
static int tVtAberta(void);
#define addons_n tN
#define addons_base tBase
#define addons_nome tNome
#define addons_ativo tAtivo
#define addons_versao tVersao
#define desc_vertudo_filtro tFiltro
#define desc_vertudo_e tE
#define desc_vertudo_n tVtN
#define desc_vertudo_item tVtItem
#define desc_vertudo_revisao tRev
#define desc_vertudo_carregando tCarregando
#define desc_vertudo_fim tFim
#define desc_vertudo_erro tErro
#define desc_vertudo_mais tMais
#define vertudo_aberta tVtAberta
#include "../src/busca.c"
#include "dados.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

static int falhas;
#define OK(c) do { if (!(c)) { falhas++; printf("FAIL line %d: %s (painel %d foco %d/%d nFil %d genN %d)\n", \
  __LINE__, #c, painel, focoRes.fileira, focoRes.coluna, nFil, genN); } } while (0)

// --- the add-ons ---
static int ligado[2] = { 1, 1 };
static unsigned versao = 1;
static const char *const BASES[2] = { "http://cinemeta", "http://altro" };
static int tN(void) { return 2; }
static const char *tBase(int i) { return BASES[i]; }
static const char *tNome(int i) { return i ? "Altro" : "Cinemeta"; }
static int tAtivo(int i) { return ligado[i]; }
static unsigned tVersao(void) { return versao; }

// --- the reader ---
static char rB[64], rT[16], rC[96], rG[128];
static int rN, rTotal = 70, rCarrega, rErro, rFalha, rPedidos, rMais, vtAberta;
static unsigned rRev = 1;
static void tFiltro(const char *b, const char *t, const char *c, const char *g) {
  snprintf(rB, sizeof rB, "%s", b); snprintf(rT, sizeof rT, "%s", t);
  snprintf(rC, sizeof rC, "%s", c); snprintf(rG, sizeof rG, "%s", g ? g : "");
  rN = 0; rErro = 0; rCarrega = 1; rRev++; rPedidos++;
}
static int tE(const char *b, const char *t, const char *c, const char *g) {
  return !strcmp(rB, b) && !strcmp(rT, t) && !strcmp(rC, c) && !strcmp(rG, g);
}
static int tVtN(void) { return rN; }
static unsigned tRev(void) { return rRev; }
static int tCarregando(void) { return rCarrega; }
static int tFim(void) { return !rCarrega && !rErro && rN >= rTotal; }
static int tErro(void) { return rErro; }
static void tMais(void) { rMais++; rErro = 0; rCarrega = 1; }
static int tVtItem(int i, CatItem *d) {
  if (i < 0 || i >= rN) return 0;
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "tt9%06d", i);
  snprintf(d->tipo, sizeof d->tipo, "%s", rT);
  snprintf(d->titulo, sizeof d->titulo, "%s %d", rG[0] ? rG : "Titolo", i + 1);
  // Casa (2026-12-27): NUVIO_LOC = a folder of posters (0.jpg, 1.jpg, ...), for captures with real pictures.
  if (getenv("NUVIO_LOC")) snprintf(d->poster, sizeof d->poster, "%s/%d.jpg", getenv("NUVIO_LOC"), i % 18);
  snprintf(d->meta, sizeof d->meta, "%d", 2026 - i);
  return 1;
}
static void chega(void) {   // the page asked for arrives
  if (!rCarrega) return;
  rCarrega = 0;
  if (rFalha) { rErro = 1; return; }
  rN += 25; if (rN > rTotal) rN = rTotal;
  rRev++;
}
static int tVtAberta(void) { return vtAberta; }

static void publicar(const char *base, const char *m) {
  GencatLote *l = gencat_lote();
  for (const char *p = js_array(m, NULL, "catalogs"); p; p = js_prox(js_fim(p))) {
    char tipo[16] = "", id[96] = "", nome[200] = "";
    const char *f = js_fim(p);
    js_texto_raiz_em(p, f, "type", tipo, sizeof tipo);
    js_texto_raiz_em(p, f, "id", id, sizeof id);
    js_texto_raiz_em(p, f, "name", nome, sizeof nome);
    gencat_juntar(l, tipo, id, nome, p, f);
  }
  gencat_publicar(l, base);
}
#define GEN "\"Action\",\"Adventure\",\"Animation\",\"Comedy\",\"Crime\",\"Documentary\",\"Drama\",\"Family\",\"Fantasy\"," \
  "\"History\",\"Horror\",\"Mystery\",\"Romance\",\"Sci-Fi\",\"Thriller\",\"War\",\"Western\""

static GLuint fbo, fboTex;
static const char *pasta;
static int intero;   // Casa (2026-12-27): whole pixels only for a capture; the other frames are for the state of the page
static void quadro(void) {
  SDL_PumpEvents();
  txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, intero ? 1920 : 192, intero ? 1080 : 108);
  glClearColor(0.051f, 0.051f, 0.051f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  busca_desenhar(SDL_GetTicks());
}
static void quadros(int n) { while (n--) quadro(); }
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN; busca_evento(&e);
  e.type = SDL_KEYUP;   busca_evento(&e);
  quadro();
}
static void foto(const char *nome) {
  unsigned char *pix;
  SDL_Surface *s;
  char c[600];
  if (!pasta || !pasta[0]) return;
  for (int i = 0; i < 40; i++) { quadro(); SDL_Delay(12); }
  intero = 1; quadros(4); intero = 0;
  pix = malloc(1920 * 1080 * 4);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < 1080; y++) {
    unsigned char *d = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(d, pix + (1079 - y) * 1920 * 4, 1920 * 4);
    for (int x = 0; x < 1920; x++) d[x * 4 + 3] = 255;
  }
  snprintf(c, sizeof c, "%s/%s.png", pasta, nome);
  IMG_SavePNG(s, c);
  SDL_FreeSurface(s); free(pix);
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  int cols, p0;
  pasta = argc > 1 ? argv[1] : "";
  if (!dir || !*dir) return 2;
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)) return 2;
  IMG_Init(IMG_INIT_PNG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  { SDL_Window *w = SDL_CreateWindow("busca_genero", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!w || !SDL_GL_CreateContext(w)) { printf("no GL: %s\n", SDL_GetError()); return 2; } }
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  tex_iniciar(32);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir);
  ajustes_dir(dir);   // before there is a file: the values of a new install
  { char c[700];   // the language of the captures (idiomacod.h)
    FILE *f;
    const char *li = getenv("NUVIO_SHOT_IDIOMA");
    snprintf(c, sizeof c, "%s/ajustes.txt", dir);
    if (li && (f = fopen(c, "w"))) { fprintf(f, "idioma %s\n", li); fclose(f); ajustes_dir(dir); assert(ajustes_idioma() == atoi(li)); } }   // ajustes_dir reads the file, not ajustes_iniciar
  ajustes_iniciar();
  { CatItem base;
    memset(&base, 0, sizeof base);
    strcpy(base.imdb, "tt0000555"); strcpy(base.titulo, "Unrelated"); strcpy(base.tipo, "movie");
    cat_definir_tudo(&base, 1, NULL, 0); cat_quadro(); }

  // 1. No add-on with genres: the page is as it was.
  busca_iniciar(); quadros(3);
  OK(!genVisivel() && painel == 0);
  // 2. The manifests arrive: the pills show up, the focus stays on the keyboard.
  publicar(BASES[0],
    "{\"catalogs\":[{\"type\":\"movie\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[" GEN "]},{\"name\":\"skip\"}]},"
    "{\"type\":\"movie\",\"id\":\"year\",\"name\":\"New\",\"extra\":[{\"name\":\"genre\",\"isRequired\":true,\"options\":[\"2026\",\"2025\",\"2024\"]}]},"
    "{\"type\":\"series\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[" GEN "]}]}]}");
  publicar(BASES[1], "{\"catalogs\":[{\"type\":\"movie\",\"id\":\"pop\",\"name\":\"Popular\",\"genres\":[\"Horror\",\"Drama\"]}]}");
  quadros(3);
  OK(genVisivel() && painel == 0 && !genAtivo && rPedidos == 0);
  OK(genVista.n[GENCAT_FILMES] == 3 && genVista.n[GENCAT_SERIES] == 1);
  foto("1-apertura");
  // 3. Onto the pills and across them.
  genEntrar(BU_RES_X); quadro();
  OK(painel == 3 && genFoco == BU_G_TIPO);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  OK(genFoco == BU_G_GENERO);
  // 4. The menu: Back closes it alone; OK chooses.
  tecla(SDLK_RETURN);
  OK(genAberto && genMenu == BU_G_GENERO && genCur == 0 && genMenuN(genMenu) == 18);
  OK(genVoltar() && !genAberto && painel == 3);
  tecla(SDLK_RETURN);
  for (int i = 0; i < 14; i++) tecla(SDLK_DOWN);
  OK(genCur == 14 && !strcmp(genValor(genItem(), genCur), "Sci-Fi"));
  foto("2-menu");
  tecla(SDLK_RETURN);
  OK(!genAberto && genAtivo && painel == 3 && rPedidos == 1);
  OK(!strcmp(rG, "Sci-Fi") && !strcmp(rC, "top") && !strcmp(rT, "movie"));
  quadros(3);
  OK(nFil == 0 && painel == 3);
  foto("3-carica");
  // 5. The first page.
  chega(); quadros(3);
  cols = buGradeCols();
  OK(genN == 25 && nFil == (25 + cols - 1) / cols && fil[0].grade && fil[0].itens[0] == -2);
  OK(!strcmp(buItem(fil[1].itens[0])->imdb, genItens[cols].imdb));
  tecla(SDLK_DOWN);
  OK(painel == 1 && focoRes.fileira == 0 && focoRes.coluna > 0);
  foto("4-griglia");
  // 6. Going down asks for the next page; it arrives under the focus, which does not move.
  for (int i = 0; i < 40 && focoRes.fileira < nFil - 1; i++) tecla(SDLK_DOWN);
  OK(rCarrega);
  p0 = focoRes.fileira;
  { int c0 = focoRes.coluna;
    chega(); quadros(3);
    OK(genN == 50 && painel == 1 && focoRes.fileira == p0 && focoRes.coluna == c0); }
  for (int i = 0; i < 30; i++) { tecla(SDLK_DOWN); chega(); quadros(2); }
  OK(genN == 70 && tFim() && focoRes.fileira == nFil - 1 && focoRes.coluna < fil[nFil - 1].n);
  { int m = rMais; quadros(20); OK(rMais == m); }
  foto("5-fondo");
  // 7. OK opens the title: only now it enters the catalog, and the index is the right one.
  { int idx = -1, antes = cat_n();
    const char *id = genItens[(nFil - 1) * cols + focoRes.coluna].imdb;
    tecla(SDLK_RETURN);
    OK(busca_pediu_abrir(&idx) && idx >= 0 && cat_n() == antes + 1);
    if (idx >= 0) OK(!strcmp(cat_item(idx)->imdb, id)); }
  // 8. "See all" on top takes the reader: the page underneath leaves it alone, and asks again when it closes.
  { int l = focoRes.fileira, c = focoRes.coluna, ped;
    vtAberta = 1; tFiltro("http://x", "movie", "y", ""); ped = rPedidos;
    quadros(10);
    OK(rPedidos == ped && !strcmp(rB, "http://x"));
    chega(); quadros(3);
    OK(genN == 70);
    vtAberta = 0; quadros(2);
    OK(rPedidos == ped + 1 && !strcmp(rG, "Sci-Fi") && genN == 70);
    for (int i = 0; i < 12; i++) { chega(); quadros(2); OK(nFil > 0 && focoRes.fileira == l && focoRes.coluna == c); }
    OK(genN == 70 && genMeu() && rN == 70); }
  // 9. Back: grid, pills, start page. Never out of the page on the way.
  OK(genVoltar() && painel == 3 && genAtivo);
  OK(genVoltar() && painel == 3 && !genAtivo && !genItens);
  OK(!genVoltar());
  quadros(3);
  // 10. Another catalog keeps the genre if it has it, or takes its first row; one that wants a genre offers no "every genre".
  genFoco = BU_G_CAT; tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  OK(!strcmp(rC, "pop") && !strcmp(rG, "") && !strcmp(genItem()->nome, "Popular \xc2\xb7 Altro"));
  genFoco = BU_G_CAT; tecla(SDLK_RETURN); tecla(SDLK_UP); tecla(SDLK_RETURN);
  OK(!strcmp(rC, "year") && !strcmp(rG, "2026") && genMenuN(BU_G_GENERO) == 3);
  // 11. An error: the pill to try again, and Back from it.
  rFalha = 1; chega(); quadros(3);
  OK(genErroNaTela() && painel == 3);
  tecla(SDLK_DOWN);
  OK(painel == 4);
  foto("6-errore");
  OK(genVoltar() && painel == 3);
  tecla(SDLK_DOWN);
  rFalha = 0; tecla(SDLK_RETURN);
  OK(rCarrega);
  chega(); quadros(3);
  OK(nFil > 0 && painel == 3);
  // 12. An empty list.
  rTotal = 0; genFoco = BU_G_GENERO; tecla(SDLK_RETURN); tecla(SDLK_DOWN); tecla(SDLK_RETURN); chega(); quadros(3);
  OK(nFil == 0 && tFim());
  tecla(SDLK_DOWN);
  OK(painel == 3);
  foto("7-vuota");
  rTotal = 70;
  // 13. Typing leaves the genre for the search; the emptied field gives the grid back.
  genFoco = BU_G_GENERO; tecla(SDLK_RETURN); tecla(SDLK_UP); tecla(SDLK_RETURN); chega(); quadros(3);
  OK(genN == 25);
  busca_definir_consulta("unre"); quadros(5);
  OK(!sugestao && !genVisivel() && painel != 3 && (nFil == 0 || fil[0].itens[0] > -2));
  { int ped = rPedidos; versao++; quadros(5); OK(rPedidos == ped); }
  foto("8-ricerca");
  busca_definir_consulta(""); quadros(5);
  OK(sugestao && genVisivel() && genAtivo && nFil > 0 && fil[0].itens[0] == -2);
  // 14. The add-on switched off with its list on screen: the page goes back to its start.
  genEntrar(BU_RES_X); ligado[0] = 0; versao++; quadros(3);
  OK(!genAtivo && genVista.n[GENCAT_FILMES] == 1 && painel == 3);
  ligado[1] = 0; versao++; quadros(3);
  OK(!genVisivel() && painel == 0);
  puts(falhas ? "busca_genero: FAIL" : "busca_genero: PASS");
  fflush(stdout);
  _Exit(falhas != 0);
}
