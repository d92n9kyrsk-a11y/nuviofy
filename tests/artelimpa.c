// Casa (2026-12-29): backgrounds with the rank, the genre and the logo printed on them (src/artelimpa.h). Reddit,
// plsgivefreexboxlive: they showed on Continue watching and behind the title page.
#include "artehero.h"
#include "artelimpa.h"
#include "progresso.h"
#include <assert.h>

int         ajustes_idioma_ingles(void) { return 0; }
int         ajustes_idioma(void)        { return 0; }
const char *i18n(const char *s)         { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void)             { return ""; }
const char *sessao_usuario(void)        { return ""; }
int         perfis_ativo(void)          { return 1; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_oculto_vence(const char *imdb, long long visto) { (void)imdb; (void)visto; return 0; }

#define PIC "https://pictorium.elfhosted.com/api/poster/movie/tt22084616?u=0f8f&live=1&shape=landscape"
#define XRDB "http://192.168.1.5:3000/backdrop/tmdb:tv:1399.jpg?ratings=imdb"

static const char *caiu[2];
static int falhouDuble(const char *u) { return (caiu[0] && !strcmp(u, caiu[0])) || (caiu[1] && !strcmp(u, caiu[1])); }

static CatItem novo(const char *imdb, const char *tipo, const char *fundo) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "Titolo");
  snprintf(c.poster, sizeof c.poster, "https://pictorium.elfhosted.com/api/poster/movie/tt22084616?shape=poster");
  snprintf(c.paisagem, sizeof c.paisagem, "https://pictorium.elfhosted.com/api/poster/movie/tt22084616?shape=landscape&x=1");
  snprintf(c.backdrop, sizeof c.backdrop, "%s", fundo);
  snprintf(c.backdropCatalogo, sizeof c.backdropCatalogo, "%s", fundo);
  return c;
}

