// Casa (2026-12-29): the title page as a menu on the left and the episodes one under the other, see tests/detail_newflix.sh:
// arrows, OK, Back, seasons, ratings, cast, similar titles, data that lands late, and the captures of each page. No network.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "descoberta.h"
#include "equipe.h"
#include "extras.h"
#include "gfx.h"
#include "gl_compat.h"
#include "home.h"
#include "menu.h"
#include "tex_cache.h"
#include "text.h"

static int serie = 1, arrivato = 1, senzaVoti;   // what the network has answered
static const char *REL[8] = { "Widow's Bay", "The Prestige", "From", "Prisoners", "Spaceman", "The Martian", "Mercy", "Lost" };
static int fx_vivo(void) { return !arrivato; }
static int fx_pronte(void) { return arrivato; }
static int fx_nota(int f) { return !arrivato || senzaVoti ? 0 : f == EX_IMDB ? 83 : f == EX_TRAKT ? 810 : f == EX_TMDB ? 820 : f == EX_TOMATOES ? 930 : 0; }
static int fx_rel(void) { return arrivato ? 8 : 0; }
static const char *fx_nome(int i) { return REL[i & 7]; }
static const char *fx_anno(int i) { (void)i; return "2024"; }
static const char *fx_id(int i) { static char b[4][24]; static int k; k = (k + 1) & 3; snprintf(b[k], sizeof b[k], "tt90000%02d", i); return b[k]; }
static const char *fx_poster(int i) { static char b[4][64]; static int k; k = (k + 1) & 3; snprintf(b[k], sizeof b[k], "deploy/app/art/poster/%02d.jpg", i + 1); return b[k]; }
static int fx_uno(void) { return 1; }
static int fx_zero(void) { return 0; }
static void fx_pedir(const char *a, int b, long c) { (void)a; (void)b; (void)c; }
static void fx_eps_pedir(int a, int b) { (void)a; (void)b; }
static int fx_eps_vivo(int i) { (void)i; return !arrivato; }
static int fx_eps_pre(int i) { (void)i; return 0; }
static int fx_nt(void) { return arrivato && serie && !senzaVoti ? 2 : 0; }
static int fx_tnum(int t) { return t + 1; }
static int fx_neps(int t) { return t ? 12 : 8; }
static int fx_epnum(int t, int i) { (void)t; return i + 1; }
static int fx_epnota(int t, int i) { static const int V[2][12] = { { 84, 86, 82, 85, 83, 87, 86, 91 }, { 83, 80, 88, 79, 84, 89, 74, 90, 81, 86, 0, 0 } }; return V[t][i]; }
static int fx_equipe(const char *s) { (void)s; return 0; }

#define extras_carregando fx_vivo
#define extras_notas_prontas fx_pronte
#define extras_nota fx_nota
#define extras_n_relacionados fx_rel
#define extras_relacionado_titulo fx_nome
#define extras_relacionado_ano fx_anno
#define extras_relacionado_imdb fx_id
#define extras_relacionado_poster fx_poster
#define extras_n_trailers fx_uno
#define extras_n_colecao fx_zero
#define extras_n_comentarios fx_zero
#define extras_pedir fx_pedir
#define extras_n_temporadas fx_nt
#define extras_temporada_numero fx_tnum
#define extras_n_eps fx_neps
#define extras_ep_numero fx_epnum
#define extras_ep_nota fx_epnota
#define desc_episodios fx_eps_pedir
#define desc_episodios_carregando fx_eps_vivo
#define desc_episodios_precarregar fx_eps_pre
#define desc_elenco_carregando fx_eps_vivo
#define equipe_n fx_equipe
#include "../src/detail.c"

static int falhas;
#define OK(vero) do { if (!(vero)) { falhas++; printf("FAIL line %d: %s (pag %d nivel %d fil %d col %d i %d/%d temp %d esq %d nota %d,%d)\n", \
  __LINE__, #vero, dnPag(), nivel, foco.fileira, foco.coluna, dn.i, dn.n, temporada, dn.esq, dn.nl, dn.nc); } } while (0)
static CatItem ci0;
static CatEp eps[20];
static const char *NOMI[8] = { "The End", "The Target", "The Head", "The Ghouls", "The Past", "The Trap", "The Radio", "The Beginning" };
static const char *TRAME[4] = {
  "Dopo duecento anni nel bunker, Lucy esce in superficie per cercare suo padre.",
  "Lucy conosce il deserto e chi lo abita. Il Ghoul insegue una taglia che vale troppo.",
  "Lucy impara a sue spese che in superficie vige una sola regola. Maximus ha un problema con l'armatura.",
  "Prigioniera del Ghoul, Lucy scopre fin dove pu\xc3\xb2 spingersi chi vuole restare vivo, e quanto poco basta per diventare come lui quando si resta soli nel deserto senza una goccia d'acqua." };
