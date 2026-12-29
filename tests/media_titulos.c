// A connected Emby or Jellyfin server and NO add-on and no debrid: a title of any
// catalogue row ("tt...", "tmdb:...") must get the server's sources. Real addons.c,
// mediaaddons.c, jellyfin.c and rede.c against the fake servers; only the screen
// list, TMDB and the app services are stubs. PRIMA = the wiring of 2.1.9.
//   teste emby|jellyfin <server> <data dir>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "stub_perfisessao.h"
#include "../src/fontecache.c"
#include "servidores.h"
#include "debrid.h"
#include "watchstate.h"
#ifndef PRIMA
#include "tituloficha.h"
#endif

static char dirDados[512], listaAlvo[64], pedidoAlvo[64];
static Stream *lista;
static int nLista, fichasPedidas;
void wsenvio_podar(void) {}
void wsenvio_podar_addon(const char *b) { (void)b; }
void ws_decl_ler(const char *c, WsDecl *d) { (void)c; memset(d, 0, sizeof *d); }
void ondever_pedir(const char *i, int s, long t) { (void)i; (void)s; (void)t; }
int dados_gravar_leve(const char *n, const char *c) { (void)n; (void)c; return 1; }
char *dados_caminho(char *d, unsigned t, const char *n) { snprintf(d, t, "%s/%s", dirDados, n); return d; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_apagar(const char *n) { (void)n; return 0; }
void dados_fs_travar(void) {}
void dados_fs_liberar(void) {}
const char *sessao_usuario(void) { return "conta"; }
int perfis_ativo(void) { return 1; }
int ajustes_jellyfin_ligado(void) { return 1; }
int player_carregando(void) { return 0; }
void debrid_nova_busca(void) {}
void debrid_definir_episodio(int t, int e) { (void)t; (void)e; }
int debrid_resolver_cache(const char *h, int i, char *u, unsigned t, int *f) { (void)h; (void)i; (void)u; (void)t; (void)f; return 0; }
void debrid_contexto_capturar(DebridContexto *c) { memset(c, 0, sizeof *c); }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
const char *i18n(const char *s) { return s; }
void marco(const char *s) { (void)s; }
uint64_t badges_detectar(const char *m) { (void)m; return 0; }
void sync_sujar_addons(const char *u) { (void)u; }
int stream_extrair(const char *j, const char *p, Stream **s) { (void)j; (void)p; *s = NULL; return 0; }
void stream_definir_alvo(const char *id) { snprintf(pedidoAlvo, sizeof pedidoAlvo, "%s", id); }
void stream_folha_canal(int s) { (void)s; }
void stream_filtro_tipo(const char *t) { (void)t; }
void stream_preparar_dica_p2p(const Stream *l, int n) { (void)l; (void)n; }
void stream_definir_lista_idade(const Stream *l, int n, Uint32 i) {
  (void)i; free(lista); lista = NULL; nLista = n > 0 ? n : 0;
  if (nLista) { lista = malloc(sizeof *l * (size_t)n); assert(lista); memcpy(lista, l, sizeof *l * (size_t)n); }
  snprintf(listaAlvo, sizeof listaAlvo, "%s", pedidoAlvo);
}
void stream_definir_lista(const Stream *l, int n) { stream_definir_lista_idade(l, n, 0); }
void stream_lista_acrescentar(const Stream *l, int n, int o) {
  (void)o;
  lista = realloc(lista, sizeof *l * (size_t)(nLista + n)); assert(lista);
  memcpy(lista + nLista, l, sizeof *l * (size_t)n); nLista += n;
}
void stream_invalidar(const char *p) { (void)p; stream_definir_lista(NULL, 0); }
int stream_n(void) { return nLista; }
int stream_lista_do_alvo(const char *id) { return nLista > 0 && !strcmp(listaAlvo, id); }
int stream_titulos(const char *id, char t[][160]) {
  if (strstr(id, "tt00003")) { strcpy(t[0], "Perfect Days \xc3\xa8"); return 1; }
  return 0;
}
#ifndef PRIMA
int titulo_ficha(const char *imdb, long tmdb, int serie, TituloFicha *o) {
  (void)serie;
  fichasPedidas++;
  memset(o, 0, sizeof *o);
  if (!strcmp(imdb, "tt0000102")) { o->tmdb = 502; return 1; }                      // on Emby only by TMDB id
  if (tmdb == 801) { o->tmdb = 801; strcpy(o->t[0], "Show"); return 1; }
  if (tmdb == 701) { o->tmdb = 701; strcpy(o->t[0], "Not there"); strcpy(o->t[1], "Perfect Days"); return 1; }
  return 0;
}
#endif

static int fontes(const char *id, const char *tipo) {
  int k;
  stream_definir_alvo(id);
  addons_buscar(id, tipo);
  for (k = 0; k < 8000 && addons_estado() == ADD_BUSCANDO; k++) usleep(1000);
  assert(k < 8000);
  fprintf(stderr, "%-15s %-7s %d source(s)%s%s\n", id, tipo, nLista, nLista ? "  " : "", nLista ? lista[0].rotulo : "");
  return nLista;
}
static void entrar(int emby, const char *raiz) {
  char url[300], senha[64];
  int k;
  snprintf(url, sizeof url, "%s/%s", raiz, emby ? "media" : "jf");
  assert(emby ? emby_definir_servidor(url) : jellyfin_definir_servidor(url));
  for (k = 0; k < 5000 && (emby ? emby_estado(NULL, 0) : jellyfin_estado(NULL, 0)) != JF_EST_SERVIDOR_OK; k++) usleep(1000);
  strcpy(senha, emby ? "emby p\xc3\xa4ssword" : "p\xc3\xa4ssw\xc3\xb6rd \"quoted\"");
  assert(emby ? emby_entrar_senha("emby user", senha) : jellyfin_entrar_senha("ana", senha));
  for (k = 0; k < 5000 && !(emby ? emby_conectado() : jellyfin_conectado()); k++) usleep(1000);
  assert(emby ? emby_conectado() : jellyfin_conectado());
}
int main(int argc, char **argv) {
  int emby, i;
  assert(argc == 4);
  emby = !strcmp(argv[1], "emby");
  snprintf(dirDados, sizeof dirDados, "%s", argv[3]);
  entrar(emby, argv[2]);
#ifdef PRIMA
  fontes(emby ? "tt0000101" : "tt0000301", "movie");
  fontes(emby ? "tt0000201:1:2" : "tmdb:801:1:2", "series");
  assert(nLista == 0);
#else
  mediaservidores_ligar_aos_addons();
  if (emby) {
    int copia = 0;
    assert(fontes("tt0000101", "movie") >= 2 && !fichasPedidas);   // by IMDb: TMDB is not even asked
    for (i = 0; i < nLista; i++) {
      assert(!strcmp(lista[i].provedor, "Emby") && strstr(lista[i].url, "api_key="));
      if (strstr(lista[i].url, "/emby/Videos/1003/stream?static=true")) copia = 1;
    }
    assert(copia);   // second copy, transcoding off for this account: still offered
    assert(fontes("tmdb:501", "movie") >= 1);
    assert(fontes("tt0000102", "movie") == 2 && fichasPedidas == 1);   // no IMDb on the server: by the TMDB id
    assert(fontes("tt0000201:1:2", "series") == 2 && strstr(lista[0].url, "/Videos/3012/"));
    assert(fontes("tt0000201:2:1", "series") == 2 && strstr(lista[0].url, "/Videos/3021/"));
    assert(fontes("tt0000201:1:9", "series") == 0);                    // "Virtual": no file
    assert(fontes("tt0000201", "movie") == 0);                         // a series is not the film
    assert(fontes("tt0000404", "movie") == 0 && !addons_busca_incompleta());
    assert(fontes("tt0000999", "movie") == 0);                         // unfiltered answer: nothing is guessed
  } else {
    assert(fontes("tt0000301", "movie") >= 1 && !strcmp(lista[0].provedor, "Jellyfin"));
    for (i = 0; i < nLista; i++) assert(!strstr(lista[i].url, "c0ffee008"));   // same words, another film
    assert(fontes("tmdb:701", "movie") >= 1);
    assert(fontes("tmdb:801:1:2", "series") >= 1);
    assert(fontes("tt0000404", "movie") == 0);
  }
  { // next-episode preparation: same answer, from a captured account
    AddonsConsulta *c = addons_consulta_capturar();
    Stream *l = NULL;
    int n;
    assert(c && addons_consulta_atual(c));
    n = addons_consulta_consultar(c, emby ? "tt0000201:2:2" : "tmdb:801:2:2", "series", 1, NULL, NULL, &l);
    assert(n >= 1 && l);
    free(l);
    if (emby) emby_perfil_trocou(); else jellyfin_perfil_trocou();
    assert(!addons_consulta_atual(c));
    addons_consulta_liberar(c);
  }
  assert(fontes(emby ? "tt0000101" : "tt0000301", "movie") == 0);   // signed out: nobody is asked
#endif
  addons_encerrar();
  emby_encerrar(); jellyfin_encerrar(); plex_encerrar();
  free(lista);
  fprintf(stderr, "%s titles: ok\n", argv[1]);
  return 0;
}
