// Casa (2026-12-22): R34 regression, seen three times on the Mi Box: "Immersive page" on, the series page unchanged.
// The Android target defines NV_TOUCH_UI for phones AND for TV boxes (android/app/src/main/cpp/CMakeLists.txt): the
// phone layout is a run-time mode (telefoneui_ativo), not a build. imersivo() opened with "#ifdef NV_TOUCH_UI
// return 0", so on every Android device the mode was compiled to nothing, while every Linux test, built without the
// flag, saw it work. This test is built the way Android is and follows the setting from ajustes.txt to the answer
// the drawing asks for.
#include "../src/detail.c"
#include "../src/dados.h"
#include <assert.h>
#ifndef NV_TOUCH_UI
#error "build this test with -DNV_TOUCH_UI, as the Android target is"
#endif

// What the app finds on disk: the home layout (4 Nuviofy, 5 Opera, 2 Dinamica) and the switch (0 = on, 1 = off).
static void ajustesNoDisco(int layout, int imersiva) {
  char caminho[600];
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  FILE *f = fopen(caminho, "w");
  assert(f);
  fprintf(f, "homeLayoutLocal %d\ndetImersivaLocal %d\n", layout, imersiva);
  fclose(f);
  ajustes_dir(getenv("NUVIO_DADOS"));
}
static int imersivoEmTxt(void) {   // the page asks inside its text layer, like the drawing does
  TXT_INI();
  int r = imersivo();
  TXT_FIM();
  return r;
}

int main(void) {
  assert(getenv("NUVIO_DADOS"));
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(getenv("NUVIO_DADOS"));
  CatItem serie = {0}, filme = {0};
  snprintf(serie.tipo, sizeof serie.tipo, "series");
  snprintf(serie.imdb, sizeof serie.imdb, "tt17491088");
  snprintf(filme.tipo, sizeof filme.tipo, "movie");
  snprintf(filme.imdb, sizeof filme.imdb, "tt1375666");

  // A TV box: the touch build in TV mode, 1920 x 1080.
  ajustesNoDisco(HOME_LAYOUT_OPERA, 0);
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  assert(!telefoneui_ativo() && !detalheRetrato());
  // The setting reaches the accessor from the file...
  assert(ajustes_home_opera() && ajustes_det_imersiva());
  cat_definir_tudo(&serie, 1, NULL, 0); idx = 0; carro = 0;
  assert(ehSerie() && epModerna() && !epApple());
  { TXT_INI(); assert(imSinLinhas() >= 0); TXT_FIM(); }
  // ...and the page: a series on Opera, the case of the Mi Box (The Diplomat). This is the line that failed.
  assert(imersivoEmTxt());
  for (int e = 0; e < 6; e++) {   // every text size keeps it on
    static const float ESC[6] = { 0.85f, 0.9f, 1.0f, 1.1f, 1.2f, 1.3f };
    gfx_escala_txt_definir(ESC[e]);
    assert(imersivoEmTxt());
  }
  gfx_escala_txt_definir(1.0f);
  ajustesNoDisco(HOME_LAYOUT_NUVIOFY, 0);
  assert(!ajustes_home_opera() && ajustes_home_nuviofy() && imersivoEmTxt());

  // Where it must stay off: the switch off, a film, the Dinamica layout, the phone layout.
  ajustesNoDisco(HOME_LAYOUT_OPERA, 1);
  assert(!ajustes_det_imersiva() && !imersivoEmTxt());
  ajustesNoDisco(HOME_LAYOUT_OPERA, 0);
  cat_definir_tudo(&filme, 1, NULL, 0); idx = 0;
  assert(!ehSerie() && !imersivoEmTxt());
  cat_definir_tudo(&serie, 1, NULL, 0); idx = 0;
  ajustesNoDisco(HOME_LAYOUT_DINAMICA, 0);
  assert(epApple() && !imersivoEmTxt());
  ajustesNoDisco(HOME_LAYOUT_OPERA, 0);
  assert(imersivoEmTxt());
  layout_modo_definir(1); layout_tela_definir(1080, 2340);   // a phone, upright
  assert(telefoneui_ativo() && !imersivoEmTxt());
  layout_tela_definir(2340, 1080);                           // the same phone on its side: still the phone layout
  assert(telefoneui_ativo() && !imersivoEmTxt());
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  assert(imersivoEmTxt());
  puts("PASS: Immersive page comes on in the Android TV build (touch build, TV mode) and stays off on phones");
  return 0;
}