static const char *lingua = "";   // the language the logo is known to be in
static void pubblica(int prog) {
  memset(&ci0, 0, sizeof ci0);
  snprintf(ci0.titulo, sizeof ci0.titulo, serie ? "Fallout" : "The Martian");
  snprintf(ci0.imdb, sizeof ci0.imdb, serie ? "tt12637874" : "tt3659388");
  snprintf(ci0.tipo, sizeof ci0.tipo, serie ? "series" : "movie");
  snprintf(ci0.backdrop, sizeof ci0.backdrop, "deploy/app/art/%s.jpg", serie ? "00" : "12");
  snprintf(ci0.logo, sizeof ci0.logo, "deploy/app/art/logo/%s.png", serie ? "00" : "12");
  snprintf(ci0.poster, sizeof ci0.poster, "deploy/app/art/poster/%s.jpg", serie ? "00" : "12");
  snprintf(ci0.genero, sizeof ci0.genero, "%s", serie ? "Programa de TV \xc2\xb7 Ficção científica \xc2\xb7 Drama" : "Filme \xc2\xb7 Aventura");
  snprintf(ci0.meta, sizeof ci0.meta, "%s", serie ? "2024 \xc2\xb7 2 temporadas" : "2015 \xc2\xb7 141 min");
  if (arrivato) {
    snprintf(ci0.classificacao, sizeof ci0.classificacao, "14");
    snprintf(ci0.sinopse, sizeof ci0.sinopse, "%s", serie
      ? "In una Los Angeles distrutta dalla guerra atomica, chi vive nei bunker sotterranei deve difendersi da radiazioni, mutanti e predoni. Lucy esce in superficie per ritrovare suo padre."
      : "Un astronauta creduto morto resta solo su Marte. Per sopravvivere fino ai soccorsi pu\xc3\xb2 contare soltanto sul suo ingegno.");
    ci0.nElenco = 10;
    for (int i = 0; i < 10; i++) {
      static const char *N[3] = { "Ella Purnell", "Aaron Moten", "Walton Goggins" };
      if (i < 3) snprintf(ci0.elenco[i].nome, sizeof ci0.elenco[i].nome, "%s", N[i]); else snprintf(ci0.elenco[i].nome, sizeof ci0.elenco[i].nome, "Nome Cognome %d", i);
      snprintf(ci0.elenco[i].papel, sizeof ci0.elenco[i].papel, "Personaggio");
      if (i != 6) snprintf(ci0.elenco[i].foto, sizeof ci0.elenco[i].foto, "deploy/app/art/elenco/%02d_%d.jpg", i / 6, i % 6);
      ci0.elenco[i].tmdb = 100 + i;
    }
  }
  if (serie && arrivato) { ci0.nTemporadas = 2; ci0.temporadas[0] = 1; ci0.temporadas[1] = 2; }
  if (prog) { ci0.progresso = 46; ci0.restanteMin = 31; if (serie) { ci0.temporada = 1; ci0.episodio = 3; } }
  if (lingua[0]) { snprintf(ci0.logoIdioma, sizeof ci0.logoIdioma, "%s", lingua); snprintf(ci0.logoIdiomaUrl, sizeof ci0.logoIdiomaUrl, "%s", ci0.logo); }
  cat_definir_tudo(&ci0, 1, NULL, 0); cat_quadro();
  if (!serie || !arrivato) return;
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 20; i++) {
    CatEp *e = &eps[i];
    e->temporada = i < 8 ? 1 : 2; e->episodio = i < 8 ? i + 1 : i - 7;
    snprintf(e->nome, sizeof e->nome, "%s", NOMI[i % 8]);
    snprintf(e->sinopse, sizeof e->sinopse, "%s", TRAME[i % 4]);
    snprintf(e->duracao, sizeof e->duracao, "%d min", 45 + i % 3 * 6);
    snprintf(e->data, sizeof e->data, "11 aprile 202%d", e->temporada + 3);
    if (i < 8) snprintf(e->thumb, sizeof e->thumb, "deploy/app/art/ep/00_1_%02d.jpg", i + 1);
    e->nota = 80 + i % 7;
  }
  cat_definir_episodios(0, eps, 20);
}
static GLuint fbo, fboTex;
static int intero;   // the photos are full size, the frames in between are not: the software GL is slow
static const char *pasta = "";
static void quadro(void) {
  static Uint32 ant;
  const Uint32 ora = SDL_GetTicks();
  const float dt = ant ? fminf((float)(ora - ant) / 1000.0f, 0.05f) : 0.016f;
  ant = ora;
  tex_bombear(4);
  detail_atualizar(dt, ora);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro();
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, intero ? 1920 : 480, intero ? 1080 : 270);
  glClearColor(.3f, .1f, .3f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  gfx_sem_recorte();
  detail_desenhar(ora);
}
static void passa(Uint32 ms) { const Uint32 t0 = SDL_GetTicks(); do { quadro(); SDL_Delay(8); } while (SDL_GetTicks() - t0 < ms); }
static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN; detail_evento(&e);
  e.type = SDL_KEYUP;   detail_evento(&e);
  quadro();
}
static void piu(SDL_Keycode k, int n) { while (n--) tecla(k); }
static void foto1(const char *nome) {
  unsigned char *pix;
  SDL_Surface *s;
  char c[600];
  if (!pasta[0]) return;
  intero = 1; quadro(); quadro(); intero = 0;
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
static void foto(const char *nome) { if (pasta[0]) { passa(1100); foto1(nome); } else passa(300); }
static void apri(void) {
  HomeItem h;
  memset(&h, 0, sizeof h);
  h.indice = 0; h.titulo = ci0.titulo; h.arte = ci0.poster; h.genero = ci0.genero; h.meta = ci0.meta;
  h.rect = (GfxRect){ 300, 500, 311, 502 };
  detail_abrir(&h);
}
static void chiudi(void) { detail_fechar_seco(); quadro(); }
static int voce(int m) { for (int i = 0; i < dn.n; i++) if (dn.m[i] == m) return i; return -1; }
static void vai(int m) { int g = 0; while (dn.i < voce(m) && g++ < 20) tecla(SDLK_DOWN); while (dn.i > voce(m) && g++ < 20) tecla(SDLK_UP); OK(dn.m[dn.i] == m); }

static void provaSerie(void) {
  int t = 0, e = 0;
  const char *so = getenv("NV_SOLO");
  serie = 1; arrivato = 1; pubblica(1);
  apri();
  passa(120); foto1("0-apre");
  passa(700);
  OK(dnAtiva() && dnPag() == DN_MENU && dn.i == 0 && dn.m[0] == DNM_PLAY && dn.m[1] == DNM_INICIO && dn.m[2] == DNM_EPS && voce(DNM_VISTO) < 0);
  if (so && strchr(so, '2')) goto fine1;
  if (so && strchr(so, '3')) goto fine2;
  foto("1-menu");
  tecla(SDLK_RETURN); OK(detail_pediu_reproduzir() && detail_ep_foco(&t, &e) && t == 1 && e == 3);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); OK(detail_pediu_do_inicio()); (void)detail_pediu_reproduzir();
  tecla(SDLK_DOWN); foto("2-menu-episodi");
  vai(DNM_FONTES); tecla(SDLK_RETURN); OK(detail_pediu_fontes());
  foto("3-menu-giu");
  tecla(SDLK_LEFT); OK(detail_pediu_menu());
  // The episodes: on the one to watch, whole seasons on the left.
  vai(DNM_EPS); tecla(SDLK_RETURN);
  OK(dnPag() == DN_EPIS && foco.fileira == SEC_EPISODIOS && foco.coluna == 2 && temporada == 0);
  passa(120); foto1("4-episodi-entra");
  foto("5-episodi");
  tecla(SDLK_DOWN); OK(foco.coluna == 3);
  OK(detail_ep_foco(&t, &e) && t == 1 && e == 4);
  tecla(SDLK_RETURN); OK(detail_pediu_reproduzir());
  foto("6-episodi-giu");
  tecla(SDLK_LEFT); OK(foco.fileira == SEC_TEMPORADAS && foco.coluna == 1);
  tecla(SDLK_RIGHT); OK(foco.fileira == SEC_EPISODIOS && foco.coluna == 3);
  tecla(SDLK_LEFT); tecla(SDLK_DOWN); OK(temporada == 1 && foco.fileira == SEC_TEMPORADAS);
  tecla(SDLK_DOWN); OK(temporada == 1);
  passa(600); OK(dn.dT == 1);
  foto("7-stagioni");
  tecla(SDLK_RETURN); OK(foco.fileira == SEC_EPISODIOS && foco.coluna == 0);
  piu(SDLK_DOWN, 11); OK(foco.coluna == 11);
  foto("8-episodi-fine");
  piu(SDLK_UP, 12); OK(temporada == 0 && foco.coluna == 7);   // over the edge, to the season before
  tecla(SDLK_ESCAPE); OK(dnPag() == DN_MENU && dn.m[dn.i] == DNM_EPS && detail_aberto() && !saindo);
  // Again: always on the one to watch.
  tecla(SDLK_RETURN); OK(foco.coluna == 2 && temporada == 0); tecla(SDLK_ESCAPE);
  if (so && strchr(so, '1')) { chiudi(); return; }
fine1:
  // Cast and ratings.
  vai(DNM_ELENCO); tecla(SDLK_RETURN); OK(dnPag() == DN_CASTVOTI && foco.fileira == SEC_ELENCO && !dn.esq);
  tecla(SDLK_RIGHT); OK(foco.coluna == 1);
  foto("9-cast");
  piu(SDLK_DOWN, 3); OK(foco.coluna == 9);
  foto("9b-cast-giu");
  tecla(SDLK_LEFT); OK(foco.coluna == 8); tecla(SDLK_LEFT); OK(dn.esq);
  tecla(SDLK_DOWN); OK(foco.fileira == SEC_NOTAS_EP && dn.esq);
  passa(500); tecla(SDLK_RIGHT); OK(!dn.esq);
  dn.nl = 0; dn.nc = 3; foto("10-voti");
  tecla(SDLK_DOWN); OK(dn.nl == 1 && dn.nc == 3); tecla(SDLK_DOWN); OK(dn.nl == 1 && dn.nc == 11);
  foto("10b-voti-giu");
  tecla(SDLK_UP); OK(dn.nc == 3); tecla(SDLK_UP); OK(dn.nl == 0 && dn.nc == 3);
  tecla(SDLK_RETURN); OK(dnPag() == DN_EPIS && foco.coluna == 3 && temporada == 0);
  tecla(SDLK_ESCAPE); vai(DNM_ELENCO); tecla(SDLK_RETURN); piu(SDLK_LEFT, 1); OK(dn.esq); piu(SDLK_DOWN, 4); OK(foco.fileira == SEC_NOTAS);
  foto("11-voti-titolo");
  tecla(SDLK_ESCAPE);
  if (so && strchr(so, '2')) { chiudi(); return; }
fine2:
  // The similar titles, under the last entry.
  piu(SDLK_DOWN, dn.n); OK(dn.i == dn.n - 1);
  foto("12-menu-fine");
  tecla(SDLK_DOWN); OK(dnPag() == DN_SIMILI);
  passa(180); foto1("13-simili-entra");
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); OK(foco.coluna == 2);
  foto("14-simili");
  tecla(SDLK_UP); OK(dnPag() == DN_MENU && dn.i == dn.n - 1);
  // Thumbs, more, and today's page for the rest.
  vai(DNM_VALUTA); tecla(SDLK_RETURN); passa(400); OK(pol.aberto); foto("15-valuta"); tecla(SDLK_ESCAPE); OK(!pol.aberto && !saindo);
  vai(DNM_MAIS); tecla(SDLK_RETURN); passa(400); OK(detmais_aberto()); foto("16-altro"); tecla(SDLK_ESCAPE); passa(300); OK(!saindo && dnPag() == DN_MENU);
  vai(DNM_DETALHES); tecla(SDLK_RETURN); passa(400); OK(!dnAtiva() && nivel == 1); foto("17-dettagli");
  tecla(SDLK_ESCAPE); passa(100); OK(dnAtiva() && dnPag() == DN_MENU && dn.m[dn.i] == DNM_DETALHES);
  tecla(SDLK_ESCAPE); OK(saindo); passa(60); foto1("18-esce"); passa(900); OK(!detail_aberto());
}
// Everything lands late: the page is born whole, and the focus put on the episodes finds them.
static void provaTardi(void) {
  serie = 1; arrivato = 0; pubblica(1);
  apri(); passa(900);
  OK(dnAtiva() && voce(DNM_EPS) >= 0);
  foto("20-attesa");
  { const int n = dn.n;
    vai(DNM_EPS); tecla(SDLK_RETURN); passa(500); foto("21-attesa-episodi");
    arrivato = 1; pubblica(1); passa(700);
    OK(foco.fileira == SEC_EPISODIOS && foco.coluna == 2 && dn.n == n);
    foto("22-arrivati"); }
  chiudi();
}
static void provaFilm(void) {
  serie = 0; arrivato = 1; pubblica(0);
  apri(); passa(900);
  OK(dnAtiva() && voce(DNM_EPS) < 0 && voce(DNM_INICIO) < 0 && voce(DNM_VISTO) >= 0);
  foto("30-film");
  vai(DNM_ELENCO); tecla(SDLK_RETURN); tecla(SDLK_LEFT); tecla(SDLK_DOWN); OK(foco.fileira == SEC_NOTAS); piu(SDLK_DOWN, 2); OK(foco.fileira == SEC_NOTAS);
  foto("31-film-voti");
  chiudi();
}

