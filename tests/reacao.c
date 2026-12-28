// "O que achou?" in the credits (reacao.c) and the activity queue (atividade.c).
//
//   bash tests/reacao.sh
//
// No window and no network: the rule for when to ask is pure, the card is
// exercised through reacao_player_atualizar/reacao_evento (without drawing), and the
// queue is compiled with ATIV_SEM_FIO, the events stay in the queue for the test
// to read, and no POST goes out.
#include "reacao.h"
#include "atividade.h"
#include "recomenda.h"
#include "dados.h"
#include "ajustes.h"
#include "perfis.h"
#include "trakt.h"
#include "ilhaacao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define CHECA(c, msg) do { if (!(c)) { printf("FALHOU: %s (linha %d)\n", msg, __LINE__); falhas++; } } while (0)

static SDL_Event tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  return e;
}

static CatItem item(const char *imdb, const char *tipo, const char *titulo) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo);
  snprintf(c.poster, sizeof c.poster, "https://img.exemplo/p.jpg");
  return c;
}

// Quantas linhas da fila contem `trecho`.
static int naFila(const char *trecho) {
  char l[1700];
  int i, n = 0;
  for (i = 0; i < atividade_fila_n(); i++)
    if (atividade_fila_linha(i, l, sizeof l) && strstr(l, trecho)) n++;
  return n;
}

static void regra(void) {
  CHECA(reacao_nota_trakt(REACAO_GOSTEI) == 8 && reacao_nota_trakt(REACAO_MAIS_MENOS) == 5 &&
        reacao_nota_trakt(REACAO_NAO) == 2 && reacao_nota_trakt(7) == 0, "notas do Trakt 8/5/2");
}

static void quadros(int n, Uint32 *agora) {
  int i;
  for (i = 0; i < n; i++) { *agora += 100; reacao_player_atualizar(0.1f, *agora); }
}

// Casa (2026-12-27): the setting is read from ajustes.txt, as on the TV. 1 was "off" with the four old values and still is.
static int pergunta(int v, int serie) {
  char t[40];
  snprintf(t, sizeof t, "reacaoCreditosLocal %d\n", v);
  dados_gravar("ajustes.txt", t);
  ajustes_dir(dados_dir());
  return ajustes_reacao_creditos(serie);
}

