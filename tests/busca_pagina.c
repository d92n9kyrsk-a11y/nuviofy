// Casa (2026-12-27): the results page of the TV (best result, posters of 270 x 405), see tests/busca_pagina.sh.
//   t foto  <folder>   the states of the page at 1920 x 1080
//   t misura           how the posters load: size asked and size got, memory, slow network, missing picture, fast scrolling
#include "catalogo.h"
#include "descoberta.h"
#include "spotpessoa.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
static void tBuscar(const char *t);
static int tAlvos(void);
static int tAlvoN(int a, const char *t);
static int tAlvoItem(int a, int i, CatItem *d);
static const char *tAlvoNome(int a);
static int tZero(int a);
static int tBase0(const char *b);
static int tBuscando(void);
static int tN(const char *t);
static int tChegou(const char *t);
static int tPend(const char *t);
static int tPn(const char *t);
static unsigned tPger(void);
static int tPitem(const char *t, int i, SpotPessoa *p);
static GLuint tTex(const char *url, float larg);
#define desc_buscar tBuscar
#define desc_busca_n_alvos tAlvos
#define desc_busca_alvo_n tAlvoN
#define desc_busca_alvo_item tAlvoItem
#define desc_busca_alvo_titulo tAlvoNome
#define desc_busca_alvo_addon tAlvoNome
#define desc_busca_alvo_nuvio tZero
#define desc_busca_base_oculta tBase0
#define desc_buscando tBuscando
#define desc_busca_n tN
#define desc_busca_chegou tChegou
#define spotpessoa_pendente tPend
#define spotpessoa_n tPn
#define spotpessoa_geracao tPger
#define spotpessoa_item tPitem
#define tex_obter_larg tTex
#include "../src/busca.c"
#undef tex_obter_larg
#include "dados.h"
#include "rede.h"

static int falhas;
#define OK(c) do { if (!(c)) { falhas++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// --- the titles ---
static const struct { const char *id, *nome, *meta, *genero; int nota; } T[] = {
  { "tt1160419", "Dune", "2021  \xc2\xb7  155 min", "Filme  \xc2\xb7  Aventura", 80 },
  { "tt15239678", "Dune: Part Two", "2024  \xc2\xb7  166 min", "Filme", 85 },
  { "tt31378509", "Dune: Part Three", "2026", "Filme", 0 },
  { "tt0087182", "Dune", "1984  \xc2\xb7  137 min", "Filme", 62 },
  { "tt0058625", "Woman in the Dunes", "1964", "Filme", 85 },
  { "tt1935156", "Jodorowsky's Dune", "2013", "Filme", 80 },
  { "tt6910678", "The Dunes", "2021", "Filme", 40 },
  { "tt15331462", "Planet Dune", "2021", "Filme", 20 },
  { "tt11835714", "Dune Drifter", "2020", "Filme", 38 },
  { "tt0099474", "Dune Warriors", "1991", "Filme", 41 },
  { "tt14450978", "Dune World", "2021", "Filme", 20 },
  { "tt45048320", "Dune - The Real Story", "2026", "Filme", 0 },
  { "tt0309338", "Dune", "1989", "Filme", 0 },
  { "tt0470738", "Dunechka", "2004", "Filme", 60 },
  { "tt11018038", "Dune Dreams", "2021", "Filme", 0 },
  { "tt2251648", "The Dune", "2013", "Filme", 58 },
  { "tt4681432", "The Dunes", "2019", "Filme", 30 },
  { "tt44441558", "Dunes", "2021", "Filme", 0 },          // has no picture
  { "tt0396572", "Dune Surfer", "1988", "Filme", 0 },
  { "tt38501669", "Bankie Banx: King of the Dune", "2024", "Filme", 0 },
};
#define NT ((int)(sizeof T / sizeof *T))
static char termo[96];
static const char *const loc = "https://prova.locale";
static int atraso, pronti, nPers, persPronte;   // delay of the pictures; titles answered; people
static int fase;   // part of the id: the catalogue keeps a known title with its old picture address, so each phase brings new titles
static unsigned persGer = 1;
static void tBuscar(const char *t) { snprintf(termo, sizeof termo, "%s", t); }
static int tAlvos(void) { return 2; }
static int tAlvoN(int a, const char *t) {   // two add-ons: they share the list
  const int meta = (NT + 1) / 2;
  if (strcmp(t, termo) || !pronti) return 0;
  return a ? (pronti > 1 ? NT - meta : 0) : meta;
}
static int tAlvoItem(int a, int i, CatItem *d) {
  const int k = a ? (NT + 1) / 2 + i : i;
  memset(d, 0, sizeof *d);
  snprintf(d->imdb, sizeof d->imdb, "%s%d", T[k].id, fase);
  snprintf(d->tipo, sizeof d->tipo, "movie");
  snprintf(d->titulo, sizeof d->titulo, "%s", T[k].nome);
  snprintf(d->meta, sizeof d->meta, "%s", T[k].meta);
  snprintf(d->genero, sizeof d->genero, "%s", T[k].genero);
  d->nota = T[k].nota;
  snprintf(d->poster, sizeof d->poster, "%s/d%d/ps-%s.jpg", loc, atraso, T[k].id);
  if (!k) snprintf(d->backdrop, sizeof d->backdrop, "%s/d%d/bm-%s.jpg", loc, atraso, T[k].id);
  return 1;
}
static const char *tAlvoNome(int a) { return a ? "Altro" : "Cinemeta"; }
static int tZero(int a) { (void)a; return 0; }
static int tBase0(const char *b) { (void)b; return 0; }
static int tBuscando(void) { return termo[0] && pronti < 2; }
static int tN(const char *t) { return tAlvoN(0, t) + tAlvoN(1, t); }
static int tChegou(const char *t) { return pronti > 0 && !strcmp(t, termo); }
static int tPend(const char *t) { (void)t; return termo[0] && !persPronte; }
static int tPn(const char *t) { (void)t; return persPronte ? nPers : -1; }
static unsigned tPger(void) { return persGer; }
static int tPitem(const char *t, int i, SpotPessoa *p) {
  static const char *const N[] = { "Denis Villeneuve", "Frank Herbert", "Dune Mossé" };
  (void)t;
  memset(p, 0, sizeof *p);
  if (i >= nPers) return 0;
  p->tmdb = 100 + i; p->tituloTmdb = 1;
  snprintf(p->nome, sizeof p->nome, "%s", N[i % 3]);
  snprintf(p->tituloTipo, sizeof p->tituloTipo, "movie");
  return 1;
}

