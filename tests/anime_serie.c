// B71 (Reddit, 27/12/2026): one season of an anime opened from an anime site's list becomes the whole series.
// Here: the match by date (certain or nothing), the known pairs on the disk, and what was watched or left half way
// under the entry's id taken to the series without losing anything and without a single false "watched".
// No network, no SDL: the disk is a map in memory.
#include "animelevar.h"
#include "animepar.h"
#include "progresso.h"
#include "vistoep.h"
#include "vistonao.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define QUER(caso, cond) do { int ok_ = (cond) ? 1 : 0; if (!ok_) falhas++; \
  printf("%s %s\n", ok_ ? "ok    " : "FAILED", caso); } while (0)

// ---------------------------------------------------------------- doubles
static int perfil = 1;
static long long agora = 1766880000000LL;
static long long relogio(void) { return agora; }
int perfis_ativo(void) { return perfil; }
int perfis_sessao_travar(uint64_t g) { return g == 0; }
uint64_t perfis_sessao_geracao(void) { return 0; }
int perfis_sessao_atual(uint64_t g) { return !g; }
void perfis_sessao_destravar(void) {}
int sessao_logada(void) { return 0; }
const char *sessao_usuario(void) { return ""; }

static struct { char nome[128]; char *txt; } disco[16];
static int acha(const char *n) {
  int i;
  for (i = 0; i < 16; i++) if (disco[i].txt && !strcmp(disco[i].nome, n)) return i;
  return -1;
}
char *dados_ler(const char *n) { int i = acha(n); return i < 0 ? NULL : strdup(disco[i].txt); }
int dados_gravar(const char *n, const char *c) {
  int i = acha(n);
  char *novo = strdup(c);
  if (i < 0) for (i = 0; i < 16 && disco[i].txt; i++) {}
  if (i >= 16) { free(novo); return 0; }
  snprintf(disco[i].nome, sizeof disco[i].nome, "%s", n);
  free(disco[i].txt);
  disco[i].txt = novo;
  return 1;
}
int dados_apagar(const char *n) { int i = acha(n); if (i >= 0) { free(disco[i].txt); disco[i].txt = NULL; } return 1; }

// Each case on a profile of its own: what was taken out of Continue watching stays in memory (progresso.c), as in the app.
static void limpo(void) {
  int i;
  perfil++;
  for (i = 0; i < 16; i++) { free(disco[i].txt); disco[i].txt = NULL; }
  prog_invalidar(); vistoep_esquecer(); vistonao_esquecer(); animepar_invalidar();
}

// ---------------------------------------------------------------- bodies
typedef struct { int temp, ini, n, dia, passo; } Bloco;   // episodes ini..ini+n-1, the first on day `dia`, one every `passo`
static char *corpo(const char *id, const Bloco *b, int nb, int semDataDepois) {
  static char m[4][65536]; static int vez;
  char *p = m[vez = (vez + 1) % 4];
  size_t k = (size_t)snprintf(p, sizeof m[0], "{\"meta\":{\"id\":\"%s\",\"type\":\"series\",\"name\":\"X\",\"videos\":[", id);
  int i, e, tot = 0;
  for (i = 0; i < nb; i++) for (e = 0; e < b[i].n; e++, tot++) {
    int d = b[i].dia + e * b[i].passo;
    k += (size_t)snprintf(p + k, sizeof m[0] - k, "%s{\"id\":\"v%d\",\"season\":%d,\"episode\":%d", tot ? "," : "",
                          tot, b[i].temp, b[i].ini + e);
    if (!semDataDepois || tot < semDataDepois)
      k += (size_t)snprintf(p + k, sizeof m[0] - k, ",\"released\":\"%04d-%02d-%02dT00:00:00.000Z\"",
                            2020 + d / 336, d % 336 / 28 + 1, d % 28 + 1);
    k += (size_t)snprintf(p + k, sizeof m[0] - k, "}");
  }
  snprintf(p + k, sizeof m[0] - k, "]}}");
  return p;
}
static int casa(const Bloco *a, int na, const Bloco *b, int nb, int *t, int *i, int *n) {
  *t = *i = *n = 0;
  return animepar_casar(corpo("kitsu:1", a, na, 0), corpo("tt1", b, nb, 0), t, i, n) == 1;
}

