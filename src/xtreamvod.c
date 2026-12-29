// Casa (2026-12-28): see xtreamvod.h.
#include "xtreamvod.h"
#include "xtream.h"
#include "iptvfontes.h"
#include "fontetitulo.h"
#include "rede.h"
#include "dados.h"
#include "js.h"
#include "jsw.h"
#include "perfis.h"
#include "perfisessao.h"
#include <ctype.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define XV_VALIDADE_S   (3 * 86400)            // refresh after three days
#define XV_PARCIAL_S    (6 * 3600)             // an index with only films or only series is retried sooner
#define XV_VUOTA_S     (7 * 86400)            // an empty list wins over an index this old
#define XV_RETENTA_S    1800                   // after a failed download
#define XV_REGISTROS    400000                 // caps for absurd panels: the index stays a file, never memory
#define XV_ARQ_MAX      (48L * 1024 * 1024)
#define XV_REDE_MAX     (512LL * 1024 * 1024)
#define XV_OBJ_MAX      (64 * 1024)            // one entry of the panel's list; a longer one is skipped
#define XV_POR_CONTA    8
#define XV_TOTAL        16
#define XV_CONFIRMAR    3                      // entries without a year: how many the panel is asked about
#define XV_SERIES_MAX   4

static uint64_t msAgora(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u;
}

// --- names ----------------------------------------------------------------------------

