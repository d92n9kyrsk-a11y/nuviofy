// SCREENSHOTS OF MY GROUPS (R69), made by the real guide code with invented channels and programmes.
//   guia_meus_shot <output prefix>
#define main guia_shot_main
#include "guia_shot.c"
#undef main

static void quadro(const char *saida, const char *qual, SDL_Window *w) {
  char nome[600];
  int i, y;
  snprintf(nome, sizeof nome, "%s-%s.png", saida, qual);
  for (i = 0; i < 90; i++) {
    SDL_PumpEvents();
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    glClearColor(0.03f, 0.03f, 0.035f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gmAtualizar(0.016f, SDL_GetTicks());
    guia_desenhar(SDL_GetTicks());
    if (i == 89) {
      unsigned char *pix = malloc(1920 * 1080 * 4);
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
      assert(pix && s);
      glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
      for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
      for (y = 0; y < 1920 * 1080; y++) ((unsigned char *)s->pixels)[y * 4 + 3] = 255;
      assert(IMG_SavePNG(s, nome) == 0);
      SDL_FreeSurface(s); free(pix);
    }
    SDL_GL_SwapWindow(w);
  }
  printf("capture: %s\n", nome);
}

static const struct { const char *grupo, *nome; } CI[] = {
  { "Generali", "Rete Uno" }, { "Generali", "Rete Due" }, { "Generali", "Canale Verde" }, { "Generali", "Tele Nord" },
  { "Sport", "Sport Uno" }, { "Sport", "Calcio 24" }, { "Sport", "Motori TV" }, { "Sport", "Tennis Live" },
  { "Cinema", "Cinema Prime Visioni" }, { "Cinema", "Cinema Azione" }, { "Cinema", "Cinema Family" },
  { "Bambini", "Cartoni Non Stop" }, { "Bambini", "Junior TV" }, { "Documentari", "Natura" }, { "Documentari", "Storia" },
};
static void canaisItalia(void) {
  static const char *T[] = { "Telegiornale", "Quiz della sera", "Partita in diretta", "Studio e interviste", "Film della sera",
                             "Speciale", "Documentario", "Replica" };
  ShotCanal v[20];
  char *xml = malloc(60000), ini[24], fim[24];
  size_t p = 0;
  int i, k, n = (int)(sizeof CI / sizeof CI[0]);
  assert(xml);
  for (i = 0; i < n; i++) {
    memset(&v[i], 0, sizeof v[i]);
    v[i].fonte = "La mia lista"; v[i].grupo = CI[i].grupo; v[i].nome = CI[i].nome; v[i].numero = i + 1;
  }
  p += (size_t)snprintf(xml + p, 60000 - p, "<?xml version=\"1.0\"?><tv>");
  for (i = 0; i < n; i++)
    p += (size_t)snprintf(xml + p, 60000 - p, "<channel id=\"k%d.it\"><display-name>%s</display-name></channel>", i, CI[i].nome);
  for (i = 0; i < n; i++)
    for (k = 0; k < 5; k++) {
      int a = -30 - i * 3 % 25 + k * 55, b = a + 55;
      xtv(ini, time(NULL) + (time_t)a * 60); xtv(fim, time(NULL) + (time_t)b * 60);
      p += (size_t)snprintf(xml + p, 60000 - p, "<programme channel=\"k%d.it\" start=\"%s\" stop=\"%s\"><title>%s</title></programme>",
                            i, ini, fim, T[(i + k) % 8]);
    }
  snprintf(xml + p, 60000 - p, "</tv>");
  epg_xml_processar(xml);
  free(xml);
  semearCanais(v, n);
}
static GCanal *ch(const char *nome) {
  for (int i = 0; i < nCanais; i++) if (!strcmp(canais[i].nome, nome)) return &canais[i];
  assert(!"channel"); return NULL;
}
static void grupo(const char *nome, const char *const *c, int n) {
  int g = gmQ++;
  snprintf(gmNome[g], sizeof gmNome[g], "%s", nome);
  for (int i = 0; i < n; i++) gmGuardar(g, chaveDo(ch(c[i])), ch(c[i])->id);
}
static void posicao(int l, int c) {
  focoLin = l; focoCol = c; focoTopo = 0; focoAnelOk = 0;
  { float maxY = listaAltura() + G_L_FADE - (G_L_BASE - G_L_TOPO);
    rolL = listaYDe(focoLin, focoCol) - G_L_HEAD - G_L_ROW;
    if (rolL > maxY) rolL = maxY;
    if (rolL < 0.0f) rolL = 0.0f; }
}

int main(int argc, char **argv) {
  extern void ajustes_teste_vidro_env(void);
  const char *saida = argc > 1 ? argv[1] : "/tmp/guia-meus", *dir;
  char nome[600]; FILE *f; SDL_Window *w; SDL_GLContext gl; int l;
  static const char *DOM[] = { "Sport Uno", "Calcio 24", "Rete Due" }, *BIM[] = { "Junior TV", "Cinema Family" };
  dados_iniciar("deploy/app/art");
  dir = dados_dir(); assert(dir && *dir);
  snprintf(nome, sizeof nome, "%s/ajustes.txt", dir); f = fopen(nome, "w"); assert(f);
  fprintf(f, "idioma %d\nidiomaAutoLocal 0\nselected_theme 2\nvidroLocal 0\n", IDIOMA_IT); fclose(f);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  w = SDL_CreateWindow("guia_meus", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN); assert(w);
  gl = SDL_GL_CreateContext(w); assert(gl);
  SDL_GL_SetSwapInterval(0); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  ajustes_dir(dir); ajustes_teste_vidro_env();
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64); gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");

  canaisItalia();
  canais[0].fav = 1; vistaMontar();
  gmLido = 1;
  aberta = 1; entrada = heroA = 1.0f; previewLigado = 0; previewLido = 1; modoLista = modoLido = 1;
  posicao(0, 0);
  quadro(saida, "0-senza-gruppi", w);
  // 1: held OK on a channel.
  for (l = 0; l < nLinhas() && linhaItem(l, 0) != ch("Sport Uno"); l++) {}
  posicao(l, 0);
  fopCanalAbrir(ch("Sport Uno")); fopFoco = 2;
  quadro(saida, "1-menu-canale", w);
  gmListaAbrir(0); quadro(saida, "2-primo-gruppo", w);
  // 3: the keyboard with the name typed.
  gmTeclado(1);
  teclado_abrir_com("Nome do grupo", "Por exemplo: Esportes de domingo", 30, GM_TECLAS, "Domenica sport"); teclado_aceitar_utf8(1);
  quadro(saida, "3-nome", w);
  gmTecla = 0;
  grupo("Bambini e famiglia", BIM, 2); grupo("Domenica sport", DOM, 3); gmRefazer(-1);
  gmGrupo = 1; fopCanal = ch("Calcio 24"); gmListaAbrir(1);
  quadro(saida, "4-canale-nei-gruppi", w);
  fopModo = FOP_MEU; fopFoco = 0; quadro(saida, "5-rinomina", w);
  fopAberto = 0;
  for (l = 0; l < nLinhas() && strcmp(linhaNome(l), "Domenica sport"); l++) {}
  assert(l < nLinhas());
  posicao(l, 0); quadro(saida, "6-guida", w);
  catAberto = 2; catFoco = l; catAnim = 1.0f; quadro(saida, "7-categorie", w);
  catAberto = 0; catAnim = 0.0f;
  modoLista = 0; posicao(l, 0); quadro(saida, "8-schede", w);
  tex_encerrar(); txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(w); SDL_Quit();
  puts("PASS: my groups captured");
  return 0;
}
