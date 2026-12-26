// Casa (2026-12-26): the wall of posters behind the profile choice (psestilos.c, style Films)
// must drift as an endless ring. Before, each column jumped one card back every time its
// offset wrapped (every 21 to 37 seconds): on the TV it "jerked and started again".
//
// What this test checks, with no window, no SDL and no network (the stand-ins below record
// every gfx_rect/gfx_cor asked by psestilos_desenhar, same idea as psestilos_luz_barra.c):
//   1. over 240 seconds (6 to 11 wraps per column) no visible poster changes place or
//      picture between two frames: every card continues the card of the frame before;
//   2. after ten hours on the screen the drift still moves in even steps;
//   3. a poster whose texture arrives late fades in, and one that is already in memory when
//      the screen opens shows at once;
//   4. a wall that arrives on an empty screen rises from black instead of popping in;
//   5. moving the focus to another profile in the middle of a cross-fade never makes a wall
//      appear or vanish in one frame;
//   6. the same poster is never in two neighbouring columns at once (4 posters or more), nor
//      in columns two apart (9 or more).
#include "../src/psestilos.h"
#include "../src/gfx.h"
#include "../src/layout.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define GIRO   (-0.16f)
#define CW     245.0f
#define CH     368.0f
#define PASSO  410.0f

// --- STAND-INS ----------------------------------------------------------------
typedef struct { float x, y, a; GLuint tex; } Carta;
static Carta cartas[2][192];      // posters (GFX_CARD), this frame and the one before
static int   nCartas[2], qual;
static Carta fundos[128];         // dark cards with no poster yet (gfx_cor)
static int   nFundos;

void gfx_rect(GfxRect r, GLuint tex, GfxModo m, float foco, float parx, float pary,
              float raio, float cr, float cg, float cb, float ca) {
  (void)foco; (void)parx; (void)pary; (void)raio; (void)cr; (void)cg; (void)cb;
  if (m != GFX_CARD) return;
  assert(nCartas[qual] < 192);
  cartas[qual][nCartas[qual]++] = (Carta){ r.x, r.y, ca, tex };
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio; (void)cr; (void)cg; (void)cb;
  if (r.w != CW) return;          // the black backdrop of the screen is not a card
  assert(nFundos < 128);
  fundos[nFundos++] = (Carta){ r.x, r.y, ca, 0 };
}
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
int  gfx_efeitos_leves(void)  { return 0; }
int  gfx_efeitos_minimos(void) { return 0; }
float gfx_tex_aspect_atual, gfx_card_forcar_cover_atual, gfx_card_veu_tela_atual;

// Each profile (1, 2, 3) has its own 12 pictures: profile p owns u(12*(p-1)) .. u(12*p-1).
static int  nParede;              // posters of the profile's own wall
static int  chegou[48];           // which textures are ready
static char urls[48][16];
int psparede_n(int i) { (void)i; return nParede; }
const char *psparede_url(int i, int k) { return urls[(i - 1) * 12 + k]; }
void tex_cache_marcar_larg(int grupo, const char *u, float l, int e, int u2) {
  (void)grupo; (void)u; (void)l; (void)e; (void)u2;
}
GLuint tex_obter_larg_qualquer(const char *c, float l) {
  int k = (c[1] - '0') * 10 + (c[2] - '0');
  (void)l;
  return chegou[k] ? (GLuint)(k + 1) : 0;
}
float tex_aspecto(const char *c) { (void)c; return 0.667f; }

