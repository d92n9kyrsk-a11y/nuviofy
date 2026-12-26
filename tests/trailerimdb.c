// Resolves a title's trailer through IMDb and checks that the URL is a signed MP4 with an expiry. No disk:
// dados_caminho returns NULL. The network is fake unless TESTE_REDE (see trailerimdb.sh).
#include "../src/trailerimdb.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
char *dados_caminho(char *dst, unsigned tam, const char *nome) { (void)dst; (void)tam; (void)nome; return NULL; }
void dados_marcar_sujo(int leve) { (void)leve; }
const char *dados_dir(void) { return NULL; }
void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots) { (void)mb; (void)fixo; (void)slots; if (memTotal) *memTotal = 0; }
int qualidade = 0;
int ajustes_trailer_qualidade(void) { return qualidade; }
int memlog_android_fraco(void) { return 0; }
#ifndef TESTE_REDE
static int pedidos;
static const char *defeito;   // NULL = the good answer
char *rede_baixar_com(const char *url, int s, const char *const *cab) {
  static const char *const def[] = {"480p", "1080p", "720p"};   // out of order on purpose
  char *b = malloc(4096); size_t n; int i, referer = 0;
  (void)s; pedidos++;
  for (i = 0; cab && cab[i]; i++) referer |= !strncmp(cab[i], "Referer: https://www.imdb.com", 29);
  if (!referer || !strstr(url, "title%28id%3A%22tt")) { free(b); return NULL; }
  if (defeito) { snprintf(b, 4096, "%s", defeito); return b; }
  n = (size_t)snprintf(b, 4096, "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[{\"node\":{\"name\":{\"value\":\"Official Trailer\"},"
      "\"playbackURLs\":[{\"url\":\"https://x.invalid/a.m3u8?Expires=1\",\"videoMimeType\":\"M3U8\",\"videoDefinition\":\"DEF_AUTO\"}");
  for (i = 0; i < 3; i++)
    n += (size_t)snprintf(b + n, 4096 - n, ",{\"url\":\"https://x.invalid/%s.mp4?Expires=%ld&Signature=s\",\"videoMimeType\":\"MP4\","
        "\"videoDefinition\":\"DEF_%s\"}", def[i], (long)time(NULL) + 86400, def[i]);
  snprintf(b + n, 4096 - n, "]}}]}}}}");
  return b;
}
static int esperar(const char *id) {
  trailerimdb_pedir(id);
  for (int i = 0; i < 200 && !trailerimdb_respondeu(id); i++) usleep(10000);
  return trailerimdb_respondeu(id);
}
#endif
int main(int argc, char **argv) {
  const char *id = argc > 1 ? argv[1] : "tt2012616";
  const char *u, *nome = NULL;
  int i;
  trailerimdb_pedir(id);
  for (i = 0; i < 200 && !trailerimdb_respondeu(id); i++) usleep(100000);
  u = trailerimdb_url(id, &nome);
  if (!u) { printf("FALHOU: sem url para %s\n", id); return 1; }
  if (!strstr(u, ".mp4") || !strstr(u, "Expires=")) { printf("FALHOU: url estranha %s\n", u); return 1; }
  printf("ok  %s -> \"%s\" %.70s...\n", id, nome ? nome : "", u);
  qualidade = 720;
  { const char *u7 = trailerimdb_url(id, NULL);
    if (!u7 || (strstr(u, "1080p") && strstr(u7, "1080p"))) { printf("FALHOU: teto 720 devolveu %s\n", u7 ? u7 : "nada"); return 1; }
    printf("ok  teto 720p -> %.70s...\n", u7); }
  qualidade = 0;
#ifndef TESTE_REDE
  if (!strstr(u, "1080p") || !nome || strcmp(nome, "Official Trailer")) { printf("FALHOU: escolheu %s, nome %s\n", u, nome ? nome : "nada"); return 1; }
  if (!esperar(id) || pedidos != 1) { printf("FALHOU: refez um pedido ainda valido (%d)\n", pedidos); return 1; }
  // No trailer: an answer kept for a day. A page instead of the JSON: same, never a crash or a URL.
  defeito = "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[]}}}}";
  if (!esperar("tt0000001") || trailerimdb_url("tt0000001", NULL)) { printf("FALHOU: url sem trailer\n"); return 1; }
  if (!esperar("tt0000001") || pedidos != 2) { printf("FALHOU: sem trailer devia valer um dia\n"); return 1; }
  defeito = "<html>403 Forbidden</html>";
  if (!esperar("tt0000002") || trailerimdb_url("tt0000002", NULL)) { printf("FALHOU: url de uma pagina de erro\n"); return 1; }
  printf("ok  um pedido so, sem trailer e pagina de erro\n");
#else
  trailerimdb_pedir(id);   // idempotente: nao deve refazer
#endif
  printf("trailerimdb: tudo ok\n");
  return 0;
}
