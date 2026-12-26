// Casa (2026-12-23): STEPS INSIDE ONE FRAME, for the frame trace (setprop debug.nuvio.quadros 1).
//
// The trace splits a slow frame into update, draw and swap, and the first frame of every opening is one
// block: 163 ms opening a title on the Mi Box with des=125 ms, text 0 and 14 ms of GL sections, 116 ms
// entering Settings with des=74 ms. Nothing said WHICH part of the page those milliseconds were in, and the
// guesses made from the log lines that happen to fall inside the frame pointed at three different places.
// QDPASSO("name") gives the time since the previous step (or since QDPASSO_INI) to `name`; the same name
// twice in a frame is summed. main.c prints the steps of a frame over 25 ms right under its [qd] line:
//   [qd-passo] apos-des=14.2 detail_abrir=18.0 det-fundo=24.1 hero-logo=3.0 det-hero=41.7 ...
// The line belongs to the same iteration as its [qd] line: the previous update, draw and swap ("apos-des")
// plus this iteration's events. The stretch between the events and app_atualizar (textures pumped, the
// GPU level) is in no step: app_atualizar restarts the clock.
// With the trace off it costs one test of an int per step. Draw thread only (no lock): a call from any
// other thread is dropped.
#ifndef NV_QDPASSO_H
#define NV_QDPASSO_H

extern int qdpasso_ligado;
void qdpasso_(const char *nome);            // nome NULL: only restarts the clock
// A wait on a lock inside the frame, measured by whoever holds the lock (cat_espera_ms, desc_espera_ep_ms).
// It is shown next to the steps and is NOT taken out of them: the step it happened in still includes it.
void qdpasso_espera(const char *nome, double ms);
void qdpasso_novo_quadro(int ligado);       // main.c, once per frame
void qdpasso_imprimir(void);                // main.c, for a frame over the trace's threshold

#define QDPASSO(nome) do { if (qdpasso_ligado) qdpasso_(nome); } while (0)
#define QDPASSO_INI() do { if (qdpasso_ligado) qdpasso_((const char *)0); } while (0)

#endif
