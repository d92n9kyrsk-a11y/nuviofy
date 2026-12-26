// Casa (2026-12-24): leaving the player rebuilds "Continue watching" (cat_trocar_continuar). The open title page
// follows its title onto the fresh copy; that copy must keep the genres and the streaming service the page loaded
// (Interstellar on the Mi Box lost "Avventura · Dramma" and the Prime Video logo), without overwriting its own fields.
#include "descoberta.h"
#include "intro.h"
#define desc_episodios_garantir(i) ((void)(i))
#define intro_pedir_ids(id, tmdb, t, e, da, dp) ((void)0)
#define intro_pedir_ids_mapeados(id, tmdb, t, e, it, ie, da, dp) ((void)0)
#include "../src/player.c"
#include "dados.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(""); perfis_definir_ativo(1);
  CatItem v[3] = {0};
  CatFileira f[2] = {0};
  snprintf(v[0].imdb, sizeof v[0].imdb, "tt0111161"); snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  snprintf(v[1].imdb, sizeof v[1].imdb, "tt0816692"); snprintf(v[1].tipo, sizeof v[1].tipo, "movie");
  snprintf(v[2].imdb, sizeof v[2].imdb, "tt0903747"); snprintf(v[2].tipo, sizeof v[2].tipo, "series");
  snprintf(f[0].chave, sizeof f[0].chave, "continue_watching"); f[0].ini = 0; f[0].n = 2;
  snprintf(f[1].chave, sizeof f[1].chave, "series_top"); f[1].ini = 2; f[1].n = 1;
  cat_definir_tudo(v, 3, f, 2);
  // What the page filled when it opened (/meta and TMDB).
  CatItem enr = *cat_item(1);
  snprintf(enr.genero, sizeof enr.genero, "Avventura · Dramma · Fantascienza");
  snprintf(enr.provNome, sizeof enr.provNome, "Amazon Prime Video");
  snprintf(enr.provLogo, sizeof enr.provLogo, "https://example.invalid/prime.png");
  snprintf(enr.sinopse, sizeof enr.sinopse, "Old synopsis");
  enr.nota = 83;
  cat_atualizar_item_sem_abas(1, &enr);
  assert(!strcmp(cat_item(1)->genero, "Avventura · Dramma · Fantascienza"));
  // The rebuilt row: Interstellar first, as montarContinuar makes it (no genres, no service), own synopsis.
  CatItem cw[2] = {0};
  snprintf(cw[0].imdb, sizeof cw[0].imdb, "tt0816692"); snprintf(cw[0].tipo, sizeof cw[0].tipo, "movie");
  snprintf(cw[0].sinopse, sizeof cw[0].sinopse, "New synopsis");
  snprintf(cw[1].imdb, sizeof cw[1].imdb, "tt0111161"); snprintf(cw[1].tipo, sizeof cw[1].tipo, "movie");
  cat_trocar_continuar(cw, 2);
  const CatItem *a = cat_item(cat_indice_por_imdb("tt0816692"));
  printf("after rebuild: genre='%s' service='%s' rating=%d synopsis='%s'\n", a->genero, a->provNome, a->nota, a->sinopse);
  assert(cat_indice_por_imdb("tt0816692") == 0);
  assert(!strcmp(a->genero, "Avventura · Dramma · Fantascienza"));   // before the fix: empty
  assert(!strcmp(a->provNome, "Amazon Prime Video") && a->provLogo[0]);
  assert(a->nota == 83);
  assert(!strcmp(a->sinopse, "New synopsis"));                        // its own field is never overwritten
  assert(!cat_item(1)->genero[0] && !cat_item(1)->provNome[0]);       // another title inherits nothing
  printf("PASS cwherda\n");
  return 0;
}
