// Christmas opening. See natal.h.
#include "natal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int natal_periodo(int mes, int dia) { return (mes == 12 && dia >= 8) || (mes == 1 && dia <= 6); }

// "key N" lines, the format of ajustes.txt. The file is read here, and not through ajustes.c, because the animation is
// already on screen before the core has loaded its settings.
static int valorDe(const char *t, const char *chave, int padrao) {
  size_t n = strlen(chave);
  while (t && *t) {
    if (!strncmp(t, chave, n) && t[n] == ' ') return atoi(t + n + 1);
    t = strchr(t, '\n');
    if (t) t++;
  }
  return padrao;
}

int natal_quer(const char *ajustes, int mes, int dia) {
  if (!natal_periodo(mes, dia)) return 0;
  if (valorDe(ajustes, "aberturaNatalLocal", 0) != 0) return 0;   // V_LIGA: 0 = on
  if (valorDe(ajustes, "aberturaAppLocal", 0) == 2) return 0;     // "Direct": the person wants no opening at all
  return valorDe(ajustes, "animacoes", 0) != 1;                   // reduced animations
}

#if !defined(NV_ANDROID)
int natal_cobre(void) { return 0; }
int natal_visivel(void) { return 0; }
int natal_inteira(void) { return 1; }
int natal_sair(uint32_t ms, int zoom) { (void)ms; (void)zoom; return 0; }
#endif

#if defined(NV_ANDROID) || defined(NV_NATAL_TESTE)
#include <GLES2/gl2.h>
#include <webp/decode.h>
#include <math.h>

#define W 1920.0
#define H 1080.0
#define FPS 60.0
#define Q_CONTATO 91   // the hat touches the mark: puff of snow
#define Q_MAPA 138     // from here flakes can rest on the hat and on the mark
// Point of the screen of the SVG of the mark (design/logo-novo/simbolo.svg).
#define E 0.7654
#define SX(x) (945.9 + ((x) - 832.0) * E)
#define SY(y) (446.7 + ((y) - 408.0) * E)