// Language marks the panels write before or after the title, with the flag the source sheet shows (stream_parse.c reads
// it as declared audio). Only these are recognised.
static const struct { const char *marca, *iso, *bandeira; } LINGUAS[] = {
  {"IT","it","🇮🇹"},{"ITA","it","🇮🇹"},{"ITALIAN","it","🇮🇹"},
  {"EN","en","🇬🇧"},{"ENG","en","🇬🇧"},{"ENGLISH","en","🇬🇧"},{"UK","en","🇬🇧"},{"US","en","🇬🇧"},{"USA","en","🇬🇧"},
  {"FR","fr","🇫🇷"},{"FRA","fr","🇫🇷"},{"VF","fr","🇫🇷"},{"VFF","fr","🇫🇷"},{"VFQ","fr","🇫🇷"},{"FRENCH","fr","🇫🇷"},
  {"DE","de","🇩🇪"},{"GER","de","🇩🇪"},{"DEU","de","🇩🇪"},{"GERMAN","de","🇩🇪"},
  {"ES","es","🇪🇸"},{"ESP","es","🇪🇸"},{"SPA","es","🇪🇸"},{"SPANISH","es","🇪🇸"},{"CASTELLANO","es","🇪🇸"},
  {"LAT","la","💃🏻"},{"LATAM","la","💃🏻"},{"LATINO","la","💃🏻"},
  {"PT","pt","🇵🇹"},{"POR","pt","🇵🇹"},{"BR","br","🇧🇷"},{"PT-BR","br","🇧🇷"},{"PTBR","br","🇧🇷"},
  {"NL","nl","🇳🇱"},{"PL","pl","🇵🇱"},{"RO","ro","🇷🇴"},{"TR","tr","🇹🇷"},{"GR","el","🇬🇷"},{"RU","ru","🇷🇺"},
  {"SE","sv","🇸🇪"},{"SV","sv","🇸🇪"},{"DK","da","🇩🇰"},{"FI","fi","🇫🇮"},{"NO","no","🇳🇴"},{"HU","hu","🇭🇺"},
  {"CZ","cs","🇨🇿"},{"SK","sk","🇸🇰"},{"BG","bg","🇧🇬"},{"HR","hr","🇭🇷"},{"SR","sr","🇷🇸"},{"SI","sl","🇸🇮"},
  {"AR","ar","🇸🇦"},{"UA","uk","🇺🇦"},{"JP","ja","🇯🇵"},{"KR","ko","🇰🇷"},{"IL","he","🇮🇱"},
};
// Quality marks and shops: say nothing about which film it is.
static const char *const TECNICAS[] = {
  "4K","8K","UHD","FHD","HD","SD","HQ","HDR","HDR10","HDR10+","DV","SDR","HEVC","H265","H.265","H264","H.264","X265","X264",
  "AV1","2160P","1080P","1080I","720P","480P","MULTI","MULTI-AUDIO","MULTISUB","MULTI-SUB","MULTI SUB","DUAL","DUAL AUDIO",
  "VO","VOST","VOSTFR","SUB","SUB ITA","SUB-ITA","SUBS","DUB","DUBBED","DOLBY VISION","ATMOS","5.1","3D","IMAX",
  "BLURAY","BLU-RAY","WEB-DL","WEBRIP","REMUX","CAM","TS","NF","NETFLIX","AMZN","AMZ","DSNP","DSNY","HBO","HMAX",
  "ATVP","PRMT","PMTP","VOD",
};
static int linguaDe(const char *s, size_t n) {
  for (size_t i = 0; i < sizeof LINGUAS / sizeof *LINGUAS; i++)
    if (strlen(LINGUAS[i].marca) == n && !strncasecmp(LINGUAS[i].marca, s, n)) return (int)i;
  return -1;
}
static int tecnicaDe(const char *s, size_t n) {
  for (size_t i = 0; i < sizeof TECNICAS / sizeof *TECNICAS; i++)
    if (strlen(TECNICAS[i]) == n && !strncasecmp(TECNICAS[i], s, n)) return 1;
  return 0;
}
static int maiusculo(const char *s, size_t n) {
  for (size_t i = 0; i < n; i++) if (islower((unsigned char)s[i])) return 0;
  return 1;
}
static void aparar(const char **s, size_t *n) {
  while (*n && isspace((unsigned char)**s)) { (*s)++; (*n)--; }
  while (*n && isspace((unsigned char)(*s)[*n - 1])) (*n)--;
}
// One mark, taken out of the title. 1 when it was one.
static int marca(XvNome *o, const char *s, size_t n) {
  aparar(&s, &n);
  int l = linguaDe(s, n);
  if (l >= 0) { if (!o->lingua[0]) snprintf(o->lingua, sizeof o->lingua, "%s", LINGUAS[l].iso); return 1; }
  if (!tecnicaDe(s, n)) return 0;
  size_t k = strlen(o->extras);
  if (k + n + 2 < sizeof o->extras) snprintf(o->extras + k, sizeof o->extras - k, "%s%.*s", k ? " " : "", (int)n, s);
  return 1;
}
static int anoEm(const char *s, size_t n) {
  int a;
  aparar(&s, &n);
  if (n != 4) return 0;
  for (size_t i = 0; i < 4; i++) if (!isdigit((unsigned char)s[i])) return 0;
  a = atoi((char[5]){ s[0], s[1], s[2], s[3], 0 });
  return a >= 1880 && a <= 2100 ? a : 0;
}
void xtreamvod_nome(const char *bruto, XvNome *o) {
  char t[400];
  size_t n = 0;
  memset(o, 0, sizeof *o);
  // The bars panels draw with (┃ │ ▎ ❘ ｜) all mean "|".
  for (const char *p = bruto ? bruto : ""; *p && n + 1 < sizeof t; ) {
    static const char *const BARRAS[] = { "┃", "│", "▎", "❘", "｜", "▌", "║", NULL };
    int b = 0;
    for (int i = 0; BARRAS[i] && !b; i++) if (!strncmp(p, BARRAS[i], strlen(BARRAS[i]))) { t[n++] = '|'; p += strlen(BARRAS[i]); b = 1; }
    if (b) continue;
    t[n++] = (unsigned char)*p < ' ' ? ' ' : *p;
    p++;
  }
  const char *s = t;
  aparar(&s, &n);
  // Before the title: "|IT| ", "[IT] ", "IT| ", "IT - ", "IT: ", "4K-IT - ". A bare word needs capitals and a separator.
  for (int volta = 0; volta < 4 && n; volta++) {
    const char *f = NULL; size_t salto = 0, k = 0;
    const char *ini = s;
    if (*s == '|' || *s == '[' || *s == '(') {
      char fecha = *s == '|' ? '|' : *s == '[' ? ']' : ')';
      f = memchr(s + 1, fecha, n - 1);
      if (!f) break;
      ini = s + 1; k = (size_t)(f - ini); salto = (size_t)(f - s) + 1;
    } else {
      for (size_t i = 1; i < n && i < 14; i++) {
        if (s[i] == '|' || (s[i] == ':' && i + 1 < n && s[i + 1] == ' ')) { k = i; salto = i + 1; break; }
        if (s[i] == ' ' && i + 2 < n && s[i + 1] == '-' && s[i + 2] == ' ') { k = i; salto = i + 3; break; }
      }
      if (!salto || !maiusculo(s, k)) break;
    }
    XvNome copia = *o;
    if (!marca(&copia, ini, k)) {
      // "4K-IT", "IT/EN": every piece must be a mark
      size_t a = 0; int todas = k > 0;
      for (size_t i = 0; i <= k && todas; i++)
        if (i == k || ini[i] == '-' || ini[i] == '/' || ini[i] == '+' || ini[i] == ' ') { todas = i > a && marca(&copia, ini + a, i - a); a = i + 1; }
      if (!todas) break;
    }
    const char *resto = s + salto; size_t nr = n - salto;
    aparar(&resto, &nr);
    while (nr && (*resto == '|' || *resto == '-')) { resto++; nr--; aparar(&resto, &nr); }
    if (!nr) break;                       // the whole name was a mark: then it is the title
    *o = copia; s = resto; n = nr;
  }
  // After the title: "(2021)", "[4K]", "(IT)", a bare "4K". A bare year stays: "Wonder Woman 1984" is a title.
  for (int volta = 0; volta < 6 && n; volta++) {
    size_t corte = n;
    XvNome copia = *o;
    if (s[n - 1] == ')' || s[n - 1] == ']' || s[n - 1] == '|') {
      char abre = s[n - 1] == ')' ? '(' : s[n - 1] == ']' ? '[' : '|';
      size_t i = n - 1;
      while (i > 0 && s[i - 1] != abre) i--;
      if (!i) break;
      int a = anoEm(s + i, n - 1 - i);
      if (a) { if (copia.ano && copia.ano != a) break; copia.ano = a; }
      else if (!marca(&copia, s + i, n - 1 - i)) break;
      corte = i - 1;
    } else {
      size_t i = n;
      while (i > 0 && s[i - 1] != ' ') i--;
      if (!i || !maiusculo(s + i, n - i) || !tecnicaDe(s + i, n - i) || !marca(&copia, s + i, n - i)) break;
      corte = i;
    }
    const char *q = s; size_t nq = corte;
    aparar(&q, &nq);
    while (nq && (q[nq - 1] == '-' || q[nq - 1] == '|')) { nq--; aparar(&q, &nq); }
    if (!nq) break;
    *o = copia; s = q; n = nq;
  }
  if (n >= sizeof o->titulo) n = sizeof o->titulo - 1;
  memcpy(o->titulo, s, n); o->titulo[n] = 0;
}