// --- the network: tex_cache.c is built with this in place of rede_baixar_bin_medido_controle (busca_pagina.sh) ---
// https://prova.locale/d<ms>/<name> answers after <ms> with the file <name> of NUVIO_LOC; a name that is not there is a 404.
static SDL_atomic_t richieste, doppie, inVolo, inVoloMax;
char *prova_baixar(const char *url, int segundos, const char *const *cab, const RedeControle *ctl, long *tam, RedeMedida *md);
char *prova_baixar(const char *url, int segundos, const char *const *cab, const RedeControle *ctl, long *tam, RedeMedida *md) {
  static struct { char u[200]; } gia[256];
  static SDL_SpinLock l;
  const char *p = strstr(url, "/d"), *nome = strrchr(url, '/') + 1;
  const int ms = p ? atoi(p + 2) : 0, n = SDL_AtomicAdd(&richieste, 1), v = SDL_AtomicAdd(&inVolo, 1) + 1;
  char c[700], *b = NULL;
  FILE *f;
  (void)segundos; (void)cab; (void)ctl;
  SDL_AtomicLock(&l);
  if (v > SDL_AtomicGet(&inVoloMax)) SDL_AtomicSet(&inVoloMax, v);
  for (int i = 0; i < n && i < 256; i++) if (!strcmp(gia[i].u, url)) { SDL_AtomicAdd(&doppie, 1); break; }
  if (n < 256) snprintf(gia[n].u, sizeof gia[n].u, "%s", url);
  SDL_AtomicUnlock(&l);
  SDL_Delay((Uint32)ms);
  *tam = 0;
  snprintf(c, sizeof c, "%s/%s", getenv("NUVIO_LOC"), nome);
  if ((f = fopen(c, "rb"))) {
    fseek(f, 0, SEEK_END); *tam = ftell(f); rewind(f);
    b = malloc((size_t)*tam + 1);
    if (fread(b, 1, (size_t)*tam, f) != (size_t)*tam) *tam = 0;
    fclose(f);
  }
  if (md) { memset(md, 0, sizeof *md); md->status = b ? 200 : 404; md->ms = (unsigned long)ms; md->bytes = *tam; }
  SDL_AtomicAdd(&inVolo, -1);
  return b;
}