static void cartao(void) {
  CatItem f = item("tt0111161", "movie", "Um Sonho de Liberdade");
  CatItem s = item("tt0903747", "series", "Breaking Bad");
  Uint32 agora = 1000;
  char alvo[40];
  SDL_Event e;

  // Casa (2026-12-27): THE THUMBS OF THE END PANEL (posplay.c). No card rises by itself in the player any more.
  CHECA(pergunta(0, 0) && pergunta(0, 1) && pergunta(2, 1) && pergunta(3, 0), "asks by default, films and series");
  CHECA(!pergunta(1, 0) && !pergunta(1, 1), "off stays off");
  pergunta(0, 0);
  reacao_fechar();
  quadros(100, &agora);
  CHECA(!reacao_aberta(), "nothing opens by itself in the player");
  CHECA(reacao_fila_alvo(&f, 0, 0, 0, alvo, sizeof alvo) && !strcmp(alvo, "tt0111161"), "a film rates the title");
  CHECA(reacao_fila_nota(alvo) == -1, "no thumb chosen yet");
  reacao_fila_pendente(&f);
  CHECA(reacao_estado("tt0111161") == REACAO_PENDENTE && reacao_detalhe_pendente(&f), "unanswered film waits on its page");
  CHECA(!reacao_fila_votar(&f, alvo, 0) && !reacao_aberta() && reacao_fila_nota(alvo) == 0, "thumb down saved, no card");
  CHECA(reacao_estado("tt0111161") == REACAO_NAO && !reacao_detalhe_pendente(&f), "answered: nothing pending");
  reacao_fila_votar(&f, alvo, 2);
  CHECA(reacao_fila_nota(alvo) == 2 && reacao_estado("tt0111161") == REACAO_GOSTEI, "another thumb replaces it");
  reacao_fila_pendente(&f);
  CHECA(reacao_estado("tt0111161") == REACAO_GOSTEI, "a rated film does not go back to pending");
  reacao_fila_votar(&f, alvo, 2);
  CHECA(reacao_fila_nota(alvo) == -1 && reacao_nota("tt0111161") == 0, "the chosen thumb again takes the rating back");
  // An episode: its own rating, the series is not touched.
  CHECA(reacao_fila_alvo(&s, 1, 2, 5, alvo, sizeof alvo) && !strcmp(alvo, "tt0903747:2:5"), "a series rates the episode");
  CHECA(!reacao_fila_votar(&s, alvo, 1) && reacao_fila_nota(alvo) == 1, "episode thumb saved");
  CHECA(reacao_nota("tt0903747") == 0 && reacao_estado("tt0903747") == REACAO_NENHUMA, "the series keeps no rating of its own");
  { CatItem k = item("kitsu:1", "series", "Anime");
    CHECA(!reacao_fila_alvo(&k, 1, 1, 1, alvo, sizeof alvo), "no IMDb id: nothing to rate");
    CHECA(!reacao_fila_alvo(&s, 1, 1, 0, alvo, sizeof alvo), "unknown episode: nothing to rate"); }
  reacao_nota_definir("tt0111161", 5);   // what the blocks below start from
  reacao_fila_pendente(&s);

  // TITLE PAGE: pending appears; UP opens; BACK skips and stays pending.
  CHECA(reacao_detalhe_pendente(&s), "detalhe ve a pendencia");
  CHECA(!reacao_detalhe_pendente(&f), "respondida nao aparece no detalhe");
  CHECA(reacao_detalhe_abrir(&s) && reacao_aberta(), "detalhe abre o cartao");
  e = tecla(SDLK_UP); CHECA(reacao_evento(&e, 1), "no detalhe o cartao e modal");
  e = tecla(SDLK_ESCAPE); CHECA(reacao_evento(&e, 1), "VOLTAR consome");
  CHECA(!reacao_aberta() && reacao_estado("tt0903747") == REACAO_PENDENTE, "VOLTAR pula e mantem pendente");
  CHECA(reacao_detalhe_abrir(&s), "abre de novo");
  e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
  CHECA(reacao_estado("tt0903747") == REACAO_GOSTEI, "OK no foco inicial = Gostei");
  CHECA(!reacao_detalhe_pendente(&s), "respondida some do detalhe");

  // The profile file keeps both.
  { char *b = dados_ler("reacoes-p1.txt");
    if (!b) b = dados_ler("reacoes.txt");
    CHECA(b && strstr(b, "tt0111161\t0\t") && strstr(b, "tt0903747\t1\t"), "reacoes gravadas por perfil");
    free(b); }
}

// Casa (2026-12-27): an undoable action done BEFORE the rating (list, watched): the card's "Undo" must not reach it.
static int outraDesfeita;
static void desfazerOutra(const void *ctx) { (void)ctx; outraDesfeita++; }
static void outraAcao(void) {
  IlhaAcao a = {0};
  a.frase = "Added to list"; a.titulo = "Another title"; a.desfazer = desfazerOutra;
  outraDesfeita = 0;
  ilhaacao_feita(&a);
}

