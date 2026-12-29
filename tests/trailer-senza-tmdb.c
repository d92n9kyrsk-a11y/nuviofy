// Casa (2026-12-29): with TMDB off, the highlight, the cards and the title page get the YouTube trailer from the
// Cinemeta record (by id) and, only when it is surely the same title, from a search by name. The real worker of
// extras.c and the real search of trailerbusca.c; the network is a canned answer, unless the test is built with
// TRAILER_VIVO (real requests for the titles given on the command line: "id|name|year|series").
#define SDL_MAIN_HANDLED   // with __ANDROID__ SDL renames main
#include "../src/extras.h"
#include "../src/trailerbusca.h"
#include "../src/metaprov.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int tmdbOn, trailersOn = 1, falhas;
static const char *chave = "", *lingua = "en-US";
const char *desc_chave_tmdb(void) { return tmdbOn ? chave : ""; }
const char *desc_tmdb_idioma(void) { return lingua; }
int ajustes_tmdb_ligado(void) { return tmdbOn; }
int ajustes_tmdb_trailers(void) { return tmdbOn && trailersOn; }
const char *ajustes_trailer_audio(void) { return ""; }
const char *ling_conta_audio_valor(void) { return ""; }

static int pedidos;
#ifdef TRAILER_VIVO
void marco(const char *n) { (void)n; }
#else
static const char *video = "", *quando = "", *meta;
static char resposta[600];
char *rede_postar(const char *url, int s, const char *const *cab, const char *corpo) {
  (void)url; (void)s; (void)cab; (void)corpo;
  pedidos++;
  snprintf(resposta, sizeof resposta, "{\"videoRenderer\":{\"videoId\":\"ByName00001\",\"title\":{\"runs\":[{\"text\":\"%s\"}]},"
    "\"publishedTimeText\":{\"simpleText\":\"%s\"},\"lengthText\":{\"simpleText\":\"2:10\"},"
    "\"ownerText\":{\"runs\":[{\"text\":\"Canale\"}]}}}", video, quando);
  return strdup(resposta);
}
char *rede_baixar(const char *url, int s) { (void)url; (void)s; falhas++; printf("FALHOU: asked TMDB\n"); return NULL; }
char *metaprov_meta_cinemeta_com(const char *tipo, const char *id, int seg, MetaprovGet get, void *ctx, MetaprovCineResult *r) {
  (void)tipo; (void)id; (void)seg; (void)get; (void)ctx;
  *r = meta ? METAPROV_CINE_FOUND : METAPROV_CINE_RETRY;
  return meta ? strdup(meta) : NULL;
}
#endif

static int aspetta(const char *id, char *yt, unsigned cap) {
  int i;
  for (i = 0; i < 300 && !extras_hero_trailer_respondeu(id); i++) SDL_Delay(50);
  return extras_hero_trailer_obter(id, yt, cap);
}
#ifndef TRAILER_VIVO
static void check(const char *nome, int ok) {
  printf("%s %s\n", ok ? "ok" : "FALHOU:", nome);
  if (!ok) falhas++;
}
// The first two of the list for a title, as "a,b".
static const char *lista(const char *nome, int serie, const char *m) {
  static char d[40]; static int num;
  char id[24], a[16] = "", b[16] = "";
  snprintf(id, sizeof id, "tt%07d", ++num);
  meta = m; pedidos = 0;
  extras_hero_trailer_dica(id, nome, "");
  extras_hero_trailer_pedir(id, serie, 0);
  aspetta(id, a, sizeof a);
  extras_hero_trailer_obter_i(id, 1, b, sizeof b);
  snprintf(d, sizeof d, "%s,%s", a, b);
  return d;
}
static int nome(const char *n, int serie, int ano, const char *tit, const char *q) {
  char yt[16], t[120];
  video = tit; quando = q;
  return trailerbusca_yt_certo(n, "", "it", serie, ano, yt, sizeof yt, t, sizeof t);
}
#define META(nome, ano, genere, trailers) "{\"meta\":{\"id\":\"x\",\"genres\":[" genere "],\"trailers\":[" trailers "],\"name\":\"" nome "\",\"releaseInfo\":\"" ano "\"}}"
#define TR(id) "{\"source\":\"" id "\",\"type\":\"Trailer\"}"
#endif