static double lerp(double a, double b, double n) { return (1.0 - n) * a + n * b; }
static double prende(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static double suave(double x) { x = prende(x, 0.0, 1.0); return x * x * (3.0 - 2.0 * x); }

// ---- package (tools/natal-pacote.c) ------------------------------------------------------------------------------------
typedef struct { float x, y, w, h; uint16_t pw, ph; uint32_t off, tam; } Item;
typedef struct { uint32_t item; float z, rz; } Pose;
static struct {
  const uint8_t *p; size_t tam;
  Item *itens; Pose *poses; uint16_t (*letras)[2];
  int nQ, nItens, nLetras, itNome, itFermo, maxW, maxH;
} pk;

static void packLiberar(void) {
  free(pk.itens); free(pk.poses); free(pk.letras);
  memset(&pk, 0, sizeof pk);
}

int natal_pack(const uint8_t *p, size_t tam) {
  uint16_t c[4]; size_t pos = 12; int i;
  packLiberar();
  if (tam < 12 || memcmp(p, "NTL1", 4)) return 0;
  memcpy(c, p + 4, 8);
  pk.nQ = c[0]; pk.nItens = c[1]; pk.nLetras = c[2];
  if (pk.nQ <= Q_MAPA || pk.nItens < 3 || pk.nLetras > 24 ||
      tam < pos + sizeof(Item) * (size_t)pk.nItens + sizeof(Pose) * (size_t)pk.nQ + 4u * (size_t)pk.nLetras) { packLiberar(); return 0; }
  pk.itens = malloc(sizeof(Item) * (size_t)pk.nItens);
  pk.poses = malloc(sizeof(Pose) * (size_t)pk.nQ);
  pk.letras = malloc(4u * (size_t)pk.nLetras + 4u);
  if (!pk.itens || !pk.poses || !pk.letras) { packLiberar(); return 0; }
  memcpy(pk.itens, p + pos, sizeof(Item) * (size_t)pk.nItens); pos += sizeof(Item) * (size_t)pk.nItens;
  memcpy(pk.poses, p + pos, sizeof(Pose) * (size_t)pk.nQ); pos += sizeof(Pose) * (size_t)pk.nQ;
  memcpy(pk.letras, p + pos, 4u * (size_t)pk.nLetras);
  pk.itNome = pk.nItens - 2; pk.itFermo = pk.nItens - 1;
  for (i = 0; i < pk.nItens; i++) {
    const Item *t = &pk.itens[i];
    if (!t->pw || !t->ph || t->pw > 2048 || t->ph > 2048 || t->off > tam || t->tam > tam - t->off) { packLiberar(); return 0; }
    if (i < pk.itNome) { if (t->pw > pk.maxW) pk.maxW = t->pw; if (t->ph > pk.maxH) pk.maxH = t->ph; }
  }
  for (i = 0; i < pk.nQ; i++) if (pk.poses[i].item != 0xffffu && pk.poses[i].item >= (uint32_t)pk.itNome) { packLiberar(); return 0; }
  pk.p = p; pk.tam = tam;
  return 1;
}

static const Item *itemDe(int f) {
  if (!pk.p) return NULL;
  if (f < 0) return &pk.itens[pk.itFermo];
  if (f >= pk.nQ) f = pk.nQ - 1;
  return pk.poses[f].item == 0xffffu ? NULL : &pk.itens[pk.poses[f].item];
}
int natal_figura(int f) { const Item *t = itemDe(f); return t ? (int)(t - pk.itens) : -1; }
void natal_maior(int *w, int *h) { *w = pk.maxW; *h = pk.maxH; }
int natal_medida(int f, int *w, int *h) {
  const Item *t = itemDe(f);
  if (!t) return 0;
  *w = t->pw; *h = t->ph;
  return 1;
}
static int decodificar(const Item *t, uint8_t *px, int passo) {
  return t && WebPDecodeRGBAInto(pk.p + t->off, t->tam, px, (size_t)passo * t->ph, passo) != NULL;
}
int natal_decodificar(int f, uint8_t *px, int passo) { return decodificar(itemDe(f), px, passo); }

// ---- snow --------------------------------------------------------------------------------------------------------------
// Snowflake.update() of react-snowfall (MIT, Cahil Foley), same colour, speed and wind; the puff is the one of
// "Santa Hat Logo" (MIT, DHxWhy) with a fifth of its flakes. Licences in deploy/app/licencas/natal.txt.
typedef struct { int z, fixo, giu; double x, y, speed, wind, ns, nw, n, cf, r, a, inc; } Floco;
typedef struct { double x, y, vx, vy, r, l, e; } Grao;
#define N_FLOCOS 31
#define N_GRAOS 14
static Floco fl[N_FLOCOS]; static int nFl;
static Grao gr[N_GRAOS]; static int nGr;
static int32_t semente;
static int passos;            // film frames already lived
static uint8_t *mapa;         // alpha of the final picture, for the flakes that rest
static int mapaW, mapaH;

static double R(double a, double b) {
  uint32_t s, k;
  semente = (int32_t)((uint32_t)semente + 0x6D2B79F5u);
  s = (uint32_t)semente;
  k = (s ^ s >> 15) * (1u | s);
  k = (k + (k ^ k >> 7) * (61u | k)) ^ k;
  return a + (b - a) * ((double)(k ^ k >> 14) / 4294967296.0);
}
static void floco(int z, double x, double y, int fixo) {
  Floco *f = &fl[nFl++];
  memset(f, 0, sizeof *f);
  f->z = z; f->x = x; f->y = y; f->fixo = fixo;
  f->speed = R(1, 3); f->wind = R(-.5, 2); f->ns = R(1, 3); f->nw = R(-.5, 2);
  f->n = R(0, 200); f->cf = R(200, 300);
  f->r = z == 0 ? R(5, 7.5) : z == 1 ? R(8, 12.5) : R(22, 42);
  f->a = z == 0 ? R(.16, .3) : z == 1 ? R(.72, .95) : R(.09, .17);
}
static void semear(void) {
  static const double perto[6][2] = { {766,-230}, {845,-90}, {905,-330}, {1000,-60}, {1085,40}, {1060,-300} };
  int i; double x;
  semente = 11; nFl = nGr = 0; passos = 0;
  for (i = 0; i < 11; i++) { x = (i + R(.1, .9)) * W / 11; floco(0, x, R(0, H), 0); }
  for (i = 0; i < 9; i++)  { x = (i + R(.1, .9)) * W / 9;  floco(1, x, R(-80, H * .9), 0); }
  for (i = 0; i < 5; i++)  { x = (i + R(.1, .9)) * W / 5;  floco(2, x, R(-100, H), 0); }
  for (i = 0; i < 6; i++) floco(1, perto[i][0], perto[i][1], 1);
}
static int alfaEm(int x, int y) {
  const Item *t = &pk.itens[pk.itFermo];
  int i = (int)((x + .5 - t->x) / t->w * t->pw), j = (int)((y + .5 - t->y) / t->h * t->ph);
  return !mapa || x < t->x || y < t->y || i < 0 || j < 0 || i >= mapaW || j >= mapaH ? 0 : mapa[j * mapaW + i];
}
static int bordo(int x, int y) { int k; for (k = y - 12; k < y + 13; k++) if (alfaEm(x, k) > 140) return k; return -9999; }

void natal_passo(void) {
  static const double vz[3] = { .45, .95, 1.9 };
  int i;
  if (passos == Q_CONTATO) for (i = 0; i < N_GRAOS; i++) {
    double k = R(0, 1), d = k < .5 ? -1 : 1; Grao *g = &gr[nGr++];
    g->x = lerp(SX(690), SX(850), k) + R(-12, 12); g->y = lerp(SY(280), SY(195), k) + R(-9, 9);
    g->vx = d * R(14, 150); g->vy = -R(10, 120); g->r = R(3, 7.5); g->l = R(.55, 1.2); g->e = 0;
  }
  for (i = 0; i < nFl; i++) {
    Floco *f = &fl[i]; const double k = vz[f->z];
    if (f->giu) { f->giu++; continue; }
    f->x += (f->fixo ? f->wind * .25 : f->wind) * k; f->y += f->speed * k;
    if (f->x > W + f->r * 2) f->x = -f->r;
    if (f->y > H + f->r * 2) f->y = -f->r;
    f->speed = lerp(f->speed, f->ns, .01); f->wind = lerp(f->wind, f->nw, .01);
    if (f->n++ > f->cf) { f->ns = R(1, 3); f->nw = R(-.5, 2); f->n = 0; }
    // A flake rests where it meets the top edge of the hat or of the mark, if the edge is not steep, along its slope.
    if (passos >= Q_MAPA && mapa && f->z == 1) {
      int x = (int)f->x, y = (int)(f->y + f->r * .1), l, d;
      if (alfaEm(x, y) > 140 && alfaEm(x, y - 9) < 90 && (l = bordo(x - 8, y)) > -9999 && (d = bordo(x + 8, y)) > -9999 &&
          abs(l - d) < 13) { f->giu = 1; f->inc = atan2(d - l, 16); }
    }
  }
  for (i = 0; i < nGr; i++) {
    Grao *g = &gr[i]; const double h = 1.0 / FPS;
    g->e += h;
    if (g->e > g->l) continue;
    g->vy += 300 * h; g->vx *= 1 - 1.8 * h; g->x += g->vx * h; g->y += g->vy * h;
  }
  passos++;
}
int natal_quadro_atual(void) { int f = passos - 1; return f >= pk.nQ ? pk.nQ - 1 : f; }
int natal_quadro_ultimo(void) { return pk.nQ - 1; }

// ---- drawing -----------------------------------------------------------------------------------------------------------
static GLuint prog, progFuro, tFloco, tNome, tQuadro[3], tFermo;
static GLint uTela, uFuro, uAlt, uCor, uRaio;
static int vez = -1, quadroNaTex = -1, fermoLinhas, fermoPronto;
static struct { float x, y, u, v, a; } vert[6 * 64];
static int nVert;

static GLuint sombra(GLenum tipo, const char *s) {
  GLuint o = glCreateShader(tipo); GLint ok = 0;
  glShaderSource(o, 1, &s, NULL); glCompileShader(o); glGetShaderiv(o, GL_COMPILE_STATUS, &ok);
  if (!ok) { char m[400] = ""; glGetShaderInfoLog(o, sizeof m, NULL, m); printf("[natal] shader: %s\n", m); glDeleteShader(o); return 0; }
  return o;
}
static GLuint programa(const char *v, const char *f) {
  GLuint a = sombra(GL_VERTEX_SHADER, v), b = sombra(GL_FRAGMENT_SHADER, f), p; GLint ok = 0;
  if (!a || !b) return 0;
  p = glCreateProgram();
  glAttachShader(p, a); glAttachShader(p, b);
  glBindAttribLocation(p, 0, "p"); glBindAttribLocation(p, 1, "t");
  glLinkProgram(p); glDeleteShader(a); glDeleteShader(b);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) { glDeleteProgram(p); return 0; }
  return p;
}
static GLuint textura(int w, int h, const void *px) {
  GLuint t;
  glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  return t;
}
// Radial gradients of the film: left the sharp flake, right the out-of-focus one.
static void pintarFlocos(uint8_t *px) {
  static const float nit[4][5] = { {0,232,237,255,1}, {.38f,226,232,254,.92f}, {.7f,222,228,253,.32f}, {1,222,228,253,0} };
  static const float mac[4][5] = { {0,222,228,253,1}, {.45f,222,228,253,.55f}, {1,222,228,253,0}, {1.01f,222,228,253,0} };
  int s, x, y, i, k;
  for (s = 0; s < 2; s++) for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) {
    const float (*g)[5] = s ? mac : nit; uint8_t *o = px + 4 * (y * 128 + x + 64 * s);
    float d = hypotf(x + .5f - 32.0f, y + .5f - 32.0f) / 32.0f, c[4], u;
    if (d > 1.0f) d = 1.0f;
    for (i = 0; i < 2 && d > g[i + 1][0]; i++) ;
    u = (d - g[i][0]) / (g[i + 1][0] - g[i][0]);
    for (k = 0; k < 4; k++) c[k] = g[i][k + 1] + (g[i + 1][k + 1] - g[i][k + 1]) * u;
    for (k = 0; k < 3; k++) o[k] = (uint8_t)(c[k] * c[3] + .5f);
    o[3] = (uint8_t)(c[3] * 255.0f + .5f);
  }
}

