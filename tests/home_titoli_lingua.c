// Casa (2026-12-27): Reddit rustyjame5 (B67, the same defect as G605). The row titles the app names itself ("Continuar
// assistindo", "Filmes em breve"...) stayed in Portuguese on a Home in another language, and were right only while moving
// from one row to the next. The titles are stored in Portuguese and translated when they are drawn; the letter-spaced line
// of the Editorial title style was the one drawing function that did not translate.
//
// tests/i18n.sh looks at the tables, and the tables were complete: nobody looked at what the Home DRAWS. This one does: it
// runs the real home.c and text.c, focuses every row in every Home and title style, and reads the strings that reach the
// screen, both at rest and while the focus travels. It also slows the text budget down to the floor of a slow TV, because
// that is when the drawing falls back to another function.
//
//   bash tests/home_titoli_lingua.sh
//   NV_CRUDI=1 bash tests/home_titoli_lingua.sh     the opposite: films and series called "Dom" and "Extras" keep their name
//                                                   (they are also texts of the app: "Sun" in English, "Extra" in Italian)
#undef NDEBUG
#include <assert.h>
#include "../src/home.c"
#include "tex_cache.h"
#include "text.h"
#include "idioma.h"

#define PER_FILA 6
static const struct { const char *chave, *titulo, *tipo; } F[] = {
  { "continue_watching", "Continuar assistindo", "movie" },
  { "upcoming_movies",   "Filmes em breve",      "movie" },
  { "upcoming_section_t", "Próximos episódios",  "series" },
  { "last_session_t",    "Retomar agora",        "movie" },
  { "picked_t",          "Escolhidos para você", "movie" },
  { "friends_t",         "Amigos assistindo",    "movie" },
};
#define NF (int)(sizeof F / sizeof *F)

// --- what reached the screen in the current frame ---
static char visti[512][240];
static int nVisti;
void titoli_visto(const char *s) {
  if (nVisti < 512) snprintf(visti[nVisti++], sizeof visti[0], "%s", s);
}
static int visto(const char *s) { for (int i = 0; i < nVisti; i++) if (!strcmp(visti[i], s)) return 1; return 0; }

// NV_CRUDI: the titles of the content are two words that the tables know, and no Home may translate them.
static int crudi;
static const char *TITOLI[2] = { "Dom", "Extras" };
static long crudiVisti;
static int ehTitolo(const char *s) { return crudi && (!strcmp(s, TITOLI[0]) || !strcmp(s, TITOLI[1])); }

static int errori;
static char gia[64][300]; static int nGia;
static void errore(const char *dove, const char *cosa) {
  char m[300]; int i;
  errori++;
  snprintf(m, sizeof m, "%s: %s", dove, cosa);
  for (i = 0; i < nGia; i++) if (!strcmp(gia[i], m)) return;
  if (nGia < 64) { snprintf(gia[nGia++], sizeof gia[0], "%s", m); printf("ERR %s\n", m); }
}

