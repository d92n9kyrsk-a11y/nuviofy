// Casa (2026-12-27): FAST AND WITHOUT MOVING. The first answer is on screen at once; every later one fills the places still empty
// and nothing that has been seen changes place. The best result is decided by a title equal to the text or one second after the
// first answer, and stays. The people come after the titles, when every source has answered, or before them when the text is the name of
// a person; once seen they do not move either. Run in both layouts.
// SEARCH (#368): network debounce, rows of the previous term without flicker and ONE
// cat_acrescentar_lote per refilter. busca.c is compiled with the discovery/catalogue
// symbols redirected (-D...=teste_...) to these stubs.
#include "busca.h"
#include "spotpessoa.h"
#include "catalogo.h"
#include "dados.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int busca_teste_itens(void);
int busca_teste_id(int k, char *dst, int cap);
int busca_teste_visti(void);
int busca_teste_persone(void);

// --- stubs -------------------------------------------------------------------
#define NALVOS 4
static int  nBuscar, nLote;
static char ultimoTermo[96];
static char termoResp[96];     // termo da "resposta" simulada
static int  respondeu[NALVOS]; // which targets have already answered for termoResp
static int  nPorAlvo = 3;
static int  soloUno;           // 1 = only the target 1 finds something
static int  esatto = -1;       // the target whose second title is equal to the text
static int  diversi;           // 1 = the titles do not look like the text
static int  personeN, personeFinite;
static unsigned personeGen;

void teste_desc_buscar(const char *t) {
  if (!strcmp(t, ultimoTermo)) return;   // like the real one: the same term does not redo the request
  nBuscar++; snprintf(ultimoTermo, sizeof ultimoTermo, "%s", t);
}
int teste_desc_busca_n_alvos(void) { return NALVOS; }
int teste_desc_busca_alvo_n(int a, const char *t) {
  if (soloUno && a != 1) return 0;
  return (a >= 0 && a < NALVOS && respondeu[a] && !strcmp(t, termoResp)) ? nPorAlvo : 0;
}
int teste_desc_busca_alvo_item(int a, int i, CatItem *d) {
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "tt9%d%d%s", a, i, termoResp);
  for (char *q = d->imdb; *q; q++) if (*q == ' ') *q = '_';
  if (a == esatto && i == 1) snprintf(d->titulo, sizeof d->titulo, "%s", termoResp);
  else snprintf(d->titulo, sizeof d->titulo, "%s Zzz %d %d", diversi ? "Altro" : termoResp, a, i);
  snprintf(d->tipo, sizeof d->tipo, "movie");
  return 1;
}
const char *teste_desc_busca_alvo_titulo(int a) { (void)a; return "Filmes"; }
const char *teste_desc_busca_alvo_addon(int a) { (void)a; return "Addon"; }
int teste_desc_busca_alvo_nuvio(int a) { (void)a; return 0; }
// Somebody is still answering: the request is out and not every target has answered for it.
int teste_desc_buscando(void) {
  int a;
  if (!ultimoTermo[0]) return 0;
  if (strcmp(ultimoTermo, termoResp)) return 1;
  for (a = 0; a < NALVOS; a++) if (!respondeu[a]) return 1;
  return 0;
}
int teste_desc_busca_n_fontes(void) { return 2; }
int teste_desc_busca_base_oculta(const char *b) { (void)b; return 0; }
int teste_desc_busca_n(const char *t) {
  int a, s = 0;
  for (a = 0; a < NALVOS; a++) s += teste_desc_busca_alvo_n(a, t);
  return s;
}
int teste_desc_busca_chegou(const char *t) {
  int a;
  if (strcmp(t, termoResp)) return 0;
  for (a = 0; a < NALVOS; a++) if (respondeu[a]) return 1;
  return 0;
}
// The people of TMDB.
int  teste_spotpessoa_pendente(const char *t) { (void)t; return ultimoTermo[0] && !personeFinite; }
int  teste_spotpessoa_n(const char *t) { (void)t; return personeFinite ? personeN : -1; }
unsigned teste_spotpessoa_geracao(void) { return personeGen; }
int  teste_spotpessoa_item(const char *t, int i, SpotPessoa *p) {
  (void)t;
  memset(p, 0, sizeof *p);
  p->tmdb = 100 + i; p->tituloTmdb = 1;
  snprintf(p->nome, sizeof p->nome, "Persona %d", i);
  snprintf(p->tituloTipo, sizeof p->tituloTipo, "movie");
  return i < personeN;
}
int cat_acrescentar_lote(const CatItem *v, int qtd, int *saidaIdx);
int teste_cat_lote(const CatItem *v, int qtd, int *saidaIdx) {
  nLote++;
  return cat_acrescentar_lote(v, qtd, saidaIdx);
}

