// #205: the latest cast selection wins while the previous fetch is blocked.
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#define NV_PERFIL_SESSAO_FORTE
const char *desc_chave_tmdb(void) { return "k"; }
const char *desc_chave_tmdb_reserva(void) { return "k"; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
const char *i18n(const char *s) { return s; }
int ajustes_tmdb_elenco(void) { return 1; }
static pthread_mutex_t portao = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t sinal = PTHREAD_COND_INITIALIZER;
static int aberto, entrou, falhar, cenario, perfis;

// Casa (2026-12-22): a long career in TMDB's order: 80 obscure films, then the famous one, the same famous one again,
// a talk show with a huge popularity and a part as themselves in a very popular series.
static char *carreiraLonga(void) {
  char *b = malloc(32768);
  size_t n = (size_t)sprintf(b, "{\"name\":\"Ator C\",\"combined_credits\":{\"cast\":[");
  for (int i = 0; i < 80; i++)
    n += (size_t)sprintf(b + n, "{\"id\":%d,\"media_type\":\"movie\",\"title\":\"Film %d\",\"character\":\"X\","
                         "\"genre_ids\":[18],\"popularity\":%d.5},", 100 + i, i, i % 40);
  sprintf(b + n,
    "{\"id\":900,\"media_type\":\"movie\",\"title\":\"Famous\",\"genre_ids\":[28,12],\"popularity\":99.0},"
    "{\"id\":900,\"media_type\":\"movie\",\"title\":\"Famous\",\"genre_ids\":[28,12],\"popularity\":99.0},"
    "{\"id\":900,\"media_type\":\"tv\",\"name\":\"Same id, a series\",\"genre_ids\":[18],\"popularity\":98.0},"
    "{\"id\":903,\"media_type\":\"tv\",\"name\":\"Guest, then a role\",\"character\":\"Self\",\"genre_ids\":[18],\"popularity\":97.0},"
    "{\"id\":903,\"media_type\":\"tv\",\"name\":\"Guest, then a role\",\"character\":\"Dr. X\",\"genre_ids\":[18],\"popularity\":97.0},"
    "{\"id\":904,\"media_type\":\"tv\",\"name\":\"The shop\",\"character\":\"Selfridge\",\"genre_ids\":[18],\"popularity\":96.0},"
    "{\"id\":905,\"media_type\":\"tv\",\"name\":\"One episode\",\"character\":\"Buddy\",\"genre_ids\":[35],\"popularity\":700.0,\"episode_count\":1},"
    "{\"id\":906,\"media_type\":\"tv\",\"name\":\"Four episodes\",\"character\":\"Tim\",\"genre_ids\":[35],\"popularity\":180.0,\"episode_count\":4},"
    "{\"id\":907,\"media_type\":\"tv\",\"name\":\"The lead\",\"character\":\"Extra\",\"genre_ids\":[18],\"popularity\":95.0,\"episode_count\":1},"
    "{\"id\":907,\"media_type\":\"tv\",\"name\":\"The lead\",\"character\":\"Walter\",\"genre_ids\":[18],\"popularity\":95.0,\"episode_count\":62},"
    "{\"id\":908,\"media_type\":\"movie\",\"title\":\"Cameo\",\"character\":\"Creature (voice)\",\"genre_ids\":[12],\"popularity\":193.0,\"order\":63},"
    "{\"id\":909,\"media_type\":\"movie\",\"title\":\"Tenth in the cast\",\"character\":\"Boss\",\"genre_ids\":[28],\"popularity\":110.0,\"order\":9},"
    "{\"id\":910,\"media_type\":\"movie\",\"title\":\"Eighth in the cast\",\"character\":\"Friend\",\"genre_ids\":[28],\"popularity\":89.0,\"order\":7},"
    "{\"id\":901,\"media_type\":\"tv\",\"name\":\"Late show\",\"genre_ids\":[35,10767],\"popularity\":900.0},"
    "{\"id\":902,\"media_type\":\"tv\",\"name\":\"As self\",\"character\":\"Self - Guest\",\"genre_ids\":[18],\"popularity\":800.0}"
    "]}}");
  return b;
}

char *rede_baixar(const char *u, int t) {
  (void)t;
  if (strstr(u, "/person/77?")) return carreiraLonga();
  if (strstr(u, "/person/81?"))
    return strdup("{\"name\":\"Nome TMDB\",\"profile_path\":\"/tmdb.jpg\",\"combined_credits\":{\"cast\":[{\"title\":\"Film\"}]}}");
  if (strstr(u, "/person/7081?")) return NULL;
  if (strstr(u, "/person/78?"))
    return strdup("{\"name\":\"Host\",\"combined_credits\":{\"cast\":["
      "{\"id\":1,\"media_type\":\"tv\",\"name\":\"Late show\",\"genre_ids\":[10767],\"popularity\":900},"
      "{\"id\":2,\"media_type\":\"movie\",\"title\":\"Small film\",\"popularity\":1}]}}");
  // Casa (2026-12-23): a director who also acts a little, and an actor with one direction.
  if (strstr(u, "/person/79?") || strstr(u, "/person/80?")) {
    char *b = malloc(4096);
    sprintf(b, "{\"name\":\"Regista\",\"known_for_department\":\"%s\",\"combined_credits\":{\"cast\":["
      "{\"id\":1,\"media_type\":\"movie\",\"title\":\"Both\",\"character\":\"Jimmie\",\"popularity\":50,\"order\":3},"
      "{\"id\":2,\"media_type\":\"movie\",\"title\":\"Only acted\",\"character\":\"Man\",\"popularity\":10}],\"crew\":["
      "{\"id\":1,\"media_type\":\"movie\",\"title\":\"Both\",\"job\":\"Director\",\"popularity\":50},"
      "{\"id\":1,\"media_type\":\"movie\",\"title\":\"Both\",\"job\":\"Writer\",\"popularity\":50},"
      "{\"id\":3,\"media_type\":\"movie\",\"title\":\"Only directed\",\"job\":\"Director\",\"popularity\":30},"
      "{\"id\":4,\"media_type\":\"movie\",\"title\":\"Produced\",\"job\":\"Producer\",\"popularity\":90}]}}",
      strstr(u, "/person/79?") ? "Directing" : "Acting");
    return b;
  }
  if (cenario) {
    if (strstr(u, "/find/"))
      return cenario == 1 ? NULL : strdup("{\"movie_results\":[{\"id\":42}]}");
    if (strstr(u, "/movie/42/credits"))
      return cenario == 2 ? NULL : strdup("{\"cast\":[{\"id\":8,\"name\":\"Ator B\"}]}");
    if (strstr(u, "/search/person"))
      return strdup("{\"results\":[{\"id\":99,\"name\":\"Ator B\"},{\"id\":8,\"name\":\"ATOR B\"}]}");
    if (strstr(u, "/person/")) {
      perfis++;
      return strdup("{\"name\":\"Ator B\",\"combined_credits\":{\"cast\":[{\"title\":\"Wrong film\"}]}}");
    }
    return NULL;
  }
  if (strstr(u, "/person/7")) {
    pthread_mutex_lock(&portao);
    entrou = 1;
    pthread_cond_signal(&sinal);
    while (!aberto) pthread_cond_wait(&sinal, &portao);
    pthread_mutex_unlock(&portao);
    return strdup("{\"name\":\"Ator A\",\"combined_credits\":{\"cast\":[{\"title\":\"Filme A\"}]}}");
  }
  if (strstr(u, "/search/person") && strstr(u, "Ator+B"))
    return strdup("{\"results\":[{\"id\":8,\"name\":\"Ator B\"}]}");
  if (strstr(u, "/person/8") && !falhar)
    return strdup("{\"name\":\"Ator B\",\"combined_credits\":{\"cast\":[{\"title\":\"Filme B\"}]}}");
  return NULL;
}
char *rede_baixar_com(const char *u, int t, const char *const *c) {
  (void)c; return rede_baixar(u, t);
}
#include "../src/pessoa.c"

static void esperar(void) {
  for (int i = 0; i < 2000; i++) {
    pthread_mutex_lock(&trava);
    int vivo = fioVivo;
    pthread_mutex_unlock(&trava);
    if (!vivo) return;
    usleep(1000);
  }
  assert(!"worker timed out");
}

int main(void) {
  pessoa_pedir(7, "Ator A", "a.jpg");
  pthread_mutex_lock(&portao);
  while (!entrou) pthread_cond_wait(&sinal, &portao);
  pthread_mutex_unlock(&portao);
  pessoa_pedir(9, "Skipped", "skip.jpg");
  pessoa_pedir(0, "Ator B", "b.jpg");
  pthread_mutex_lock(&trava);
  assert(!strcmp(nome, "Ator B"));
  assert(!strcmp(foto, "b.jpg") && nCred == 0);
  pthread_mutex_unlock(&trava);
  pthread_mutex_lock(&portao);
  aberto = 1;
  pthread_cond_signal(&sinal);
  pthread_mutex_unlock(&portao);
  esperar();
  assert(pessoa_pronta() && !strcmp(pessoa_nome(), "Ator B"));
  assert(pessoa_n_creditos() == 1);
  assert(!strcmp(pessoa_credito_titulo(0), "Filme B"));
  assert(!strcmp(pessoa_foto(), "b.jpg"));
  puts("ok #205: latest actor replaces blocked actor and owns filmography");
  pessoa_pedir(0, "Unknown", "unknown.jpg");
  esperar();
  assert(pessoa_falhou() && !pessoa_pronta() && pessoa_n_creditos() == 0);
  falhar = 1;
  pessoa_pedir(8, "Ator B", "b.jpg");
  esperar();
  assert(pessoa_falhou());
  falhar = 0;
  pessoa_pedir(8, "Ator B", "b.jpg");
  esperar();
  assert(!pessoa_falhou() && pessoa_pronta() && pessoa_n_creditos() == 1);
  puts("ok #205: unresolved names and network failures allow retry");
  // Casa (2026-12-27): the photo and the name the page opened with are the ones it keeps, in the size of the sheet from the start.
  pessoa_pedir(81, "Nome Nel Cast", "https://image.tmdb.org/t/p/w185/cast.jpg");
  assert(!strcmp(pessoa_foto(), "https://image.tmdb.org/t/p/w342/cast.jpg"));
  esperar();
  assert(pessoa_pronta() && !strcmp(pessoa_nome(), "Nome Nel Cast"));
  assert(!strcmp(pessoa_foto(), "https://image.tmdb.org/t/p/w342/cast.jpg"));
  assert(!strcmp(pessoa_foto_reserva(), "https://image.tmdb.org/t/p/w342/tmdb.jpg"));
  pessoa_pedir(7081, "", "");
  assert(!pessoa_foto()[0] && !pessoa_foto_reserva()[0]);
  pessoa_pedir(81, "", "");
  esperar();
  assert(!strcmp(pessoa_nome(), "Nome TMDB") && !strcmp(pessoa_foto(), "https://image.tmdb.org/t/p/w342/tmdb.jpg"));
  puts("ok: the actor's photo and name do not change when TMDB answers");
  pessoa_contexto_titulo("tt0000042", "movie");
  for (cenario = 1; cenario <= 2; cenario++) {
    pessoa_pedir(0, "Ator B", "b.jpg");
    esperar();
    assert(pessoa_falhou() && !pessoa_pronta() && pessoa_n_creditos() == 0);
    assert(perfis == 0);
  }
  puts("ok #205: ambiguous missing-ID cast rejected after title lookup or credits failure");
  pessoa_pedir(0, "Ator B", "b.jpg");
  esperar();
  assert(pessoa_pronta() && !pessoa_falhou() && idPedido == 8 && perfis == 1);
  puts("ok #205: title credits confirm cast identity despite ambiguous name search");
  // Casa (2026-12-22): the whole career is read, not the first ones of TMDB's order.
  pessoa_pedir(77, "Ator C", "c.jpg");
  esperar();
  assert(pessoa_pronta() && pessoa_n_creditos() == PES_MAX);
  assert(!strcmp(pessoa_credito_titulo(0), "Famous"));
  assert(!strcmp(pessoa_credito_titulo(1), "Same id, a series"));
  assert(!strcmp(pessoa_credito_titulo(2), "Guest, then a role"));
  assert(!strcmp(pessoa_credito_titulo(3), "The shop"));
  // Casa (2026-12-22): the series' popularity weighs by the episodes of the part.
  assert(!strcmp(pessoa_credito_titulo(4), "The lead") && !strcmp(pessoa_credito_papel(4), "Walter"));
  assert(!strcmp(pessoa_credito_titulo(5), "Four episodes"));
  // Casa (2026-12-22): and a film's by the place in the cast, from the ninth on (110 * 8 / 10 = 88).
  assert(!strcmp(pessoa_credito_titulo(6), "Eighth in the cast"));
  assert(!strcmp(pessoa_credito_titulo(7), "Tenth in the cast"));
  for (int i = 1; i < pessoa_n_creditos(); i++) {
    assert(strcmp(pessoa_credito_titulo(i), "Famous") && strcmp(pessoa_credito_titulo(i), "One episode"));
    assert(strcmp(pessoa_credito_titulo(i), "Late show") && strcmp(pessoa_credito_titulo(i), "As self"));
    // 193 * 8 / 64 = 24.1: after the 8 above and the 32 films from 39.5 to 24.5.
    assert(!strcmp(pessoa_credito_titulo(i), "Cameo") == (i == 40));
    assert(cred[i].tmdb > 0);
  }
  // A guest part is kept, after the real works, when there is room for it.
  pessoa_pedir(78, "Host", "h.jpg");
  esperar();
  assert(pessoa_n_creditos() == 2);
  assert(!strcmp(pessoa_credito_titulo(0), "Small film") && !strcmp(pessoa_credito_titulo(1), "Late show"));
  // Casa (2026-12-23): a director's page lists what they directed or wrote; an actor's page stays as it was.
  pessoa_pedir(79, "Regista", "r.jpg");
  esperar();
  assert(pessoa_n_creditos() == 3);
  assert(!strcmp(pessoa_credito_titulo(0), "Both") && !strcmp(pessoa_credito_papel(0), "Direção e roteiro"));
  assert(!strcmp(pessoa_credito_titulo(1), "Only directed") && !strcmp(pessoa_credito_papel(1), "Na direção"));
  assert(!strcmp(pessoa_credito_titulo(2), "Only acted") && !strcmp(pessoa_credito_papel(2), "Man"));
  pessoa_pedir(80, "Attore", "a.jpg");
  esperar();
  assert(pessoa_n_creditos() == 2 && !strcmp(pessoa_credito_papel(0), "Jimmie"));
  // equipe.c: film credits, series creators, second role on the same card, unknown title.
  { EquipePessoa e;
    equipe_guardar("tt1", "{\"cast\":[{\"id\":5,\"name\":\"Actor\"}],\"crew\":["
      "{\"id\":8,\"name\":\"Writer W\",\"job\":\"Writer\",\"profile_path\":null},{\"id\":7,\"name\":\"Dir D\",\"job\":\"Director\",\"profile_path\":\"/d.jpg\"},"
      "{\"id\":7,\"name\":\"Dir D\",\"job\":\"Screenplay\"},{\"id\":9,\"name\":\"Prod\",\"job\":\"Producer\"}]}", 0);
    assert(equipe_n("tt1") == 2 && equipe_n("tt1:1:3") == 2 && equipe_n("tt2") == 0 && equipe_n(NULL) == 0);
    assert(equipe_pessoa("tt1", 0, &e) && e.tmdb == 7 && !strcmp(equipe_papel(e.papel), "Direção e roteiro"));
    assert(!strcmp(e.foto, "https://image.tmdb.org/t/p/w185/d.jpg"));
    assert(equipe_pessoa("tt1", 1, &e) && e.tmdb == 8 && !e.foto[0] && !strcmp(equipe_papel(e.papel), "No roteiro"));
    assert(!equipe_pessoa("tt1", 2, &e) && !equipe_pessoa("tt1", -1, &e));
    equipe_guardar("tt1", "{\"crew\":[]}", 0);
    assert(equipe_n("tt1") == 2);
    equipe_guardar("tvdb:5", "{\"created_by\":[{\"id\":3,\"name\":\"C\"}],\"name\":\"S\"}", 1);
    assert(equipe_n("tvdb:5") == 1 && equipe_n("tvdb:6") == 0);
    for (int i = 0; i < 40; i++) { char k[16]; sprintf(k, "tt9%d", i); equipe_n("tt1"); equipe_guardar(k, "{\"crew\":[{\"id\":1,\"name\":\"N\",\"job\":\"Director\"}]}", 0); }
    assert(equipe_n("tt1") == 2 && equipe_n("tt90") == 0 && equipe_n("tt939") == 1); }
  puts("ok #205: director page and crew of a title");
  puts("ok #205: long filmography keeps the best known works, once each, guest parts last");
  return 0;
}
