// Casa (2026-12-27): R81, the kids profile (perfilinfantil.h) shows no title for adults: not in the Home rows, Continue
// watching, search, collections, "See all", similar titles, nor by opening its page some other way.
//
// WHERE THE AGE COMES FROM. The lists of the add-ons do not carry it, so every title is asked for once, in the
// background: Trakt first (its public key, the certification of the USA), TMDB when Trakt has none (the country of the
// interface, then the USA, then the strictest one there is). The answer stays on this TV (idades.txt), so the wait is of
// the first time only.
//
// THE RULE IS CLOSED BY DEFAULT: 14 and over (the red badge of seloidade.h) is hidden, and so is a title nobody rated,
// except a family film or a children's series. While the answer is on its way the title is hidden too: it appears when
// it is known to be fine, never the other way round.
//
// WHAT IT CANNOT PROMISE: live channels have no rating at all (only the ones whose name or group says "adult", "xxx",
// "18+" are hidden), and a wrong rating on Trakt or TMDB is taken as it is.
#ifndef NV_IDADEFILTRO_H
#define NV_IDADEFILTRO_H

#include "catalogo.h"
#include <string.h>

#define IDADEF_CORTE 14   // hidden from this age up

typedef enum { IDADEF_VISIVEL = 0, IDADEF_OCULTO, IDADEF_ESPERA } IdadefEstado;

int  idadef_ativo(void);                          // the profile in use is a kids one
IdadefEstado idadef_estado(const CatItem *it);    // ESPERA = asked, not known yet
int  idadef_oculto(const CatItem *it);            // anything but VISIVEL; always 0 outside a kids profile
// The same with the id alone ("tt123", "tmdb:123"), for the lists that are not CatItem (similar titles).
int  idadef_oculto_id(const char *id, int serie);
int  idadef_chegando(void);   // Casa (2026-12-28): answers are on their way, or not told to the lists yet
int  idadef_espera_id(const char *id, int serie);   // Casa (2026-12-28): its age is still being asked for
// Changes when hidden titles became visible (in batches: at most one step every 2 s), and with the profile. Who keeps a
// filtered list rebuilds it when this number moves.
unsigned idadef_revisao(void);

// Pure parts, for tests/idadefiltro.sh.
int  idadef_chave(const char *id, char *dst, unsigned cap);   // "tt12:1:2" -> "tt12", "tmdb:movie:7" -> "tmdb:7"; 0 = no id that can be asked
int  idadef_trakt(const char *corpo, int *familia);           // age or -1
int  idadef_tmdb(const char *corpo, int serie, const char *regiao, int *familia);
int  idadef_canal_adulto(const char *titulo, const char *grupo);
#ifdef IDADEF_TESTE
void idadef_teste_por(const char *id, int serie, int idade, int familia);
void idadef_teste_falha(long haMs);
#endif

// What the screens call. Weak, as in perfisessao.h: the tests that build one screen alone do without this module.
#if (defined(__GNUC__) || defined(__clang__)) && !defined(__APPLE__)
#define NV_IDADE_OPCIONAL __attribute__((weak))
#else
#define NV_IDADE_OPCIONAL
#endif
extern int idadef_ativo(void) NV_IDADE_OPCIONAL;
extern IdadefEstado idadef_estado(const CatItem *it) NV_IDADE_OPCIONAL;
extern int idadef_oculto_id(const char *id, int serie) NV_IDADE_OPCIONAL;
extern unsigned idadef_revisao(void) NV_IDADE_OPCIONAL;
extern int idadef_espera_id(const char *id, int serie) NV_IDADE_OPCIONAL;
extern int idadef_chegando(void) NV_IDADE_OPCIONAL;
extern int extras_idade_espera(void) NV_IDADE_OPCIONAL;
extern int idadef_canal_adulto(const char *titulo, const char *grupo) NV_IDADE_OPCIONAL;
static inline int nv_idade_ativa(void) { return idadef_ativo ? idadef_ativo() : 0; }
static inline int nv_idade_oculta(const CatItem *it) { return idadef_estado && idadef_estado(it) != IDADEF_VISIVEL; }
static inline int nv_idade_espera(const CatItem *it) { return idadef_estado && idadef_estado(it) == IDADEF_ESPERA; }
static inline int nv_idade_oculta_id(const char *id, int serie) { return idadef_oculto_id ? idadef_oculto_id(id, serie) : 0; }
// Casa (2026-12-28): the same with the type as the social server writes it, which may be missing: an IMDb id is one title only, so
// it is hidden unless it is fine as a film or as a series; a TMDB number may be two titles, so both have to be fine.
static inline int nv_idade_oculta_tipo(const char *id, const char *tipo) {
  int f, s;
  if (!nv_idade_ativa()) return 0;
  if (tipo && tipo[0]) return nv_idade_oculta_id(id, strcmp(tipo, "movie") != 0);
  f = nv_idade_oculta_id(id, 0); s = nv_idade_oculta_id(id, 1);
  return id && !strncmp(id, "tt", 2) ? f && s : f || s;
}
// A live channel, by its name and the name of its group.
static inline int nv_idade_canal(const char *titulo, const char *grupo) { return nv_idade_ativa() && idadef_canal_adulto && idadef_canal_adulto(titulo, grupo); }
static inline int nv_idade_espera_id(const char *id, int serie) { return idadef_espera_id ? idadef_espera_id(id, serie) : 0; }
// The title page (extras.c): a similar title or a film of the saga may still turn out to be fine, so their rows are not empty yet.
static inline int nv_idade_extras_espera(void) { return nv_idade_ativa() && extras_idade_espera && extras_idade_espera(); }
// Casa (2026-12-28): A LIST THAT IS EMPTY ONLY BECAUSE ITS AGES ARE MISSING IS NOT EMPTY YET. The screens that keep skeletons until
// every source has answered wait for the ages too: `altro` = something else is still coming (it starts the wait over). The first
// 300 ms count as waiting, the list asks for the ages when it is rebuilt; 4 s at most; once over it stays over until `altro` again.
typedef struct { unsigned em; int fatto; } IdadeAttesa;
#define NV_IDADE_ATTESA_MS 4000u
static inline int nv_idade_attesa(IdadeAttesa *a, int altro, unsigned agora) {
  if (altro) { a->em = 0; a->fatto = 0; return 1; }
  if (a->fatto) return 0;
  if (!a->em) a->em = agora ? agora : 1u;
  if (nv_idade_ativa() && agora - a->em < NV_IDADE_ATTESA_MS &&
      (agora - a->em < 300u || (idadef_chegando && idadef_chegando()))) return 1;
  a->fatto = 1;
  return 0;
}
static inline unsigned nv_idade_revisao(void) { return idadef_revisao ? idadef_revisao() : 0; }

#endif