int natal_gl_iniciar(void) {
  static const char *vs =
    "attribute vec2 p; attribute vec3 t; varying mediump vec3 v; uniform vec2 tela;\n"
    "void main(){ v = t; gl_Position = vec4(p.x*tela.x-1.0, 1.0-p.y*tela.y, 0.0, 1.0); }";
  static const char *fs =
    "precision mediump float; varying mediump vec3 v; uniform sampler2D tex;\n"
    "void main(){ gl_FragColor = texture2D(tex, v.xy) * v.z; }";
  static const char *vf = "attribute vec2 p; attribute vec3 t; void main(){ gl_Position = vec4(p, 0.0, 1.0) + 0.0*t.x; }";
  // Signed distance to the rounded play of the mark, in units of its SVG.
  static const char *ff =
    "precision highp float; uniform vec4 m; uniform float alt; uniform float esc; uniform vec4 cor;\n"
    "float lado(vec2 p, vec2 a, vec2 b){ vec2 q = p-a, d = b-a; return length(q - d*clamp(dot(q,d)/dot(d,d), 0.0, 1.0)); }\n"
    "void main(){ vec2 f = vec2(gl_FragCoord.x, alt-gl_FragCoord.y);\n"
    " vec2 p = vec2(m.x*f.x-m.y*f.y+m.z, m.y*f.x+m.x*f.y+m.w);\n"
    " vec2 a = vec2(804.0,377.86), b = vec2(854.46,408.0), c = vec2(804.0,438.14);\n"
    " float d = min(lado(p,a,b), min(lado(p,b,c), lado(p,c,a)));\n"
    " vec2 ab = b-a, pa = p-a, cb = c-b, pb = p-b;\n"
    " if (p.x > a.x && ab.x*pa.y-ab.y*pa.x > 0.0 && cb.x*pb.y-cb.y*pb.x > 0.0) d = -d;\n"
    " gl_FragColor = cor * clamp(0.5-(d-9.0)*esc, 0.0, 1.0); }";
  uint8_t *px; int i; const Item *n;
  if (!pk.p) return 0;
  semear();
  prog = programa(vs, fs); progFuro = programa(vf, ff);
  n = &pk.itens[pk.itNome];
  px = malloc((size_t)(n->pw * n->ph > 128 * 64 ? n->pw * n->ph : 128 * 64) * 4u);
  if (!prog || !progFuro || !px) {   // the package stays: the decoding thread may be reading it. The caller closes it
    free(px); glDeleteProgram(prog); glDeleteProgram(progFuro); prog = progFuro = 0;
    return 0;
  }
  uTela = glGetUniformLocation(prog, "tela");
  uFuro = glGetUniformLocation(progFuro, "m"); uAlt = glGetUniformLocation(progFuro, "alt");
  uRaio = glGetUniformLocation(progFuro, "esc"); uCor = glGetUniformLocation(progFuro, "cor");
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  pintarFlocos(px); tFloco = textura(128, 64, px);
  if (decodificar(n, px, n->pw * 4)) tNome = textura(n->pw, n->ph, px);
  free(px);
  // Three textures in turn: the one being drawn is never the one being written, so the driver does not have to wait.
  for (i = 0; i < 3; i++) tQuadro[i] = textura(pk.maxW, pk.maxH, NULL);
  tFermo = textura(pk.itens[pk.itFermo].pw, pk.itens[pk.itFermo].ph, NULL);
  vez = quadroNaTex = -1; fermoLinhas = fermoPronto = 0;
  return 1;
}

