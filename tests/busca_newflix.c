// Casa (2026-12-29): the Search page of the Newflix style, see tests/busca_newflix.sh. Keys, list, genres, answers that arrive
// one after the other, and the captures of each state. No network: the add-ons are the test's own.
#include "catalogo.h"
#include "descoberta.h"
#include "spotpessoa.h"
#include "addons.h"
#include "detail.h"
#include "vertudo.h"
#include "generocat.h"
#include "js.h"
static void tBuscar(const char *t);
static int tAlvos(void);
static int tAlvoN(int a, const char *t);
static int tAlvoItem(int a, int i, CatItem *d);
static const char *tAlvoNome(int a);
static int tZero(int a);
static int tBase0(const char *b);
static int tBuscando(void);
static int tMontando(void);
static int tN(const char *t);
static int tChegou(const char *t);
static int tPend(const char *t);
static int tPn(const char *t);
static unsigned tPger(void);
static int tPitem(const char *t, int i, SpotPessoa *p);
static int tAN(void);
static const char *tABase(int i);
static const char *tANome(int i);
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
#define desc_buscar tBuscar
#define desc_busca_n_alvos tAlvos
#define desc_busca_alvo_n tAlvoN
#define desc_busca_alvo_item tAlvoItem
#define desc_busca_alvo_titulo tAlvoNome
#define desc_busca_alvo_addon tAlvoNome
#define desc_busca_alvo_nuvio tZero
#define desc_busca_base_oculta tBase0
#define desc_buscando tBuscando
#define desc_montando tMontando
#define desc_busca_n tN
#define desc_busca_chegou tChegou
#define spotpessoa_pendente tPend
#define spotpessoa_n tPn
#define spotpessoa_geracao tPger
#define spotpessoa_item tPitem
#define addons_n tAN
#define addons_base tABase
#define addons_nome tANome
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
#include "../src/busca.c"
#include "dados.h"
#include "ilha.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

static int falhas;
#define OK(vero) do { if (!(vero)) { falhas++; printf("FAIL line %d: %s (painel %d tasto %d/%d lista %d/%d foco %d/%d nFil %d)\n", \
  __LINE__, #vero, painel, nb.r, nb.c, nb.l, nb.n, focoRes.fileira, focoRes.coluna, nFil); } } while (0)

// --- the titles: the pictures of deploy/app/art/poster, under invented names ---
static const char *const NOMI[] = { "Dune", "Dune: Part Two", "Dunkirk", "Dungeon Meshi", "The Dunes", "Duncan", "Dunes", "Dune Drifter",
  "Woman in the Dunes", "Jodorowsky's Dune", "Dune World", "Dune Dreams", "Dune Surfer", "Dunechka", "Planet Dune", "Dunwich", "Dun", "Dunia" };