// A letter fontetitulo_normalizar drops (Greek, Cyrillic, Arabic, Hebrew, CJK, and Latin beyond the western accents):
// "Мстители 4" would become "4" and match a film called "4", "Ćma" would become "ma". Such a name is compared by TMDB id only.
static int naoLatino(const char *s) {
  for (const unsigned char *p = (const unsigned char *)s; *p; ) {
    unsigned cp = *p; int n = 1;
    if (cp >= 0xF0) { cp &= 7; n = 4; } else if (cp >= 0xE0) { cp &= 15; n = 3; } else if (cp >= 0xC0) { cp &= 31; n = 2; }
    for (int i = 1; i < n; i++) { if ((p[i] & 0xC0) != 0x80) return 1; cp = cp << 6 | (p[i] & 63); }
    p += n;
    if ((cp >= 0x100 && cp < 0x300) || (cp >= 0x370 && cp < 0x2000) || (cp >= 0x2C00 && cp < 0xFB00) || (cp >= 0xFB1D && cp < 0xFE00) ||
        (cp >= 0xFE70 && cp < 0xFF01) || (cp >= 0xFF66 && cp < 0xFFF0) || (cp >= 0x20000 && cp < 0x40000)) return 1;
  }
  return 0;
}
int xtreamvod_normal(const char *titulo, char *out, size_t n) {
  if (n) out[0] = 0;
  if (!titulo || naoLatino(titulo)) return 0;
  int k = fontetitulo_normalizar(titulo, out, n);
  if (strlen(out) + 1 >= n) { out[0] = 0; return 0; }   // cut: two long names could look equal
  return k;
}

// --- index file -----------------------------------------------------------------------
// Header, then one record after the other, scanned from the start at every search: a few megabytes read in blocks, no
// memory kept. Record = Reg + ext + normalised title + panel name (no terminators).
#define XV_MAGIA 0x31565558u   // "XUV1"
typedef struct { uint32_t magia, versao; uint64_t marca; int64_t quando; uint32_t filmes, series, parcial, reserva; } Cab;
typedef struct { uint64_t id; uint32_t tmdb; uint16_t ano; uint8_t serie, ext, norm, nome; } Reg;
#define REG_DISCO 18
static void regPor(unsigned char *b, const Reg *r) {
  memcpy(b, &r->id, 8); memcpy(b + 8, &r->tmdb, 4); memcpy(b + 12, &r->ano, 2);
  b[14] = r->serie; b[15] = r->ext; b[16] = r->norm; b[17] = r->nome;
}
static void regLer(const unsigned char *b, Reg *r) {
  memcpy(&r->id, b, 8); memcpy(&r->tmdb, b + 8, 4); memcpy(&r->ano, b + 12, 2);
  r->serie = b[14]; r->ext = b[15]; r->norm = b[16]; r->nome = b[17];
}
static int cabLer(FILE *f, uint64_t marcaConta, Cab *c) {
  return fread(c, sizeof *c, 1, f) == 1 && c->magia == XV_MAGIA && c->versao == 1 && c->marca == marcaConta;
}

// --- building it ----------------------------------------------------------------------
static int (*ocupado)(void);
void xtreamvod_definir_ocupado(int (*f)(void)) { ocupado = f; }

typedef struct {
  FILE *f; int serie; uint64_t sessao;
  char *obj; size_t n; int guardar;       // current entry
  int prof, texto, esc, iniciou, fechou, erro;
  int objeto, cheio;                      // the root is {} and not []; a cap was reached
  long gravados, vistos; long long lidos; long bytesArq;
} Fluxo;