void natal_dar_quadro(int f, const uint8_t *px, int passo) {
  const Item *t = itemDe(f);
  if (!t || passo != t->pw * 4) return;
  vez = (vez + 1) % 3;
  glBindTexture(GL_TEXTURE_2D, tQuadro[vez]);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, t->pw, t->ph, GL_RGBA, GL_UNSIGNED_BYTE, px);
  quadroNaTex = f;
}
int natal_dar_fermo(const uint8_t *px, int passo, int linhas) {
  const Item *t = itemDe(-1); int i, n;
  if (!t || fermoPronto || passo != t->pw * 4) return 1;
  if (!mapa && (mapa = malloc((size_t)t->pw * t->ph)) != NULL) {
    for (i = 0; i < t->pw * t->ph; i++) mapa[i] = px[i * 4 + 3];
    mapaW = t->pw; mapaH = t->ph;
  }
  n = t->ph - fermoLinhas; if (n > linhas) n = linhas;
  glBindTexture(GL_TEXTURE_2D, tFermo);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, fermoLinhas, t->pw, n, GL_RGBA, GL_UNSIGNED_BYTE, px + (size_t)fermoLinhas * passo);
  fermoLinhas += n;
  fermoPronto = fermoLinhas >= t->ph;
  return fermoPronto;
}