// --- what is asked of the texture cache ---
static struct { char url[200]; float larg; GLuint tex; int cambi, larghezze, vuoti; } ch[128];
static int nCh, vuotiOra, disegnateOra;
static GLuint tTex(const char *url, float larg) {
  const GLuint t = tex_obter_larg(url, larg);
  int k = 0;
  while (k < nCh && strcmp(ch[k].url, url)) k++;
  if (k == nCh) {
    if (nCh == 128) return t;
    memset(&ch[k], 0, sizeof ch[k]);
    snprintf(ch[k].url, sizeof ch[k].url, "%s", url); ch[k].larg = larg; nCh++;
  }
  if (larg != ch[k].larg) { ch[k].larghezze++; ch[k].larg = larg; }
  if (ch[k].tex && t != ch[k].tex) ch[k].cambi++;   // the picture on screen replaced or taken away
  if (t) ch[k].tex = t;
  disegnateOra++;
  if (!t && !tex_falhou(url)) { ch[k].vuoti++; vuotiOra++; }
  return t;
}

// --- drawing ---
static GLuint fbo, fboTex;
static int fbW, fbH;
static void quadro(void) {
  SDL_PumpEvents();
  txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro();
  busca_atualizar(1.0f / 60.0f, SDL_GetTicks());
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, fbW, fbH);
  glClearColor(0.051f, 0.051f, 0.051f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  vuotiOra = disegnateOra = 0;
  busca_desenhar(SDL_GetTicks());
}
static void alvo(int w, int h) {   // the size the pixels are drawn at; the page is laid out on 1920 x 1080 all the same
  if (!fbo) { glGenTextures(1, &fboTex); glGenFramebuffers(1, &fbo); }
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  fbW = w; fbH = h;
}
static void passa(Uint32 ms) { const Uint32 t0 = SDL_GetTicks(); do { const Uint32 q = SDL_GetTicks(); quadro(); if (SDL_GetTicks() - q < 16) SDL_Delay(16 - (SDL_GetTicks() - q)); } while (SDL_GetTicks() - t0 < ms); }
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN; busca_evento(&e);
  e.type = SDL_KEYUP;   busca_evento(&e);
  quadro();
}
static const char *pasta = "";
static unsigned char *leggi(void) { unsigned char *p = malloc((size_t)fbW * fbH * 4); glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, p); return p; }
static void foto(const char *nome, Uint32 ms) {   // the time and the springs pass in small frames, a few whole ones for the capture
  unsigned char *pix;
  SDL_Surface *s;
  char c[600];
  alvo(192, 108); passa(ms); for (int i = 0; i < 90; i++) quadro();
  alvo(1920, 1080); for (int i = 0; i < 5; i++) quadro();
  pix = leggi();
  s = SDL_CreateRGBSurfaceWithFormat(0, fbW, fbH, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < fbH; y++) {
    unsigned char *d = (unsigned char *)s->pixels + y * s->pitch;
    memcpy(d, pix + (size_t)(fbH - 1 - y) * fbW * 4, (size_t)fbW * 4);
    for (int x = 0; x < fbW; x++) d[x * 4 + 3] = 255;
  }
  snprintf(c, sizeof c, "%s/%s.png", pasta, nome);
  IMG_SavePNG(s, c);
  SDL_FreeSurface(s); free(pix);
}
static void cerca(const char *t, int titoli, int persone) {   // a new search with these answers already in
  termo[0] = 0; pronti = titoli; nPers = persone; persPronte = 1; persGer++;
  painel = 0;
  busca_definir_consulta(t);
}
static int fila(int grade) { for (int r = 0; r < nFil; r++) if (grade ? !fil[r].melhor && !filEspecial(r) && fil[r].n > 0 : fil[r].melhor) return r; return -1; }
static void foco(int r, int c) { painel = 1; focoRes.fileira = r; focoRes.coluna = c; }
// The rows of posters on the screen: is every picture there? (or known to be missing)
static int tutte(void) { return vuotiOra == 0; }
static long memoria(void) { int a, b, q; long by, bq; tex_estatisticas(&a, &b, &by, &q, &bq); return by; }
static Uint32 finche(Uint32 max) { const Uint32 t0 = SDL_GetTicks(); while (!tutte() && SDL_GetTicks() - t0 < max) passa(1); return SDL_GetTicks() - t0; }