// What is off in Settings has no entry here either: "Season by the numbers" and the ratings section.
// GitHub #38: a logo known to be in another language has the name written under it, in the same place of the page.
static void provaLogoStraniero(void) {
  serie = 1; arrivato = 1; pubblica(1);
  apri(); passa(900); OK(dn.logoNome == 0); chiudi();
  lingua = "zz"; pubblica(1);
  apri(); passa(900); OK(dn.logoNome == 1); foto("33-logo-straniero");
  chiudi(); lingua = "";
}

// The file Play will open: the same line of the page, first the shape, then the name.
static void provaFile(const char *dir) {
  char c[700], al[64]; FILE *f;
  snprintf(c, sizeof c, "%s/ajustes.txt", dir);
  if (!(f = fopen(c, "w"))) { falhas++; return; }
  fprintf(f, "idioma 8\nhomeLayoutLocal 6\nfonteArquivoLocal 0\n"); fclose(f);
  ajustes_dir(dir); OK(ajustes_fonte_arquivo());
  serie = 0; arrivato = 1; pubblica(1);
  apri(); passa(900); OK(arquivoH() > 0.0f); foto("34-file-attesa");
  snprintf(al, sizeof al, "%s", ci0.imdb);
  detail_fonte_do_play(al, DET_FONTE_NOME, "The.Martian.2015.EXTENDED.2160p.UHD.BluRay.REMUX.DV.HDR.HEVC.TrueHD.7.1.Atmos-GRUPPO.mkv");
  passa(900); foto("35-file-nome");
  chiudi();
}

