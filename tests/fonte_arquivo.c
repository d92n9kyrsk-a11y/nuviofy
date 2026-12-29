// Casa (2026-12-29): Reddit JuniorEmergency7687, "File name on the title page" (AJ_FONTE_ARQUIVO).
// The real app.c decides WHICH name (fonteDoPlay) and the real detail.c draws it. What has to hold:
//   off: the page is the one of always; on: the room is there from the first frame and the name takes the place of the skeleton
//   without one other pixel moving; while the add-ons answer no name is made up; the name is the file Play would open.
//   bash tests/fonte_arquivo.sh [folder]
#include "../src/addons.h"
static int cercando;
#define addons_estado() (cercando ? ADD_BUSCANDO : ADD_PRONTO)
#define sessao_usuario teste_sessao_usuario
#include "../src/app.c"
#undef addons_estado
const char *teste_sessao_usuario(void) { return "conta"; }   // the saved link belongs to an account
#include <SDL2/SDL_image.h>
#include "badges.h"
#undef NDEBUG
#include <assert.h>
static int falhas;
#undef assert
#define assert(x) do { if (!(x)) { falhas++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)

enum { LW = 1920, LH = 1080 };
static SDL_Window *janela;
static const char *saida;
static unsigned char fotoA[LW * LH * 4], fotoB[LW * LH * 4];

static void ler(unsigned char *p) { glFinish(); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, p); }
static void salvar(const char *id, const unsigned char *p) {
  SDL_Surface *s;
  char nome[700];
  if (!saida) return;
  s = SDL_CreateRGBSurface(0, LW, LH, 24, 0xff, 0xff00, 0xff0000, 0);
  for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++)
    memcpy((unsigned char *)s->pixels + y * s->pitch + x * 3, p + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4, 3);
  snprintf(nome, sizeof nome, "%s/%s.png", saida, id);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s);
}
static void quadros(int q) {
  for (int i = 0; i < q; i++) {
    SDL_PumpEvents(); tex_bombear(4);
    detail_atualizar(1.0f / 60, SDL_GetTicks());
    txt_novo_quadro(); tex_novo_quadro();
    if (i + 8 < q) continue;
    gfx_novo_quadro();
    glClearColor(0.05f, 0.05f, 0.05f, 1); glClear(GL_COLOR_BUFFER_BIT);
    detail_desenhar(SDL_GetTicks());
  }
}
static void esperar(Uint32 ms) { const Uint32 t = SDL_GetTicks(); while (SDL_GetTicks() - t < ms) { quadros(1); SDL_Delay(8); } }
static void nome(void) { SDL_Delay(510); app_teste_fonte_do_play(); }   // it looks twice a second
// First and last line that differ (from the top), and how many pixels. The row of buttons is left out: Play breathes and the glass takes a new copy of the picture.
static int diferenca(int *y0, int *y1) {
  int n = 0; *y0 = LH; *y1 = -1;
  for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) {
    if (y > 340 && y < 480) continue;
    const unsigned char *a = fotoA + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4, *b = fotoB + ((size_t)(LH - 1 - y) * LW + (size_t)x) * 4;
    if (abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) > 24) { n++; if (y < *y0) *y0 = y; if (y > *y1) *y1 = y; }
  }
  return n;
}
static void ajuste(const char *txt) {
  char c[700]; FILE *f;
  snprintf(c, sizeof c, "%s/ajustes.txt", dados_dir());
  f = fopen(c, "w"); assert(f); fputs(txt, f); fclose(f);
  ajustes_dir(dados_dir());
}
static Stream fonte(const char *arq, int n, int alt) {
  Stream s; memset(&s, 0, sizeof s);
  snprintf(s.provedor, sizeof s.provedor, "Comet"); snprintf(s.addonChave, sizeof s.addonChave, "Comet");
  snprintf(s.rotulo, sizeof s.rotulo, "%s", arq); snprintf(s.descricao, sizeof s.descricao, "%s", arq); snprintf(s.arquivo, sizeof s.arquivo, "%s", arq);
  snprintf(s.url, sizeof s.url, "https://exemplo.invalido/%d.mkv", n);
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "it,en");
  s.altura = alt; s.fileIdx = -1; s.tamanhoMB = 9000; s.tamanhoBytes = 9000ull << 20; s.emCache = 1; s.badges = badges_detectar(arq);
  return s;
}
static void abrir(int i) {
  HomeItem hi; const CatItem *c = cat_item(i);
  memset(&hi, 0, sizeof hi);
  hi.indice = i; hi.rect = (GfxRect){ 0, 0, LW, LH }; hi.titulo = c->titulo; hi.genero = c->genero; hi.meta = c->meta;
  detail_abrir(&hi);
}
static int achar(const char *t) { for (int i = 0; i < cat_n(); i++) if (!strcmp(cat_item(i)->titulo, t)) return i; return -1; }

