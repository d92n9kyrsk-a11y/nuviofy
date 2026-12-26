// Casa (2026-12-22): R38 (Reddit, samflynnstone: "a Sports tab like Nuvio One"), the Sport hub.
//
// THE SOURCE OF FIXTURES AND SCORES, behind one small interface. The first source is ESPN's public
// scoreboard (sportespn.c): no key, no account, Serie A included, live scores. It is NOT an official,
// documented service and it can change or close without notice, so nothing else in the app knows it:
// sport.c talks to a SportFonte, and replacing the service is one new file with one of these tables
// plus the line in sport.c that names the active one.
//
// A source only answers "the matches of this competition on this calendar day". Teams followed,
// the cache, the refresh rhythm and the channel lookup live in sport.c and do not depend on it.
#ifndef NV_SPORTFONTE_H
#define NV_SPORTFONTE_H

enum { SPORT_ANTES, SPORT_AO_VIVO, SPORT_FIM, SPORT_ADIADO };

typedef struct {
  char id[16];       // the source's team id (only compared, never shown)
  char nome[48];     // full name, "Hellas Verona"
  char curto[32];    // short name for the row, "Verona"
  char logo[160];    // crest URL, small file
  int  gols;         // points or goals; meaningless before the start
} SportTime;

typedef struct {
  char id[24];        // the source's event id
  int  liga;          // index in the source's table of competitions
  long long inicio;   // start, seconds since the epoch (UTC)
  int  estado;        // SPORT_*
  char relogio[24];   // while playing, the source's short clock: "67'", "HT", "5:32 - 3rd"
  SportTime casa, fora;
  // Casa (2026-12-22): R38 goal alerts. The LAST scoring play the source lists for the match, so the
  // alert can say who scored. A scoreboard often shows the new score a few seconds before the play:
  // `nGols` is how many scoring plays were listed, and the fields above it are only about the newest
  // goal when nGols equals casa.gols + fora.gols. Not saved in today's file (a restart has no alert to give).
  char golQuem[40];       // "Lautaro Martínez"; empty = the source did not say
  char golCurto[28];      // "L. Martínez", for when the full name does not fit the fixed line
  char golMin[12];        // "90'+1'"
  signed char golLado;    // 0 home, 1 away, -1 unknown
  unsigned char golTipo;  // SPORT_GOL_*
  short nGols;
  // Filled by sport.c, not by the source: when the source last ANSWERED for this match in this
  // session (0 = it only comes from today's file). A match kept on screen after a failed request
  // keeps its old instant, which is how the goal watcher tells a fresh score from a repeated one.
  long long visto;
} SportJogo;

enum { SPORT_GOL_NORMAL, SPORT_GOL_PENALTI, SPORT_GOL_CONTRA };

typedef struct {
  const char *cod;      // the source's own code for the competition
  const char *nome;     // proper name, shown as it is (not translated)
  int diaAnterior;      // 1 = played in the American evening: a local day also needs the source's day before
  // Casa (2026-12-22): 1 = each change of the score is worth an alert (football). Basketball scores
  // every few seconds: there the followed teams only get "starting soon" and the final result.
  int gols;
} SportLiga;

// Casa (2026-12-22): R38, the DETAIL of one match, asked only when its panel opens: the plays worth a
// line (goals and red cards, oldest first) and the table of its competition. Kept out of SportJogo on
// purpose: three days of matches are copied whole at every refresh, and nobody reads the scorers of
// a match whose panel is closed.
#define SPORT_MAX_LANCES 16
#define SPORT_MAX_TABELA 40    // the Champions League's single table has 36 rows

enum { SPORT_L_GOL, SPORT_L_PENALTI, SPORT_L_CONTRA, SPORT_L_VERMELHO };

typedef struct {
  char min[12];           // "45'+2'"
  char quem[40];          // "Lautaro Martínez"; empty = the source did not say
  signed char lado;       // 0 home, 1 away, -1 unknown
  unsigned char tipo;     // SPORT_L_*
} SportLance;

typedef struct {
  char id[16];            // the team's id, compared with SportTime.id
  char nome[48];
  short pos, jogos, saldo, pontos;   // rank, played, goal difference, points
} SportLinha;

typedef struct {
  SportLance lances[SPORT_MAX_LANCES];   // more than fit: the newest are kept
  int nLances;
  SportLinha tabela[SPORT_MAX_TABELA];   // by rank; 0 rows = this stage has no table (a cup tie)
  int nTabela;
} SportDetalhe;

typedef struct {
  const char *nome;             // credited on the screen ("ESPN")
  const SportLiga *ligas;       // in the order the screen lists them
  int nLigas;
  // BLOCKING, network: call it from a worker thread. The matches of competition `liga` on the source's
  // calendar day `aaaammdd` (20261222). Returns how many were written to `out`, -1 when the request failed.
  int (*dia)(int liga, int aaaammdd, SportJogo *out, int cap);
  // Casa (2026-12-22): BLOCKING, network. The detail of match `j` of competition `liga`. 1 = the
  // source answered (even with nothing to list), 0 = the request failed. NULL = this source has none.
  // Only asked for the competitions with `gols` (football): the others answer in another shape.
  int (*detalhe)(int liga, const SportJogo *j, SportDetalhe *out);
} SportFonte;

extern const SportFonte SPORT_FONTE_ESPN;   // sportespn.c

#endif
