// Casa (2026-12-27): "the page must be already fixed, with the icons loading": NOTHING ON THE TITLE PAGE MOVES OR IS REPLACED WHILE
// ITS DATA ARRIVES (owner, Harry Potter and MasterChef Italia).
//
// The REAL detail.c, drawn into a tiny target: every text, icon and text block it draws is written down with its position. The
// answers of the network (sheet, episodes in three versions, ratings, related, trailers, comments, studios, watched state, age
// certificate) land one at a time in many different orders, some of them empty, and after each one the page is compared with the
// frame before: what was on screen must still be there, in the same place, saying the same thing. Then the same with the page
// scrolled to the lower rows. Every kind of title takes its turn (IMDb, anime, add-on ids, episodes not out yet), and so do the
// network that answers nothing, the one that stays silent for ten seconds and the page whose data was already saved. At the end,
// the actor's page: its skeletons must be the cards themselves.
//
//   bash tests/detail_fermo.sh            the checks
//   NV_FERMO_FOTO=dir bash tests/...      also saves the loading frames as pictures
//   NUVIO_DETAIL_SOURCE=/path/detail.c    tries another version of the page
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <math.h>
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
#include "musica.h"
#include "parental.h"
#include "seriefrases.h"
#include "sinopse.h"
#include "tex_cache.h"
#include "text.h"

static Uint32 fxRelogio = 1000;
static Uint32 fx_ticks(void) { return fxRelogio; }

// --- WHAT HAS ARRIVED ---------------------------------------------------------------------------------------------------------
enum { EV_FICHA, EV_EPS1, EV_EPS2, EV_EPS3, EV_NOTAS, EV_REL, EV_TRAILER, EV_COM, EV_EST, EV_COL, EV_PROG, EV_IDADE, EV_N };
static int veio[EV_N], vazio[EV_N], fxSerie;
static int ha(int ev, int n) { return veio[ev] && !vazio[ev] ? n : 0; }
static int fx_vivo(void) { return !(veio[EV_NOTAS] && veio[EV_REL] && veio[EV_TRAILER] && veio[EV_COM] && veio[EV_EST] && veio[EV_COL]); }
// Every answer the empty rows wait for, the sheet and a series' list included: only when the last one is in may they leave.
static int fx_attesa(void) { return fx_vivo() || !veio[EV_FICHA] || (fxSerie && !veio[EV_EPS1]); }
static int fx_notas(void) { return veio[EV_NOTAS]; }
static int fx_nota(int f) { return ha(EV_NOTAS, 1) && f < 3 ? 770 : 0; }
static int fx_rel(void) { return ha(EV_REL, 9); }
static int fx_trail(void) { return ha(EV_TRAILER, 3); }
static int fx_com(void) { return ha(EV_COM, 4); }
static int fx_est(void) { return ha(EV_EST, 4); }
// A saga exists only on a film (TMDB's belongs_to_collection): a series that got one would grow a tab bar the app can never show.
static int fx_col(void) { return fxSerie ? 0 : ha(EV_COL, 3); }
static int fx_prog(void) { return veio[EV_PROG]; }
static int fx_visto(int t, int e) { return ha(EV_PROG, 1) ? t < 2 || (t == 2 && e < 4) : 0; }
static int fx_prox(int *t, int *e) { if (!ha(EV_PROG, 1)) return 0; *t = 2; *e = 4; return 1; }
static int fx_eps_vivo(int i) { (void)i; return !veio[EV_FICHA] || (fxSerie && !veio[EV_EPS1]); }
static int fx_elenco_vivo(int i) { (void)i; return !veio[EV_FICHA]; }
static int fx_ep_pronto(int i, int t) { (void)i; (void)t; return veio[EV_EPS3]; }
static void fx_ep_vista(int t) { (void)t; }
static void fx_pedir(const char *a, int b, long c) { (void)a; (void)b; (void)c; }
static void fx_eps_pedir(int a, int b) { (void)a; (void)b; }
static int  fx_eps_pre(int a) { (void)a; return 0; }
static int fx_equipe(const char *s) { (void)s; return 0; }
static const char *fx_nome(int i) { static char b[8][40]; static int k; k = (k + 1) & 7; snprintf(b[k], sizeof b[k], "Correlato %d", i); return b[k]; }
static const char *fx_trailer_nome(int i) { static char b[8][40]; static int k; k = (k + 1) & 7; snprintf(b[k], sizeof b[k], "Trailer %d", i); return b[k]; }
static const char *fx_studio(int i) { static char b[8][40]; static int k; k = (k + 1) & 7; snprintf(b[k], sizeof b[k], "Studio %d", i); return b[k]; }
static const char *fx_utente(int i) { static char b[8][40]; static int k; k = (k + 1) & 7; snprintf(b[k], sizeof b[k], "utente%d", i); return b[k]; }
static const char *fx_testo(int i) { (void)i; return "Un commento abbastanza lungo da occupare due righe della scheda dei commenti."; }
static const char *fx_yt(int i) { (void)i; return "dQw4w9WgXcQ"; }
static const char *fx_nulla(int i) { (void)i; return ""; }
static int fx_par_n(void) { return ha(EV_IDADE, 5); }
static int fx_par_de(const char *s) { (void)s; return 1; }
static int fx_par_pronto(const char *s) { (void)s; return veio[EV_IDADE]; }
static const char *fx_par_rot(int i) { static const char *R[] = { "Violence", "Profanity", "Alcohol", "Frightening", "Sex" }; return R[i % 5]; }
static const char *fx_par_grav(int i) { static const char *G[] = { "Severe", "Mild", "Moderate", "Mild", "Mild" }; return G[i % 5]; }
static void fx_par_pede(const char *s) { (void)s; }
static void fx_par_solta(void) {}
static int fxPessoa;   // 1 = the actor's sheet has landed
static int fx_pes_pronta(void) { return fxPessoa; }
static int fx_pes_falhou(void) { return 0; }
static int fx_pes_n(void) { return fxPessoa ? 9 : 0; }
static void fx_pes_pedir(long t, const char *n, const char *f) { (void)t; (void)n; (void)f; }
static const char *fx_pes_nome(void) { return "Attore Di Prova"; }
static const char *fx_pes_foto(void) { return ""; }
static const char *fx_pes_bio(void) { return fxPessoa ? "Una biografia di prova che occupa qualche riga." : ""; }
static const char *fx_pes_area(void) { return fxPessoa ? "Regia" : ""; }
static const char *fx_opera(int i) { static char b[16][24]; static int k; k = (k + 1) & 15; snprintf(b[k], sizeof b[k], "Opera %d", i); return b[k]; }
static const char *fx_opera_ano(int i) { (void)i; return "2001"; }
static long fx_opera_id(int i) { return 100 + i; }
static int fx_frases_vivo(void) { return fx_vivo(); }
static int fx_frases_n(void) { return 0; }
static MusEstado fx_mus(const char *a, int b, MusAlbum *c) { (void)a; (void)b; (void)c; return MUS_VAZIO; }
static void fx_mus_pedir(const char *a, const char *b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }

