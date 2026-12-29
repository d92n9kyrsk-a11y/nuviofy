// THE "CONTINUE WATCHING" CARD SHOWS THE EPISODE STILL (report from the Shield TV Pro
// 2019, test 318.3: "the episode thumbnail shows the series background"). The
// "Miniatura do episodio" setting (useEpisodeThumbnailsInCw, AJ_CW_THUMB) existed, with
// its help and everything, but ajustes_cw_thumb_episodio() had no caller: the card asked
// for arte_por_identidade(idx, 1), which is the title background (arte_por_formato), and
// the still only went to the hero (2).
// Code 3 of arte_por_identidade is the resume card: the episode still with the setting on,
// the title background with it off, for a film, or when the cache already knows the still
// does not come (404 from the metahub).
//
// No window, network or TV: includes src/home.c, like tests/heroidentidade_home.c.
#include "posterprov.h"
#include <assert.h>
void cachearte_marcar_grupo(int grupo, const char *url, int variante, int essencial, int emUso) {
  (void)grupo; (void)url; (void)variante; (void)essencial; (void)emUso; }
void cachearte_limpar_referencias_grupo(int grupo) { (void)grupo; }
void cachearte_estatisticas_pedir(void) {}
void tex_cache_marcar_larg(int grupo, const char *url, float larg, int essencial, int emUso) {
  (void)grupo; (void)url; (void)larg; (void)essencial; (void)emUso; }