static void nota(void) {
  CHECA(reacao_nota("tt0111161") == 5, "atalho Mais ou menos grava nota 5");
  CHECA(reacao_nota("tt0903747") == 7, "atalho Gostei grava nota 7");   // Casa (2026-12-27): the middle thumb is 7 now
  CHECA(reacao_nota("tt9999999") == 0, "sem nota = 0");
  reacao_nota_definir("tt0111161", 9);
  CHECA(reacao_nota("tt0111161") == 9 && reacao_estado("tt0111161") == REACAO_GOSTEI,
        "4,5 estrelas vira Gostei");
  reacao_nota_definir("tt0111161", 1);
  CHECA(reacao_nota("tt0111161") == 1 && reacao_estado("tt0111161") == REACAO_NAO, "meia estrela vira Nao gostei");
  { CatItem f = item("tt0111161", "movie", "Rated movie");
    SDL_Event e;
    CHECA(reacao_detalhe_abrir(&f), "rated title can reopen rating editor");
    e = tecla(SDLK_RIGHT); reacao_evento(&e, 1);
    e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
    CHECA(reacao_nota("tt0111161") == 2, "title editor starts on stars and moves half a star");
    // Casa (2026-12-27): the pill, and its undo, come once the card is closed.
    e = tecla(SDLK_ESCAPE); reacao_evento(&e, 1);
    reacao_simkl_passo(0);
    CHECA(ilhaacao_tem_desfazer(), "rating confirms through island with undo");
    ilhaacao_botao(1);
    CHECA(reacao_nota("tt0111161") == 1, "undo restores previous rating");
  }
  // Casa (2026-12-18): the owner's case: a thumb at the end of the film, then the saved card's stars must move.
  // Casa (2026-12-26): films lost the stars in the player; the saved card with stars is now the friends' tab one (reacao_rec_abrir).
  { CatItem f = item("tt0666666", "movie", "Thumb then stars");
    SDL_Event e;
    CHECA(reacao_rec_abrir(7, f.imdb, f.titulo, f.tipo, "", "", 960), "friends tab opens the card");
    e = tecla(SDLK_RETURN); reacao_evento(&e, 0);   // "I liked it" (the middle pill): 7
    CHECA(reacao_nota(f.imdb) == 7, "thumb saves 7");
    e = tecla(SDLK_RIGHT); reacao_evento(&e, 0);
    e = tecla(SDLK_RIGHT); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 7, "stars moved on the saved card wait for OK");
    e = tecla(SDLK_RETURN); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 9, "OK on the saved card saves the moved stars");
    e = tecla(SDLK_LEFT); reacao_evento(&e, 0);
    e = tecla(SDLK_ESCAPE); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 8, "Back keeps stars moved on the saved card");
    reacao_fechar();
  }
  { CatItem f = item("tt0777777", "movie", "Island rating");
    SDL_Event e;
    outraAcao();
    CHECA(reacao_rec_abrir(8, f.imdb, f.titulo, f.tipo, "", "", 960), "friends tab opens the card");
    // Up reaches the star row; one Right is exactly half a star.
    e = tecla(SDLK_UP); reacao_evento(&e, 0);
    e = tecla(SDLK_RIGHT); reacao_evento(&e, 0);
    e = tecla(SDLK_RETURN); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 8, "island Up/Right saves 4 stars");
    // Casa (2026-12-27): the same OK still held (repeats with repeat = 0) does not undo what it has just saved.
    e = tecla(SDLK_RETURN); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 8 && reacao_aberta(), "a held OK does not undo the rating");
    SDL_Delay(450);
    // Casa (2026-12-18): on the saved card OK is "Undo" (LEFT/RIGHT now move the stars, see the next block).
    e = tecla(SDLK_RETURN); reacao_evento(&e, 0);
    CHECA(reacao_nota(f.imdb) == 0 && reacao_estado(f.imdb) == REACAO_NENHUMA,
          "saved island undo restores unrated title");
    CHECA(!reacao_aberta() && !outraDesfeita, "the card's undo leaves the previous action alone");
    CHECA(!ilhaacao_tem_desfazer(), "undone once: nothing left to undo");
    reacao_simkl_passo(0);
    CHECA(!ilhaacao_tem_desfazer(), "the saved pill does not come back after the undo");
    reacao_fechar();
    perfis_definir_ativo(2); perfis_definir_ativo(1);
    CHECA(reacao_nota(f.imdb) == 0, "undo removal survives profile reload");
  }
  reacao_nota_definir("tt0111161", 11);
  CHECA(reacao_nota("tt0111161") == 1, "nota fora de 1 a 10 ignorada");
  reacao_nota_definir("tt0903747:1:2", 7);
  CHECA(reacao_nota("tt0903747:1:2") == 7 && reacao_nota("tt0903747") == 7, "episodio guarda so a propria nota");
  { char corpo[300];
    CHECA(trakt_nota_corpo(corpo, sizeof corpo, "tt0903747:1:2", "series", 7) &&
          strstr(corpo, "\"number\":1,\"episodes\":[{\"number\":2,\"rating\":7}"), "Trakt payload targets episode");
    CHECA(!trakt_nota_corpo(corpo, sizeof corpo, "tt123:1:2junk", "series", 7), "invalid episode rejected");
    CatItem s = item("tt0903747", "series", "Breaking Bad");
    SDL_Event e;
    CHECA(reacao_episodio_abrir(&s, 1, 2), "episode opens star editor");
    e = tecla(SDLK_RIGHT); reacao_evento(&e, 1);
    e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
    CHECA(reacao_nota("tt0903747:1:2") == 8 && reacao_nota("tt0903747") == 7, "episode UI preserves series score");
    for (int i = 0; i < 15; i++) { e = tecla(SDLK_LEFT); reacao_evento(&e, 1); }
    for (int i = 0; i < 4; i++) {
      e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
      e = tecla(SDLK_RIGHT); reacao_evento(&e, 1);
    }
    CHECA(reacao_tags("tt0903747:1:2") == (7u << 12), "quick tags cap at three without reusing legacy IDs");
    e = tecla(SDLK_LEFT); reacao_evento(&e, 1);
    e = tecla(SDLK_LEFT); reacao_evento(&e, 1);
    e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
    CHECA(reacao_tags("tt0903747:1:2") == (3u << 12), "selected tag toggles off");
    e = tecla(SDLK_ESCAPE); reacao_evento(&e, 1);
    // 3x2 grid per page: Right, Down, OK always lands on a visible chip
    // (the 5-column model jumped to the hidden page).
    reacao_episodio_abrir(&s, 1, 2);
    { SDL_Event ev = tecla(SDLK_RETURN); reacao_evento(&ev, 1); }
    { int j;
      for (j = 0; j < 15; j++) { e = tecla(SDLK_LEFT); reacao_evento(&e, 1); }
      e = tecla(SDLK_RIGHT); reacao_evento(&e, 1);
      CHECA(reacao_tag_foco() == 1, "ep foco no segundo chip");
      e = tecla(SDLK_DOWN); reacao_evento(&e, 1);
      CHECA(reacao_tag_foco() == 4, "ep baixo fica na mesma pagina");
      e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
      CHECA(reacao_tags("tt0903747:1:2") == (3u << 12) + 2u, "chip visivel alternado");
      e = tecla(SDLK_DOWN); reacao_evento(&e, 1);
      CHECA(reacao_tag_foco() == 7, "ep terceira linha sobe de pagina");
      e = tecla(SDLK_DOWN); reacao_evento(&e, 1);
      CHECA(reacao_tag_foco() == 10, "ep pagina 3 pelo baixo");
      e = tecla(SDLK_UP); reacao_evento(&e, 1);
      CHECA(reacao_tag_foco() == 7, "ep volta uma linha"); }
    e = tecla(SDLK_ESCAPE); reacao_evento(&e, 1);
    perfis_definir_ativo(2);
    CHECA(reacao_nota("tt0903747:1:2") == 0 && !reacao_tags("tt0903747:1:2"), "profile isolates ratings and tags");
    perfis_definir_ativo(1);
    CHECA(reacao_nota("tt0903747:1:2") == 8 && reacao_tags("tt0903747:1:2") == (3u << 12) + 2u, "ratings and tags reload from disk");
    reacao_episodio_abrir(&s, 1, 2);
    perfis_definir_ativo(2);
    e = tecla(SDLK_RETURN); reacao_evento(&e, 1);
    CHECA(!reacao_aberta() && reacao_nota("tt0903747:1:2") == 0, "profile change invalidates open card");
    perfis_definir_ativo(1);
  }
  { char *b = dados_ler("notas-p1.txt");
    if (!b) b = dados_ler("notas.txt");
    CHECA(b && strstr(b, "tt0111161\t1\t") && strstr(b, "tt0903747:1:2\t8\t"), "notas gravadas por perfil");
    free(b); }
}

