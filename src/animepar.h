// Casa (2026-12-28): B71. One season of an anime, listed as if it were a whole title, and the series it belongs to.
//
// The anime sites (Kitsu, MyAnimeList, AniList) have ONE entry per season, or per part of one, and every entry
// numbers its episodes from 1 as "season 1". Opened from a list of those sites (AniSync's "MAL Watchlist"), The
// Apothecary Diaries showed a single "Season 1" with 12 episodes that are really season 3. The page now opens the
// whole series (the "tt" of IMDb) on the right season, but ONLY when the match is certain; anything else keeps the
// page as it was.
//
// CERTAIN means the release dates say so: every dated episode of the entry came out on the same day (one day of
// tolerance, the sites disagree on the time zone) as consecutive episodes of ONE season of the series, and there is
// a single place where that happens. Nothing here trusts the season number ARM gives, which is wrong for the parts.
//
// The found pairs are kept (animepar.txt), because the sources need them later: an add-on that speaks only
// "kitsu:" has to be asked "kitsu:50021:5" when the page plays tt27432264 season 3 episode 5, also after a restart.
//
// Weak imports: the tests that link only some modules leave this file out and nothing changes for them.
#ifndef NV_ANIMEPAR_H
#define NV_ANIMEPAR_H
#include <stddef.h>
#include "perfisessao.h"

typedef struct {
  char de[24];     // the entry: "kitsu:50021"
  char tt[24];     // the series: "tt27432264"
  int temp;        // its season there
  int ini;         // the entry's episode 1 is this episode of the season
  int n;           // how many episodes the entry has
} AnimePar;

// Pure. `parte` and `inteira` are /meta bodies. 1 with season, first episode and count when the match is certain; 0 when
// it is not; -1 when the bodies are not enough to say (no dates, a sheet that is not one season, a series cut short).
// A companion of shorts ("Re:Zero Break Time", 3 minutes) comes out on the very days of the series and carries its
// "tt": the type and the length of the entry, when the sheet has them, tell it apart.
extern int animepar_casar(const char *parte, const char *inteira, int *temp, int *ini, int *n) NV_PERFIL_OPCIONAL;

// A kind of entry that is never a season of the series: "SPECIAL", "OVA", "MOVIE", "MUSIC" (any case).
extern int animepar_midia_extra(const char *tipo) NV_PERFIL_OPCIONAL;

extern void animepar_guardar(const AnimePar *p) NV_PERFIL_OPCIONAL;
// By the entry's id ("kitsu:50021", an episode at the end is ignored). 1 if known.
extern int animepar_da_parte(const char *id, AnimePar *p) NV_PERFIL_OPCIONAL;
// The entry's own id of an episode of the series: "tt27432264:3:5" -> "kitsu:50021:5". 1 if a known pair covers it.
extern int animepar_id_episodio(const char *id, char *dst, size_t tam) NV_PERFIL_OPCIONAL;
// The same season can be known by the id of more than one site: the k-th one (0 = the newest, the one above).
extern int animepar_id_episodio_n(const char *id, int k, char *dst, size_t tam) NV_PERFIL_OPCIONAL;
// The match is no longer true (the series was renumbered).
extern void animepar_esquecer(const char *id) NV_PERFIL_OPCIONAL;
// Forget the cache in memory (tests); the next call reads the file again.
extern void animepar_invalidar(void) NV_PERFIL_OPCIONAL;
#endif