#define DE "kitsu:50021"
#define TT "tt27432264"
static const AnimePar P3 = { DE, TT, 3, 1, 12 };
static int v(const char *id, int t, int e) { return vistoep_estado(id, t, e); }
static int visto1(int t, int de, int ate) { for (; de <= ate; de++) if (v(TT, t, de) != 1) return 0; return 1; }
static int nenhum(int t, int de, int ate) { for (; de <= ate; de++) if (v(TT, t, de) == 1) return 0; return 1; }
static int reg(const char *id, int t, int e, ProgRegistro *r) {
  char k[48];
  prog_chave(k, sizeof k, id, t, e);
  return prog_por_chave(k, r);
}

// ---------------------------------------------------------------- cases
static void datas(void) {
  const Bloco serie[] = { {0,1,2,3,3}, {1,1,24,20,7}, {2,1,24,400,7}, {3,1,12,700,7} };
  int t, i, n;
  { Bloco a[] = {{1,1,12,700,7}};  QUER("season 3 found by its dates", casa(a,1,serie,4,&t,&i,&n) && t==3 && i==1 && n==12); }
  { Bloco a[] = {{1,1,12,484,7}};  QUER("second half of a season: starts at its episode 13", casa(a,1,serie,4,&t,&i,&n) && t==2 && i==13 && n==12); }
  { Bloco a[] = {{1,1,12,701,7}};  QUER("one day of difference is the time zone", casa(a,1,serie,4,&t,&i,&n) && t==3); }
  { Bloco a[] = {{1,1,12,703,7}};  QUER("three days of difference: not certain", !casa(a,1,serie,4,&t,&i,&n) && !t); }
  { Bloco a[] = {{1,1,14,700,7}};  QUER("more episodes than the season has: not certain", !casa(a,1,serie,4,&t,&i,&n)); }
  { Bloco a[] = {{1,1,2,700,7}};   QUER("two dates prove nothing", !casa(a,1,serie,4,&t,&i,&n)); }
  { Bloco a[] = {{1,1,24,20,7}}, b[] = {{1,1,24,20,7}}; QUER("the entry is the whole series: nothing to open", !casa(a,1,b,1,&t,&i,&n)); }
  { Bloco a[] = {{1,1,6,100,0}}, b[] = {{1,1,12,100,0},{2,1,6,300,0}}; QUER("all released in one day: two places, not certain", !casa(a,1,b,2,&t,&i,&n)); }
  { Bloco a[] = {{1,1,6,300,0}}, b[] = {{1,1,12,100,0},{2,1,6,300,0}}; QUER("all in one day, a single place", casa(a,1,b,2,&t,&i,&n) && t==2 && i==1); }
  { Bloco a[] = {{1,13,12,700,7}}; QUER("an entry that does not start from 1: not touched", !casa(a,1,serie,4,&t,&i,&n)); }
  { Bloco a[] = {{1,1,12,20,7},{2,1,12,400,7}}; QUER("an entry with two seasons is not an entry", !casa(a,2,serie,4,&t,&i,&n)); }
  { Bloco a[] = {{1,1,12,700,7}};
    t = i = n = 0;
    QUER("still airing: the undated ones at the end do not matter",
         animepar_casar(corpo("k",a,1,5), corpo("t",serie,4,0), &t,&i,&n) == 1 && t==3 && n==12);
    QUER("series without dates: not certain", animepar_casar(corpo("k",a,1,0), corpo("t",serie,4,1), &t,&i,&n) != 1);
    QUER("entry without dates: cannot say", animepar_casar(corpo("k",a,1,1), corpo("t",serie,4,0), &t,&i,&n) == -1);
    QUER("empty or broken bodies", animepar_casar("", "", &t,&i,&n) == -1 && animepar_casar("{\"meta\":", corpo("t",serie,4,0), &t,&i,&n) == -1 &&
         animepar_casar(NULL, NULL, &t,&i,&n) == -1); }
  { Bloco a[] = {{1,1,12,700,7}};   // the shorts of a series come out on its same days
    static char pa[70000], se[70000];
    const char *k = corpo("k",a,1,0), *s = corpo("t",serie,4,0);
    #define COM(dst, src, campi) snprintf(dst, sizeof dst, "{\"meta\":{" campi ",%s", (src) + 9)
    COM(se, s, "\"runtime\":\"1h 5 min\"");
    COM(pa, k, "\"runtime\":\"3 min\"");
    QUER("three minute shorts on the same days: not the series", animepar_casar(pa, se, &t,&i,&n) == 0);
    COM(pa, k, "\"animeType\":\"special\"");
    QUER("a special on the same days: not the series", animepar_casar(pa, se, &t,&i,&n) == 0);
    COM(pa, k, "\"animeType\":\"TV\",\"runtime\":\"45 min\"");
    QUER("a season of about the same length is", animepar_casar(pa, se, &t,&i,&n) == 1 && t==3);
    #undef COM
  }
}