static void fila(void) {
  CatItem f = item("tt0068646:0:0", "movie", "O \"Poderoso\" \\ Chefao\nII\t");
  CatItem s = item("tt0903747", "series", "Breaking Bad");
  AtivEvento e;
  char buf[2048], nome[64];
  int i;

  // --- JSON com escape ---------------------------------------------------------
  memset(&e, 0, sizeof e);
  snprintf(e.ev, sizeof e.ev, "fim");
  snprintf(e.imdb, sizeof e.imdb, "tt1");
  snprintf(e.midia, sizeof e.midia, "movie");
  snprintf(e.titulo, sizeof e.titulo, "A \"b\" \\ c\nd\té");
  e.pct = 140; e.seg = 61; e.reacao = 5; e.rec = 42;
  CHECA(atividade_json(&e, buf, sizeof buf) > 0, "json monta");
  CHECA(!strcmp(buf, "{\"ev\":\"fim\",\"imdb\":\"tt1\",\"midia\":\"movie\","
                     "\"titulo\":\"A \\\"b\\\" \\\\ c\\u000ad\\u0009é\",\"poster\":\"\","
                     "\"temporada\":0,\"episodio\":0,\"pct\":100,\"seg\":61,\"reacao\":1,\"rec\":42}"),
        "json com escape, pct preso em 100 e reacao normalizada");
  CHECA(atividade_json(&e, buf, 40) == 0 && buf[0] == 0, "buffer pequeno nao corta JSON");
  atividade_id_puro(buf, sizeof buf, "tt123:2:5");
  CHECA(!strcmp(buf, "tt123"), "id puro");

  if (!recomenda_ativo()) {
    // PACKAGE WITHOUT SERVICE: nothing comes in, not even when allowed.
    atividade_definir_permitido(1);
    atividade_player_passo(&f, 0, 0, 10, 6000, 1, 0, 0.1f);
    atividade_salvo(&f, 1);
    CHECA(atividade_fila_n() == 0 && !atividade_envia(), "sem URL nada entra na fila");
    CHECA(atividade_origem("tt0068646", nome, sizeof nome) == 0, "sem URL sem origem");
    return;
  }

  // --- origin --------------------------------------------------------------------
  // Two recommendations of the same title: the NEWEST counts.
  { char linhas[512];
    snprintf(linhas, sizeof linhas,
             "# nuvio recomendacoes v2\n"
             "5\t100\t0\t0\tmovie\t1972\ttrakt:bia\tBia\ttt0068646\t\t\t92\t\tO Poderoso Chefao\n"
             "9\t200\t0\t0\tmovie\t1972\ttrakt:caio\tCaio\ttt0068646\t\t\t92\t\tO Poderoso Chefao\n");
    dados_gravar("recomendacoes.txt", linhas);
    recomenda_iniciar(); }
  CHECA(atividade_origem("tt0068646:1:2", nome, sizeof nome) == 9 && !strcmp(nome, "Caio"),
        "origem pela recomendacao mais nova");
  atividade_marcar_origem(5, "tt0068646", "Bia");
  CHECA(atividade_origem("tt0068646", nome, sizeof nome) == 5 && !strcmp(nome, "Bia"),
        "origem marcada pelo painel ganha da busca");
  CHECA(atividade_origem("tt9999999", nome, sizeof nome) == 0 && !nome[0], "sem origem = 0");

  // --- desligado: nada sai ---------------------------------------------------------
  atividade_definir_permitido(0);
  atividade_player_passo(&f, 0, 0, 10, 6000, 1, 0, 0.1f);
  atividade_player_saiu(20, 6000, 0);
  atividade_salvo(&f, 1);
  CHECA(atividade_fila_n() == 0 && !atividade_envia(), "permitido 0: nada na fila");

  // --- trecho: inicio, progresso a cada 5 min, abandono ---------------------------
  atividade_definir_permitido(1);
  atividade_player_passo(&f, 0, 0, 10, 6000, 0, 0, 0.1f);
  CHECA(atividade_fila_n() == 0, "pausado nao e inicio");
  atividade_player_passo(&f, 0, 0, 10, 6000, 1, 0, 0.1f);
  CHECA(naFila("\"ev\":\"inicio\",\"imdb\":\"tt0068646\"") == 1, "inicio com id puro");
  CHECA(naFila("\"rec\":5}") == 1, "inicio leva a recomendacao de origem");
  CHECA(naFila("\\\"Poderoso\\\" \\\\ Chefao\\u000aII\\u0009") == 1, "titulo escapado na fila");
  for (i = 0; i < 2990; i++) atividade_player_passo(&f, 0, 0, 300, 6000, 1, 0, 0.1f);
  CHECA(naFila("\"ev\":\"progresso\"") == 0, "progresso nao antes de 5 min");
  for (i = 0; i < 1000; i++) atividade_player_passo(&f, 0, 0, 300, 6000, 0, 0, 0.1f);
  CHECA(naFila("\"ev\":\"progresso\"") == 0, "pausado nao conta para os 5 min");
  for (i = 0; i < 10; i++) atividade_player_passo(&f, 0, 0, 300, 6000, 1, 0, 0.1f);
  CHECA(naFila("\"ev\":\"progresso\",") == 1 && naFila("\"pct\":5,\"seg\":300,") == 1,
        "progresso aos 5 min tocando, com seg do trecho");
  atividade_player_saiu(600, 6000, 0);
  CHECA(naFila("\"ev\":\"abandono\"") == 0, "sair do player nao e mais abandono");
  CHECA(naFila("\"pct\":10,\"seg\":0,") == 1 && naFila(",\"parou\":1}") == 1,
        "parada a 10% = progresso com parou=1 (so fecha o agora)");
  atividade_player_saiu(600, 6000, 0);
  CHECA(naFila(",\"parou\":1}") == 1, "saida sem trecho nao repete");

  // --- ends at 90% or at the credits, only once ----------------------------------------
  atividade_definir_permitido(0);   // limpa
  CHECA(atividade_fila_n() == 0, "desligar apaga a fila");
  atividade_definir_permitido(1);
  atividade_player_passo(&f, 0, 0, 5000, 6000, 1, 0, 0.1f);
  atividade_player_passo(&f, 0, 0, 5500, 6000, 1, 1, 0.1f);   // creditos
  atividade_player_passo(&f, 0, 0, 5600, 6000, 1, 1, 0.1f);
  CHECA(naFila("\"ev\":\"fim\"") == 1 && naFila("\"pct\":100,") == 1, "fim nos creditos, uma vez");
  atividade_player_saiu(5900, 6000, 1);
  CHECA(atividade_fila_n() == 2, "saida depois do fim nao manda mais nada");

  // --- serie: trocar de episodio fecha o trecho anterior ------------------------------
  atividade_definir_permitido(0); atividade_definir_permitido(1);
  atividade_player_passo(&s, 1, 3, 1500, 2400, 1, 0, 0.1f);
  atividade_player_passo(&s, 1, 4, 10, 2400, 1, 0, 0.1f);
  CHECA(naFila("\"temporada\":1,\"episodio\":3,\"pct\":62,") == 2, "E3: inicio e parada (progresso)");
  CHECA(naFila("\"ev\":\"progresso\",\"imdb\":\"tt0903747\"") == 1, "parada a 62% = progresso");
  CHECA(naFila("\"ev\":\"inicio\",\"imdb\":\"tt0903747\",\"midia\":\"series\",\"titulo\":\"Breaking Bad\","
               "\"poster\":\"https://img.exemplo/p.jpg\",\"temporada\":1,\"episodio\":4") == 1,
        "E4 comeca outro trecho");
  atividade_player_saiu(2300, 2400, 0);
  CHECA(naFila("\"ev\":\"fim\",\"imdb\":\"tt0903747\"") == 1, "parada a 95% = fim");

  // --- salvo e reacao ---------------------------------------------------------------------
  atividade_definir_permitido(0); atividade_definir_permitido(1);
  atividade_salvo(&s, 0);
  CHECA(atividade_fila_n() == 0, "remover da lista nao e evento");
  atividade_salvo(&s, 1);
  CHECA(naFila("\"ev\":\"salvo\",\"imdb\":\"tt0903747\"") == 1, "+ salvou = salvo");
  reacao_responder("tt0068646", REACAO_NAO);
  CHECA(naFila("\"ev\":\"reacao\",\"imdb\":\"tt0068646\"") == 1 && naFila("\"reacao\":-1,") == 1,
        "reacao vai para a fila");

  // --- full queue: the oldest goes out; and it survives on disk ------------------------------
  atividade_definir_permitido(0); atividade_definir_permitido(1);
  for (i = 0; i < ATIV_FILA_MAX + 8; i++) {
    char id[24];
    CatItem x;
    snprintf(id, sizeof id, "tt%07d", 1000 + i);
    x = item(id, "movie", "X");
    atividade_salvo(&x, 1);
  }
  CHECA(atividade_fila_n() == ATIV_FILA_MAX, "fila presa no teto");
  CHECA(atividade_fila_linha(0, buf, sizeof buf) && strstr(buf, "tt0001008"), "o mais velho saiu");
  atividade_iniciar();   // rele do disco
  CHECA(atividade_fila_n() == ATIV_FILA_MAX, "fila relida do disco");
  atividade_definir_permitido(0);
  atividade_iniciar();
  CHECA(atividade_fila_n() == 0, "desligar apaga tambem o arquivo");
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  if (!dir || !*dir) { puts("reacao: NUVIO_DADOS ausente; recusando rodar"); return 1; }
  dados_iniciar(dir);
  if (strcmp(dados_dir(), dir)) { puts("reacao: dados_dir() nao e NUVIO_DADOS; recusando rodar"); return 1; }
  regra();
  cartao();
  nota();
  fila();
  if (falhas) { printf("reacao: %d falha(s)\n", falhas); return 1; }
  printf("reacao: tudo ok (%s)\n", recomenda_ativo() ? "com servico" : "sem servico");
  return 0;
}