static int arrivate(void) { int n = 0; for (int k = 0; k < nCh; k++) n += ch[k].tex != 0; return n; }
static void fotografie(void) {
  cerca("dune", 0, 0); persPronte = 0; foto("1-attesa", 1500);
  pronti = 1; foto("2-prima-risposta", 200);
  pronti = 2; persPronte = 1; nPers = 2; persGer++; foto("3-mentre-scrivi", 4500);
  foco(fila(0), 0); foto("4-migliore-scelto", 1500);
  foco(fila(1), 1); foto("5-locandina-scelta", 1500);
  foco(fila(1) + 1, 1); foto("6-scendendo", 2500);
  foco(nFil - 1, 0); foto("7-fondo-persone", 3500);
  cerca("denis villeneuve", 2, 2); foto("8-nome-di-persona", 3500);
  OK(arrivate() >= (ajustes_busca_estilo() ? 12 : 9));
}

static void misura(void) {
  int r1;
  long m0, m1;
  Uint32 ms;
  alvo(192, 108);   // few pixels: a frame takes a few ms and the clock is the real one
  // 1. Size: what is asked, what comes, how much memory one takes.
  atraso = 0;
  cerca("dune", 0, 0); passa(1200);
  m0 = memoria(); nCh = 0;
  pronti = 2; persGer++; passa(400); passa(2500);
  r1 = fila(1);
  { TXT_INI(); printf("larghezza disegnata %.0f px, chiesta alla cache %.0f\n", buCartazW() * gfx_escala(), buCartazW() * gfx_escala() * 1.25f);
    OK(fabsf(buCartazW() * gfx_escala() - 270.0f) < 0.5f); TXT_FIM(); }
  m1 = memoria();
  { int pst = 0; for (int k = 0; k < nCh; k++) if (strstr(ch[k].url, "/ps-") && ch[k].tex) { if (!pst) printf("file della locandina largo %d px, in memoria %.3f di rapporto\n", tex_largura_fonte(ch[k].url), tex_aspecto(ch[k].url)); pst++; }
    OK(pst >= 4);   // the pictures really came: without them everything below would pass on an empty page
    printf("memoria: %d immagini nuove tra viste e anticipate, %ld KB in tutto\n", pst, (m1 - m0) / 1024); }
  // 2. Down the list slowly: is the row there when it is reached?
  foco(r1, 0); passa(1200);
  for (int r = r1 + 1; r < nFil && fil[r].grade; r++) { tecla(SDLK_DOWN); printf("scendo alla riga %d: %d immagini mancanti su %d\n", r - r1 + 1, vuotiOra, disegnateOra); OK(tutte()); passa(1500); }
  for (int k = 0; k < nCh; k++) { if (ch[k].cambi || ch[k].larghezze) printf("  %s: %d cambi, %d larghezze diverse\n", ch[k].url, ch[k].cambi, ch[k].larghezze); OK(!ch[k].cambi && !ch[k].larghezze); }
  // 3. Slow network: every picture answers after 900 ms. Nothing but the pictures changes on the page.
  const int prima0 = SDL_AtomicGet(&richieste);
  atraso = 900; fase = 1; alvo(960, 540);
  cerca("dune", 0, 0); passa(1200); nCh = 0;
  pronti = 2; persGer++; { const Uint32 t0 = SDL_GetTicks(); while (buMostrato == 0) passa(1); passa(700);
    int l = -1, prima[BU_MAX_FILEIRAS]; float al[BU_MAX_FILEIRAS];
    l = nFil; for (int r = 0; r < l; r++) { prima[r] = fil[r].itens[0]; al[r] = filTopo(r); }
    printf("rete lenta (900 ms): a %u ms sullo schermo %d sagome su %d\n", SDL_GetTicks() - t0, vuotiOra, disegnateOra);
    ms = finche(15000); printf("rete lenta: tutte presenti dopo altri %u ms (%d arrivate)\n", ms, arrivate()); OK(tutte() && arrivate() >= 5);
    passa(600);
    OK(l == nFil); for (int r = 0; r < l; r++) OK(prima[r] == fil[r].itens[0] && al[r] == filTopo(r)); }
  passa(3000);   // the rows under are asked for meanwhile
  OK(SDL_AtomicGet(&richieste) >= prima0 + 9);   // the phase really went to the network
  // 4. Fast: DOWN every 90 ms to the end and back.
  alvo(192, 108); atraso = 300; fase = 2;
  const int prima1 = SDL_AtomicGet(&richieste);
  cerca("dune", 0, 0); passa(1200); nCh = 0; pronti = 2; persGer++; passa(300);
  r1 = fila(1); foco(r1, 0);
  { int peggio = 0;
    for (int i = 0; i < 6; i++) { tecla(SDLK_DOWN); passa(75); if (vuotiOra > peggio) peggio = vuotiOra; }
    ms = finche(15000); printf("scorrimento veloce: al massimo %d sagome insieme, dopo la fermata tutte in %u ms\n", peggio, ms); OK(tutte());
    for (int i = 0; i < 6; i++) { tecla(SDLK_UP); passa(75); }
    printf("tornando su: %d sagome\n", vuotiOra); passa(500); OK(tutte());
    for (int k = 0; k < nCh; k++) OK(!ch[k].cambi); OK(arrivate() >= NT - 1); }
  OK(SDL_AtomicGet(&richieste) >= prima1 + NT - 1);
  // 5. The picture that is not there: the plain card stays and the page does not ask for it for ever.
  { int k; for (k = 0; k < nCh && !strstr(ch[k].url, "tt44441558"); k++) ;
    OK(k < nCh && !ch[k].tex); if (k < nCh) { printf("immagine mancante: fallita=%d\n", tex_falhou(ch[k].url)); OK(tex_falhou(ch[k].url)); } }
  printf("richieste %d, ripetute %d, insieme al massimo %d\n", SDL_AtomicGet(&richieste), SDL_AtomicGet(&doppie), SDL_AtomicGet(&inVoloMax));
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  if (argc < 2 || !dir || !*dir) return 2;
  setvbuf(stdout, NULL, _IONBF, 0);
  pasta = argc > 2 ? argv[2] : "";
  if (!getenv("NUVIO_LOC")) return 2;
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)) return 2;
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG | IMG_INIT_WEBP);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  { SDL_Window *w = SDL_CreateWindow("busca_pagina", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!w || !SDL_GL_CreateContext(w)) { printf("no GL: %s\n", SDL_GetError()); return 2; } }
  alvo(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  if (!gfx_iniciar() || !txt_iniciar("deploy/app", 1)) return 2;
  tex_iniciar(96);
  gfx_icones_dir("deploy/app/art");
  dados_iniciar(dir);
  ajustes_dir(dir);   // before there is a file: the values of a new install
  { char c[700];
    FILE *f;
    snprintf(c, sizeof c, "%s/tex", dir); tex_cache_dir(c);
    snprintf(c, sizeof c, "%s/ajustes.txt", dir);
    if ((f = fopen(c, "w"))) { fprintf(f, "idioma %s\nbuscaEstiloLocal %s\n%s\n", getenv("NUVIO_SHOT_IDIOMA") ? getenv("NUVIO_SHOT_IDIOMA") : "8" /* Italian, idiomacod.h */, getenv("NUVIO_ESTILO") ? getenv("NUVIO_ESTILO") : "1", getenv("NUVIO_AJUSTE") ? getenv("NUVIO_AJUSTE") : ""); fclose(f); } }
  ajustes_dir(dir);   // this is what reads the file, not ajustes_iniciar
  ajustes_iniciar();
  printf("lingua %d, disposizione %s\n", ajustes_idioma(), ajustes_busca_estilo() ? "unificata" : "classica");
  OK(ajustes_idioma() == atoi(getenv("NUVIO_SHOT_IDIOMA") ? getenv("NUVIO_SHOT_IDIOMA") : "8"));
  OK(ajustes_busca_estilo() == atoi(getenv("NUVIO_ESTILO") ? getenv("NUVIO_ESTILO") : "1"));
  { CatItem base;
    memset(&base, 0, sizeof base);
    strcpy(base.imdb, "tt0000555"); strcpy(base.titulo, "Unrelated"); strcpy(base.tipo, "movie");
    cat_definir_tudo(&base, 1, NULL, 0); cat_quadro(); }
  busca_iniciar(); quadro();
  if (!strcmp(argv[1], "foto")) fotografie(); else misura();
  puts(falhas ? "busca_pagina: FAIL" : "busca_pagina: PASS");
  fflush(stdout);
  _Exit(falhas != 0);
}