static void pares(void) {
  AnimePar p, q = { "mal:58514", TT, 3, 1, 12 }, m = { "kitsu:7", TT, 2, 13, 12 };
  char id[64];
  int i, ok = 1;
  limpo();
  QUER("no pair known", !animepar_da_parte(DE, &p) && !animepar_id_episodio(TT ":3:5", id, sizeof id));
  animepar_guardar(&P3); animepar_guardar(&m);
  animepar_invalidar();   // restart
  QUER("the pair survives a restart", animepar_da_parte(DE ":4", &p) && !strcmp(p.tt, TT) && p.temp == 3 && p.n == 12);
  QUER("episode of the series -> the entry's id", animepar_id_episodio(TT ":3:5", id, sizeof id) && !strcmp(id, DE ":5"));
  QUER("second part: episode 13 is its first", animepar_id_episodio(TT ":2:13", id, sizeof id) && !strcmp(id, "kitsu:7:1"));
  QUER("outside every entry: nothing", !animepar_id_episodio(TT ":2:12", id, sizeof id) && !animepar_id_episodio(TT ":3:13", id, sizeof id) &&
       !animepar_id_episodio(TT ":1:5", id, sizeof id) && !animepar_id_episodio(TT, id, sizeof id) && !animepar_id_episodio("tt0944947:3:5", id, sizeof id));
  animepar_guardar(&q);
  QUER("the same season from another site: the newest", animepar_id_episodio(TT ":3:5", id, sizeof id) && !strcmp(id, "mal:58514:5"));
  QUER("and the other one after it", animepar_id_episodio_n(TT ":3:5", 1, id, sizeof id) && !strcmp(id, DE ":5") &&
       !animepar_id_episodio_n(TT ":3:5", 2, id, sizeof id));
  animepar_esquecer("mal:58514"); animepar_invalidar();
  QUER("a pair no longer true is forgotten, also on the disk", !animepar_da_parte("mal:58514", &p) && animepar_da_parte(DE, &p));
  for (i = 0; i < 300; i++) { snprintf(p.de, sizeof p.de, "kitsu:%d", 900 + i); snprintf(p.tt, sizeof p.tt, "tt%07d", i + 1); p.temp = 1; p.ini = 1; p.n = 12; animepar_guardar(&p); }
  animepar_invalidar();
  for (i = 200; i < 300; i++) { snprintf(id, sizeof id, "kitsu:%d", 900 + i); ok &= animepar_da_parte(id, &p); }
  QUER("a full file drops the oldest and keeps the newest", ok && !animepar_da_parte(DE, &p));
  limpo();
  dados_gravar("animepar.txt", "kitsu:1 tt5 0 1 12\nrubbish\nkitsu:2 kitsu:3 1 1 12\nkitsu:4 tt6 1 1 99999\nkitsu:5 tt7 2 1 12\n");
  QUER("a damaged file: only the good line", !animepar_da_parte("kitsu:1", &p) && !animepar_da_parte("kitsu:2", &p) &&
       !animepar_da_parte("kitsu:4", &p) && animepar_da_parte("kitsu:5", &p));
}