// --- WHAT THE PAGE DRAWS --------------------------------------------------------------------------------------------------------
#define REG_MAX 700
typedef struct { char k[120]; float x, y; } Reg;
static Reg reg[2][REG_MAX];
static int nReg[2], ora;
static void nota(const char *tipo, const char *s, float x, float y, float a) {
  Reg *r;
  if (a < .12f || !s || !s[0] || y > 1080.0f || y < -60.0f || x > 1920.0f || x < -300.0f || nReg[ora] >= REG_MAX) return;
  r = &reg[ora][nReg[ora]++];
  snprintf(r->k, sizeof r->k, "%s%.100s", tipo, s);
  r->x = x; r->y = y;
}
static struct { GLuint tex; char s[100]; } nomes[4096];
static TxtLinha lembra(TxtLinha l, const char *s) {
  if (l.tex && s) { unsigned i = l.tex & 4095; nomes[i].tex = l.tex; snprintf(nomes[i].s, sizeof nomes[i].s, "%s", s); }
  return l;
}
static const char *nomeDe(TxtLinha l) { unsigned i = l.tex & 4095; return l.tex && nomes[i].tex == l.tex ? nomes[i].s : ""; }
static TxtLinha fx_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { return lembra(txt_linha(e, s, r, g, b, a), s); }
static TxtLinha fx_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return lembra(txt_linha_corta(e, s, r, g, b, a, w), s); }
// Casa (2026-12-28): the names (titles, cast, episodes) are drawn as they are, by the _crua twins: without these the test no longer
// followed them, and a name that moved went unseen.
static TxtLinha fx_linha_crua(TxtEstilo e, const char *s, int r, int g, int b, int a) { return lembra(txt_linha_crua(e, s, r, g, b, a), s); }
static TxtLinha fx_corta_crua(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return lembra(txt_linha_corta_crua(e, s, r, g, b, a, w), s); }
static float fx_bloco_crua(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return txt_bloco_crua(e, s, r, g, b, x, y, w, ld, a, n);
}
static float fx_bloco_corta_crua(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return txt_bloco_corta_crua(e, s, r, g, b, x, y, w, ld, a, n);
}
static void fx_des(TxtLinha l, float x, float y, float a) { nota("", nomeDe(l), x, y, a); txt_desenhar_alpha(l, x, y, a); }
static float fx_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return txt_bloco(e, s, r, g, b, x, y, w, ld, a, n);
}
static float fx_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return txt_bloco_corta(e, s, r, g, b, x, y, w, ld, a, n);
}
static float fx_sin(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return sinopse_bloco(e, s, r, g, b, x, y, w, ld, a, n);
}
static float fx_sin_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int n) {
  if (x >= 0) nota("blocco ", s, x, y, a);
  return sinopse_bloco_corta(e, s, r, g, b, x, y, w, ld, a, n);
}
static void fx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float a) { nota("icona ", n, r.x, r.y, a); gfx_icone(r, n, cr, cg, cb, a); }
static int sagome, nPiastre, nSag;
static GfxRect piastre[64], sag[64];   // the big ones only: pictures, not lines of text
static void fx_esq(GfxRect r, float ra, float cr, float cg, float cb, float a) {
  if (a > .1f && r.y < 1080.0f && r.y + r.h > 0.0f) {
    sagome++;
    if (r.w > 100.0f && r.h > 100.0f && nSag < 64) sag[nSag++] = r;
  }
  gfx_esqueleto(r, ra, cr, cg, cb, a);
}
static void fx_cor(GfxRect r, float ra, float cr, float cg, float cb, float a) {
  if (a > .1f && r.w > 100.0f && r.h > 100.0f && r.w < 1000.0f && nPiastre < 64) piastre[nPiastre++] = r;
  gfx_cor(r, ra, cr, cg, cb, a);
}

