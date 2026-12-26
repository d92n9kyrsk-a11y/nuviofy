// Casa (2026-12-22): R35, the id of a title in the official apps. The network is a double: nothing goes out.
#include "../src/apptitolo.c"
#include <assert.h>
#include <unistd.h>

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static int nTmdb, nWiki, semRede;
static char ultima[300];
const char *desc_chave_tmdb_reserva(void) { return "test-only"; }

#define CLAIM(v, r) "{\"mainsnak\":{\"snaktype\":\"value\",\"property\":\"P1\",\"hash\":\"ab\",\"datavalue\":{\"value\":\"" v "\",\"type\":\"string\"},\"datatype\":\"external-id\"},\"type\":\"statement\",\"id\":\"Q1$x\",\"rank\":\"" r "\"}"

char *rede_baixar(const char *url, int s) {
  const char *r = NULL;
  (void)s;
  pthread_mutex_lock(&m);
  snprintf(ultima, sizeof ultima, "%s", url);
  if (strstr(url, "themoviedb")) {
    nTmdb++;
    if (strstr(url, "/tv/10/")) r = "{\"id\":10,\"imdb_id\":\"tt1\",\"wikidata_id\":\"Q117425241\"}";
    else if (strstr(url, "/movie/10/")) r = "{\"id\":10,\"wikidata_id\":\"Q25188\"}";
    else if (strstr(url, "/movie/11/")) r = "{\"id\":11,\"wikidata_id\":null}";
    else if (strstr(url, "/movie/12/")) r = "{\"id\":12,\"wikidata_id\":\"Q12\"}";
  } else {
    nWiki++;
    if (strstr(url, "Q117425241&property=P1874&")) r = "{\"claims\":{\"P1874\":[" CLAIM("81288983", "normal") "]}}";
    else if (strstr(url, "Q25188&property=P7595&")) r = "{\"claims\":{\"P7595\":[" CLAIM("old", "deprecated") "," CLAIM("first", "normal") "," CLAIM("best", "preferred") "]}}";
    else if (strstr(url, "Q12&")) r = "{\"error\":{\"code\":\"ratelimited\"}}";
    else r = "{\"claims\":{}}";
  }
  if (semRede) r = NULL;
  pthread_mutex_unlock(&m);
  return r ? strdup(r) : NULL;
}

// Same call as the sheet makes on every frame, until the thread has answered.
static int espera(const char *serv, long tmdb, int serie, char *url) {
  for (int i = 0; i < 3000; i++) {
    int parado;
    if (apptitolo_link(serv, tmdb, serie, url, 160)) return 1;
    pthread_mutex_lock(&trava); parado = !T.fio; pthread_mutex_unlock(&trava);
    if (parado) return apptitolo_link(serv, tmdb, serie, url, 160);
    usleep(1000);
  }
  assert(!"timeout");
  return 0;
}

int main(void) {
  char u[160], id[64];
  int n;
  // The answer itself.
  assert(apptitolo_id("{\"claims\":{\"P1\":[" CLAIM("a", "normal") "," CLAIM("b", "normal") "]}}", "P1", id, sizeof id) && !strcmp(id, "a"));
  assert(!apptitolo_id("{\"claims\":{\"P1\":[" CLAIM("a", "deprecated") "]}}", "P1", id, sizeof id) && !id[0]);
  assert(!apptitolo_id("{\"claims\":{\"P1\":[" CLAIM("a/../b?x=1", "normal") "]}}", "P1", id, sizeof id));
  assert(!apptitolo_id("{\"claims\":{\"P1\":[{\"mainsnak\":{\"snaktype\":\"novalue\"},\"rank\":\"normal\"}]}}", "P1", id, sizeof id));
  // A claim with no value but with a reference: the value of the reference is not the id.
  assert(!apptitolo_id("{\"claims\":{\"P1\":[{\"mainsnak\":{\"snaktype\":\"somevalue\"},\"rank\":\"normal\",\"references\":[{\"snaks\":{\"P9\":[{\"snaktype\":\"value\",\"datavalue\":{\"value\":\"ref\"}}]}}]}]}}", "P1", id, sizeof id));
  assert(!apptitolo_id("{\"claims\":{}}", "P1", id, sizeof id) && !apptitolo_id(NULL, "P1", id, sizeof id));

  // First call: not ready, and it does not wait.
  assert(!apptitolo_link("netflix", 10, 1, u, sizeof u) && !u[0]);
  assert(espera("netflix", 10, 1, u) && !strcmp(u, "https://www.netflix.com/title/81288983"));
  // Once known, no more requests; another service of the same title reuses the Wikidata item only in the same thread.
  pthread_mutex_lock(&m); n = nTmdb + nWiki; pthread_mutex_unlock(&m);
  for (int i = 0; i < 100; i++) assert(apptitolo_link("netflix", 10, 1, u, sizeof u));
  assert(n == nTmdb + nWiki && n == 2);
  // The same number is another title as a film.
  assert(espera("disneyplus", 10, 0, u) && !strcmp(u, "https://www.disneyplus.com/movies/wd/best"));
  assert(!espera("netflix", 10, 0, u) && !u[0]);
  // Not in Wikidata, unknown service, no TMDB id.
  n = nWiki; assert(!espera("appletv", 11, 0, u) && nWiki == n);
  n = nTmdb; assert(!apptitolo_link("max", 10, 1, u, sizeof u) && !apptitolo_link("netflix", 0, 1, u, sizeof u) && nTmdb == n);
  // A refused request is a failure, tried again sooner than a missing id.
  assert(!espera("netflix", 12, 0, u) && T.vence[0] - time(NULL) <= FALHA_S);
  semRede = 1; assert(!espera("netflix", 10, 1, u) && T.vence[0] - time(NULL) <= FALHA_S);
  n = nTmdb; for (int i = 0; i < 50; i++) assert(!apptitolo_link("netflix", 10, 1, u, sizeof u));
  assert(nTmdb == n);
  semRede = 0; T.vence[0] = 0; assert(espera("netflix", 10, 1, u));
  // A short buffer gives nothing instead of a cut address.
  assert(!apptitolo_link("netflix", 10, 1, u, 20) && !u[0]);
  // Changing title while the thread works.
  for (int i = 0; i < 200; i++) apptitolo_link("netflix", 10, i & 1, u, sizeof u);
  assert(espera("netflix", 10, 1, u) && !strcmp(u, "https://www.netflix.com/title/81288983"));
  puts("apptitolo: ok");
  return 0;
}