static void provaSpente(const char *dir) {
  static const struct { int numeros, notas, n; } C[] = { { 0, 0, 3 }, { 1, 0, 3 }, { 2, 0, 2 }, { 0, 2, 2 }, { 2, 2, 1 } };
  for (int i = 0; i < 5; i++) {
    char c[700]; FILE *f;
    snprintf(c, sizeof c, "%s/ajustes.txt", dir);
    if (!(f = fopen(c, "w"))) { falhas++; return; }
    fprintf(f, "idioma 8\nhomeLayoutLocal 6\ndetNumerosLocal %d\nnotasSecaoLocal %d\n", C[i].numeros, C[i].notas); fclose(f);
    ajustes_dir(dir);
    OK(ajustes_det_numeros() == C[i].numeros && ajustes_notas_secao() == C[i].notas);
    serie = 1; arrivato = 1; pubblica(1);
    apri(); passa(900);
    vai(DNM_ELENCO); tecla(SDLK_RETURN); tecla(SDLK_LEFT); OK(dn.esq && dnListaN() == C[i].n);
    tecla(SDLK_DOWN); OK(foco.fileira == (C[i].n == 1 ? SEC_ELENCO : C[i].numeros != 2 ? SEC_NOTAS_EP : SEC_NOTAS));
    piu(SDLK_DOWN, 4); OK(foco.fileira == (C[i].n == 1 ? SEC_ELENCO : C[i].notas != 2 ? SEC_NOTAS : SEC_NOTAS_EP));
    if (i == 2) foto("32-senza-stagione-in-numeri");
    chiudi();
  }
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *so = getenv("NV_SOLO");
  pasta = argc > 1 ? argv[1] : "";
  setvbuf(stdout, NULL, _IOLBF, 0);
  if (!dir || !*dir || SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)) return 2;
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  { SDL_Window *w = SDL_CreateWindow("detail_newflix", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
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
  OK(ajustes_det_menu() && ajustes_ep_vertical());
  if (!so || strchr(so, 's')) provaSerie();
  if (!so || strchr(so, 't')) provaTardi();
  if (!so || strchr(so, 'f')) provaFilm();
  if (!so || strchr(so, 'l')) provaLogoStraniero();
  if (!so || strchr(so, 'a')) provaFile(dir);
  if (!so || strchr(so, 'o')) provaSpente(dir);
  printf(falhas ? "%d FAIL\n" : "ok\n", falhas);
  return falhas != 0;
}
