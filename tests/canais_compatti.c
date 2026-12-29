// Casa (2026-12-29): Reddit JuniorEmergency7687, the compact Live TV row of Home (AJ_CANAIS_FORMA). The real Home, with the titles of
// the package and a row of channels: the two shapes, at rest and with the focus on the row.
//   the row is lower by the difference of the two cards and nothing else moves; the pill has the logo and the name only;
//   nobody asks what is on air for it; OK opens the same channel.
//   bash tests/canais_compatti.sh [folder]   (LOGHI=<folder of png>: real logos in the pictures)
#include "../src/home.c"
#include "gl_compat.h"
#include <SDL2/SDL_image.h>
#include <dirent.h>
#undef NDEBUG
#include <assert.h>
static int falhas;
#undef assert
#define assert(x) do { if (!(x)) { falhas++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
enum { LW = 1920, LH = 1080 };
static SDL_Window *janela;
static const char *saida;
static void salvar(const char *id) {
  static unsigned char p[LW * LH * 4];
  SDL_Surface *s; char nome[700];
  if (!saida) return;
  glFinish(); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, p);
  s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++)
    memcpy((unsigned char *)s->pixels + y * s->pitch + x * 3, p + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4, 3);
  snprintf(nome, sizeof nome, "%s/%s.png", saida, id); assert(IMG_SavePNG(s, nome) == 0); SDL_FreeSurface(s);
}
static void quadros(int q) {
  for (int i = 0; i < q; i++) {
    const Uint32 agora = SDL_GetTicks();
    SDL_PumpEvents(); tex_bombear(6);
    home_atualizar(1.0f / 60, agora);
    txt_novo_quadro(); tex_novo_quadro();
    if (i + 6 < q && i % 6) { SDL_Delay(6); continue; }
    gfx_novo_quadro(); gfx_ambiente_preparar();
    glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_ambiente(1.0f); home_desenhar(agora);
  }
}
static int linha(void) { for (int r = 0; r < nFileiras; r++) if (fileiras[r].tipo == FILEIRA_CANAIS) return r; return -1; }
static void ajuste(int layout, int forma) {
  char c[700]; FILE *f;
  snprintf(c, sizeof c, "%s/ajustes.txt", dados_dir());
  f = fopen(c, "w"); assert(f);
  fprintf(f, "homeLayoutLocal %d\ncanaisHomeLocal 0\ncanaisFormaLocal %d\n", layout, forma);
  if (getenv("IDIOMA")) fprintf(f, "idioma %s\n", getenv("IDIOMA"));
  fclose(f); ajustes_dir(dados_dir());
}
int main(int argc, char **argv) {
  static const char *const NOME[8] = { "Rai 1 HD", "Rai 2 HD", "Rai 3 HD", "Rai News 24", "Rai Movie", "Rai Storia", "Sky Sport Football Channel HD", "Canale senza logo" };
  static CatItem it[24];
  static CatFileira fs[3];
  char ic[4200], arq[48], b[4000] = "", chave[24], id[80], nome[140];
  const char *loghi = getenv("LOGHI");
  int n = 0, r;
  float h0 = 0, h1;
  saida = argc > 1 ? argv[1] : NULL;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  janela = SDL_CreateWindow("canais_compatti", 0, 0, LW, LH, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  SDL_GL_CreateContext(janela);
  gfx_tamanho_alvo(LW, LH); glViewport(0, 0, LW, LH);
  assert(gfx_iniciar());
  if (realpath("deploy/app/art", ic)) gfx_icones_dir(ic);
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(24);
  ajustes_iniciar(); dados_iniciar("deploy/app/art");
  assert(cat_carregar("deploy/app/art") >= 24);
  for (int i = 0; i < 24; i++) it[i] = *cat_item(i);
  it[0].progresso = 40; it[0].restanteMin = 30; it[1].progresso = 60; it[1].restanteMin = 15; it[2].progresso = 10; it[2].restanteMin = 90;
  for (int i = 0; i < 3; i++) { fs[i].ini = n; fs[i].n = i ? 10 : 3; n += fs[i].n; snprintf(fs[i].tipo, sizeof fs[i].tipo, "movie"); }
  snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); snprintf(fs[0].titulo, sizeof fs[0].titulo, "%s", "Continuar assistindo");
  snprintf(fs[1].chave, sizeof fs[1].chave, "a"); snprintf(fs[1].titulo, sizeof fs[1].titulo, "Popular");
  snprintf(fs[2].chave, sizeof fs[2].chave, "b"); snprintf(fs[2].titulo, sizeof fs[2].titulo, "Top 10");
  { AddonRemoto a = {0}; snprintf(a.nome, sizeof a.nome, "cat"); snprintf(a.url, sizeof a.url, "https://example.invalid"); a.ativo = 1; addons_definir_lista(&a, 1); }
  { char L[8][700] = {{0}}; int q = 0;
    DIR *d = loghi ? opendir(loghi) : NULL; struct dirent *e;
    static const char *const PRE[6] = { "Rai_1", "Rai_2", "Rai_3", "Rai_News", "Rai_Movie", "Rai_Storia" };
    while (d && (e = readdir(d))) for (int k = 0; k < 6; k++) if (!strncmp(e->d_name, PRE[k], strlen(PRE[k]))) snprintf(L[k], sizeof L[k], "%s/%s", loghi, e->d_name);
    if (d) closedir(d);
    for (int i = 0; i < 8; i++) q += snprintf(b + q, sizeof b - q, "k%d\tid%d\t%s\t%s\tItalia\n", i, i, NOME[i], L[i]);
    int p = perfis_ativo(); snprintf(arq, sizeof arq, "guia-ltv-home-p%d.txt", p > 0 ? p : 1); assert(dados_gravar(arq, b)); }
  for (int lay = 5; lay >= 0; lay = lay == 5 ? 4 : lay == 4 ? 0 : -1) for (int forma = 0; forma < 2; forma++) {
    char s[64];
    ajuste(lay, forma);
    assert(ajustes_canais_compactos() == forma);
    cat_definir_tudo(it, n, fs, 3);
    quadros(20);
    r = linha(); assert(r >= 0);
    if (r < 0) continue;
    if (forma) { h1 = alturaFil(r); assert(h1 == CANAISFIL_PIL_H * gfx_poster_k() && h0 - h1 > 80.0f); } else h0 = alturaFil(r);
    focoHero = 0; foco.fileira = r; foco.coluna = 1; foco.colunaLembrada[r] = 1; foco.nColunas[r] = fileiras[r].n;
    quadros(saida ? 150 : 20);
    snprintf(s, sizeof s, "L%d-%s", lay, forma ? "compatto" : "programma"); salvar(s);
    if (saida && lay == 5) { foco.coluna = fileiras[r].n - 1; quadros(120); snprintf(s, sizeof s, "L%d-%s-fine", lay, forma ? "compatto" : "programma"); salvar(s); }
    foco.coluna = 1;
    { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; home_evento(&e); e.type = SDL_KEYUP; home_evento(&e); }
    assert(home_pediu_canal(chave, sizeof chave, id, sizeof id, nome, sizeof nome) && !strcmp(id, "id1"));
  }
  printf(falhas ? "canais_compatti: %d wrong\n" : "canais_compatti: ok\n", falhas);
  fflush(stdout); _exit(falhas ? 1 : 0);
}