static int campo(const char *a, const char *b, const char *chave, char *dst, size_t n) {
  double v;
  dst[0] = 0;
  if (js_texto_raiz_em(a, b, chave, dst, n) && dst[0]) return 1;
  v = js_num(a, b, chave, -1.0);
  if (v < 0) { dst[0] = 0; return 0; }
  snprintf(dst, n, "%.0f", v);
  return 1;
}
static unsigned long long soDigitos(const char *s) {
  if (!*s || strlen(s) > 18 || strspn(s, "0123456789") != strlen(s)) return 0;
  return strtoull(s, NULL, 10);
}
static int anoCampo(const char *a, const char *b) {
  static const char *const K[] = { "year", "releaseDate", "release_date", "releasedate", NULL };
  char t[40];
  for (int i = 0; K[i]; i++) if (campo(a, b, K[i], t, sizeof t)) {
    t[4] = 0;
    int y = anoEm(t, strlen(t));
    if (y) return y;
  }
  return 0;
}
static long tmdbCampo(const char *a, const char *b) {
  char t[40];
  unsigned long long v = 0;
  if (campo(a, b, "tmdb", t, sizeof t)) v = soDigitos(t);
  if (!v && campo(a, b, "tmdb_id", t, sizeof t)) v = soDigitos(t);
  return v && v < 0x7fffffff ? (long)v : 0;
}
static void extLimpa(char *e) {
  size_t i = 0;
  for (; e[i]; i++) if (!isalnum((unsigned char)e[i])) { e[0] = 0; return; } else e[i] = (char)tolower((unsigned char)e[i]);
  if (i > 7) e[0] = 0;
}
static void gravarObjeto(Fluxo *x) {
  char id[24], nome[256], norm[202], ext[24] = "", ad[8];
  const char *a = x->obj, *b = x->obj + x->n;
  unsigned char bruto[REG_DISCO];
  XvNome nm;
  Reg r = {0};
  x->vistos++;
  // Films stop earlier, so that the series after them always find room.
  if (x->gravados >= XV_REGISTROS || x->bytesArq >= (x->serie ? XV_ARQ_MAX : XV_ARQ_MAX / 6 * 5)) { x->cheio = 1; return; }
  if (!campo(a, b, x->serie ? "series_id" : "stream_id", id, sizeof id) || !(r.id = soDigitos(id))) return;
  nome[0] = 0; js_texto_raiz_em(a, b, "name", nome, sizeof nome);
  if (!nome[0]) return;
  if (campo(a, b, "is_adult", ad, sizeof ad) && !strcmp(ad, "1")) return;
  xtreamvod_nome(nome, &nm);
  xtreamvod_normal(nm.titulo, norm, sizeof norm);
  r.tmdb = (uint32_t)tmdbCampo(a, b);
  if (!r.tmdb && !norm[0]) return;                       // nothing to recognise it by
  int ano = anoCampo(a, b);
  // The name and the field disagree: one of them is wrong, so the year is not known.
  r.ano = (uint16_t)(ano && nm.ano && ano != nm.ano ? 0 : ano ? ano : nm.ano);
  r.serie = (uint8_t)x->serie;
  if (!x->serie) { js_texto_raiz_em(a, b, "container_extension", ext, sizeof ext); extLimpa(ext); }
  r.ext = (uint8_t)strlen(ext); r.norm = (uint8_t)strlen(norm); r.nome = (uint8_t)strlen(nome);
  regPor(bruto, &r);
  if (fwrite(bruto, 1, sizeof bruto, x->f) != sizeof bruto || fwrite(ext, 1, r.ext, x->f) != r.ext ||
      fwrite(norm, 1, r.norm, x->f) != r.norm || fwrite(nome, 1, r.nome, x->f) != r.nome) { x->erro = 1; return; }
  x->bytesArq += (long)sizeof bruto + r.ext + r.norm + r.nome;
  x->gravados++;
}
// The list arrives in pieces and is never held whole: only the entry being read is.
static int receber(void *u, const char *d, size_t n) {
  Fluxo *x = u;
  if (!nv_perfil_sessao_atual(x->sessao)) return 0;
  x->lidos += (long long)n;
  if (x->lidos > XV_REDE_MAX) { x->erro = 1; return 0; }
  for (size_t i = 0; i < n; i++) {
    char c = d[i];
    if (!x->iniciou) {
      if ((unsigned char)c <= ' ' || (unsigned char)c >= 0x80) continue;   // spaces and BOM
      if (c != '[' && c != '{') { x->erro = 1; return 0; }                 // an HTML page or a text
      x->iniciou = 1; x->prof = 1; x->objeto = c == '{';
      continue;
    }
    if (x->fechou) break;
    if (x->prof >= 2 && x->guardar) {
      if (x->n + 1 < XV_OBJ_MAX) x->obj[x->n++] = c; else x->guardar = 0;
    }
    if (x->texto) {
      if (x->esc) x->esc = 0; else if (c == '\\') x->esc = 1; else if (c == '"') x->texto = 0;
      continue;
    }
    if (c == '"') x->texto = 1;
    else if (c == '{' || c == '[') {
      if (++x->prof == 2) { x->n = 0; x->guardar = c == '{'; if (x->guardar) x->obj[x->n++] = c; }
    } else if (c == '}' || c == ']') {
      if (--x->prof == 1) {
        if (x->guardar) { x->obj[x->n] = 0; gravarObjeto(x); if (x->erro) return 0; }
        x->guardar = 0;
      } else if (!x->prof) x->fechou = 1;
    }
  }
  if (ocupado && ocupado()) usleep(20000);   // about 800 KB/s at most while a video plays
  return 1;
}

typedef struct { unsigned id; uint64_t marca, sessao; char tmp[620], arq[600]; } Obra;
static atomic_int construindo;
int xtreamvod_construindo(void) { return atomic_load(&construindo); }
static pthread_mutex_t falhasTrava = PTHREAD_MUTEX_INITIALIZER;
static struct { uint64_t marca; time_t quando; } falhas[XV_CONTAS_MAX];
static int nFalhas;
static int falhouHaPouco(uint64_t m) {
  time_t agora = time(NULL); int r = 0;
  pthread_mutex_lock(&falhasTrava);
  for (int i = 0; i < XV_CONTAS_MAX; i++)
    if (falhas[i].marca == m && agora >= falhas[i].quando && agora - falhas[i].quando < XV_RETENTA_S) r = 1;
  pthread_mutex_unlock(&falhasTrava);
  return r;
}
static void falhaAnotar(uint64_t m) {
  pthread_mutex_lock(&falhasTrava);
  falhas[nFalhas].marca = m; falhas[nFalhas].quando = time(NULL);
  nFalhas = (nFalhas + 1) % XV_CONTAS_MAX;
  pthread_mutex_unlock(&falhasTrava);
}

