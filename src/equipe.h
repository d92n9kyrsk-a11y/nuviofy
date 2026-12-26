// Casa (2026-12-23): Reddit RedVladimir, "the cast section doesn't include the director and writer". Director, writers
// and creators of a title, kept beside the item: the names come from TMDB answers the Title page already downloads
// (/credits for a film, /tv/<id> for a series), so there is no extra request and CatItem, which is written to the
// catalogue cache, does not change.
#ifndef NV_EQUIPE_H
#define NV_EQUIPE_H

#define EQUIPE_MAX 6

typedef struct {
  char nome[64];
  char foto[200];   // "" when TMDB has none
  long tmdb;        // always > 0
  int  papel;       // EQUIPE_* bits
} EquipePessoa;

enum { EQUIPE_DIRECAO = 1, EQUIPE_ROTEIRO = 2, EQUIPE_CRIACAO = 4 };

// Any thread. `json` is the /movie/<id>/credits body for a film, the /tv/<id> body for a series. An answer without
// these people keeps what was there.
void equipe_guardar(const char *id, const char *json, int serie);
int  equipe_n(const char *id);
int  equipe_pessoa(const char *id, int i, EquipePessoa *out);
// TMDB "job" to EQUIPE_* bit; 0 for any other job.
int  equipe_papel_do_trabalho(const char *job);
// Interface key of the role ("" for none); the caller translates it.
const char *equipe_papel(int papel);

#endif
