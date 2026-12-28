// #570: execute the app's source-switch block with real player/catalog/progress.
#include "descoberta.h"
#include "intro.h"
#include "video.h"
static void rebuild_cw(void);
static int ready(void) { return 1; }
#define desc_refazer_continuar rebuild_cw
#define desc_episodios_garantir(i) ((void)(i))
#define intro_pedir_ids(id, tmdb, t, e, da, dp) ((void)0)
#define intro_pedir_ids_mapeados(id, tmdb, t, e, it, ie, da, dp) ((void)0)
#define video_pronto ready
#define video_url_atual() "https://example.invalid/episode.mp4"
#include "../src/player.c"
#include "dados.h"
#include <assert.h>

#define SERIES "tt0903747"
#define MOVIE "tt0111161"
static int rebuilt;
static void rebuild_cw(void) {
  CatItem cw[2] = {0};
  strcpy(cw[0].imdb, MOVIE); strcpy(cw[0].tipo, "movie");
  strcpy(cw[1].imdb, SERIES ":2:4"); strcpy(cw[1].tipo, "series");
  cw[1].temporada = 2; cw[1].episodio = 4;
  cat_trocar_continuar(cw, 2);
  rebuilt++;
}
static int otherEp;                                 // the sheet was asked for another episode's card
static void consumirFolhaTocar(int *t, int *e) { if (otherEp) { *t = 2; *e = otherEp; } }
static void diagnostico_cancelar_vazao(void) {}
static void switch_source(void) {
#include "fonte_troca_app.inc"
}
static void fixture(void) {
  CatItem v[3] = {0}; CatFileira rows[2] = {0};
  strcpy(v[0].imdb, SERIES ":2:4"); strcpy(v[0].tipo, "series");
  v[0].temporada = 2; v[0].episodio = 4;
  strcpy(v[1].imdb, SERIES); strcpy(v[1].tipo, "series");
  strcpy(v[2].imdb, MOVIE); strcpy(v[2].tipo, "movie");
  strcpy(rows[0].chave, "continue_watching"); rows[0].n = 1;
  strcpy(rows[1].chave, "series_top"); rows[1].ini = 1; rows[1].n = 2;
  cat_definir_tudo(v, 3, rows, 2);
  CatEp ep = {.temporada = 2, .episodio = 4};
  cat_definir_episodios(1, &ep, 1);
  player_abrir(1, NULL); player_definir_episodio(2, 4);
  comVideo = duracaoReal = retomadaAplicada = 1; esperandoFonte = erroFonte = 0;
  zerarAssistido();
  posSeg = 1620; duracaoSeg = 1800; assistidoSeg = 10;
  basePos = baseDur = basePct = 0; baseTocou = 0;
}
// Casa (2026-12-28): the second the new source starts from; -1 = the saved progress decides.
static double switched(double pos, double dur) {
  posSeg = (float)pos; duracaoSeg = (float)dur;
  duracaoReal = 1; retomadaAplicada = 1; assistidoSeg = 10;
  switch_source();
  return retomarFonteSeg;
}
static void seen(double pos) {                      // one frame of the player with the film running there
  posSeg = (float)pos; duracaoSeg = 1800; duracaoReal = retomadaAplicada = 1; assistidoSeg = 10;
  pontoBomAnotar();
}
static void same_second(void) {
  fixture(); assert(switched(1790 - 60, 1800) == 1730);     // 96 %: the title counted as finished and restarted
  assert(retomarPct == 0);                                 // (which is what the saved progress alone would have done)
  fixture(); assert(switched(12, 1800) == 12);              // 0.7 %: 0 as a whole number
  assert(retomarPct == 0);
  fixture(); assert(switched(0, 1800) == 0);                // the person went back to the beginning
  fixture(); assert(switched(1798, 1800) == -1);            // it had ended: from the beginning, as before
  // Another episode's sheet: the point of this one is not its point.
  fixture(); otherEp = 5; assert(switched(900, 1800) == -1); otherEp = 0;
  // A provider's clip while the film was going to 50:00, and with no point at all.
  fixture(); player_definir_retomada_fonte(3000); assert(switched(6, 30) == 3000);
  fixture(); player_definir_retomada_fonte(30); posSeg = 60; duracaoSeg = 100; assistidoSeg = 1000;   // not a clip any more
  switch_source(); assert(retomarFonteSeg == -1);
  fixture(); assert(switched(6, 30) == -1);
  // Still opening after a failure: the point it was going to. "From the beginning" holds as well.
  fixture(); player_definir_retomada_fonte(1234.5); assistidoSeg = 0; retomadaAplicada = 0;
  switch_source(); assert(retomarFonteSeg == 1234.5);
  fixture(); player_do_inicio(); assistidoSeg = 0; retomadaAplicada = 0; posSeg = 0;
  switch_source(); assert(retomarFonteSeg == 0);
  fixture(); assistidoSeg = 0; retomadaAplicada = 0; posSeg = 0;
  switch_source(); assert(retomarFonteSeg == -1);
  // The source failed in the last minutes. The error card on Android goes back to waiting before the sources open, so
  // nothing of the playback is left: the last second seen has to be there all the same.
  fixture(); seen(1700); erroFonte = 1; posSeg = 0;
  player_voltar_a_esperar(); switch_source(); assert(retomarFonteSeg == 1700);
  // The same after a first change at 0:30: the point is the last second seen, not the one of that change.
  fixture(); player_definir_retomada_fonte(30); seen(80); erroFonte = 1; posSeg = 0;
  player_voltar_a_esperar(); switch_source(); assert(retomarFonteSeg == 80);
  // "From the beginning", 50 s seen, then it fails.
  fixture(); player_do_inicio(); seen(50); erroFonte = 1;
  player_voltar_a_esperar(); switch_source(); assert(retomarFonteSeg == 50);
  // The next source was still opening: it has shown nothing yet, 0 is not where the person is.
  fixture(); seen(900); player_voltar_a_esperar(); esperandoFonte = 0; comVideo = 1; zerarAssistido(); posSeg = 0;
  switch_source(); assert(retomarFonteSeg == 900);
  // The point inside one file of a film in parts is not a point of the film.
  fixture(); player_do_inicio(); player_definir_retomada_fonte(600); player_ponto_de_parte();
  assistidoSeg = 0; retomadaAplicada = 0; posSeg = 0;
  switch_source(); assert(retomarFonteSeg == -1);
  // Part 1 had started as an ordinary source, then the other parts were found: 20 s is a point of that file, not of the film.
  fixture(); seen(20);
  { ParteArq f[2] = {{0}}; PartesLista l = {0}; char a[64];
    l.n = 2; l.arq = f; l.atual = 0; alvoStream(a, sizeof a);
    partes_sessao_iniciar(a, &l, 0); assert(partesAtiva());
    seen(1500); partes_sessao_parar("the test"); assistidoSeg = 0; retomadaAplicada = 0; posSeg = 0; }
  switch_source(); assert(retomarFonteSeg == -1);
  // Another title: nothing of the one before.
  fixture(); seen(900); player_abrir(2, NULL); assert(player_ponto_troca() == -1);
  puts("PASS: another source of the same episode starts from the same second");
}
int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(""); perfis_definir_ativo(1);
  fixture();
  switch_source();
  assert(rebuilt == 1);
  assert(retomarFonteSeg == 1620);
  assert(idbase_len(item()->imdb) == strlen(SERIES));
  assert(!strncmp(item()->imdb, SERIES, strlen(SERIES)));
  int t, e; player_episodio_atual(&t, &e);
  assert(t == 2 && e == 4);
  ProgRegistro r;
  assert(prog_por_chave(SERIES "_s2e4", &r));
  assert(r.posSeg == 1620 && r.durSeg == 1800);
  assert(vistoep_estado(SERIES, 2, 4) != 1);
  assert(!prog_por_chave(MOVIE "_s2e4", &r));
  assert(cat_item(cat_indice_por_imdb(MOVIE))->progresso == 0);
  puts("PASS: CW rebuilt during source switch; same IMDb:S:E, real resume, no watched writes");
  player_encerrar();
  // Ordinary exit still completes at 90%.
  fixture(); player_encerrar();
  assert(vistoep_estado(SERIES, 2, 4) == 1);
  puts("PASS: ordinary exit at 90% still marks watched");
  same_second();
  SDL_Quit();
}