#define SDL_GetTicks fx_ticks
#define extras_carregando fx_vivo
#define extras_notas_prontas fx_notas
#define extras_nota fx_nota
#define extras_n_relacionados fx_rel
#define extras_relacionado_titulo fx_nome
#define extras_relacionado_poster fx_nulla
#define extras_n_colecao fx_col
#define extras_colecao_titulo fx_nome
#define extras_n_trailers fx_trail
#define extras_trailer_nome fx_trailer_nome
#define extras_trailer_yt fx_yt
#define extras_trailer_miniatura fx_nulla
#define extras_n_estudios fx_est
#define extras_estudio_nome fx_studio
#define extras_estudio_logo fx_nulla
#define extras_n_comentarios fx_com
#define extras_comentario_usuario fx_utente
#define extras_comentario_texto fx_testo
#define extras_progresso_pronto fx_prog
#define extras_ep_visto fx_visto
#define extras_proximo_episodio fx_prox
#define extras_pedir fx_pedir
#define desc_episodios fx_eps_pedir
#define desc_episodios_precarregar fx_eps_pre
#define desc_episodios_carregando fx_eps_vivo
#define desc_elenco_carregando fx_elenco_vivo
#define desc_ep_pronto fx_ep_pronto
#define desc_ep_temporada_vista fx_ep_vista
#define equipe_n fx_equipe
#define parental_n fx_par_n
#define parental_e_de fx_par_de
#define parental_pronto fx_par_pronto
#define parental_rotulo fx_par_rot
#define parental_gravidade fx_par_grav
#define parental_reservar fx_par_pede
#define parental_soltar fx_par_solta
#define seriefrases_carregando fx_frases_vivo
#define seriefrases_n fx_frases_n
#define mus_estado fx_mus
#define mus_pedir fx_mus_pedir
#define txt_linha fx_linha
#define txt_linha_corta fx_corta
#define txt_desenhar_alpha fx_des
#define txt_bloco fx_bloco
#define txt_bloco_corta fx_bloco_corta
#define txt_linha_crua fx_linha_crua
#define txt_linha_corta_crua fx_corta_crua
#define txt_bloco_crua fx_bloco_crua
#define txt_bloco_corta_crua fx_bloco_corta_crua
#define sinopse_bloco fx_sin
#define sinopse_bloco_corta fx_sin_corta
#define gfx_icone fx_icone
#define gfx_esqueleto fx_esq
#define gfx_cor fx_cor
#define pessoa_pronta fx_pes_pronta
#define pessoa_falhou fx_pes_falhou
#define pessoa_pedir fx_pes_pedir
#define pessoa_nome fx_pes_nome
#define pessoa_foto fx_pes_foto
#define pessoa_foto_reserva fx_pes_foto
#define pessoa_bio fx_pes_bio
#define pessoa_area fx_pes_area
#define pessoa_n_creditos fx_pes_n
#define pessoa_credito_titulo fx_opera
#define pessoa_credito_ano fx_opera_ano
#define pessoa_credito_papel fx_nulla
#define pessoa_credito_poster fx_nulla
#define pessoa_credito_imdb fx_nulla
#define pessoa_credito_tmdb fx_opera_id
#define pessoa_credito_tipo fx_nulla
#ifndef NV_DETAIL_SOURCE
#define NV_DETAIL_SOURCE "../src/detail.c"
#endif
#include NV_DETAIL_SOURCE
#undef SDL_GetTicks

