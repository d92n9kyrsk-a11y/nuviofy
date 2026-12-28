// Casa (2026-12-27): HOW FAST IS THIS CONNECTION, remembered per network. The source sheet could only judge a server that
// had already been measured in this run, so on the first opening every row said "Connection still to be measured" (owner,
// 27/12: "how can you test the connection? So one already knows"). Two origins, never mixed:
//  - REAL: what a played file or the speed test sustained. It is the best one seen on this network in the last 7 days.
//    One slow server says little about the line, so it is a floor: it proves that a file fits, never that it does not.
//  - PROBE: one short read in the background after the start. At most 2 s and 12 MB, never
//    on a metered network, never beside a video, a trailer or a loading Home, once every 7 days per network even if it fails.
// Shown in the sheet only: the automatic choice still looks at nothing but the measure of that very server (streamfit.h).
// The network is known by a hash of transport and router, kept on the device: no name, no address.
#ifndef NV_REDEVEL_H
#define NV_REDEVEL_H
#include <stdint.h>

#define REDEVEL_VALE_MS UINT64_C(604800000)   // 7 days

enum { REDEVEL_NADA = 0, REDEVEL_REAL, REDEVEL_PROVA };
typedef struct {
  int origem;          // REDEVEL_*
  int kbps;            // measured
  int uteis;           // what a file may ask for without stalling: 75% of a real measure, 60% of a probe
  int minimo;          // the connection holds at least this, maybe more: a real measure alone, or a probe stopped by its byte cap
  uint64_t idadeMs;
} RedeVel;

void redevel_iniciar(void);                                             // reads the file, starts listening to real measures
void redevel_identidade(uint64_t sequencia, uint64_t chave, int aConsumo); // from Android, before redemarca_observar
int  redevel_agora(RedeVel *saida);                                     // 1 = something is known about the current network
// Once per frame, from the drawing thread. `livre` = nothing else is using the network or the picture.
void redevel_passo(unsigned agora, int livre);
void redevel_encerrar(void);
#endif