static int baixarLista(const Obra *o, Fluxo *x) {
  char url[1100];
  int st = 0, r;
  if (!xtream_vod_url_lista(o->id, x->serie, o->sessao, url, sizeof url)) return 0;
  r = rede_fluxo64(url, "", 0, receber, x, NULL, &st, NULL, NULL, NULL, 60000, NULL);
  memset(url, 0, sizeof url);
  // A list that stopped half way would hide films for three days: only a closed one counts.
  // {"message":"try later"} with a 200 is closed too, and is not a list: with nothing in it only [] is an empty one.
  int ok = !x->erro && x->fechou && r != 1 && (st == 200 || st == 206) &&
           (x->gravados || x->cheio || (!x->vistos && !x->objeto));
  printf("[xtream-vod] conta %u %s: HTTP %d, %ld voci lette, %ld in indice, %lld KB%s\n", o->id,
         x->serie ? "serie" : "film", st, x->vistos, x->gravados, x->lidos / 1024, ok ? "" : ", scartata");
  fflush(stdout);
  return ok;
}
static int contaAinda(const Obra *o) { return xtream_vod_ligado(o->id) && xtream_vod_marca(o->id) == o->marca; }
static void *fioIndice(void *u) {
  Obra *o = u;
  Cab c = { .magia = XV_MAGIA, .versao = 1, .marca = o->marca };
  Fluxo x[2];
  int ok[2] = {0}, bom = 0;
  char *obj = malloc(XV_OBJ_MAX);
  FILE *f = NULL;
  Cab velho = {0};
  int haVelho = 0;
  memset(x, 0, sizeof x);
  { FILE *v = fopen(o->arq, "rb"); if (v) { haVelho = cabLer(v, o->marca, &velho); fclose(v); } }
  int cs = xtream_vod_conta_ok(o->id, 15000, o->sessao);
  if (obj && cs > 0) f = fopen(o->tmp, "wb");
  if (f && fwrite(&c, sizeof c, 1, f) == 1) {
    long pos = (long)sizeof c;
    for (int i = 0; i < 2; i++) {
      x[i].f = f; x[i].serie = i; x[i].sessao = o->sessao; x[i].obj = obj; x[i].bytesArq = i ? pos : 0;
      ok[i] = nv_perfil_sessao_atual(o->sessao) && baixarLista(o, &x[i]);
      // A panel in trouble also answers []: it does not empty a list that had something, until it has said so for a week.
      if (ok[i] && !x[i].gravados && !x[i].cheio && haVelho && (i ? velho.series : velho.filmes) &&
          (int64_t)time(NULL) - velho.quando < XV_VUOTA_S) ok[i] = 0;
      if (!ok[i] && (fflush(f) || ftruncate(fileno(f), pos) || fseek(f, pos, SEEK_SET))) { ok[0] = ok[1] = 0; break; }   // drop the half list
      pos = ftell(f);
      if (pos < 0) { ok[0] = ok[1] = 0; break; }
    }
    // Half an answer does not replace a whole index; without one it is better than nothing.
    bom = !ferror(f) && ((ok[0] && ok[1]) || ((ok[0] || ok[1]) && !haVelho));
    c.quando = (int64_t)time(NULL);
    c.filmes = ok[0] ? (uint32_t)x[0].gravados : 0; c.series = ok[1] ? (uint32_t)x[1].gravados : 0;
    c.parcial = !(ok[0] && ok[1]);
    if (bom) bom = !fseek(f, 0, SEEK_SET) && fwrite(&c, sizeof c, 1, f) == 1;
  }
  if (f && fclose(f)) bom = 0;
  // The account may have been changed or removed while the list was coming down. Asked outside the session lock: xtream.c
  // takes its own lock first and the session's inside it, so the other way round could stop both threads for good.
  if (bom) bom = contaAinda(o);
  if (bom && nv_perfil_sessao_travar(o->sessao)) {
    bom = !rename(o->tmp, o->arq);
    nv_perfil_sessao_destravar();
    // Removed right between the two: the file goes too. (Another profile's accounts would say nothing about this one.)
    if (bom && !contaAinda(o) && nv_perfil_sessao_atual(o->sessao)) { remove(o->arq); bom = 0; }
  } else bom = 0;
  if (!bom) { if (f) remove(o->tmp); if (cs >= 0 && nv_perfil_sessao_atual(o->sessao)) falhaAnotar(o->marca); }   // -1: nobody asked the panel, nothing to pay for
  else dados_marcar_sujo(1);
  free(obj); free(o);
  atomic_store(&construindo, 0);
  return NULL;
}
static void indicePedir(unsigned id, uint64_t marcaConta, uint64_t sessao) {
  char nome[64];
  pthread_t t; pthread_attr_t a;
  Obra *o;
  if (falhouHaPouco(marcaConta) || atomic_exchange(&construindo, 1)) return;   // one at a time, also between accounts
  o = calloc(1, sizeof *o);
  if (o) {
    o->id = id; o->marca = marcaConta; o->sessao = sessao;
    if (nv_perfil_sessao_travar(sessao)) {
      xtream_vod_arquivo(id, nome, sizeof nome);
      if (dados_caminho(o->arq, sizeof o->arq, nome)) snprintf(o->tmp, sizeof o->tmp, "%s.tmp", o->arq);
      nv_perfil_sessao_destravar();
    }
  }
  if (!o || !o->tmp[0]) { free(o); atomic_store(&construindo, 0); return; }
  pthread_attr_init(&a);
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_attr_setstacksize(&a, 512u * 1024);
  if (pthread_create(&t, &a, fioIndice, o)) { free(o); atomic_store(&construindo, 0); }
  pthread_attr_destroy(&a);
}