static SDL_Window *janela;
static Uint32 relogio = 5000;
static char dove[120];
static long fermoGrezzo, fermoGiusto, motoGrezzo, motoGiusto;
static void quadro(int fermo) {
  relogio += 40;
  SDL_PumpEvents();
  tex_bombear(8);
  home_atualizar(0.04f, relogio);
  txt_novo_quadro();
  txt_ms += 1000.0;   // a slow TV: only the floor of lines per frame
  tex_novo_quadro(); gfx_novo_quadro();
  glClear(GL_COLOR_BUFFER_BIT);
  nVisti = 0;
  home_desenhar(relogio);
  SDL_GL_SwapWindow(janela);
  for (int i = 0; i < nVisti; i++) {
    const char *t = i18n(visti[i]);
    char m[400];
    if (crudi) for (int j = 0; j < 2; j++) if (strcmp(i18n(TITOLI[j]), TITOLI[j]) && !strcmp(visti[i], i18n(TITOLI[j]))) {
      snprintf(m, sizeof m, "the title \"%s\" became \"%s\"", TITOLI[j], visti[i]);
      errore(dove, m);
    }
    if (ehTitolo(visti[i])) { crudiVisti++; continue; }
    if (!strcmp(t, visti[i])) continue;
    snprintf(m, sizeof m, "\"%s\" on screen instead of \"%s\"%s", visti[i], t, fermo ? "" : " (moving)");
    errore(dove, m);
  }
  if (foco.fileira >= 0 && foco.fileira < nFileiras) {
    const char *g = fileiras[foco.fileira].titulo, *t = i18n(g);
    if (strcmp(g, t)) {
      if (visto(g)) { if (fermo) fermoGrezzo++; else motoGrezzo++; }
      if (visto(t)) { if (fermo) fermoGiusto++; else motoGiusto++; }
    }
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; home_evento(&e);
  e.type = SDL_KEYUP; home_evento(&e);
}
static void imposta(const char *chave, int v) { assert(ajustes_shot_valor(chave, v)); }

// Every row, from the first to the last: the travel, then the rest. Returns how many app-named rows were read.
static int giro(void) {
  int lette = 0;
  focoHero = 0; foco.fileira = 0; foco.coluna = 0;
  for (int q = 0; q < 30; q++) quadro(0);
  for (int passo = 0; passo < nFileiras; passo++) {
    int r = foco.fileira;
    const char *t = i18n(fileiras[r].titulo);
    for (int q = 0; q < 24; q++) quadro(0);
    quadro(1);
    if (visto(t)) lette++;
    else { char m[200]; snprintf(m, sizeof m, "row %s at rest without its title \"%s\"", fileiras[r].chave, t); errore(dove, m); }
    tecla(SDLK_DOWN);
    if (foco.fileira == r) break;
  }
  return lette;
}

int main(void) {
  static CatItem it[(NF + 1) * PER_FILA];
  static CatFileira fs[NF];
  static const struct { int v; const char *nome; } HOME[] = { { 4, "Nuviofy" }, { 5, "Opera" }, { 2, "Essential" } };
  static const char *STILE[] = { "Classic", "Island", "Editorial", "Accent" };
  static const struct { int v; const char *nome; } LINGUA[] = { { IDIOMA_IT, "it" }, { IDIOMA_EN, "en" } };
  char arq[48];
  int k, i, n = 0;

  crudi = getenv("NV_CRUDI") != NULL;
  assert(getenv("NUVIO_DADOS") && strstr(getenv("NUVIO_DADOS"), "nuvio-titoli"));
  dados_iniciar(getenv("NUVIO_DADOS"));
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  janela = SDL_CreateWindow("titoli", 0, 0, 480, 270, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(janela && SDL_GL_CreateContext(janela));
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 480, 270); gfx_tamanho_alvo(480, 270);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  assert(home_iniciar("deploy/app/art"));
  { AddonRemoto a = {0};
    snprintf(a.nome, sizeof a.nome, "cat"); snprintf(a.url, sizeof a.url, "http://127.0.0.1:1/manifest.json"); a.ativo = 1;
    assert(addons_definir_lista(&a, 1)); }

  fil_definir_limite(FIL_LIMITE_MAX);
  for (k = 0; k < NF; k++) {
    snprintf(fs[k].chave, sizeof fs[k].chave, "%s", F[k].chave);
    snprintf(fs[k].titulo, sizeof fs[k].titulo, "%s", F[k].titulo);
    snprintf(fs[k].tipo, sizeof fs[k].tipo, "%s", F[k].tipo);
    fs[k].ini = n; fs[k].n = PER_FILA;
    for (i = 0; i < PER_FILA; i++, n++) {
      snprintf(it[n].imdb, sizeof it[n].imdb, "tt90%05d", n);
      snprintf(it[n].tipo, sizeof it[n].tipo, "%s", F[k].tipo);
      snprintf(it[n].titulo, sizeof it[n].titulo, crudi ? TITOLI[i & 1] : "Xq%d", n);
      if (!k) { it[n].progresso = 20 + i * 10; it[n].restanteMin = 90 - i * 10; }
      if (i & 1) { it[n].naLista = 1; it[n].listaFontes = 1u << ajustes_fonte_biblioteca(); }
    }
  }
  cat_definir_tudo(it, n, fs, NF);
  { int p = perfis_ativo(); snprintf(arq, sizeof arq, "guia-ltv-home-p%d.txt", p > 0 ? p : 1); }
  assert(dados_gravar(arq, "k1\tid1\tRai 1\t\tItalia\nk2\tid2\tBBC One\t\tUK\n"));

  imposta("libraryRowLocal", 0);     // 0 = on
  imposta("canaisHomeLocal", 0);
  for (int l = 0; l < 2; l++) for (int h = 0; h < 3; h++) for (int s = 0; s < 4; s++) {
    if (crudi ? s : l && s != 2) continue;       // English: the letter-spaced style is enough
    imposta("idioma", 1 + LINGUA[l].v);
    imposta("homeLayoutLocal", HOME[h].v);
    imposta("rowTitleStyleLocal", s);
    snprintf(dove, sizeof dove, "%s, %s, %s", LINGUA[l].nome, HOME[h].nome, STILE[s]);
    fermoGrezzo = fermoGiusto = motoGrezzo = motoGiusto = crudiVisti = 0;
    int lette = giro();
    printf("%-26s rows %d of %d | at rest: Portuguese %ld, right %ld | moving: Portuguese %ld, right %ld\n", dove, lette,
           nFileiras, fermoGrezzo, fermoGiusto, motoGrezzo, motoGiusto);
    if (crudi) printf("%-26s titles drawn as they are: %ld\n", dove, crudiVisti);
    if (crudi && !crudiVisti) errore(dove, "no title of a film or series was drawn as it is");
    // The rows of the app are all there: a Home that hides them would make this test pass on nothing.
    if (nFileiras < NF + 1) errore(dove, "rows missing from the Home");
  }

  // The language changes with the app open: the rows built before must follow.
  imposta("idioma", 1 + IDIOMA_IT); imposta("rowTitleStyleLocal", 2);
  for (i = 0; i < 10; i++) quadro(0);
  imposta("idioma", 1 + IDIOMA_EN);
  snprintf(dove, sizeof dove, "it -> en with the app open");
  giro();
  { static const char *FISSI[] = { "Continuar assistindo", "Filmes em breve", "Biblioteca", "Canais ao vivo" };
    for (k = 0; k < 4; k++) for (i = 0; i < nFileiras; i++) {
      char it8[96];
      imposta("idioma", 1 + IDIOMA_IT); snprintf(it8, sizeof it8, "%s", i18n(FISSI[k])); imposta("idioma", 1 + IDIOMA_EN);
      if (strcmp(it8, i18n(FISSI[k])) && !strcmp(fileiras[i].titulo, it8)) {
        char m[200]; snprintf(m, sizeof m, "row %s kept the Italian title \"%s\"", fileiras[i].chave, it8); errore(dove, m); }
    } }

  for (i = 0; i < nFileiras; i++) printf("row %d: %s = %s\n", i, fileiras[i].chave, fileiras[i].titulo);
  if (errori) { printf("home_titoli_lingua: %d errors\n", errori); return 1; }
  puts("home_titoli_lingua: ok");
  return 0;
}