static void soltar(GLuint tex) {
  if (nVert) { glBindTexture(GL_TEXTURE_2D, tex); glDrawArrays(GL_TRIANGLES, 0, nVert); }
  nVert = 0;
}
// Quad centred on (x,y), half sizes a,b, turned by `ang`, part u0..u1 v0..v1 of the texture.
static void quad(double x, double y, double a, double b, double ang, double u0, double v0, double u1, double v1, double alfa) {
  static const signed char c[6][2] = { {-1,-1}, {1,-1}, {-1,1}, {-1,1}, {1,-1}, {1,1} };
  double co = cos(ang), si = sin(ang); int i;
  if (alfa <= .002 || nVert + 6 > (int)(sizeof vert / sizeof *vert)) return;
  if (x + a + b < 0 || x - a - b > W || y + a + b < 0 || y - a - b > H) return;
  for (i = 0; i < 6; i++, nVert++) {
    double dx = c[i][0] * a, dy = c[i][1] * b;
    vert[nVert].x = (float)(x + dx * co - dy * si); vert[nVert].y = (float)(y + dx * si + dy * co);
    vert[nVert].u = (float)(c[i][0] < 0 ? u0 : u1); vert[nVert].v = (float)(c[i][1] < 0 ? v0 : v1);
    vert[nVert].a = (float)alfa;
  }
}
// The zoom of the exit, around the play.
static double zs, zx, zy;
#define ZX(x) (zx + ((x) - zx) * zs)
#define ZY(y) (zy + ((y) - zy) * zs)
static void retangulo(double x, double y, double w, double h, double u0, double v0, double u1, double v1, double a) {
  quad(ZX(x + w * .5), ZY(y + h * .5), w * .5 * zs, h * .5 * zs, 0, u0, v0, u1, v1, a);
}
static void flocos(int z, double a) {
  int i; double r;
  for (i = 0; i < nFl; i++) if (fl[i].z == z && !fl[i].giu) {
    r = fl[i].r * sqrt(zs) * (z == 2 ? 1.6 : 1.0);
    quad(ZX(fl[i].x), ZY(fl[i].y), r, r, 0, z == 2 ? .5 : 0, 0, z == 2 ? 1 : .5, 1, fl[i].a * a);
  }
}
static void imagem(const Item *t, GLuint tex, int tw, int th, double a) {
  // Half a texel in: outside the picture the texture keeps the previous one.
  double u = .5 / tw, v = .5 / th, mx = .5 * t->w / t->pw, my = .5 * t->h / t->ph;
  retangulo(t->x + mx, t->y + my, t->w - 2 * mx, t->h - 2 * my, u, v, (t->pw - .5) / tw, (t->ph - .5) / th, a);
  soltar(tex);
}
static void apagar(int vw, int vh, const float *m, float alt, float esc, float a, float branco) {
  static const float cheio[4][2] = { {-1,-1}, {1,-1}, {-1,1}, {1,1} };
  glUseProgram(progFuro);
  glUniform4fv(uFuro, 1, m); glUniform1f(uAlt, alt); glUniform1f(uRaio, esc);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, cheio);
  glDisableVertexAttribArray(1);
  glViewport(0, 0, vw, vh);
  glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);          // takes the opening away...
  glUniform4f(uCor, a, a, a, a); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  if (branco > .002f) {                                  // ...and leaves the white of the play, which fades into the app
    glBlendFunc(GL_ONE, GL_ONE);
    glUniform4f(uCor, branco, branco, branco, branco); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }
  glEnableVertexAttribArray(1);
}