// --- searching it ---------------------------------------------------------------------
typedef struct { uint64_t id; uint16_t ano; uint32_t tmdb; char ext[8], nome[256]; } Achado;
typedef struct { Achado certos[XV_POR_CONTA], perto[XV_POR_CONTA], duvida[XV_CONFIRMAR]; int nc, np, nd; } Achados;

static void juntar(Achado *v, int *n, int max, const Reg *r, const char *ext, const char *nome) {
  if (*n >= max) return;
  Achado *a = &v[(*n)++];
  a->id = r->id; a->ano = r->ano; a->tmdb = r->tmdb;
  snprintf(a->ext, sizeof a->ext, "%.*s", (int)(r->ext < 8 ? r->ext : 7), ext);
  snprintf(a->nome, sizeof a->nome, "%.*s", (int)r->nome, nome);
}
// 1 = index read, 0 = there is none for this account. *velho = time to refresh it.
static int procurar(const char *arq, uint64_t marcaConta, const XvPedido *p, Achados *A, int *velho) {
  char q[XV_TITULOS_MAX][202]; int palavras[XV_TITULOS_MAX], nq = 0;
  Cab c;
  FILE *f = fopen(arq, "rb");
  *velho = 1;
  if (!f) return 0;
  if (!cabLer(f, marcaConta, &c)) { fclose(f); return 0; }
  { int64_t idade = (int64_t)time(NULL) - c.quando;
    *velho = idade < 0 || idade > (c.parcial ? XV_PARCIAL_S : XV_VALIDADE_S); }
  for (int i = 0; i < p->nt && i < XV_TITULOS_MAX; i++)
    if ((palavras[nq] = xtreamvod_normal(p->titulos[i], q[nq], sizeof q[nq])) > 0) nq++;
  char *bloco = malloc(65536);
  if (bloco) setvbuf(f, bloco, _IOFBF, 65536);
  for (;;) {
    unsigned char b[REG_DISCO];
    char ext[256], norm[256], nome[256];
    Reg r;
    if (fread(b, 1, sizeof b, f) != sizeof b) break;
    regLer(b, &r);
    if (fread(ext, 1, r.ext, f) != r.ext || fread(norm, 1, r.norm, f) != r.norm || fread(nome, 1, r.nome, f) != r.nome) break;
    if (r.serie != p->serie) continue;
    if (p->tmdb && r.tmdb) {
      if ((uint32_t)p->tmdb == r.tmdb) juntar(A->certos, &A->nc, XV_POR_CONTA, &r, ext, nome);
      continue;                                                // both know who they are: the name has no say
    }
    int igual = 0, comAno = 0, longo = 0;
    norm[r.norm < 255 ? r.norm : 255] = 0;
    for (int i = 0; i < nq && r.norm; i++) {
      size_t k = strlen(q[i]);
      if (!strncmp(norm, q[i], k) && (!norm[k] || (p->ano && norm[k] == ' ' && atoi(norm + k + 1) == p->ano && strlen(norm + k) == 5))) {
        // "Matrix 1999": the title and its own year, written without brackets
        if (norm[k]) comAno = 1; else igual = 1;
        if (palavras[i] >= 2) longo = 1;
      }
    }
    if (comAno && (!r.ano || r.ano == p->ano)) { juntar(A->certos, &A->nc, XV_POR_CONTA, &r, ext, nome); continue; }
    if (!igual) continue;
    if (p->ano && r.ano == p->ano) juntar(A->certos, &A->nc, XV_POR_CONTA, &r, ext, nome);
    else if (p->ano && r.ano && abs((int)r.ano - p->ano) == 1) { if (longo) juntar(A->perto, &A->np, XV_POR_CONTA, &r, ext, nome); }
    else if (!r.ano || !p->ano) juntar(A->duvida, &A->nd, XV_CONFIRMAR, &r, ext, nome);
  }
  fclose(f); free(bloco);
  return 1;
}