static void pagina(int i, const char *id, const char *lay, const char *arq) {
  char s[300], n[64], alvo[64];
  int y0, y1, q;
  Stream v[2];
  // Off: as always.
  snprintf(s, sizeof s, "%sfonteArquivoLocal 1\n", lay); ajuste(s);
  abrir(i); cercando = 1; stream_definir_lista(NULL, 0); nome(); esperar(1500); quadros(9); ler(fotoA);
  snprintf(n, sizeof n, "%s-spento", id); salvar(n, fotoA);
  detail_fechar_seco();
  // On, the add-ons still answering: the skeleton.
  snprintf(s, sizeof s, "%sfonteArquivoLocal 0\nescolherFonteManual 1\n", lay); ajuste(s);
  assert(ajustes_fonte_arquivo());
  abrir(i); nome();
  idDoAlvo(cat_item(i), alvo, sizeof alvo);
  esperar(1500); quadros(9); ler(fotoA);
  snprintf(n, sizeof n, "%s-attesa", id); salvar(n, fotoA);
  // The list is here: the name of the one Play opens.
  v[0] = fonte("Altro.File.2024.720p.WEB.mkv", 1, 720); v[1] = fonte(arq, 2, 2160);
  stream_definir_alvo(alvo); stream_definir_lista(v, 2); cercando = 0;
  nome(); esperar(700); quadros(9); ler(fotoB);
  snprintf(n, sizeof n, "%s-nome", id); salvar(n, fotoB);
  q = diferenca(&y0, &y1);
  printf("%s: %d pixels change, lines %d-%d\n", id, q, y0, y1);
  assert(q > 800);                    // the name is there
  assert(y1 - y0 < 40);                // and nothing else moved
  // Nothing found: it says so on the same line.
  memcpy(fotoA, fotoB, sizeof fotoA);
  stream_definir_lista(NULL, 0); stream_definir_alvo(alvo); nome(); esperar(700);
  detail_fechar_seco();
}

int main(int argc, char **argv) {
  SDL_GLContext gl;
  char ic[4200];
  int filme, serie;
  saida = argc > 1 ? argv[1] : NULL;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  janela = SDL_CreateWindow("fonte_arquivo", 0, 0, LW, LH, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  gl = SDL_GL_CreateContext(janela); (void)gl;
  gfx_tamanho_alvo(LW, LH); glViewport(0, 0, LW, LH);
  assert(gfx_iniciar());
  if (realpath("deploy/app/art", ic)) gfx_icones_dir(ic);
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(16);
  ajustes_iniciar(); dados_iniciar("deploy/app/art");
  assert(dados_dir() && strstr(dados_dir(), "tmp"));
  assert(cat_carregar("deploy/app/art") > 0);
  filme = achar("The Prestige"); serie = achar("Fallout");
  assert(filme >= 0 && serie >= 0);
  assert(!ajustes_fonte_arquivo());                                    // off out of the box
  ajuste("fonteArquivoLocal 0\nescolherFonteManual 0\n"); assert(!ajustes_fonte_arquivo());   // chosen by hand: there is no name to show
  pagina(filme, "film", "homeLayoutLocal 4\n", "The.Prestige.2006.2160p.UHD.BluRay.REMUX.DV.HDR10.TrueHD.7.1.Atmos.iTA.ENG-FGT.mkv");
  pagina(serie, "serie", "homeLayoutLocal 4\n", "Fallout.S01E01.The.End.2160p.AMZN.WEB-DL.DDP5.1.Atmos.DV.HDR10.H.265-NTb.mkv");
  pagina(filme, "film-n", "homeLayoutLocal 0\n", "The.Prestige.2006.1080p.BluRay.x264.mkv");
  // The link saved from the last time comes first, even while the add-ons answer: it is what Play opens.
  { Stream g = fonte("The.Prestige.2006.SALVATO.1080p.mkv", 9, 1080);
    char alvo[64];
    int y0, y1;
    ajuste("homeLayoutLocal 4\nescolherFonteManual 1\nfonteArquivoLocal 0\nlinkReusarLocal 0\n");
    fontevolta_configurar(1, 3600);
    abrir(filme); idDoAlvo(cat_item(filme), alvo, sizeof alvo);
    cercando = 1; stream_definir_lista(NULL, 0); nome(); esperar(900); quadros(9); ler(fotoA);
    // On a busy computer the page is still coming in, or the bell of an empty search joins the row: first it must stand still.
    for (int k = 0; k < 15; k++) { esperar(600); quadros(9); ler(fotoB); { const int n = diferenca(&y0, &y1); memcpy(fotoA, fotoB, sizeof fotoA); if (!n || y1 - y0 < 40) break; } }
    fontevolta_guardar(alvo, sessao_usuario(), perfis_ativo(), &g, 0, SDL_GetTicks());
    nome(); esperar(700); quadros(9); ler(fotoB); salvar("film-salvato", fotoB);
    assert(diferenca(&y0, &y1) > 800 && y1 - y0 < 40);
    detail_fechar_seco(); }
  printf(falhas ? "fonte_arquivo: %d wrong\n" : "fonte_arquivo: ok\n", falhas);
  fflush(stdout);
  _exit(falhas ? 1 : 0);
}