// --- ajudantes ---------------------------------------------------------------
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  busca_evento(&e);
}
// Casa (2026-12-27): the clock is the test's own: one frame is 16 ms, whatever the machine needs to draw it (400 ms in the container).
static Uint32 orologio = 1000;
Uint32 teste_ticks(void) { return orologio; }
static void quadro(void) {
  SDL_PumpEvents();
  orologio += 16;
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro();
  busca_atualizar(1.0f / 60.0f, orologio);
  glViewport(0, 0, 192, 108);   // Casa (2026-12-27): nobody looks at the pixels here, and a whole frame costs 600 ms in the container
  busca_desenhar(orologio);   // Casa (2026-12-27): a row counts as seen when it has been drawn on screen
}
static void espera(Uint32 ms) {
  const Uint32 t0 = orologio;
  while (orologio - t0 < ms) quadro();
}

// What has been seen, and where: noted before an answer, checked after it.
static char visti[64][24];
static int  nVisti;
static void nota(void) {
  nVisti = busca_teste_visti();
  assert(nVisti <= 64);
  for (int k = 0; k < nVisti; k++) assert(busca_teste_id(k, visti[k], sizeof visti[k]));
}
static void fermi(const char *quando) {
  char id[24];
  printf("%s: %d titoli gia' visti\n", quando, nVisti);
  for (int k = 0; k < nVisti; k++) {
    assert(busca_teste_id(k, id, sizeof id));
    if (strcmp(id, visti[k])) { printf("  posto %d: era %s, adesso %s\n", k, visti[k], id); abort(); }
  }
  assert(busca_teste_visti() >= nVisti);
}

