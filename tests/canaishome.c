// Casa (2026-12-22): "Live channels on Home" (R52). Off by default: no row. On: the row of the last session comes at
// once from the file, right after "Continue watching", and ends with the guide's card; OK asks for the channel or for
// the guide, never for a title page.
//
//   bash tests/canaishome.sh
#undef NDEBUG
#include <assert.h>
#include "../src/home.c"

static Uint32 relogio = 1000;
static void quadro(void) { relogio += 16; home_atualizar(0.016f, relogio); }
static int naHome(void) {
  for (int r = 0; r < nFileiras; r++) if (fileiras[r].tipo == FILEIRA_CANAIS) return r;
  return -1;
}
static void ok(int fileira, int coluna) {
  SDL_Event e = {0};
  focoHero = 0; foco.fileira = fileira; foco.coluna = coluna;
  if (fileira < FOCUS_MAX_FILEIRAS) foco.nColunas[fileira] = fileiras[fileira].n;
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; home_evento(&e);
  e.type = SDL_KEYUP;   e.key.keysym.sym = SDLK_RETURN; home_evento(&e);
}

int main(void) {
  static CatItem it[3];
  static CatFileira fs[2];
  char chave[24], id[80], nome[140], arq[48];
  int r;
  dados_iniciar(getenv("NUVIO_DADOS"));   // without it nothing can be written
  fil_definir_limite(FIL_LIMITE_MAX);
  for (int i = 0; i < 3; i++) {
    snprintf(it[i].imdb, sizeof it[i].imdb, "tt%d00", i + 1); snprintf(it[i].titulo, sizeof it[i].titulo, "T%d", i);
    snprintf(it[i].tipo, sizeof it[i].tipo, "movie");
  }
  it[0].progresso = 40; it[0].restanteMin = 30;
  snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].ini = 0; fs[0].n = 1; snprintf(fs[0].titulo, sizeof fs[0].titulo, "C");
  snprintf(fs[1].chave, sizeof fs[1].chave, "a"); fs[1].ini = 1; fs[1].n = 2; snprintf(fs[1].titulo, sizeof fs[1].titulo, "A");
  cat_definir_tudo(it, 3, fs, 2);
  { AddonRemoto a = {0};
    snprintf(a.nome, sizeof a.nome, "cat"); snprintf(a.url, sizeof a.url, "https://example.invalid"); a.ativo = 1;
    addons_definir_lista(&a, 1); }
  { int p = perfis_ativo(); snprintf(arq, sizeof arq, "guia-ltv-home-p%d.txt", p > 0 ? p : 1); }
  assert(dados_gravar(arq, "k1\tid1\tRai 1\t\tItalia\nk2\tid2\tBBC One\t\tUK\nbroken line\n"));

  // A row of the app, like Continue watching: never pruned as an add-on catalog, never counted in the limit.
  assert(fil_origem_de("live_channels") == FIL_ORIGEM_APP);
  assert(fil_origem_de("live_channels_x") == FIL_ORIGEM_CATALOGO);
  assert(!ajustes_canais_home());
  quadro(); quadro();
  assert(naHome() < 0);
  puts("ok  off by default: no Live TV row");

  assert(ajustes_shot_valor("canaisHomeLocal", 0) && ajustes_canais_home());
  quadro(); quadro();
  r = naHome();
  assert(r >= 0 && fileiras[r].n == 3 && canaisfil_e_guia(2));
  { int cw = -1, a = -1;
    for (int k = 0; k < nFileiras; k++) { if (!strcmp(fileiras[k].chave, "continue_watching")) cw = k; if (!strcmp(fileiras[k].chave, "a")) a = k; }
    assert(cw >= 0 && r == cw + 1 && (a < 0 || a > r)); }
  puts("ok  on: last session's channels plus the guide, right after Continue watching");

  fil_definir_limite(3);
  quadro(); quadro();
  assert(naHome() >= 0);
  fil_definir_limite(FIL_LIMITE_MAX);
  { static const char *ids[] = { "cat" }, *bases[] = { "https://example.invalid" };
    int achou = 0;
    fil_podar_catalogos(ids, bases, 1, perfis_ativo());
    for (int k = 0; k < fil_n(); k++) if (!strcmp(fil_chave(k), "live_channels")) achou = 1;
    assert(achou); }
  quadro(); quadro();
  r = naHome();
  assert(r >= 0);
  puts("ok  the catalog limit and the pruning leave the row alone");

  ok(r, 1);
  assert(!home_pediu_abrir() && home_pediu_canal(chave, sizeof chave, id, sizeof id, nome, sizeof nome));
  assert(!strcmp(chave, "k2") && !strcmp(id, "id2") && !strcmp(nome, "BBC One"));
  assert(!home_pediu_canal(chave, sizeof chave, id, sizeof id, nome, sizeof nome));
  puts("ok  OK on a channel asks for that channel, once");

  ok(r, 2);
  assert(!home_pediu_canal(chave, sizeof chave, id, sizeof id, nome, sizeof nome) && home_pediu_guia(id, sizeof id) && !id[0]);
  puts("ok  OK on the last card asks for the guide");

  assert(ajustes_shot_valor("canaisHomeLocal", 1) && !ajustes_canais_home());
  quadro();
  assert(naHome() < 0);
  puts("ok  off again: row gone");
  return 0;
}
