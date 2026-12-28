// "WHAT DID YOU THINK?" - the reaction in the credits (Screen D of the Social redesign).
//
// IN THE PLAYER (Casa, 2026-12-27) the question is the FIRST ROW OF THE END PANEL (posplay.c): one line and three
// thumbs above the next episode, or above the similar titles of a film. No card of its own rises any more: two boxes
// on the same credits were what the owner could not make sense of. For a series the thumbs rate the EPISODE that is
// ending. Settings (Reproducao > "Perguntar o que achou nos creditos") turns the row on or off.
// The card of this file still opens there for one thing: a title a friend recommended goes on, after the thumb, to
// its second step, "send a message?" (8 s without a key and it leaves; it takes keys only with the controls hidden).
//
// NOT ANSWERED, THE QUESTION STAYS PENDING and shows up discreetly on the title page
// (detail.c): a small line in the bottom right corner, "↑ O que achou de X?". UP on the
// button row opens the same card, without a count. Pending expires after 30 days.
//
// THE ANSWER: writes to reacoes[-p<N>].txt (per profile), sends ev=reacao
// (atividade.c, only when sending is allowed) and, with Trakt on, a note in
// /sync/ratings: reacao_nota_trakt keeps 8/5/2 for the reaction classes; the card buttons send 3/7/9 (Casa 11/12/2026).
#ifndef NV_REACAO_H
#define NV_REACAO_H
#include "catalogo.h"
#include <SDL2/SDL.h>

#define REACAO_GOSTEI    1
#define REACAO_MAIS_MENOS 0
#define REACAO_NAO      -1
#define REACAO_PENDENTE  9      // perguntada e sem resposta
#define REACAO_NENHUMA  -9      // nunca perguntada
#define REACAO_TIMEOUT_MS 8000u
#define REACAO_PENDENTE_DIAS 30

// --- pure (test) --------------------------------------------------------------
// Trakt note for each answer (8/5/2); 0 for an invalid value.
int reacao_nota_trakt(int reacao);
// 1 with the card on screen in the player (so the player dims the video underneath).
int reacao_visivel(void);

// --- local state ----------------------------------------------------------------
// REACAO_GOSTEI/MAIS_MENOS/NAO, REACAO_PENDENTE or REACAO_NENHUMA.
int  reacao_estado(const char *imdb);
// Answers (saves, ev=reacao, Trakt note). `ci` can be NULL if `imdb` comes from a
// line already stored.
void reacao_responder(const char *imdb, int reacao);
// Casa (2026-12-12): the same for a title that may not be in the catalog: type and name come from the
// caller (the catalog would answer "movie" for an unknown series, and Trakt would file the note wrongly).
void reacao_responder_tipo(const char *imdb, const char *tipo, const char *titulo, int reacao);
// "Not for me" about a title she has NOT seen: kept on this TV only. A 3/10 on Trakt or Simkl for
// something never watched would be a false rating.
void reacao_recusar(const char *imdb, const char *tipo, const char *titulo);
// Undo of the two above; `contas` = also take the rating back from Trakt/Simkl.
void reacao_esquecer(const char *imdb, const char *tipo, int contas);

// Half-star rating, 1 to 10 (0 = no rating). `imdb` of the title or "tt:S:E".
int  reacao_nota(const char *imdb);
unsigned reacao_tags(const char *id);
int reacao_episodio_abrir(const CatItem *ci, int temporada, int episodio);
// Casa (2026-12-27): THE THUMBS OF THE END PANEL (posplay.c). `alvo` is what they rate, "tt..." for a film or "tt...:S:E" for
// the episode, written by reacao_fila_alvo (0 = this title cannot be rated).
int  reacao_fila_alvo(const CatItem *ci, int serie, int temporada, int episodio, char *dst, size_t n);
int  reacao_fila_nota(const char *alvo);              // the thumb already chosen, 0 to 2, or -1
// OK on thumb `i`: saves it (or takes it back when it was the chosen one), with the same storage, upload and answer to a
// friend as the card. 1 = the card opened for the message to that friend.
int  reacao_fila_votar(const CatItem *ci, const char *alvo, int i);
void reacao_fila_pendente(const CatItem *ci);         // a film left unanswered: the question waits on its page
void reacao_nota_definir(const char *imdb, int nota);
int  reacao_nota_para_reacao(int nota);   // >=7 gostei, 4-6 mais ou menos, 1-3 nao
// Casa (2026-12-14): per frame; imports the ratings of the linked Simkl account (see reacao.c). No network on the caller.
void reacao_simkl_passo(unsigned agoraMs);

// --- player -----------------------------------------------------------------------
// Per frame: animates the card and counts its 8 s.
void reacao_player_atualizar(float dt, Uint32 agora);
// 1 = consumed. `controlesVisiveis`: with the bar up the card takes no key.
int  reacao_evento(const SDL_Event *e, int controlesVisiveis);
// `baseY` is the line above which the card fits (already minus the post-playback).
void reacao_desenhar(Uint32 agora, float baseY);
// Closes without answering (the pending item, if there was a question, stays). New title.
void reacao_fechar(void);
int  reacao_aberta(void);

// --- title page ----------------------------------------------------------------
// 1 when there is a pending question for `ci` (and the setting is on).
int  reacao_detalhe_pendente(const CatItem *ci);
// Opens the card (without a count) to answer from the page. 1 = opened.
int  reacao_detalhe_abrir(const CatItem *ci);
// The discreet line, in the bottom right corner. `a` = alpha of the page.
void reacao_detalhe_dica(const CatItem *ci, float a);
// Casa (2026-12-15): item 50, the big card opened straight on the half-star row for the WHOLE title (film or series),
// reached from the "Rate with stars" slot of the thumbs chooser and from the "..." island. 1 = opened.
int  reacao_detalhe_estrelas(const CatItem *ci);
// Casa (2026-12-15): item 50, the Netflix-style thumbs chooser of the title page (detail.c). `id` = the title's IMDb id
// (a series is rated as a whole) or "tt...:S:E" for one episode; `nota` 3 / 7 / 10, or 0 to take the rating back
// (locally and on Trakt/Simkl). Same storage and same upload as the card (reacao_nota_definir).
void reacao_polegar(const char *id, const char *tipo, const char *titulo, int nota);

// --- Friends tab: "Ja assisti" on a received recommendation -----------------------
// The SAME card, modal and without a count, centered on `cx` (the middle of the panel;
// <0 = middle of the screen). Step 1: gostei / mais ou menos / nao gostei (goes to the
// sender and counts as the title's reaction); step 2: "Valeu pela dica!", "Escrever
// mensagem" (on-screen keyboard) or "Agora nao". Back closes without answering: the
// recommendation stays marked as watched. 1 = opened.
int  reacao_rec_abrir(long long rec, const char *imdb, const char *titulo, const char *midia,
                      const char *poster, const char *nome, float cx);
int  reacao_painel_aberta(void);
// Whoever owns the screen (the panel) calls both per frame and hands the keys to
// reacao_evento(e, 0) while reacao_painel_aberta().
void reacao_painel_atualizar(float dt, Uint32 agora);
void reacao_painel_desenhar(Uint32 agora);
// 0 = reaction question, 1 = "mandar uma mensagem?", -1 = closed. Test.
int  reacao_passo(void);
// Teste do ponteiro (#99): a resposta em foco (0..2).
int  reacao_teste_foco(void);
int  reacao_tag_foco(void);

// For the screen test: opens the card as in the player, with an optional origin.
void reacao_teste_abrir(const char *imdb, const char *titulo, const char *midia,
                        long long rec, const char *nomeRec, int envia);
#endif
