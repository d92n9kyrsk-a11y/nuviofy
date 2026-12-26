// Casa (2026-12-26): packs the Christmas opening (src/natal.c) from the rendered frames. Runs on the PC, never in the app.
//   natal-pacote <folder with NNNN.png and fermo.png> <motoA.json as "al z rz" lines> <logo-novo-marca.png> <out.pack> <quality>
// Every frame is resampled to the 1080p pixel grid it will be shown on, cropped to what it draws and stored as lossy WebP
// with premultiplied colour, so the TV uploads it as it comes out of the decoder.
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <webp/encode.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define QUADROS 175          // the film stops moving here
#define QX 609.3             // where the 700x933 render sits on the 1920x1080 screen
#define QY (-54.6)
#define QW 551.1
#define LX 661.0             // the mark (1000x746) in the film: 0.6 scale, centred
#define LY 271.5
#define LK 0.6

typedef struct { float x, y, w, h; uint16_t pw, ph; uint32_t off, tam; } Item;
typedef struct { int w, h; float *p; } Img;   // premultiplied RGBA, 0..1

static Img ler(const char *f) {
  Img i = { 0, 0, NULL };
  SDL_Surface *s = IMG_Load(f), *c;
  int x, y, k;
  if (!s) return i;
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(s);
  i.w = c->w; i.h = c->h; i.p = malloc(sizeof(float) * 4 * (size_t)i.w * (size_t)i.h);
  for (y = 0; y < i.h; y++) for (x = 0; x < i.w; x++) {
    const uint8_t *q = (const uint8_t *)c->pixels + y * c->pitch + x * 4;
    float *o = i.p + 4 * ((size_t)y * i.w + x), a = q[3] / 255.0f;
    for (k = 0; k < 3; k++) o[k] = q[k] / 255.0f * a;
    o[3] = a;
  }
  SDL_FreeSurface(c);
  return i;
}

static double lanczos(double x) {
  x = fabs(x);
  if (x < 1e-9) return 1.0;
  if (x >= 2.0) return 0.0;
  return 2.0 * sin(M_PI * x) * sin(M_PI * x / 2.0) / (M_PI * M_PI * x * x);
}
// 1-D pass: n output samples; output pixel j covers source position (j + 0.5 - desl) * passo.
static void eixo(const float *in, int inW, int linhas, int passoIn, int saltoIn, float *out, int n, int passoOut, int saltoOut,
                 double desl, double passo) {
  int j, l, k, m;
  double r = 2.0 * (passo > 1.0 ? passo : 1.0);
  for (j = 0; j < n; j++) {
    double c = (j + 0.5 - desl) * passo - 0.5, soma = 0.0, peso[64];
    int a = (int)ceil(c - r), b = (int)floor(c + r), np = 0;
    if (b - a > 63) b = a + 63;
    for (m = a; m <= b; m++) { peso[np] = lanczos((m - c) / (r / 2.0)); soma += peso[np++]; }
    for (l = 0; l < linhas; l++) for (k = 0; k < 4; k++) {
      double v = 0.0;
      for (m = a; m <= b; m++) if (m >= 0 && m < inW) v += peso[m - a] * in[l * saltoIn + m * passoIn + k];
      out[l * saltoOut + j * passoOut + k] = (float)(v / soma);
    }
  }
}
// Only the part of the screen the render covers: TX..TX+TW, 0..TH.
#define TX 608
#define TW 554
#define TH 682
static Img naTela(Img s, double x, double y, double w) {
  Img t = { TW, TH, NULL }, m = { TW, s.h, NULL };
  double passo = s.w / w;
  m.p = calloc(4 * (size_t)m.w * (size_t)m.h, sizeof(float));
  t.p = calloc(4 * (size_t)t.w * (size_t)t.h, sizeof(float));
  eixo(s.p, s.w, s.h, 4, s.w * 4, m.p, m.w, 4, m.w * 4, x - TX, passo);
  eixo(m.p, m.h, m.w, m.w * 4, 4, t.p, t.h, t.w * 4, 4, y, passo);
  free(m.p);
  return t;
}

static uint8_t *dados; static size_t usado, cabe;
static Item itens[256]; static int nItens;
static float qual;