// Value of a depth-1 key of the object at `o` ('{'); NULL when missing.
static const char *valorRaiz(const char *o, const char *chave) {
  const char *p = o && *o == '{' ? o + 1 : NULL;
  size_t k = strlen(chave);
  while (p) {
    while (*p && ((unsigned char)*p <= ' ' || *p == ',')) p++;
    if (*p != '"') return NULL;
    const char *n = p + 1, *f = js_fim_elemento(p);
    if (!f || !*f) return NULL;
    p = f;
    while (*p && ((unsigned char)*p <= ' ' || *p == ':')) p++;
    if ((size_t)(f - 1 - n) == k && !strncmp(n, chave, k)) return p;
    if (*p == '"' || *p == '{' || *p == '[') { p = js_fim_elemento(p); if (!p) return NULL; }
    else while (*p && *p != ',' && *p != '}') p++;
  }
  return NULL;
}
static const char *abreCorpo(const char *c) {
  while (c && *c && *c != '{' && *c != '[') c++;
  return c && *c == '{' ? c : NULL;
}
// What the panel says about one entry against what was asked: 1 the same, 0 not known, -1 another one. `folga` = the
// entry was already accepted with a year of difference.
static int infoConfere(const char *corpo, const XvPedido *p, int folga) {
  const char *i = valorRaiz(abreCorpo(corpo), "info"), *f;
  if (!i || *i != '{' || !(f = js_fim(i))) return 0;
  long t = tmdbCampo(i, f);
  if (t && p->tmdb) return t == p->tmdb ? 1 : -1;
  int a = anoCampo(i, f);
  if (a && p->ano) return a == p->ano ? 1 : abs(a - p->ano) <= folga ? 0 : -1;
  return 0;
}

typedef struct { uint64_t id; char ext[8], titulo[200]; } Episodio;
static int episodioDaLista(const char *l, int tempChave, const XvPedido *p, Episodio *e) {
  const char *v = l + 1;
  while (*v && (unsigned char)*v <= ' ') v++;
  while (v && *v == '{') {
    const char *f = js_fim(v);
    char t[40];
    if (!f || f <= v) return 0;
    int temp = campo(v, f, "season", t, sizeof t) ? atoi(t) : tempChave;
    if (tempChave >= 0 && temp != tempChave) temp = -1;            // the panel contradicts itself
    if (temp == p->temp && campo(v, f, "episode_num", t, sizeof t) && soDigitos(t) == (unsigned long long)p->ep) {
      if (campo(v, f, "id", t, sizeof t) && (e->id = soDigitos(t))) {
        char ext[24] = "";
        js_texto_raiz_em(v, f, "container_extension", ext, sizeof ext); extLimpa(ext);
        snprintf(e->ext, sizeof e->ext, "%.7s", ext);
        e->titulo[0] = 0; js_texto_raiz_em(v, f, "title", e->titulo, sizeof e->titulo);
        return 1;
      }
    }
    v = js_prox(f);
  }
  return 0;
}
// "episodes" is {"1":[...],"2":[...]} on most panels and [[...],[...]] on some.
static int episodioAchar(const char *corpo, const XvPedido *p, Episodio *e) {
  const char *v = valorRaiz(abreCorpo(corpo), "episodes");
  int objeto = v && *v == '{';
  if (!v || (*v != '{' && *v != '[')) return 0;
  for (v++; *v; ) {
    int chave = -1;
    while (*v && ((unsigned char)*v <= ' ' || *v == ',')) v++;
    if (objeto) {
      if (*v != '"') return 0;
      chave = isdigit((unsigned char)v[1]) ? atoi(v + 1) : -1;
      v = js_fim_elemento(v);
      while (v && *v && ((unsigned char)*v <= ' ' || *v == ':')) v++;
    }
    if (!v || *v != '[') return 0;
    if (episodioDaLista(v, chave, p, e)) return 1;
    v = js_fim(v);
    if (!v) return 0;
  }
  return 0;
}

static int cancelou(int (*c)(void *), void *ctx, uint64_t s) { return !nv_perfil_sessao_atual(s) || (c && c(ctx)); }

static int fonteEscrever(Jsw *w, const XvConta *c, const XvPedido *p, const Achado *a, const Episodio *e, uint64_t sessao) {
  char url[1100], nome[160], tit[900], grupo[96];
  const char *band = "";
  XvNome nm;
  const char *ext = p->serie ? e->ext : a->ext;
  if (!xtream_vod_url(c->id, p->serie, p->serie ? e->id : a->id, ext, sessao, url, sizeof url)) return 0;
  xtreamvod_nome(a->nome, &nm);
  for (size_t i = 0; nm.lingua[0] && i < sizeof LINGUAS / sizeof *LINGUAS; i++)
    if (!strcmp(LINGUAS[i].iso, nm.lingua)) { band = LINGUAS[i].bandeira; break; }
  int ano = nm.ano ? nm.ano : a->ano, k;
  snprintf(nome, sizeof nome, "%s%s%s", c->nome[0] ? c->nome : "Xtream", nm.extras[0] ? " " : "", nm.extras);
  k = snprintf(tit, sizeof tit, "%s", nm.titulo);
  if (ano) k += snprintf(tit + k, sizeof tit - (size_t)k, " (%d)", ano);
  if (p->serie) k += snprintf(tit + k, sizeof tit - (size_t)k, " S%02dE%02d", p->temp, p->ep);
  if (nm.extras[0]) k += snprintf(tit + k, sizeof tit - (size_t)k, " %s", nm.extras);
  if (band[0]) snprintf(tit + k, sizeof tit - (size_t)k, "\n🗣️ %s", band);
  // The same series of the same account is the same source from one episode to the next.
  snprintf(grupo, sizeof grupo, "xtream|%u|%c%llu", c->id, p->serie ? 's' : 'f', (unsigned long long)a->id);
  jsw_obj_ini(w);
  jsw_cs(w, "url", url);
  jsw_cs(w, "name", nome);
  jsw_cs(w, "title", tit);
  jsw_chave(w, "behaviorHints"); jsw_obj_ini(w);
  jsw_cs(w, "bingeGroup", grupo);
  jsw_obj_fim(w);
  jsw_obj_fim(w);
  memset(url, 0, sizeof url);
  return 1;
}