int main(void) {
  static const char *stampate[] = { PIC, XRDB,
    "https://xrdb.example.org/c/abc/backdrop/tt0944947.jpg",
    "https://api.ratingposterdb.com/t0-key/imdb/backdrop-default/tt0111161.jpg",
    "https://api.top-streaming.stream/key/imdb/background/tt0111161.jpg",
    "https://nas.example:8443/api/poster/tv/123?lang=en",
    "https://meta.example/poster/series/tt0944947?fallback=https%3A%2F%2Fimage.tmdb.org%2Fa.jpg",
    "https://img.example/render?src=https%3A%2F%2Fhost%2Ftt0944947.jpg", NULL };
  static const char *foto[] = { "", "pacote/art/bg1.jpg",
    "https://image.tmdb.org/t/p/w1280/abc.jpg", "https://images.metahub.space/background/medium/tt0111161/img",
    "https://media.trakt.tv/images/movies/000/fanarts/medium/x.jpg.webp", "https://assets.fanart.tv/fanart/movies/1/moviebackground/x.jpg",
    "https://artworks.thetvdb.com/banners/v4/series/1/backgrounds/x.jpg",
    "https://nuvio.invalid/arte/tmdb/w1280/tt0111161", "https://addon.example/bg.jpg", "https://addon.example/bg.jpg?w=1280",
    "https://addon.example/backdrops/tt0111161.jpg",            // plain photos kept by id: not a renderer
    "https://addon.example/backdrop/watt12345.jpg",             // "tt" inside a word is not an id
    "http://192.168.1.9:8096/Items/1/Images/Backdrop?maxWidth=1280", NULL };
  int i;
  for (i = 0; stampate[i]; i++) if (!arte_estampada(stampate[i])) { printf("non riconosciuta: %s\n", stampate[i]); return 1; }
  for (i = 0; foto[i]; i++) if (arte_estampada(foto[i])) { printf("foto presa per stampata: %s\n", foto[i]); return 1; }
  assert(!arte_estampada(NULL));
  puts("ok  riconosce le immagini stampate e lascia stare le foto");

  // An episode of Continue watching carries "tt:season:episode".
  { CatItem c = novo("tt22084616:1:3", "series", PIC), prima = c;
    assert(arte_item_limpar(&c));
    assert(!strcmp(c.backdrop, "https://images.metahub.space/background/medium/tt22084616/img"));
    assert(!strcmp(c.backdropCatalogo, PIC) && !strcmp(c.poster, prima.poster) && !strcmp(c.paisagem, prima.paisagem));
    assert(!arte_item_limpar(&c)); }
  { CatItem c = novo("tmdb:1399", "series", XRDB);
    assert(arte_item_limpar(&c) && !strcmp(c.backdrop, "https://nuvio.invalid/arte/tmdb/w1280/tmdb:1399/t1399")); }
  { CatItem c = novo("tt22084616", "movie", PIC);
    snprintf(c.backdropTmdb, sizeof c.backdropTmdb, "https://image.tmdb.org/t/p/w1280/abc.jpg");
    assert(arte_item_limpar(&c) && !strcmp(c.backdrop, c.backdropTmdb)); }
  { CatItem c = novo("kitsu:7442", "series", PIC);        // no id to ask a clean one with: it stays
    assert(!arte_item_limpar(&c) && !strcmp(c.backdrop, PIC)); }
  puts("ok  sfondo pulito dall'id, locandine intatte");

  // The metadata add-on answers later, for a title of Continue watching that came from Trakt.
  { CatItem c = novo("tt22084616", "movie", "https://images.metahub.space/background/medium/tt22084616/img");
    assert(arte_item_fundo(&c, PIC));
    assert(!strcmp(c.backdrop, "https://images.metahub.space/background/medium/tt22084616/img") && !strcmp(c.backdropCatalogo, PIC));
    assert(!arte_item_fundo(&c, PIC));                    // the same answer again is not a change: no redraw loop
    assert(arte_item_fundo(&c, "https://image.tmdb.org/t/p/w1280/z.jpg"));
    assert(!strcmp(c.backdrop, "https://image.tmdb.org/t/p/w1280/z.jpg") && !strcmp(c.backdropCatalogo, c.backdrop)); }
  puts("ok  risposta tardiva dell'add-on");

  // What the screens ask for.
  { CatItem c = novo("tt22084616", "movie", PIC);
    snprintf(c.origem, sizeof c.origem, "https://addon.example");
    arte_item_limpar(&c);
    artehero_definir_falhou(falhouDuble);
    assert(!arte_estampada(artehero_url_destaque(&c, ARTEHERO_AUTO, 0)));
    assert(!arte_estampada(artehero_url_card_fonte(&c, ARTEHERO_AUTO, 0)));
    assert(!arte_estampada(artehero_url_destaque(&c, ARTEHERO_AUTO, 1)));
    assert(!strcmp(artehero_url_destaque(&c, ARTEHERO_CATALOGO, 0), PIC));      // chosen by hand: exactly that
    artehero_fundo_addon(1);
    assert(!strcmp(artehero_url_destaque(&c, ARTEHERO_AUTO, 0), PIC));
    artehero_fundo_addon(0);
    caiu[0] = c.backdrop;                                 // no clean one anywhere: the printed one beats an empty screen
    assert(!strcmp(artehero_url_destaque(&c, ARTEHERO_AUTO, 0), PIC) && !strcmp(artehero_url_card(&c), PIC));
    caiu[1] = PIC;
    assert(strcmp(artehero_url(&c), PIC)); }
  puts("ok  hero, pagina del titolo e schede; scelta a mano e ripiego");

  // The catalogue: whatever comes in, also from the cache of an older build.
  { static CatItem v[2];
    v[0] = novo("tt22084616", "movie", PIC);
    v[1] = novo("tt0111161", "movie", "https://image.tmdb.org/t/p/w1280/abc.jpg");
    cat_definir(v, 2);
    assert(!arte_estampada(cat_item(0)->backdrop) && !strcmp(cat_item(1)->backdrop, v[1].backdrop));
    assert(!strcmp(cat_item(0)->poster, v[0].poster));
    cat_atualizar_item(0, &v[0]);
    assert(!arte_estampada(cat_item(0)->backdrop));
    i = cat_acrescentar(&v[0]);
    assert(i == 2 && !arte_estampada(cat_item(2)->backdrop));
    cat_trocar_continuar(v, 1);
    assert(!arte_estampada(cat_item(0)->backdrop));
    assert(!cat_aplicar_localizado(0, "tt22084616", NULL, NULL, NULL, PIC) && !arte_estampada(cat_item(0)->backdrop)); }
  puts("artelimpa: tutto ok");
  return 0;
}