// Crops to what is visible and stores; `ex` = screen units per image pixel.
static int guardar(Img i, float al, double x0, double y0, double ex) {
  int a = i.w, b = -1, c = i.h, d = -1, x, y, k; uint8_t *px, *w = NULL; size_t n;
  WebPConfig cf; WebPPicture pic; WebPMemoryWriter mw;
  for (y = 0; y < i.h; y++) for (x = 0; x < i.w; x++)
    if (i.p[4 * ((size_t)y * i.w + x) + 3] * al > 1.5f / 255.0f) { if (x < a) a = x; if (x > b) b = x; if (y < c) c = y; if (y > d) d = y; }
  if (b < 0) return 0xffff;
  // one empty pixel around, so the bilinear edge fades instead of smearing; even size for the chroma planes
  if (a > 0) a--; if (c > 0) c--; if (b < i.w - 1) b++; if (d < i.h - 1) d++;
  if ((b - a) % 2 == 0) { if (b < i.w - 1) b++; else if (a > 0) a--; }
  if ((d - c) % 2 == 0) { if (d < i.h - 1) d++; else if (c > 0) c--; }
  { int W = b - a + 1, H = d - c + 1; Item *t = &itens[nItens];
    px = malloc(4 * (size_t)W * (size_t)H);
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
      const float *q = i.p + 4 * ((size_t)(y + c) * i.w + x + a); uint8_t *o = px + 4 * ((size_t)y * W + x);
      float al1 = q[3] * al; if (al1 < 0) al1 = 0; if (al1 > 1) al1 = 1;
      for (k = 0; k < 3; k++) { float v = q[k] * al; if (v < 0) v = 0; if (v > al1) v = al1; o[k] = (uint8_t)(v * 255.0f + 0.5f); }
      o[3] = (uint8_t)(al1 * 255.0f + 0.5f);
    }
    WebPConfigInit(&cf); WebPPictureInit(&pic); WebPMemoryWriterInit(&mw);
    cf.quality = qual; cf.method = 6; cf.alpha_quality = 100; cf.alpha_filtering = 2; cf.use_sharp_yuv = 1; cf.exact = 1;
    cf.filter_strength = 20; cf.autofilter = 1;
    pic.width = W; pic.height = H; pic.use_argb = 1; pic.writer = WebPMemoryWrite; pic.custom_ptr = &mw;
    if (!WebPPictureImportRGBA(&pic, px, W * 4) || !WebPEncode(&cf, &pic)) { fprintf(stderr, "webp %d\n", pic.error_code); exit(1); }
    w = mw.mem; n = mw.size;
    if (usado + n > cabe) { cabe = (usado + n) * 2; dados = realloc(dados, cabe); }
    memcpy(dados + usado, w, n);
    t->x = (float)(x0 + a * ex); t->y = (float)(y0 + c * ex); t->w = (float)(W * ex); t->h = (float)(H * ex);
    t->pw = (uint16_t)W; t->ph = (uint16_t)H; t->off = (uint32_t)usado; t->tam = (uint32_t)n;
    usado += n; WebPPictureFree(&pic); WebPMemoryWriterClear(&mw); free(px);
  }
  return nItens++;
}

int main(int c, char **v) {
  static uint16_t qual1[QUADROS]; static float pose[QUADROS][2], al[QUADROS];
  uint16_t letras[32][2], nl = 0; char f[700]; int i, x, y, a = -1; FILE *g; Img im, corte;
  uint16_t cab[4]; uint32_t base;
  if (c < 6) return 2;
  qual = (float)atof(v[5]);
  g = fopen(v[2], "r"); if (!g) return 3;
  for (i = 0; i < QUADROS; i++) if (fscanf(g, "%f %f %f", &al[i], &pose[i][0], &pose[i][1]) != 3) return 3;
  fclose(g);
  for (i = 0; i < QUADROS; i++) {
    qual1[i] = 0xffff;
    if (i < 5) continue;
    if (i >= 45 && i <= 62) { qual1[i] = qual1[44]; continue; }   // the mark stands still before the hat: the same picture
    snprintf(f, sizeof f, "%s/%04d.png", v[1], i);
    im = ler(f); if (!im.p) { fprintf(stderr, "%s\n", f); return 4; }
    corte = naTela(im, QX, QY, QW); free(im.p);
    qual1[i] = (uint16_t)guardar(corte, al[i], TX, 0, 1); free(corte.p);
  }
  // the name, at the size of the file (the film draws it like this too), and its letters
  im = ler(v[3]); if (!im.p) return 5;
  corte.w = im.w; corte.h = im.h - 600; corte.p = im.p + 4 * (size_t)im.w * 600;
  i = guardar(corte, 1, LX, LY + 600 * LK, LK);
  for (x = 0; x <= im.w; x++) {
    int tem = 0;
    if (x < im.w) for (y = 0; y < corte.h && !tem; y++) tem = corte.p[4 * ((size_t)y * im.w + x) + 3] > 8.0f / 255.0f;
    if (tem && a < 0) a = x;
    if (!tem && a >= 0) { int o = (int)lround((itens[i].x - LX) / LK); letras[nl][0] = (uint16_t)(a - 1 - o); letras[nl++][1] = (uint16_t)(x + 1 - o); a = -1; }
  }
  free(im.p);
  // the large still, for the exit that flies through it
  snprintf(f, sizeof f, "%s/fermo.png", v[1]);
  im = ler(f); if (!im.p) return 6;
  guardar(im, 1, QX, QY, QW / im.w); free(im.p);
  g = fopen(v[4], "wb"); if (!g) return 7;
  cab[0] = QUADROS; cab[1] = (uint16_t)nItens; cab[2] = nl; cab[3] = 0;
  fwrite("NTL1", 1, 4, g); fwrite(cab, 2, 4, g);
  base = (uint32_t)(12 + 28 * nItens + 12 * QUADROS + 4 * nl);
  for (i = 0; i < nItens; i++) { itens[i].off += base; fwrite(&itens[i], 28, 1, g); }
  for (i = 0; i < QUADROS; i++) { uint32_t q = qual1[i]; fwrite(&q, 4, 1, g); fwrite(pose[i], 4, 2, g); }
  fwrite(letras, 4, nl, g);
  fwrite(dados, 1, usado, g); fclose(g);
  { int mw = 0, mh = 0; for (i = 0; i < nItens - 2; i++) { if (itens[i].pw > mw) mw = itens[i].pw; if (itens[i].ph > mh) mh = itens[i].ph; }
    printf("%d itens, %d letras, %zu bytes, quadro ate %dx%d, nome %dx%d, fermo %dx%d\n", nItens, nl, usado + base, mw, mh,
           itens[nItens-2].pw, itens[nItens-2].ph, itens[nItens-1].pw, itens[nItens-1].ph); }
  return 0;
}
