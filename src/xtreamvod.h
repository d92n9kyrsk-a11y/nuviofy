// Casa (2026-12-28): films and series of the person's Xtream accounts as SPARE sources (asked on Reddit, R92). The panel
// has no search by id: it only gives its whole list, up to hundreds of thousands of titles. So this module keeps a compact
// index on disk, refreshed in the background, and answers "does this account have this film or episode?" from it.
//
// Rule of the matching: better no source than the wrong film. A TMDB id decides when both sides have it; otherwise the
// name must be the same word by word AND the year must agree. Full design: docs/vault/Codice/Xtream film e serie.md.
//
// The index holds names, ids and years only. User and password stay in xtream.c and in the source URL (memory).
#ifndef NV_XTREAMVOD_H
#define NV_XTREAMVOD_H
#include <stddef.h>
#include <stdint.h>
#include "streams.h"

#define XV_TITULOS_MAX 8
typedef struct {
  int  serie;                      // 0 film, 1 series
  long tmdb;                       // 0 = unknown
  int  ano;                        // release year / first air year; 0 = unknown
  int  temp, ep;                   // series only
  char titulos[XV_TITULOS_MAX][160];
  int  nt;
} XvPedido;

// The accounts a search may use, copied once.
#define XV_CONTAS_MAX 32
typedef struct { unsigned id; char nome[96]; uint64_t marca; } XvConta;
int xtreamvod_contas(XvConta *out, int max);
int xtreamvod_ativo(void);         // at least one account is on, with its films and series
void xtreamvod_ligar_aos_addons(void);   // xtreamvodaddons.c, at startup

// Fills *saida (malloc) and returns how many sources, 0 when there is none, -1 when cancelled. BLOCKS for about `prazoMs`
// at most (one request may end a little later). An account without an index gives nothing now and its index starts to be
// built in the background; an old one is used and refreshed.
int xtreamvod_consultar(const XvConta *contas, int nc, const XvPedido *p, uint64_t sessao, int prazoMs,
                        int (*cancelado)(void *), void *ctx, Stream **saida);

// While this returns 1 (a video is playing) the index download slows down, to leave the network to the video.
void xtreamvod_definir_ocupado(int (*f)(void));

// --- exposed for the tests ---
// Splits a panel name into what is the title and what is not: "|IT| Dune (2021) [4K]" -> "Dune", 2021, language "it",
// extras "4K". Anything it does not recognise stays in the title, so an odd name simply does not match.
typedef struct { char titulo[200]; int ano; char lingua[4]; char extras[64]; } XvNome;
void xtreamvod_nome(const char *bruto, XvNome *out);
int  xtreamvod_normal(const char *titulo, char *out, size_t n);   // 0 when the name cannot be compared (not Latin)
int  xtreamvod_construindo(void);
#endif
