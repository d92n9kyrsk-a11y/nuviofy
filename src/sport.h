// Casa (2026-12-22): R38 (Reddit, samflynnstone: "a Sports tab like Nuvio One"), the Sport hub's data.
//
// What the screen (sportui.c) asks and nothing more:
//   - the matches of yesterday, today and tomorrow (LOCAL calendar days), read from the active source
//     (sportfonte.h) on a worker thread, kept in memory and, for today, in a small file so the screen
//     opens with something on it;
//   - the teams the profile follows (sport-p<N>.txt);
//   - which channels of the user's own TV guide are showing a match.
//
// LIGHT ON PURPOSE: for the screen, nothing here runs unless it is open (sport_pedir is called by it
// every frame and decides when a refresh is due: one minute with a match being played, ten otherwise).
//
// Casa (2026-12-22): goal alerts (sportgol.c) added the only work done with the screen closed, and
// only for a profile that follows at least one team: one full round of today every six hours to
// know the fixtures, and, while a followed team is playing, the scoreboard of ITS competition every
// twenty seconds. No followed team on the pitch means no request at all.
#ifndef NV_SPORT_H
#define NV_SPORT_H
#include "sportfonte.h"

#define SPORT_MAX_JOGOS  96
#define SPORT_MAX_TIMES  24
#define SPORT_MAX_CANAIS 4

enum { SPORT_D_CARREGANDO, SPORT_D_PRONTO, SPORT_D_FALHOU };

// The screen opened: reads the followed teams of the active profile and today's file.
void sport_abrir(void);

// `dia`: -1 yesterday, 0 today, 1 tomorrow.
// Call every frame for the day on screen (drawing thread). Starts a refresh when one is due.
void sport_pedir(int dia);
int  sport_estado(int dia);
// Copies the day's matches when `*versao` differs from the published one (and updates it). Returns how
// many are in `out`, or -1 when nothing changed since `*versao`. Grouped by competition, by start time.
int  sport_jogos(int dia, SportJogo *out, int cap, unsigned *versao);
long long sport_atualizado(int dia);   // seconds since the epoch of the last good answer, 0 = never

// Casa (2026-12-22): R38 goal alerts, for sportgol.c (drawing thread). See sport.c for each.
int  sport_fundo_completo(int dia, long idade);
int  sport_fundo_ligas(int dia, unsigned mascara);
void sport_manter(void);
int  sport_seguidos(int dia, SportJogo *out, int cap);
int  sport_texto_anuncia(const SportJogo *j, const char *texto);
int  sport_liga_gols(int liga);   // 1 = each goal of this competition is worth an alert

// Casa (2026-12-22): R38, the detail of ONE match for its open panel: who scored, the red cards
// and the table of its competition. One request when the panel opens, one a minute while that
// match is being played; see sport.c.
int  sport_liga_detalhe(int liga);                // 1 = this competition has a detail to ask
void sport_detalhe_pedir(const SportJogo *j);     // every frame while the panel of `j` is open
int  sport_detalhe(const char *id, SportDetalhe *out, unsigned *versao);   // SPORT_D_*

const char *sport_fonte_nome(void);
const char *sport_liga_nome(int liga);

// FOLLOWED TEAMS of the active profile.
int  sport_segue(const SportTime *t);
void sport_alternar(const SportTime *t);   // follow / stop following, saved at once
int  sport_n_seguidos(void);

// WHERE TO WATCH: the channels of the guide that announce the match, by the programme on air around
// the start time or by the channel's own name (lists that write the fixture in it). The scan is cut
// in slices of a few milliseconds: start it, then call the step once per frame until it returns 0.
typedef struct {
  int  indice;        // guide index at the time of the scan (re-checked by name before use)
  char nome[96];
  int  pelaGrade;     // 1 = found in the programme guide, 0 = in the channel name
} SportCanal;
void sport_canais_iniciar(const SportJogo *j);
int  sport_canais_passo(void);
int  sport_canais(const SportCanal **lista);
// Casa (2026-12-23): THE REPLAY of a finished match from the archive the provider keeps (catch-up). Same slices as
// the scan above: start it, call the step once per frame until it returns 0, then ask. 1 = a channel of the guide
// announced the match in its programme, keeps an archive, and the match is still inside it.
typedef struct {
  int  indice;        // guide index at the time of the scan (re-checked by name before use)
  char nome[96];
  long long ini;      // where the recording starts, seconds since the epoch
  long long fim;      // where it ends when all of it is recorded already (the scan may be older than the key press)
  int  min;           // how many minutes there were to ask for when the scan ran
} SportReplica;
void sport_replica_iniciar(const SportJogo *j);
int  sport_replica_de(const SportJogo *j);   // 1 = the scan in memory (running or over) is this match's
int  sport_replica_passo(void);
int  sport_replica(SportReplica *r);
// Casa (2026-12-22): R38, the channel the user picked by hand for a competition (see sport.c).
void sport_canal_lembrar(int liga, const char *id, const char *nome);   // saved at once
int  sport_canal_meu(const SportCanal **c);   // 1 = the pick of the match being searched, not already listed

#endif