static void vistos(void) {
  VistoPar lote[3] = {{1,6},{1,7},{1,8}};
  int i;
  limpo();
  for (i = 1; i <= 4; i++) vistoep_fonte(DE, 1, i, 1, 0, NULL);
  vistoep_fonte(DE, 1, 5, 0, 0, NULL);
  QUER("before the pair is known nothing crosses", nenhum(1,1,24) && nenhum(3,1,12));
  animepar_guardar(&P3);
  QUER("4 watched episodes copied", vistoep_parte_para_serie(DE) == 4 && visto1(3,1,4));
  QUER("and only those", nenhum(3,5,12) && nenhum(1,1,24) && nenhum(2,1,24));
  QUER("the entry keeps its own", v(DE,1,1) == 1 && v(DE,1,4) == 1 && v(DE,1,5) == 0);
  for (i = 1; i <= 12; i++) vistoep_fonte(TT, 3, i, 0, 0, NULL);
  QUER("Trakt's \"no\" on the series does not undo them", visto1(3,1,4) && nenhum(3,5,12));
  vistoep_definir(TT, 3, 2, 0);
  // As episodios.c does it, with the list to send: without it the gesture is refused and the judge never hears it.
  { VistoPar u = {3,2}, envio[1]; int ja = 0; vistoep_aplicar(TT, &u, 1, 0, envio, &ja); }
  QUER("unmarked by the person on the series", v(TT,3,2) == 0);
  vistoep_parte_para_serie(DE); vistoep_fonte(TT, 3, 2, 0, 0, NULL);
  QUER("stays unmarked when the page opens again and when Trakt answers", v(TT,3,2) == 0 && visto1(3,1,1) && visto1(3,3,4));
  vistoep_definir(DE, 1, 5, 1);
  QUER("an episode finished from the entry's own card", v(TT,3,5) == 1);
  vistoep_marcar_lote(DE, lote, 3, 1);
  QUER("marked in a batch on the entry", visto1(3,6,8));
  vistoep_marcar_lote(DE, lote + 1, 1, 0);
  QUER("unmarked on the entry", v(TT,3,7) == 0 && visto1(3,8,8));
  vistoep_fonte(DE, 1, 7, 1, 0, NULL);
  QUER("an old source does not bring it back on the series", v(TT,3,7) != 1);
  vistoep_definir(DE, 1, 13, 1); vistoep_definir(DE, 2, 1, 1); vistoep_definir(DE, 0, 1, 1);
  QUER("episodes outside the entry never cross", nenhum(3,13,20) && nenhum(4,1,3) && nenhum(0,1,3));
  { AnimePar q = { "mal:58514", TT, 3, 1, 12 };
    animepar_guardar(&q);
    vistoep_fonte(TT, 3, 1, 0, 0, NULL);
    QUER("watched by the kitsu id, opened by the mal one: Trakt's \"no\" does not undo it", v(TT,3,1) == 1); }
  vistoep_titulo_gesto(DE, 0);
  vistoep_definir("tt0944947", 1, 1, 1);
  QUER("an ordinary series is not involved", v("tt0944947",1,1) == 1 && nenhum(1,1,1));
}