int main(int argc, char **argv) {
  int i;
  for (i = 1; i < argc; i++) {
    char id[24], nome_[120], ano[16], yt[16] = "", tutti[80] = ""; int serie = 0, k;
    Uint32 t = SDL_GetTicks();
    if (sscanf(argv[i], "%23[^|]|%119[^|]|%15[^|]|%d", id, nome_, ano, &serie) < 3) continue;
    extras_hero_trailer_dica(id, nome_, ano);
    extras_hero_trailer_pedir(id, serie, 0);
    aspetta(id, yt, sizeof yt);
    for (k = 0; extras_hero_trailer_obter_i(id, k, yt, sizeof yt); k++) { strcat(tutti, " "); strcat(tutti, yt); }
    printf("%s ->%s in %u ms\n", nome_, tutti[0] ? tutti : " none", (unsigned)(SDL_GetTicks() - t));
  }
#ifndef TRAILER_VIVO
  { char anni[32]; time_t ora = time(NULL); int y = gmtime(&ora)->tm_year + 1900;
    snprintf(anni, sizeof anni, "%d anni fa", y - 2022);
    check("one word, another film of the same name uploaded now: refused", !nome("Chiara", 0, 2022, "Chiara | Trailer Ufficiale | Netflix Italia", "1 mese fa"));
    check("one word, even at the right time: refused without the year", !nome("Chiara", 0, 2021, "Chiara | Trailer Ufficiale", anni));
    check("one word with its year: taken", nome("Chiara", 0, 2023, "CHIARA (2022) Trailer Ufficiale ITA", anni));
    check("\"A Chiara\" is not \"Chiara\"", !nome("Chiara", 0, 2020, "A Chiara (2021) Trailer Ufficiale ITA", anni));
    check("one-word series with the season: taken", nome("From", 1, y - 4, "FROM 4 | Trailer Ufficiale ITA | Paramount+", "2 mesi fa"));
    check("one-word series without it: refused", !nome("From", 1, y - 3, "From | Trailer Ufficiale ITA", "2 mesi fa"));
    check("a series of 1999 does not take the remake of today", !nome("One Piece", 1, 1999, "One Piece | Trailer Ufficiale | Netflix Italia", "1 anno fa"));
    check("the old series of the same name, uploaded again: refused", !nome("Charmed", 1, y - 6, "Charmed (1998) | Trailer Ufficiale ITA Stagione 1", "3 anni fa"));
    check("a film of 1994 does not take the remake", !nome("Il Re Leone", 0, 1994, "Il Re Leone | Trailer Ufficiale Italiano", "7 anni fa"));
    check("two words, uploaded around the release: taken", nome("Il Re Leone", 0, y, "Il Re Leone | Trailer Ufficiale Italiano", "3 mesi fa"));
    check("not a trailer: refused", !nome("Il Re Leone", 0, y - 1, "Il Re Leone | Canzone Ufficiale Italiano", "3 mesi fa"));
    check("year not known: refused", !nome("Il Re Leone", 0, 0, "Il Re Leone | Trailer Ufficiale Italiano", "3 mesi fa"));
  }
  lingua = "it-IT"; quando = "2 mesi fa";
  check("TMDB off: the list can arrive", extras_hero_trailer_tem_lista());
  { char m[400]; time_t ora = time(NULL); int y = gmtime(&ora)->tm_year + 1900;
    video = "Titolo Lungo | Trailer Ufficiale Italiano";
    snprintf(m, sizeof m, META("Long Title", "%d", "\"Drama\"", TR("ById000001A") "," TR("ById000002B")), y);
    check("Italian by name first, the videos of the id behind", !strcmp(lista("Titolo Lungo", 0, m), "ByName00001,ById000001A"));
    check("not marked as chosen language", !extras_hero_trailer_idioma_preferido("tt0000001"));
    video = "Altro Lungo | Trailer Ufficiale Italiano";
    snprintf(m, sizeof m, META("Another Long", "%d", "\"Biography\",\"Documentary\"", TR("ById000001A")), y);
    check("documentary: only the video of the id, no search", !strcmp(lista("Altro Lungo", 0, m), "ById000001A,") && !pedidos);
    snprintf(m, sizeof m, META("Another Long", "%d", "\"Talk-Show\"", ""), y);
    check("programme without a video of its own: the image stays", !strcmp(lista("Altro Lungo", 1, m), ",") && !pedidos);
    snprintf(m, sizeof m, META("Another Long", "%d", "", ""), y);
    check("genre not known: the image stays", !strcmp(lista("Altro Lungo", 0, m), ",") && !pedidos);
  }
  check("Cinemeta does not answer: the image stays", !strcmp(lista("Altro Lungo", 0, NULL), ",") && !pedidos);
  lingua = "en-US";
  check("English: the video of the id, no search", !strcmp(lista("Dune", 0, META("Dune", "2021", "\"Drama\"", TR("ById000001A"))), "ById000001A,") && !pedidos);
  tmdbOn = 1; trailersOn = 0; chave = "K";
  check("TMDB on, its trailers switched off: nothing", !extras_hero_trailer_tem_lista() &&
        !strcmp(lista("Dune", 0, META("Dune", "2021", "\"Drama\"", TR("ById000001A"))), ",") && !pedidos);
  printf(falhas ? "trailer-senza-tmdb: %d FALHAS\n" : "trailer-senza-tmdb: tudo ok\n", falhas);
#endif
  return falhas != 0;
}