#undef glTexImage2D
int perftv_enabled, perftv_uploads;
void glGenTextures(GLsizei n, GLuint *t) { assert(n == 1 && t); *t = 1; }
void glBindTexture(GLenum a, GLuint b) { (void)a; (void)b; }
void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei d, GLsizei e, GLint f,
                  GLenum g, GLenum h, const GLvoid *i) {
  (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i;
}

static void confere(const char *o_que, int ok) {
  printf("%s  %s\n", ok ? "ok " : "FALHA", o_que);
  assert(ok);
}

// A card that cannot be seen: its centre, once the wall is rotated, is more than 200 px outside
// the screen (half a card is at most 201 px once tilted). Those may enter or leave the list.
static int foraDaTela(const Carta *c) {
  float cx = c->x + CW * 0.5f - NV_TELA_W * 0.5f, cy = c->y + CH * 0.5f - NV_TELA_H * 0.5f;
  float rx = cx * cosf(GIRO) - cy * sinf(GIRO) + NV_TELA_W * 0.5f;
  float ry = cx * sinf(GIRO) + cy * cosf(GIRO) + NV_TELA_H * 0.5f;
  return rx < -200.0f || rx > NV_TELA_W + 200.0f || ry < -200.0f || ry > NV_TELA_H + 200.0f;
}

// The card of `de` that continues `c`: same column, same picture, less than `folga` px away.
static const Carta *continua(const Carta *c, int de, float folga) {
  int i;
  for (i = 0; i < nCartas[de]; i++) {
    const Carta *o = &cartas[de][i];
    if (fabsf(o->x - c->x) < 0.01f && o->tex == c->tex && fabsf(o->y - c->y) <= folga) return o;
  }
  return NULL;
}

static void quadro(PSCena *c, float dt) {
  qual ^= 1;
  nCartas[qual] = 0; nFundos = 0;
  psestilos_atualizar(dt, c, PS_FUNDO_FILMES);
  psestilos_desenhar(c, PS_FUNDO_FILMES, 1.0f);
}

static void cena(PSCena *c, int n, int prontas) {
  int i;
  memset(c, 0, sizeof *c);
  c->xFoco = 960.0f; c->perfil = 1;
  nParede = n;
  for (i = 0; i < 48; i++) { snprintf(urls[i], sizeof urls[i], "u%02d", i); chegou[i] = prontas; }
  psestilos_iniciar();
  nCartas[0] = nCartas[1] = 0; qual = 0;
}

// How many pairs of cards of this frame show the same picture in columns `passo` apart.
static int repetidas(int passo) {
  int i, j, n = 0;
  for (i = 0; i < nCartas[qual]; i++)
    for (j = i + 1; j < nCartas[qual]; j++)
      if (cartas[qual][i].tex == cartas[qual][j].tex &&
          fabsf(fabsf(cartas[qual][i].x - cartas[qual][j].x) - (float)passo * (CW + 42.0f)) < 0.01f) n++;
  return n;
}
static int vizinhas, aDuas;       // summed by saltos() over its frames

// Runs `quadros` frames and counts the visible cards that do not continue a card of the frame
// before (or that are not continued by one of this frame): each one is a jump on the screen.
// `desvio`: how far the worst step was from the step its column should make in one frame.
static int saltos(PSCena *c, int quadros, float dt, float folga, float *desvio) {
  int f, i, n = 0;
  if (desvio) *desvio = 0.0f;
  vizinhas = aDuas = 0;
  quadro(c, dt);
  for (f = 1; f < quadros; f++) {
    quadro(c, dt);
    vizinhas += repetidas(1); aDuas += repetidas(2);
    for (i = 0; i < nCartas[qual]; i++) {
      const Carta *k = &cartas[qual][i], *o;
      if (foraDaTela(k)) continue;
      o = continua(k, qual ^ 1, folga);
      if (!o) { n++; continue; }
      if (desvio) {
        float p = fabsf(k->y - o->y), d = 1e9f; int v;
        for (v = 11; v <= 19; v += 4) if (fabsf(p - (float)v * dt) < d) d = fabsf(p - (float)v * dt);
        if (d > *desvio) *desvio = d;
      }
    }
    for (i = 0; i < nCartas[qual ^ 1]; i++) {
      const Carta *k = &cartas[qual ^ 1][i];
      if (!foraDaTela(k) && !continua(k, qual, folga)) n++;
    }
  }
  return n;
}

int main(void) {
  static const int NS[] = { 4, 5, 6, 7, 8, 9, 10, 11, 12 };
  PSCena c;
  char txt[160];
  float dt = 1.0f / 60.0f, desvio;
  int i, n;

  // 1. 240 s at 60 fps: 11 wraps of the fast columns (19 px/s), 8 of the middle ones, 6 of the
  // slow ones. The fastest card moves 0.32 px per frame: 0.5 px of slack.
  for (i = 0; i < (int)(sizeof NS / sizeof NS[0]); i++) {
    cena(&c, NS[i], 1);
    n = saltos(&c, 240 * 60, dt, 0.5f, NULL);
    snprintf(txt, sizeof txt, "%2d posters, 240 s: no card jumps at the wraps (jumps seen: %d)", NS[i], n);
    confere(txt, n == 0);
    confere("   the wall is on the screen", nCartas[qual] >= 20);
    // 6. Counted on every card sent to the GPU in those 240 s, visible or not.
    if (NS[i] >= 4) {
      snprintf(txt, sizeof txt, "   never the same poster in two neighbouring columns (seen: %d)", vizinhas);
      confere(txt, vizinhas == 0);
    }
    if (NS[i] >= 9) {
      snprintf(txt, sizeof txt, "   nor in columns two apart (seen: %d)", aDuas);
      confere(txt, aDuas == 0);
    }
  }

  // The same with uneven frames (a TV that drops to 30 fps now and then).
  cena(&c, 12, 1);
  { int f; n = 0;
    quadro(&c, dt);
    for (f = 1; f < 6000; f++) {
      float d = (f % 7 == 0) ? 1.0f / 30.0f : (f % 11 == 0) ? 0.05f : dt;
      int k;
      quadro(&c, d);
      for (k = 0; k < nCartas[qual]; k++)
        if (!foraDaTela(&cartas[qual][k]) && !continua(&cartas[qual][k], qual ^ 1, 1.0f)) n++;
    }
    snprintf(txt, sizeof txt, "uneven frames: no card jumps (jumps seen: %d)", n);
    confere(txt, n == 0); }

  // 2. Ten hours later: the steps stay even. A column moves 11/60, 15/60 or 19/60 px per frame
  // (0.183, 0.250, 0.317): every step seen must be one of those, within 0.01 px. With the clock
  // in float the steps at this point were up to 0.05 px off, a different amount on each frame.
  cena(&c, 12, 1);
  quadro(&c, dt);
  quadro(&c, 36000.0f);
  n = saltos(&c, 1200, dt, 0.5f, &desvio);
  snprintf(txt, sizeof txt, "after 10 h: no jumps (%d) and even steps (worst step off by %.4f px)", n, desvio);
  confere(txt, n == 0 && desvio < 0.01f);

  // 3a. Textures already in memory when the screen opens: full posters in the first frame.
  cena(&c, 12, 1);
  quadro(&c, dt);
  { float a = 0.0f;
    for (i = 0; i < nCartas[qual]; i++) if (fabsf(cartas[qual][i].x - 816.5f) < 0.01f) a = cartas[qual][i].a;
    snprintf(txt, sizeof txt, "posters in memory show at once at opening (alpha %.3f)", a);
    confere(txt, nFundos == 0 && a > 0.47f); }

  // 3b. Textures that arrive later: dark cards first, then the poster rises in about 0.30 s.
  cena(&c, 12, 0);
  for (i = 0; i < 30; i++) quadro(&c, dt);
  confere("no texture yet: only dark cards", nCartas[qual] == 0 && nFundos >= 20);
  for (i = 0; i < 48; i++) chegou[i] = 1;
  { float a, antes = 0.0f, primeiro = -1.0f; int f, sobe = 1, cheio = -1, fundoNoFim;
    for (f = 0; f < 30; f++) {
      quadro(&c, dt);
      a = 0.0f;
      for (i = 0; i < nCartas[qual]; i++) if (fabsf(cartas[qual][i].x - 816.5f) < 0.01f) a = cartas[qual][i].a;
      if (f == 0) primeiro = a;
      if (a < antes - 0.0001f) sobe = 0;
      if (cheio < 0 && a > 0.47f) cheio = f;
      antes = a;
    }
    fundoNoFim = nFundos;
    snprintf(txt, sizeof txt, "late poster fades in: first frame alpha %.3f, full after %d frames", primeiro, cheio + 1);
    confere(txt, primeiro < 0.05f && sobe && cheio >= 14 && cheio <= 20);
    confere("   the dark cards are gone once the posters are in", fundoNoFim == 0); }

  // 3c. Reduced animations: no fade, the poster is whole in the frame its texture arrives.
  cena(&c, 12, 0);
  c.reduzida = 1;
  for (i = 0; i < 5; i++) quadro(&c, dt);
  for (i = 0; i < 48; i++) chegou[i] = 1;
  quadro(&c, dt);
  { float a = 0.0f;
    for (i = 0; i < nCartas[qual]; i++) if (fabsf(cartas[qual][i].x - 816.5f) < 0.01f) a = cartas[qual][i].a;
    confere("reduced animations: the late poster shows whole, no fade", nFundos == 0 && a > 0.47f); }

  // 4. The list arrives with the screen already open (catalogue mural at a cold start): the
  // wall rises from black in under a second.
  { static const char *mural[9] = { "u00", "u01", "u02", "u03", "u04", "u05", "u06", "u07", "u08" };
    float a0 = -1.0f, a = 0.0f; int f;
    cena(&c, 0, 1);
    for (i = 0; i < 20; i++) quadro(&c, dt);
    confere("no list yet: nothing drawn", nCartas[qual] == 0 && nFundos == 0);
    c.mural = mural; c.muralN = 9;
    for (f = 0; f < 60; f++) {
      quadro(&c, dt);
      a = 0.0f;
      for (i = 0; i < nCartas[qual]; i++) if (fabsf(cartas[qual][i].x - 816.5f) < 0.01f) a = cartas[qual][i].a;
      if (f == 0) a0 = a;
    }
    snprintf(txt, sizeof txt, "a wall that arrives late rises from black (first frame alpha %.3f, then %.3f)", a0, a);
    confere(txt, a0 < 0.02f && a > 0.47f); }

  // 5. Focus on profile 1, then 2, then 3 while the wall of 2 is still half way in. The alpha
  // of each wall (card of the middle column) may only move by a small step per frame: the
  // steepest frame of the 0.9 s cross-fade is 0.475 * 1.5 / 54 = 0.013.
  { float antes[3] = { 0, 0, 0 }, agora[3], pior = 0.0f; int f, w;
    cena(&c, 12, 1);
    for (f = 0; f < 200; f++) {
      c.perfil = f < 30 ? 1 : f < 50 ? 2 : 3;
      quadro(&c, dt);
      agora[0] = agora[1] = agora[2] = 0.0f;
      for (i = 0; i < nCartas[qual]; i++)
        if (fabsf(cartas[qual][i].x - 816.5f) < 0.01f) agora[(cartas[qual][i].tex - 1) / 12] = cartas[qual][i].a;
      for (w = 0; w < 3; w++) {
        if (f > 0 && fabsf(agora[w] - antes[w]) > pior) pior = fabsf(agora[w] - antes[w]);
        antes[w] = agora[w];
      }
    }
    snprintf(txt, sizeof txt, "profile changed mid cross-fade: no wall pops (worst step of alpha %.4f)", pior);
    confere(txt, pior < 0.03f);
    confere("   and the wall of the last profile is the one left", agora[2] > 0.47f && agora[0] == 0.0f && agora[1] == 0.0f); }

  puts("PASS: psestilos_parede_anel");
  return 0;
}