int main(void) {
  char id[24], migliore[24];
  int persone;
  const char *dir = getenv("NUVIO_DADOS");
  SDL_Window *janela;
  SDL_GLContext gl;
  CatItem base;
  const char *m = "matrix";
  int i;
  setvbuf(stdout, NULL, _IONBF, 0);
  if (!dir || !*dir) return 2;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP   // Casa (2026-12-22): the shaders are GLES2 there
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  janela = SDL_CreateWindow("busca debounce", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela);
  gl = SDL_GL_CreateContext(janela);
  assert(gl);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  ajustes_dir(dir);   // before there is a file: the values of a new install
  { char cam[600];   // the layout under test
    FILE *f;
    snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
    f = fopen(cam, "w");
    assert(f);
    fprintf(f, "buscaEstiloLocal %s\n", getenv("NUVIO_ESTILO") ? getenv("NUVIO_ESTILO") : "0");
    fclose(f); }
  ajustes_dir(dir);   // this is what reads the file, not ajustes_iniciar: until 28/12/2026 both runs tried the unified layout
  ajustes_iniciar();
  assert(ajustes_busca_estilo() == atoi(getenv("NUVIO_ESTILO") ? getenv("NUVIO_ESTILO") : "0"));
  printf("--- disposizione %s\n", ajustes_busca_estilo() ? "unificata" : "classica");
  memset(&base, 0, sizeof base);
  snprintf(base.imdb, sizeof base.imdb, "tt0000001");
  snprintf(base.titulo, sizeof base.titulo, "Base");
  snprintf(base.tipo, sizeof base.tipo, "movie");
  cat_definir(&base, 1);
  busca_iniciar();
  quadro();

  // 1) "matrix" digitado depressa (6 teclas, bem dentro de 300 ms): UM pedido.
  for (i = 0; m[i]; i++) tecla(SDLK_a + (m[i] - 'a'));
  assert(!strcmp(busca_consulta(), "matrix"));
  for (i = 0; i < 5; i++) quadro();
  printf("apos teclas: desc_buscar=%d (esperado 0 dentro do debounce)\n", nBuscar);
  assert(nBuscar == 0);
  espera(380);
  printf("apos assentar: desc_buscar=%d termo=%s\n", nBuscar, ultimoTermo);
  assert(nBuscar == 1 && !strcmp(ultimoTermo, "matrix"));

  // The page is all skeleton: no answer yet.
  assert(busca_teste_itens() == 0 && busca_teste_persone() < 0);

  // The first target answers: its titles are there at once, except the one that may become the best result.
  snprintf(termoResp, sizeof termoResp, "matrix");
  nLote = 0;
  respondeu[2] = 1; espera(250);
  printf("prima risposta: itens=%d lotti=%d\n", busca_teste_itens(), nLote);
  assert(busca_teste_itens() == nPorAlvo - 1 && nLote == 1);
  assert(!busca_teste_id(-1, id, sizeof id));
  assert(busca_teste_persone() < 0 && busca_teste_visti() == nPorAlvo - 1);   // more titles may come: the people have no place yet
  nota();
  // One second later the best result takes its place, and nothing else changes.
  espera(1100);
  assert(busca_teste_id(-1, id, sizeof id) && busca_teste_itens() == nPorAlvo);
  snprintf(migliore, sizeof migliore, "%s", id);
  fermi("migliore deciso");

  // 3) the other three answer in the SAME frame: ONE cat_acrescentar_lote, and they go after what is there. One of them is equal to
  // the text: too late for the place of the best result.
  esatto = 1;
  for (i = 0; i < NALVOS; i++) respondeu[i] = 1;
  nLote = 0;
  nota();
  espera(250);
  printf("respostas de %d alvos: cat_acrescentar_lote=%d itens=%d\n", NALVOS, nLote, busca_teste_itens());
  assert(nLote == 1 && busca_teste_itens() == NALVOS * nPorAlvo);
  fermi("le altre insieme");
  assert(busca_teste_id(-1, id, sizeof id) && !strcmp(id, migliore));
  // The people: nobody is found, and nothing moves.
  assert(busca_teste_persone() < 0);
  personeFinite = 1; personeGen++;
  espera(250);
  assert(busca_teste_persone() < 0);
  fermi("nessuna persona");
  esatto = -1;

  // 2) types one more letter: the rows of the previous term stay while the person is typing; the request leaves and they go.
  tecla(SDLK_s);
  for (i = 0; i < 3; i++) quadro();
  printf("novo termo sem resposta: itens=%d (esperado %d)\n", busca_teste_itens(), NALVOS * nPorAlvo);
  assert(busca_teste_itens() == NALVOS * nPorAlvo);
  personeFinite = 0;
  espera(380);   // the request goes out; still no answer
  assert(nBuscar == 2 && !strcmp(ultimoTermo, "matrixs"));
  assert(busca_teste_itens() == 0);
  // The people answer first, then the targets one by one from the last: each one is seen at once and moves nothing. The title equal
  // to the text is the best result without waiting.
  for (i = 0; i < NALVOS; i++) respondeu[i] = 0;
  snprintf(termoResp, sizeof termoResp, "matrixs");
  personeN = 2; personeFinite = 1; personeGen++;
  espera(250);
  assert(busca_teste_persone() < 0 && busca_teste_itens() == 0);
  esatto = 3;
  for (i = NALVOS - 1; i >= 0; i--) {
    nota();
    respondeu[i] = 1; espera(250);
    printf("risponde %d: itens=%d\n", i, busca_teste_itens());
    assert(busca_teste_itens() == (NALVOS - i) * nPorAlvo);
    fermi("una alla volta");
    assert((busca_teste_persone() >= 0) == (i == 0));   // the people under the last title, once it is known
    assert(busca_teste_id(-1, id, sizeof id) && !strcmp(id, "tt931matrixs"));
  }
  personeN = 0; esatto = -1;

  // 4) EMPTY ANSWER (review 2.0.3 #5): types "x" and the new term has no answer; then ALL targets answer with 0 items.
  personeFinite = 0;
  tecla(SDLK_x);
  espera(380);
  assert(nBuscar == 3 && !strcmp(ultimoTermo, "matrixsx"));
  espera(200);
  assert(busca_teste_itens() == 0);
  snprintf(termoResp, sizeof termoResp, "matrixsx");
  nPorAlvo = 0;
  for (i = 0; i < NALVOS; i++) respondeu[i] = 1;
  personeFinite = 1; personeGen++;
  espera(400);   // frames only: nothing else changes
  printf("todos responderam 0: itens=%d (esperado 0)\n", busca_teste_itens());
  assert(busca_teste_itens() == 0);

  // Confirm/voice: no debounce. ST_FIM cannot be simulated here; the "same term" path
  // does not create a request again.
  tecla(SDLK_BACKSPACE);
  espera(380);
  printf("fim: desc_buscar=%d\n", nBuscar);

  // 5) THE NAME OF A PERSON: the titles do not look like the text, so the page waits for the people (one second at most) and puts them
  // before the titles. What answers later moves neither.
  nPorAlvo = 3; diversi = 1; personeN = 2; personeFinite = 0;
  memset(respondeu, 0, sizeof respondeu);
  busca_definir_consulta("persona 0");
  espera(380);
  assert(!strcmp(ultimoTermo, "persona 0"));
  snprintf(termoResp, sizeof termoResp, "persona 0");
  respondeu[1] = 1; espera(250);
  printf("nome di persona, prima risposta: itens=%d\n", busca_teste_itens());
  assert(busca_teste_itens() == 0 && busca_teste_persone() < 0);
  personeFinite = 1; personeGen++; espera(250);
  persone = busca_teste_persone();
  printf("nome di persona: itens=%d persone a %d\n", busca_teste_itens(), persone);
  assert(busca_teste_itens() > 0 && persone > 0);
  nota();
  for (i = 0; i < NALVOS; i++) { respondeu[i] = 1; espera(500); fermi("dopo le persone"); assert(busca_teste_persone() == persone); }

  // 6) The people never answer in time: one second after the first answer the titles are there, and the people arriving later go under
  // the rows already seen.
  personeFinite = 0;
  memset(respondeu, 0, sizeof respondeu);
  busca_definir_consulta("persona 1");
  espera(380);
  snprintf(termoResp, sizeof termoResp, "persona 1");
  respondeu[1] = 1; espera(250);
  assert(busca_teste_itens() == 0);
  espera(1000);
  printf("persone in ritardo: itens=%d\n", busca_teste_itens());
  assert(busca_teste_itens() == nPorAlvo && busca_teste_visti() > 0);
  nota();
  personeFinite = 1; personeGen++; espera(250);
  fermi("persone in ritardo");
  persone = busca_teste_persone();
  assert(persone > 0);
  for (i = 0; i < NALVOS; i++) { respondeu[i] = 1; espera(250); fermi("ultime risposte"); assert(busca_teste_persone() == persone); }

  // 7) ONE title in all: it is the best result and stays on the page, with no row under it (the classic layout lost it).
  soloUno = 1; nPorAlvo = 1; diversi = 0; personeN = 0; personeFinite = 0;
  memset(respondeu, 0, sizeof respondeu);
  busca_definir_consulta("unico");
  espera(380);
  snprintf(termoResp, sizeof termoResp, "unico");
  respondeu[1] = 1; espera(250);
  assert(busca_teste_itens() == 0);   // one more second to be the best one
  espera(1100);
  printf("un titolo solo, gli altri tacciono: itens=%d\n", busca_teste_itens());
  assert(busca_teste_itens() == 1 && busca_teste_id(-1, id, sizeof id) && !strcmp(id, "tt910unico"));
  personeFinite = 1; personeGen++;
  for (i = 0; i < NALVOS; i++) respondeu[i] = 1;
  espera(400);
  printf("un titolo solo, tutti finiti: itens=%d\n", busca_teste_itens());
  assert(busca_teste_itens() == 1 && busca_teste_id(-1, id, sizeof id) && !strcmp(id, "tt910unico"));
  puts("OK busca_debounce");
  return 0;
}