int xtreamvod_contas(XvConta *out, int max) {
#ifdef __EMSCRIPTEN__
  (void)out; (void)max; return 0;   // the index needs a streamed download and a real file system
#else
  IptvConta v[IPTV_MAX_CONTAS];
  int n = iptv_contas(v, IPTV_MAX_CONTAS), k = 0;
  for (int i = 0; i < n && k < max; i++) if (v[i].tipo == IPTV_XTREAM && v[i].ativa && xtream_vod_ligado(v[i].id)) {
    memset(&out[k], 0, sizeof out[k]);
    out[k].id = v[i].id; out[k].marca = xtream_vod_marca(v[i].id);
    snprintf(out[k].nome, sizeof out[k].nome, "%s", v[i].nome);
    k++;
  }
  return k;
#endif
}
int xtreamvod_ativo(void) { XvConta c; return xtreamvod_contas(&c, 1) > 0; }

int xtreamvod_consultar(const XvConta *contas, int nc, const XvPedido *p, uint64_t sessao, int prazoMs,
                        int (*cancelado)(void *), void *ctx, Stream **saida) {
  uint64_t fim = msAgora() + (uint64_t)prazoMs;
  Achados *A = malloc(sizeof *A);
  Jsw w;
  int total = 0, n = 0;
  *saida = NULL;
  if (!A) return 0;
  jsw_iniciar(&w); jsw_obj_ini(&w); jsw_chave(&w, "streams"); jsw_arr_ini(&w);
#define RESTA() ((int)(fim > msAgora() ? fim - msAgora() : 0))
  for (int i = 0; i < nc && total < XV_TOTAL; i++) {
    const XvConta *c = &contas[i];
    char arq[600], nome[64];
    int velho = 0, tem = 0, daConta = 0;
    if (cancelou(cancelado, ctx, sessao)) break;
    xtream_vod_arquivo(c->id, nome, sizeof nome);
    if (!dados_caminho(arq, sizeof arq, nome)) continue;
    memset(A, 0, sizeof *A);
    tem = procurar(arq, c->marca, p, A, &velho);
    if (velho) indicePedir(c->id, c->marca, sessao);
    if (!tem) continue;
    // One year off counts only when nobody has the right year and the panel does not say it is another title; an entry
    // without a year, only when nothing else is there and the panel itself confirms it.
    Achado *v = A->certos; int k = A->nc, confirmar = 0;
    if (!k) { v = A->perto; k = A->np < XV_CONFIRMAR ? A->np : XV_CONFIRMAR; }
    if (!k) { v = A->duvida; k = A->nd; confirmar = 1; }
    if (!k || RESTA() < 300 || xtream_vod_conta_ok(c->id, RESTA() / 2, sessao) <= 0) continue;
    if (p->serie && k > XV_SERIES_MAX) k = XV_SERIES_MAX;
    for (int j = 0; j < k && total < XV_TOTAL; j++) {
      Episodio e = {0};
      if (p->serie || confirmar || v == A->perto) {
        if (RESTA() < 300 || cancelou(cancelado, ctx, sessao)) break;
        char *corpo = xtream_vod_info(c->id, p->serie, v[j].id, RESTA() / 2, sessao);
        int r = corpo ? infoConfere(corpo, p, v == A->perto) : 0;
        // When the list's own TMDB id matched, the details only add the episode.
        int vale = corpo && ((v[j].tmdb && p->tmdb) || (confirmar ? r == 1 : r >= 0));
        if (vale && p->serie) vale = episodioAchar(corpo, p, &e);
        free(corpo);
        if (!vale) continue;
      }
      if (fonteEscrever(&w, c, p, &v[j], &e, sessao)) { total++; daConta++; }
    }
    if (daConta) { printf("[xtream-vod] conta %u: %d fonte/i di riserva\n", c->id, daConta); fflush(stdout); }
  }
#undef RESTA
  jsw_arr_fim(&w); jsw_obj_fim(&w);
  if (cancelou(cancelado, ctx, sessao)) n = -1;
  else if (total && jsw_texto_final(&w)) {
    n = stream_extrair(jsw_texto_final(&w), "Xtream", saida);
    // The sheet says where it comes from: the name the person gave the account.
    for (int i = 0; *saida && i < n; i++) {
      unsigned id = 0;
      sscanf((*saida)[i].bingeGroup, "xtream|%u|", &id);
      for (int k = 0; k < nc; k++) if (contas[k].id == id && contas[k].nome[0])
        snprintf((*saida)[i].provedor, sizeof (*saida)[i].provedor, "%s", contas[k].nome);
    }
  }
  jsw_livre(&w); free(A);
  return n;
}