#define NT ((int)(sizeof NOMI / sizeof *NOMI))
static char termo[96];
static int pronti, nPers, persPronte, monta;
static void titolo(CatItem *d, const char *pref, int k, const char *nome, const char *tipo) {
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "%s%04d", pref, k);
  snprintf(d->tipo, sizeof d->tipo, "%s", tipo);
  snprintf(d->titulo, sizeof d->titulo, "%s", nome);
  snprintf(d->meta, sizeof d->meta, "%d", 2026 - k);
  snprintf(d->poster, sizeof d->poster, "deploy/app/art/poster/%02d.jpg", (k * 7 + (int)pref[3]) % 40);
}
static void tBuscar(const char *t) { snprintf(termo, sizeof termo, "%s", t); }
static int tAlvos(void) { return 2; }
static int tAlvoN(int a, const char *t) { return strcmp(t, termo) || !pronti || !strcmp(t, "zzz") ? 0 : a ? (pronti > 1 ? NT / 2 : 0) : NT - NT / 2; }
static int tAlvoItem(int a, int i, CatItem *d) {   // the exact title comes from the second add-on, the slow one
  const int k = a ? i : NT / 2 + i;
  titolo(d, "tt5", k, NOMI[k], "movie");
  return 1;
}
static const char *tAlvoNome(int a) { return a ? "Altro" : "Cinemeta"; }
static int tZero(int a) { (void)a; return 0; }
static int tBase0(const char *b) { (void)b; return 0; }
static int tBuscando(void) { return termo[0] && pronti < 2; }
static int tMontando(void) { return monta; }
static int tN(const char *t) { return tAlvoN(0, t) + tAlvoN(1, t); }
static int tChegou(const char *t) { return pronti > 0 && !strcmp(t, termo); }
static int tPend(const char *t) { (void)t; return termo[0] && !persPronte; }
static int tPn(const char *t) { (void)t; return persPronte ? nPers : -1; }
static unsigned tPger(void) { return 1u + (unsigned)persPronte; }
static int tPitem(const char *t, int i, SpotPessoa *p) {
  static const char *const N[] = { "Griffin Dunne", "Kirsten Dunst" };
  (void)t;
  memset(p, 0, sizeof *p);
  if (i >= nPers || i > 1) return 0;
  p->tmdb = 100 + i; p->tituloTmdb = 1;
  snprintf(p->nome, sizeof p->nome, "%s", N[i]);
  snprintf(p->tituloTipo, sizeof p->tituloTipo, "movie");
  return 1;
}
static int tAN(void) { return 1; }
static const char *tABase(int i) { (void)i; return "http://cinemeta"; }
static const char *tANome(int i) { (void)i; return "Cinemeta"; }
static int tAtivo(int i) { (void)i; return 1; }
static unsigned tVersao(void) { return 1; }
static char rT[16], rG[128];
static int rN, rCarrega, rErro, rFalha, rPedidos;
static unsigned rRev = 1;
static void tFiltro(const char *b, const char *t, const char *c, const char *g) {
  (void)b; (void)c;
  snprintf(rT, sizeof rT, "%s", t); snprintf(rG, sizeof rG, "%s", g ? g : "");
  rN = 0; rErro = 0; rCarrega = 1; rRev++; rPedidos++;
}
static int tE(const char *b, const char *t, const char *c, const char *g) { (void)b; (void)c; return !strcmp(rT, t) && !strcmp(rG, g); }
static int tVtN(void) { return rN; }
static unsigned tRev(void) { return rRev; }
static int tCarregando(void) { return rCarrega; }
static int tFim(void) { return !rCarrega && !rErro && rN >= 70; }
static int tErro(void) { return rErro; }
static void tMais(void) { rErro = 0; rCarrega = 1; }
static int tVtItem(int i, CatItem *d) {
  char n[160];
  if (i < 0 || i >= rN) return 0;
  snprintf(n, sizeof n, "%s %d", rG, i + 1);
  titolo(d, "tt9", i, n, rT);
  return 1;
}
static void chega(void) {
  if (!rCarrega) return;
  rCarrega = 0;
  if (rFalha) { rErro = 1; return; }
  rN += 25; if (rN > 70) rN = 70;
  rRev++;
}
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
static const char *pasta = "";
static int intero;
static void quadro(void) {
  SDL_PumpEvents();
  txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, intero ? 1920 : 192, intero ? 1080 : 108);
  glClearColor(0.051f, 0.051f, 0.051f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  busca_desenhar(SDL_GetTicks());
  if (intero) {
    menu_definir_destino(MENU_BUSCAR); menu_atualizar(1.0f / 60.0f, SDL_GetTicks()); menu_desenhar(SDL_GetTicks());
    ilha_relogio_visivel(1); ilha_posicionar(1); ilha_desenhar(SDL_GetTicks());
  }
}
static void quadros(int n) { while (n--) quadro(); }
static void passa(Uint32 ms) { const Uint32 t0 = SDL_GetTicks(); do { quadro(); SDL_Delay(6); } while (SDL_GetTicks() - t0 < ms); }
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN; busca_evento(&e);
  e.type = SDL_KEYUP;   busca_evento(&e);
  quadro();
}
static void scrivi(const char *t) { for (; *t; t++) tecla((SDL_Keycode)*t); }
static void foto(const char *nome) {
  unsigned char *pix;
  SDL_Surface *s;
  char c[600];
  if (!pasta[0]) return;
  for (int i = 0; i < 40; i++) { quadro(); SDL_Delay(12); }
  intero = 1; quadros(6); intero = 0;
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
  { SDL_Window *w = SDL_CreateWindow("busca_newflix", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!w || !SDL_GL_CreateContext(w)) { printf("no GL: %s\n", SDL_GetError()); return 2; } }
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir);
  { char c[700];
    FILE *f;
    snprintf(c, sizeof c, "%s/ajustes.txt", dir);
    if (!(f = fopen(c, "w"))) return 2;
    fprintf(f, "idioma %s\nhomeLayoutLocal 6\n%s\n", getenv("NUVIO_SHOT_IDIOMA") ? getenv("NUVIO_SHOT_IDIOMA") : "8", getenv("AJ") ? getenv("AJ") : ""); fclose(f); }
  ajustes_dir(dir);
  ajustes_iniciar();
  gfx_escala_txt_definir(ajustes_escala_texto());
  OK(ajustes_home_newflix() && ajustes_busca_grade() && !ajustes_busca_estilo());
  { static CatItem v[40];
    CatFileira fl[3];
    memset(fl, 0, sizeof fl);
    for (int i = 0; i < 40; i++) { char n[40]; snprintf(n, sizeof n, "Casa %d", i); titolo(&v[i], i < 20 ? "tt1" : "tt2", i, n, i < 20 ? "movie" : "series"); }
    snprintf(fl[0].chave, sizeof fl[0].chave, "a"); snprintf(fl[0].titulo, sizeof fl[0].titulo, "Film"); strcpy(fl[0].tipo, "movie"); fl[0].n = 10;
    snprintf(fl[1].chave, sizeof fl[1].chave, "b"); snprintf(fl[1].titulo, sizeof fl[1].titulo, "Serie"); strcpy(fl[1].tipo, "series"); fl[1].ini = 20; fl[1].n = 9;
    cat_definir_tudo(v, 40, fl, 2); cat_quadro(); }
  buscasrec_limpar();

  // 1. Before anything is written: whole lines only, the focus on the first letter, the pages of the home in order.
  monta = 1;
  busca_iniciar(); quadros(3);
  OK(painel == 0 && nb.r == 1 && nb.c == 0 && nFil == 4 && fil[3].n == 4 && nb.n == 0);
  publicar("http://cinemeta",
    "{\"catalogs\":[{\"type\":\"movie\",\"id\":\"year\",\"name\":\"New\",\"extra\":[{\"name\":\"genre\",\"isRequired\":true,\"options\":[\"2026\",\"2025\",\"2024\"]}]},"
    "{\"type\":\"movie\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[" GEN "]},{\"name\":\"skip\"}]},"
    "{\"type\":\"series\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[" GEN "]}]}]}");
  quadros(3); monta = 0;
  OK(nb.n == 34 && nb.v[0].tipo == NB_GEN && nb.v[17].serie == 1);
  foto("1-vuota");
  // 2. The keys: the edges, the wide keys and back to the same column.
  tecla(SDLK_LEFT); OK(painel == 0 && nb.c == 0);
  for (int i = 0; i < 4; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_UP); OK(nb.r == 0 && nb.c == 1);
  tecla(SDLK_DOWN); OK(nb.r == 1 && nb.c == 4);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); OK(painel == 1 && focoRes.coluna == 0);
  tecla(SDLK_LEFT); OK(painel == 0 && nb.c == 5);
  for (int i = 0; i < 6; i++) tecla(SDLK_DOWN);
  OK(painel == 2 && nb.l == 0);
  // 3. A genre: the grid is another, Right waits for it, Back gives the page back.
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  foto("2-elenco");
  tecla(SDLK_RETURN);
  OK(genAtivo && rPedidos == 1 && !strcmp(rG, "Comedy") && !strcmp(rT, "movie") && painel == 2);
  tecla(SDLK_RIGHT); OK(painel == 2 && nb.vai);
  chega(); quadros(4);
  OK(painel == 1 && nFil == 7 && fil[6].n == 1);
  foto("3-genere");
  for (int i = 0; i < 4; i++) tecla(SDLK_DOWN);
  OK(rCarrega);
  chega(); quadros(3);
  OK(nFil == 13 && focoRes.fileira == 4);
  tecla(SDLK_ESCAPE); OK(painel == 2 && genAtivo);
  for (int i = 0; i < 20; i++) tecla(SDLK_DOWN);
  OK(nb.l == 23 && nb.v[23].serie);
  passa(700);
  foto("4-elenco-serie");
  rFalha = 1; tecla(SDLK_RETURN); chega(); quadros(3);
  OK(genErroNaTela());
  rFalha = 0; tecla(SDLK_RETURN); chega(); quadros(3);
  OK(nFil > 0 && !strcmp(rT, "series"));
  tecla(SDLK_ESCAPE); OK(!genAtivo && painel == 2 && nFil == 4);
  tecla(SDLK_ESCAPE); OK(painel == 0 && !busca_quer_sair());
  // 4. Writing: skeleton until the first place is decided, then nothing seen moves; the exact title takes the first place.
  nPers = 2; persPronte = 0; pronti = 0;
  scrivi("dune");
  passa(400);
  OK(!strcmp(termo, "dune") && nFil == 0 && buAttende());
  foto("5-attesa");
  buPrima = 0;
  pronti = 1; quadros(4);
  OK(nFil == 0);
  passa(1300);
  OK(nFil > 0);
  { unsigned prima[8];
    for (int k = 0; k < 8; k++) prima[k] = buSegno(cat_item(fil[k / 4].itens[k % 4]));
    pronti = 2; persPronte = 1; passa(400);
    OK(nFil == 5);
    for (int k = 0; k < 8; k++) OK(prima[k] == buSegno(cat_item(fil[k / 4].itens[k % 4]))); }
  OK(nb.n >= 6 && nb.v[0].tipo == NB_TITULO && nb.v[nb.n - 1].tipo == NB_PESSOA);
  // Again, with everybody answering at once: the exact title is the first.
  for (int i = 0; i < 4; i++) tecla(SDLK_BACKSPACE);
  OK(sugestao && nb.v[0].tipo == NB_REC + NB_GEN);
  scrivi("dune"); passa(500);
  OK(nFil == 5 && !strcmp(cat_item(fil[0].itens[0])->titulo, "Dune"));
  nb.r = 1; nb.c = 5; tecla(SDLK_RIGHT);
  OK(painel == 1 && buscasrec_n() == 1);
  foto("6-risultati");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT);
  OK(focoRes.fileira == 3 && focoRes.coluna == 1);
  passa(900);
  OK(scrollY == 3.0f * NB_DY);
  foto("7-giu");
  tecla(SDLK_RETURN);
  { int i = -1; OK(busca_pediu_abrir(&i) && i == fil[3].itens[1]); }
  // 5. The list while writing: a title becomes the text, a person opens the filmography.
  tecla(SDLK_ESCAPE); OK(painel == 0);
  nb.r = kbFil; tecla(SDLK_DOWN); tecla(SDLK_DOWN); OK(painel == 2 && nb.l == 1);
  { char t[128]; snprintf(t, sizeof t, "%s", nb.v[1].nome);
    tecla(SDLK_RETURN); passa(300);
    OK(!strcmp(consulta, t) && painel == 1); }
  tecla(SDLK_ESCAPE); painel = 2; nb.l = nb.n - 1; OK(nb.v[nb.l].tipo == NB_PESSOA);
  tecla(SDLK_RETURN); { SpotPedido p; OK(busca_pediu_pessoa(&p) && p.tipo == SPOT_PESSOA && p.nome[0]); }
  // 6. Nothing found; then the page opened again has the recent searches at the top of the list, and holding OK takes one off.
  painel = 0; campoDefinir("zzz", 1); refiltrarJa(); passa(400);
  OK(nFil == 0 && !buAttende());
  foto("8-niente");
  busca_iniciar(); quadros(3);
  OK(nb.v[0].tipo == NB_REC && nFil == 4);
  foto("9-recenti");
  { const int n = buscasrec_n(); painel = 2; nb.l = 0; nbListaLongo(); quadro(); OK(buscasrec_n() == n - 1 && painel == 2); }
  // 7. Up from the keys and from the posters asks for the bar.
  painel = 0; nb.r = 0; nb.c = 0; tecla(SDLK_UP); OK(busca_quer_sair());
  painel = 1; focoRes.fileira = 0; tecla(SDLK_UP); OK(busca_quer_sair() || campoFoco);
  busca_encerrar();
  printf(falhas ? "%d FAILED\n" : "ok\n", falhas);
  return falhas != 0;
}