static void posicoes(void) {
  ProgRegistro r, u;
  int n;
  limpo(); animepar_guardar(&P3);
  agora += 1000; prog_gravar_local(DE, 1, 1, 1400, 1440, 1);
  agora += 1000; prog_gravar_local(DE, 1, 4, 600, 1440, 1);
  n = animelevar(&P3, &u);
  QUER("two positions copied", n == 2);
  QUER("half of episode 4 is half of S3E4", reg(TT,3,4,&r) && r.posSeg == 600 && r.durSeg == 1440);
  QUER("the page starts from it", !strcmp(u.contentId, TT) && u.temporada == 3 && u.episodio == 4);
  QUER("the entry's own records are still there", reg(DE,1,1,&r) && reg(DE,1,4,&r));
  QUER("one card in Continue watching: the series", prog_oculto_vence(DE, r.lastWatchedMs) && !prog_oculto_vence(TT, r.lastWatchedMs));
  QUER("no episode watched because of a position", nenhum(3,1,12) && nenhum(1,1,12));
  QUER("again: nothing to copy", animelevar(&P3, &u) == 0 && u.episodio == 4);

  agora += 1000; prog_gravar_local(TT, 3, 6, 300, 1440, 1);
  n = animelevar(&P3, &u);
  QUER("the series is ahead: it stays ahead", n == 0 && u.episodio == 6 && reg(TT,3,4,&r) && r.posSeg == 600);
  agora += 1000; prog_gravar_local(TT, 3, 4, 900, 1440, 1);
  animelevar(&P3, &u);
  QUER("the newer position of the series is not overwritten", reg(TT,3,4,&r) && r.posSeg == 900);

  limpo(); animepar_guardar(&P3);
  agora += 1000; prog_gravar_local(TT, 3, 4, 100, 1440, 1);
  agora += 1000; prog_gravar_local(DE, 1, 4, 900, 1440, 1);
  n = animelevar(&P3, &u);
  QUER("an older position of the series, never sent to the account, gives way", n == 1 && reg(TT,3,4,&r) && r.posSeg == 900 &&
       !r.pendente && u.posSeg == 900 && prog_oculto_vence(DE, r.lastWatchedMs));

  limpo(); animepar_guardar(&P3);
  agora += 1000; prog_gravar_local(TT, 3, 4, 1430, 1440, 1);
  agora += 1000; prog_gravar_local(DE, 1, 4, 100, 1440, 1);
  n = animelevar(&P3, &u);
  QUER("finished in the series and not sent yet: it stays, still to be sent", n == 0 && reg(TT,3,4,&r) && r.posSeg == 1430 && r.pendente);

  limpo(); animepar_guardar(&P3);
  agora += 1000; prog_gravar_local(DE, 1, 4, 600, 1440, 1);
  agora += 1000; prog_ocultar_continuar(DE);
  animelevar(&P3, &u);
  QUER("taken out of Continue watching: the position is kept, the card does not come back",
       reg(TT,3,4,&r) && r.posSeg == 600 && prog_oculto_vence(TT, r.lastWatchedMs) && prog_oculto_vence(DE, r.lastWatchedMs));

  limpo(); animepar_guardar(&P3);
  agora += 1000; prog_gravar_local(TT, 1, 2, 500, 1440, 1);
  agora += 1000; prog_gravar_local(DE, 1, 4, 600, 1440, 1);
  agora += 1000; prog_ocultar_continuar(DE);
  animelevar(&P3, &u);
  QUER("taken out, and the series has its own card: it stays where it was", !reg(TT,3,4,&r) && u.temporada == 1 && u.episodio == 2 &&
       !prog_oculto_vence(TT, u.lastWatchedMs));

  limpo(); animepar_guardar(&P3);
  QUER("nothing watched: nothing written", animelevar(&P3, &u) == 0 && !u.contentId[0] && !prog_oculto_vence(DE, 1));
  agora += 1000; prog_gravar_local("kitsu:500210", 1, 4, 600, 1440, 1);
  QUER("another entry with a similar number is not touched", animelevar(&P3, &u) == 0 && !reg(TT,3,4,&r));
}

int main(void) {
  prog_definir_relogio(relogio);
  vistonao_relogio(relogio);
  vistoep_lapides(vistonao_barra, vistonao_gesto);
  datas(); pares(); vistos(); posicoes();
  if (falhas) { printf("anime_serie: %d FAILED\n", falhas); return 1; }
  puts("anime_serie: PASS");
  return 0;
}