// --- THE TITLE -------------------------------------------------------------------------------------------------------------------
#define T_EPS 8
static CatItem ficha;
static CatEp eps[3 * T_EPS];
static int falhas, caso, passo;
static char descr[200];
#define FAIL(...) do { if (falhas++ < 60) { printf("FAIL  [%s, passo %d] ", descr, passo); printf(__VA_ARGS__); putchar('\n'); } } while (0)

static void publicar(void) {
  int n = fxSerie && ha(EV_EPS1, 1) ? 3 * T_EPS : 0, v = veio[EV_EPS3] ? 3 : veio[EV_EPS2] ? 2 : 1;
  if (veio[EV_FICHA] && !ficha.nElenco) {
    for (int i = 0; i < 8; i++) snprintf(ficha.elenco[i].nome, sizeof ficha.elenco[i].nome, "Attore %d", i);
    ficha.nElenco = vazio[EV_FICHA] ? 0 : 8;
    snprintf(ficha.direcao, sizeof ficha.direcao, "Regista Prova");
  }
  if (n) { ficha.nTemporadas = 3; for (int t = 0; t < 3; t++) ficha.temporadas[t] = t + 1; ficha.epsParciais = v < 3; }
  cat_definir_tudo(&ficha, 1, NULL, 0);
  if (!n) return;
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < n; i++) {
    CatEp *e = &eps[i];
    e->temporada = i / T_EPS + 1; e->episodio = i % T_EPS + 1;
    snprintf(e->nome, sizeof e->nome, v == 1 ? "Episode %d of %d" : v == 2 ? "Puntata %d.%d" : "Titolo %d.%d", e->episodio, e->temporada);
    snprintf(e->sinopse, sizeof e->sinopse, v == 1 ? "English text %d %d" : "Trama italiana %d %d", e->temporada, e->episodio);
    // The third season is not out yet.
    snprintf(e->data, sizeof e->data, "%d marzo %d", e->episodio, e->temporada == 3 ? 2099 : 2024);
    snprintf(e->dataIso, sizeof e->dataIso, "%d-03-%02d", e->temporada == 3 ? 2099 : 2024, e->episodio);
  }
  cat_definir_episodios(0, eps, n);
}
static SDL_Window *janela;
static GLuint fboP, texP, fboG, texG;
static void alvo(GLuint *fbo, GLuint *tex, int w, int h) {
  glGenTextures(1, tex); glBindTexture(GL_TEXTURE_2D, *tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, fbo); glBindFramebuffer(GL_FRAMEBUFFER, *fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
}
static void quadro(int grande) {
  fxRelogio += 16;
  ora ^= 1; nReg[ora] = 0; sagome = nPiastre = nSag = 0;
  tex_bombear(1);
  detail_atualizar(1.0f / 60.0f, fxRelogio);
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro();
  glBindFramebuffer(GL_FRAMEBUFFER, grande ? fboG : fboP);
  glViewport(0, 0, 1920, 1080);
  glClearColor(.02f, .02f, .025f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  gfx_sem_recorte();
  detail_desenhar(fxRelogio);
}
static void foto(const char *nome) {
  const char *dir = getenv("NV_FERMO_FOTO");
  char cam[600];
  unsigned char *p;
  SDL_Surface *s;
  if (!dir) return;
  for (int i = 0; i < 6; i++) quadro(1);
  p = malloc(1920 * 1080 * 4); s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(p && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, p + (1079 - y) * 1920 * 4, 1920 * 4);
  for (int i = 0; i < 1920 * 1080; i++) ((unsigned char *)s->pixels)[i * 4 + 3] = 255;
  snprintf(cam, sizeof cam, "%s/%s.png", dir, nome);
  assert(IMG_SavePNG(s, cam) == 0);
  SDL_FreeSurface(s); free(p);
}
static int conta(const Reg *r, int n, const char *k) { int c = 0; for (int i = 0; i < n; i++) c += !strcmp(r[i].k, k); return c; }
// What was on screen in `a` must be in `b` at the same place. Only pieces that are unique in both can be matched.
// The one step where the last source answers (`fine`) is the exception: what the title does not have leaves then, all together, and
// what is below it comes up. Nothing above it may move.
static int fine;
static int vuota(const char *k) {   // the heading of a section that turned out to have nothing
  for (int r = 0; r < N_SECOES; r++) { const char *t = cabecalhoDe(r); if (t && secaoN(r) <= 0 && (!strcmp(k, t) || !strcmp(k, i18n(t)))) return 1; }
  return 0;
}
static void confrontar(const Reg *a, int na, const Reg *b, int nb) {
  float limite = 1e9f;
  if (fine) for (int i = 0; i < na; i++) if (vuota(a[i].k) && !conta(b, nb, a[i].k) && a[i].y < limite) limite = a[i].y;
  for (int i = 0; i < na; i++) {
    int j;
    if (conta(a, na, a[i].k) != 1) continue;
    if (conta(b, nb, a[i].k) > 1) continue;
    for (j = 0; j < nb && strcmp(a[i].k, b[j].k); j++) {}
    if (a[i].y >= limite && (j == nb ? vuota(a[i].k) : b[j].y <= a[i].y && fabsf(a[i].x - b[j].x) < .6f)) continue;
    if (j == nb) FAIL("gone or replaced: \"%s\" (was at %.0f, %.0f)", a[i].k, a[i].x, a[i].y);
    else if (fabsf(a[i].x - b[j].x) > .6f || fabsf(a[i].y - b[j].y) > .6f)
      FAIL("moved: \"%s\" from %.0f, %.0f to %.0f, %.0f", a[i].k, a[i].x, a[i].y, b[j].x, b[j].y);
  }
}
// How the network behaves in a walk.
enum { RETE_LENTA, RETE_VUOTA, RETE_MUTA, RETE_SALVATA };
static void abrir(int serie, int salvata) {
  static const char *ID[] = { "tt99%02d%03d", "kitsu:%d%03d", "addon:prova:%d-%03d" };
  HomeItem hi;
  memset(veio, 0, sizeof veio);
  fxSerie = serie;
  memset(&ficha, 0, sizeof ficha);
  snprintf(ficha.imdb, sizeof ficha.imdb, ID[caso % 5 == 3 ? 1 : caso % 5 == 4 ? 2 : 0], serie, caso);
  snprintf(ficha.titulo, sizeof ficha.titulo, "Titolo di prova");
  snprintf(ficha.tipo, sizeof ficha.tipo, serie ? "series" : "movie");
  snprintf(ficha.meta, sizeof ficha.meta, serie ? "2022" : "2001 \xc2\xb7 152 min");
  snprintf(ficha.genero, sizeof ficha.genero, "Avventura");
  snprintf(ficha.sinopse, sizeof ficha.sinopse, "Una trama di prova che occupa piu di una riga, cosi da vedere dove finisce il blocco del testo e se spinge i pulsanti.");
  cat_definir_tudo(&ficha, 1, NULL, 0);
  if (salvata) { for (int e = 0; e < EV_N; e++) veio[e] = 1; publicar(); }
  memset(&hi, 0, sizeof hi);
  detail_abrir(&hi);
  passo = 0;
}
static unsigned sem;
static int dado(int n) { sem = sem * 1103515245u + 12345u; return (int)((sem >> 16) % (unsigned)n); }
static void percorrer(int serie, int baixo, int casoN, int rete) {
  int ordem[EV_N], n = 0;
  static Reg antes[REG_MAX];
  int nAntes;
  caso++;
  sem = (unsigned)casoN * 7919u + 17u;
  memset(vazio, 0, sizeof vazio);
  for (int e = 0; e < EV_N; e++) {
    if (!serie && (e == EV_EPS1 || e == EV_EPS2 || e == EV_EPS3 || e == EV_PROG)) continue;
    ordem[n++] = e;
    vazio[e] = rete == RETE_VUOTA || rete == RETE_MUTA ? 1 : casoN > 0 && e != EV_EPS1 && e != EV_EPS2 && e != EV_EPS3 && dado(4) == 0;
  }
  for (int i = n - 1; i > 0; i--) { int j = dado(i + 1), t = ordem[i]; ordem[i] = ordem[j]; ordem[j] = t; }
  // The three versions of the list come in their order, whatever else is between them.
  { int p[3], k = 0; for (int i = 0; i < n; i++) if (ordem[i] >= EV_EPS1 && ordem[i] <= EV_EPS3) p[k++] = i;
    for (int i = 0; i < k; i++) ordem[p[i]] = EV_EPS1 + i; }
  snprintf(descr, sizeof descr, "%s%s %d%s:", serie ? "serie" : "film", baixo ? " giu" : "", casoN,
           rete == RETE_VUOTA ? " vuota" : rete == RETE_MUTA ? " muta" : rete == RETE_SALVATA ? " salvata" : "");
  for (int i = 0; i < n; i++) snprintf(descr + strlen(descr), sizeof descr - strlen(descr), " %d%s", ordem[i], vazio[ordem[i]] ? "-" : "");
  abrir(serie, rete == RETE_SALVATA);
  for (int i = 0; i < 60; i++) quadro(0);   // the opening animation and the text gate
  if (rete == RETE_SALVATA) {
    // Everything was on disk: no skeleton of ours, and the page of the first second is the page.
    memcpy(antes, reg[ora], sizeof antes); nAntes = nReg[ora];
    for (int q = 0; q < 200; q++) quadro(0);
    confrontar(antes, nAntes, reg[ora], nReg[ora]);
    return;
  }
  if (getenv("NV_FERMO_DEBUG")) fprintf(stderr, "DEBUG %s primW %.1f pct %d guia %d prog %d vivo %d serie %d %s | %s\n", descr, heroFermo.primW, primarioPct,
    primarioGuia, extras_progresso_pronto(), extras_carregando(), ehSerie(), i18n("%s T%dE%d"), i18n("Próximo"));
  if (!sagome) FAIL("no skeleton on the page while everything is on its way");
  if (casoN == 0 && !rete) { snprintf(antes[0].k, sizeof antes[0].k, "%s-0-attesa", serie ? "serie" : "film"); if (!baixo) foto(antes[0].k); }
  if (baixo) {   // the lower half, without a focus of its own: the wheel of a pointer does the same
    nivel = 1; foco.fileira = SEC_ELENCO; foco.coluna = 0;
    for (int i = 0; i < 90; i++) quadro(0);
  }
  if (rete == RETE_MUTA) {   // ten seconds without a word: the room stays held, nothing leaves by the clock
    const int prima = sagome;
    memcpy(antes, reg[ora], sizeof antes); nAntes = nReg[ora];
    for (int q = 0; q < 640; q++) quadro(0);
    confrontar(antes, nAntes, reg[ora], nReg[ora]);
    if (!baixo && sagome < prima) FAIL("skeletons left by the clock: %d of %d", sagome, prima);
  }
  for (int i = 0; i < n; i++) {
    passo = i + 1; fine = fx_attesa();
    memcpy(antes, reg[ora], sizeof antes); nAntes = nReg[ora];
    veio[ordem[i]] = 1;
    fine = fine && !fx_attesa();
    if (ordem[i] <= EV_EPS3) publicar();
    for (int q = 0; q < 22; q++) quadro(0);
    if (casoN == 0 && !rete && !baixo && i == n / 2) { char nm[60]; snprintf(nm, sizeof nm, "%s-1-meta", serie ? "serie" : "film"); foto(nm); }
    confrontar(antes, nAntes, reg[ora], nReg[ora]);
    fine = 0;
  }
  passo++;
  for (int q = 0; q < 40; q++) quadro(0);
  if (serie && !baixo && !vazio[EV_EPS1]) {
    // The row stands on the episode to resume, with the final words.
    const char *k = ha(EV_PROG, 1) ? "Titolo 4.2" : "Titolo 1.1";
    if (scrollY < 1.0f && epRowY() < 900.0f && !conta(reg[ora], nReg[ora], k)) FAIL("the row is not on \"%s\"", k);
  }
  if (casoN == 0 && !rete) { char nm[60]; snprintf(nm, sizeof nm, "%s-%s", serie ? "serie" : "film", baixo ? "3-giu" : "2-fine"); foto(nm); }
}
// The actor's page: the pictures that wait are the pictures that stay, and the words around them do not move.
static void percorrerPessoa(void) {
  static Reg antes[REG_MAX];
  static GfxRect posti[64];
  int nAntes, nPosti, trovati = 0;
  caso++; passo = 0; fxPessoa = 0;
  snprintf(descr, sizeof descr, "attore");
  abrir(0, 1);
  for (int i = 0; i < 60; i++) quadro(0);
  detail_mostrar_pessoa(77, "Attore Di Prova", "");
  for (int i = 0; i < 60; i++) quadro(0);
  foto("attore-0-attesa");
  if (!pessoaAberta) { FAIL("the actor's page is not open"); return; }
  if (nSag < 9) FAIL("only %d pictures are waiting", nSag);
  memcpy(antes, reg[ora], sizeof antes); nAntes = nReg[ora];
  memcpy(posti, sag, sizeof posti); nPosti = nSag;
  passo = 1; fxPessoa = 1;
  for (int i = 0; i < 40; i++) quadro(0);
  foto("attore-1-fine");
  confrontar(antes, nAntes, reg[ora], nReg[ora]);
  if (!conta(reg[ora], nReg[ora], "Opera 0")) FAIL("the filmography is not there");
  for (int i = 0; i < nPosti; i++) for (int j = 0; j < nPiastre; j++)
    if (fabsf(posti[i].x - piastre[j].x) < .6f && fabsf(posti[i].y - piastre[j].y) < .6f && fabsf(posti[i].w - piastre[j].w) < .6f &&
        fabsf(posti[i].h - piastre[j].h) < .6f) { trovati++; break; }
  if (trovati < 10) FAIL("only %d of the waiting pictures became one of the final ones", trovati);   // nine works and the portrait
  pessoaAberta = 0;
}

int main(void) {
  const int casi = getenv("NV_FERMO_CASI") ? atoi(getenv("NV_FERMO_CASI")) : 14;
  char cam[600];
  FILE *f;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  janela = SDL_CreateWindow("fermo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(janela && SDL_GL_CreateContext(janela));
  alvo(&fboP, &texP, 64, 64); alvo(&fboG, &texG, 1920, 1080);
  SDL_GL_SetSwapInterval(0);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1));
  tex_iniciar(16);
  gfx_icones_dir("deploy/app/art");
  ajustes_iniciar();
  dados_iniciar("deploy/app/art");
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dados_dir());
  assert(strstr(cam, "nuvio-detail-fermo"));   // never the real data folder
  for (int l = 0; l < 2; l++) {
    f = fopen(cam, "w"); assert(f);
    fprintf(f, "idioma %d\nhomeLayoutLocal %d\nnotasSecaoLocal 1\ndetNumerosLocal %d\n", l ? 4 : 1, l ? 5 : 1, l);   // a second language too
    fclose(f); ajustes_dir(dados_dir());
    anim_politica_reduzida = getenv("NV_FERMO_FOTO") ? 0 : 1;   // what moves here was moved by the data, not by a spring
    for (int serie = 0; serie < 2; serie++) for (int baixo = 0; baixo < 2; baixo++)
      {
      for (int c = 0; c < casi; c++) percorrer(serie, baixo, c, RETE_LENTA);
      if (getenv("NV_FERMO_FOTO")) continue;
      for (int k = 0; k < 3; k++) { percorrer(serie, baixo, k, RETE_VUOTA); percorrer(serie, baixo, k, RETE_SALVATA); }
      percorrer(serie, baixo, 0, RETE_MUTA);
    }
    percorrerPessoa();
    if (getenv("NV_FERMO_FOTO")) break;
  }
  printf("%d walks of the page\n", caso);
  if (falhas) { printf("%d checks failed\n", falhas); return 1; }
  puts("PASS: nothing on the title page moves or is replaced while its data arrives");
  return 0;
}