void natal_desenhar(int vw, int vh, float saida, int zoom) {
  const double t = passos / FPS, k = fmin(vw / W, vh / H);
  const double ox = (vw - W * k) * .5, oy = (vh - H * k) * .5;
  const double na = prende((t - .05) / .9, 0, 1);
  double vis = 1, p = 0, pc = 0; int i, f = natal_quadro_atual();
  zs = 1; zx = SX(819); zy = SY(408);
  if (saida >= 0) {
    p = prende(saida, 0, 1);
    p = p < .5 ? 2 * p * p : 1 - 2 * (1 - p) * (1 - p);
    if (saida >= 1) { glViewport(0, 0, vw, vh); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT); return; }
    if (zoom) {
      // Mask zoom of the Twitter opening, as rebuilt in the React Native blog: 1 > .8 > 70.
      pc = p * 100;
      zs = pc < 10 ? lerp(1, .8, pc / 10) : lerp(.8, 70, pow((pc - 10) / 90, 1.6));
      vis = 1 - prende((pc - 4) / 30, 0, 1);
    }
  }
  glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE); glDisable(GL_DITHER);
  glClearColor(14 / 255.0f, 15 / 255.0f, 18 / 255.0f, 1); glClear(GL_COLOR_BUFFER_BIT);
  glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  glViewport((GLint)lround(ox), (GLint)lround(oy), (GLsizei)lround(W * k), (GLsizei)lround(H * k));
  glActiveTexture(GL_TEXTURE0); glBindBuffer(GL_ARRAY_BUFFER, 0);
  glUseProgram(prog); glUniform2f(uTela, 2.0f / (float)W, 2.0f / (float)H);
  glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof *vert, &vert[0].x);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof *vert, &vert[0].u);

  flocos(0, na * vis); soltar(tFloco);
  if (tNome) {                                           // the name, one letter after the other
    const Item *n = &pk.itens[pk.itNome]; const double c = n->w / n->pw;
    for (i = 0; i < pk.nLetras; i++) {
      double q = prende((t - .42 - i * .045) / .6, 0, 1), e = 1 - pow(1 - q, 4), a = pk.letras[i][0], b = pk.letras[i][1];
      if (q > 0) retangulo(n->x + a * c, n->y + (1 - e) * 26, (b - a) * c, n->h, a / n->pw, 0, b / n->pw, 1, e);
    }
    soltar(tNome);
  }
  // At rest and up to 1:1 the frame made for this grid is the sharpest; beyond that, the large still.
  if (zs > 1 && fermoPronto && f >= pk.nQ - 1) {
    const Item *n = &pk.itens[pk.itFermo]; imagem(n, tFermo, n->pw, n->ph, 1);
  } else if (vez >= 0 && itemDe(quadroNaTex)) imagem(itemDe(quadroNaTex), tQuadro[vez], pk.maxW, pk.maxH, 1);
  for (i = 0; i < nFl; i++) if (fl[i].giu) {
    double q = suave(fl[i].giu / 16.0);
    quad(ZX(fl[i].x), ZY(fl[i].y), fl[i].r * (1 + .35 * q) * zs, fl[i].r * (1 - .42 * q) * zs, fl[i].inc * q, 0, 0, .5, 1,
         lerp(fl[i].a, .96, q));
  }
  flocos(1, na * vis);
  for (i = 0; i < nGr; i++) if (gr[i].e <= gr[i].l)
    quad(gr[i].x, gr[i].y, gr[i].r, gr[i].r, 0, 0, 0, .5, 1, .95 * pow(1 - gr[i].e / gr[i].l, .8));
  flocos(2, na * vis); soltar(tFloco);

  if (saida >= 0 && !zoom) {
    static const float todo[4] = { 0, 0, 820, 408 };     // every pixel falls inside the play: a plain fade
    apagar(vw, vh, todo, (float)vh, 1, (float)p, 0);
  } else if (saida >= 0) {
    // Pixel -> screen of the film -> without the zoom -> without the tilt the mark took under the hat -> SVG.
    const Pose *q = &pk.poses[f < 0 ? 0 : f];
    const double c = cos(-q->rz), s = sin(-q->rz), e = 1 / (k * zs), ax = SX(812), ay = SY(618);
    double x0, y0, X, Y; float m[4];
    x0 = (-ox / k - zx) / zs + zx; y0 = (-oy / k - zy) / zs + zy;      // where pixel (0,0) falls
    X = x0 - ax; Y = y0 - (ay - q->z * 100 * E);
    m[0] = (float)(c * e / E); m[1] = (float)(s * e / E);
    m[2] = (float)(832 + (c * X - s * Y + ax - 945.9) / E); m[3] = (float)(408 + (s * X + c * Y + ay - 446.7) / E);
    apagar(vw, vh, m, (float)vh, (float)(E * zs * k), 1, (float)(1 - prende((pc - 6) / 12, 0, 1)));
  }
}

void natal_gl_fim(void) {
  if (prog) glDeleteProgram(prog);
  if (progFuro) glDeleteProgram(progFuro);
  if (tFloco) glDeleteTextures(1, &tFloco);
  if (tNome) glDeleteTextures(1, &tNome);
  if (tFermo) glDeleteTextures(1, &tFermo);
  if (tQuadro[0]) glDeleteTextures(3, tQuadro);
  prog = progFuro = tFloco = tNome = tFermo = tQuadro[0] = tQuadro[1] = tQuadro[2] = 0;
  free(mapa); mapa = NULL;
  packLiberar();
}
#endif