// Casa (2026-12-27): home.c asks the fixture's own answer by name. With --allow-multiple-definition the first object on
// the link line wins: a launcher that lists the objects of src/ before this file gave home.c the real tex_falhou of
// tex_cache.c, which never says "failed" here, and the 404 case looked like a fault of the app (it was not).
#define tex_falhou cwthumb_falhou
#include "../src/home.c"
void desc_sinopse_hero(const int *idx, int n) { (void)idx; (void)n; }
int  tex_largura_fonte(const char *u) { (void)u; return 0; }
const char *tex_arquivo(const char *u) { (void)u; return NULL; }
int  player_aberto(void) { return 0; }
int  detail_aberto(void) { return 0; }
int  trailer_aberto(void) { return 0; }
int  trailer_tocando(void) { return 0; }
void ctx_abrir(int indice) { (void)indice; }
void ctx_fileira(const char *c, const char *t) { (void)c; (void)t; }
void ctx_dispensar_retomar(int on) { (void)on; }
void ctx_abrir_fileira(const char *c, const char *t) { (void)c; (void)t; }
void vertudo_abrir(const char *b, const char *t, const char *c, const char *ti) {
  (void)b; (void)t; (void)c; (void)ti;
}
void vertudo_colecao(const ColFolder *f) { (void)f; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
static const char *stillFalhou;   // URL that the cache says does not come
int  tex_falhou(const char *u) { return stillFalhou && u && !strcmp(u, stillFalhou); }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int  dados_gravar(const char *nome, const char *c) { (void)nome; (void)c; return 1; }
void dados_marcar_sujo(int leve) { (void)leve; }
const char *ling_legenda(void) { return ""; }
const char *ling_audio(void) { return ""; }
const char *ling_conta_legenda_valor(void) { return ""; }
const char *ling_conta_legenda2_valor(void) { return ""; }
const char *ling_conta_audio_valor(void) { return ""; }
void ling_conta_legenda(const char *v) { (void)v; }
void ling_conta_legenda2(const char *v) { (void)v; }
void ling_conta_audio(const char *v) { (void)v; }
int  perfis_ativo(void) { return 1; }

int main(void) {
  static CatItem it[2];
  static CatFileira fs[1];
  const char *a;
  int i;
  ajustes_aplicar_blob("{\"continueWatchingEnabled\":true,\"useEpisodeThumbnailsInCw\":true}");
  for (i = 0; i < 2; i++) {
    snprintf(it[i].imdb, sizeof it[i].imdb, "tt%07d", 1000 + i);
    snprintf(it[i].titulo, sizeof it[i].titulo, "T%d", i);
    snprintf(it[i].tipo, sizeof it[i].tipo, i == 0 ? "series" : "movie");
    snprintf(it[i].poster, sizeof it[i].poster, "https://p.invalid/%d.jpg", i);
    snprintf(it[i].backdrop, sizeof it[i].backdrop, "https://b.invalid/%d.jpg", i);
    it[i].progresso = 40;
  }
  it[0].temporada = 1; it[0].episodio = 3;
  snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching");
  snprintf(fs[0].titulo, sizeof fs[0].titulo, "Continuar assistindo");
  fs[0].ini = 0; fs[0].n = 2;
  cat_definir_tudo(it, 2, fs, 1);

  a = arte_por_identidade(0, 3);
  if (!a || !strstr(a, "episodes.metahub.space/tt0001000/1/3/")) {
    fprintf(stderr, "card da retomada com miniatura ligada: %s (esperado o still T1E3)\n",
            a ? a : "(nulo)");
    return 1;
  }
  puts("ok  miniatura ligada: o card do episodio usa o still dele");

  stillFalhou = a;
  { char falhou[512];
    snprintf(falhou, sizeof falhou, "%s", a);
    stillFalhou = falhou;
    a = arte_por_identidade(0, 3);
    assert(a && !strstr(a, "episodes.metahub.space"));
    stillFalhou = NULL; }
  puts("ok  still 404: cai na arte do titulo");

  a = arte_por_identidade(1, 3);
  assert(a && !strstr(a, "episodes.metahub.space"));
  puts("ok  filme: arte do titulo");

  ajustes_aplicar_blob("{\"useEpisodeThumbnailsInCw\":false}");
  assert(!ajustes_cw_thumb_episodio());
  a = arte_por_identidade(0, 3);
  assert(a && !strstr(a, "episodes.metahub.space"));
  puts("ok  miniatura desligada: arte da serie");

  // Casa (2026-12-24): R40: the addon's 16:9 poster (landscapePoster) on the 16:9 poster cards only.
  { static CatItem p[2];
    char falhou[64] = "https://l.invalid/0.jpg";
    memcpy(p, it, sizeof p);
    snprintf(p[0].paisagem, sizeof p[0].paisagem, "%s", falhou);
    cat_definir_tudo(p, 2, fs, 1);
    a = arte_por_identidade(0, 4);
    assert(a && !strcmp(a, "https://l.invalid/0.jpg") && arteComTitulo(cat_item(0), a));
    assert(!strcmp(arte_por_identidade(0, 0), "https://p.invalid/0.jpg"));
    assert(!strcmp(arte_por_identidade(0, 1), "https://b.invalid/0.jpg"));
    assert(!strcmp(arte_por_identidade(0, 3), "https://b.invalid/0.jpg"));
    assert(!strstr(arte_por_identidade(0, 2), "l.invalid"));
    puts("ok  locandina 16:9 dell'add-on: solo sulle schede 16:9, mai hero, Continua o locandina in piedi");
    artehero_definir_falhou(tex_falhou);   // main.c does this at start-up
    a = arte_por_identidade(1, 4);
    assert(!strcmp(a, "https://b.invalid/1.jpg") && !arteComTitulo(cat_item(1), a));
    stillFalhou = falhou;
    a = arte_por_identidade(0, 4);
    assert(!strcmp(a, "https://b.invalid/0.jpg") && !arteComTitulo(cat_item(0), a));
    stillFalhou = NULL;
    puts("ok  senza locandina 16:9, o se non si scarica: lo sfondo, col suo logo");
    assert(artehero_url_paisagem(cat_item(0), ARTEHERO_CATALOGO, 0));
    assert(!artehero_url_paisagem(cat_item(0), ARTEHERO_TMDB, 0));
    assert(artehero_url_paisagem(cat_item(0), ARTEHERO_TMDB, 1));
    puts("ok  un'altra fonte scelta a mano per le schede vince");
    assert(formatoDeitado(FILEIRA_NORMAL) == 4 && formatoDeitado(FILEIRA_TOP10_NUM) == 4);
    assert(formatoDeitado(FILEIRA_LARGA) == 1 && formatoDeitado(FILEIRA_DESTAQUE) == 1);
    assert(formatoDeitado(FILEIRA_CONTINUE) == 3 && formatoDeitado(FILEIRA_RETORNO) == 3); }

  // Casa (2026-12-29): a poster provider that also renders 16:9 (Pictorium: {shape}) prints the rank, the genre and the logo.
  // The rows keep it; Continue watching writes its own logo and progress, so it gets the photo (Reddit, plsgivefreexboxlive).
  { PosterProvCfg pp;
    static CatItem p[2];
    memset(&pp, 0, sizeof pp);
    pp.prov = PP_PICTORIUM;
    snprintf(pp.modelo, sizeof pp.modelo, "https://pictorium.example/api/poster/{type}/{tmdb_id|imdb_id}?live=1&shape={shape}");
    memcpy(p, it, sizeof p);
    snprintf(p[0].imdb, sizeof p[0].imdb, "tt0903747:1:3");
    snprintf(p[1].imdb, sizeof p[1].imdb, "tt0111161");
    cat_definir_tudo(p, 2, fs, 1);
    posterprov_configurar(&pp);
    assert(posterprov_ativo());
    a = arte_por_identidade(1, 0);
    assert(strstr(a, "pictorium.example") && strstr(a, "shape=poster"));
    a = arte_por_identidade(1, 4);
    assert(strstr(a, "pictorium.example") && strstr(a, "shape=landscape"));
    a = arte_por_identidade(1, 3);
    if (strstr(a, "pictorium.example")) { fprintf(stderr, "Continua a guardare: immagine stampata %s\n", a); return 1; }
    assert(!strstr(arte_por_identidade(0, 3), "pictorium.example"));
    ajustes_aplicar_blob("{\"useEpisodeThumbnailsInCw\":true}");
    assert(strstr(arte_por_identidade(0, 3), "episodes.metahub.space/tt0903747/1/3/"));
    pp.prov = PP_DESLIGADO;
    posterprov_configurar(&pp); }
  puts("ok  servizio di locandine 16:9: nelle righe si', mai su Continua a guardare");
  puts("cwthumb: tudo ok");
  return 0;
}

// Sem textura nesta fixture de identidade.
float tex_aspecto(const char *url) { (void)url; return 0.0f; }
