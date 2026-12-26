// Casa (2026-12-23): see equipe.h.
#include "equipe.h"
#include "js.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define EQUIPE_TITULOS 16

typedef struct { char id[40]; int n; unsigned uso; EquipePessoa p[EQUIPE_MAX]; } Titulo;
static Titulo tab[EQUIPE_TITULOS];
static unsigned relogio;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// "tt123:2:5" is the same title as "tt123"; "tvdb:383203" is an id of its own and stays whole.
static void chave(const char *id, char *dst, size_t n) {
  size_t k = !id ? 0 : !strncmp(id, "tt", 2) ? strcspn(id, ":") : strlen(id);
  if (k >= n) k = 0;
  if (k) memcpy(dst, id, k);
  dst[k] = 0;
}

static Titulo *achar(const char *k) {
  int i;
  if (!k[0]) return NULL;
  for (i = 0; i < EQUIPE_TITULOS; i++)
    if (!strcmp(tab[i].id, k)) return &tab[i];
  return NULL;
}

int equipe_papel_do_trabalho(const char *job) {
  if (!strcmp(job, "Director")) return EQUIPE_DIRECAO;
  if (!strcmp(job, "Screenplay") || !strcmp(job, "Writer") || !strcmp(job, "Story")) return EQUIPE_ROTEIRO;
  if (!strcmp(job, "Creator")) return EQUIPE_CRIACAO;
  return 0;
}

// One pass over the array, taking only the people of `papel`. Who is already in gets the second role on the same card.
static int juntar(EquipePessoa *v, int n, const char *json, const char *vetor, int papel) {
  const char *p, *f;
  for (p = js_array(json, NULL, vetor); p; p = js_prox(f)) {
    char job[48] = "", caminho[128] = "";
    EquipePessoa e;
    int i;
    f = js_fim(p);
    if (!f) break;
    if (papel != EQUIPE_CRIACAO) {
      js_texto(p, f, "job", job, sizeof job);
      if (equipe_papel_do_trabalho(job) != papel) continue;
    }
    memset(&e, 0, sizeof e);
    e.papel = papel;
    e.tmdb = (long)js_num(p, f, "id", 0.0);
    js_texto(p, f, "name", e.nome, sizeof e.nome);
    if (e.tmdb <= 0 || !e.nome[0]) continue;
    if (js_texto(p, f, "profile_path", caminho, sizeof caminho) && caminho[0] == '/')
      snprintf(e.foto, sizeof e.foto, "https://image.tmdb.org/t/p/w185%s", caminho);
    for (i = 0; i < n && v[i].tmdb != e.tmdb; i++) {}
    if (i < n) v[i].papel |= papel;
    else if (n < EQUIPE_MAX) v[n++] = e;
  }
  return n;
}

void equipe_guardar(const char *id, const char *json, int serie) {
  char k[40];
  EquipePessoa v[EQUIPE_MAX];
  int n = 0, i, vaga = 0;
  Titulo *t;
  chave(id, k, sizeof k);
  if (!k[0] || !json) return;
  if (serie) n = juntar(v, n, json, "created_by", EQUIPE_CRIACAO);
  else {
    n = juntar(v, n, json, "crew", EQUIPE_DIRECAO);
    n = juntar(v, n, json, "crew", EQUIPE_ROTEIRO);
  }
  if (!n) return;
  pthread_mutex_lock(&trava);
  t = achar(k);
  if (!t) {
    for (i = 1; i < EQUIPE_TITULOS; i++) if (tab[i].uso < tab[vaga].uso) vaga = i;
    t = &tab[vaga];
    snprintf(t->id, sizeof t->id, "%s", k);
  }
  memcpy(t->p, v, sizeof v[0] * (size_t)n);
  t->n = n;
  t->uso = ++relogio;
  pthread_mutex_unlock(&trava);
}

int equipe_n(const char *id) {
  char k[40];
  Titulo *t;
  int n = 0;
  chave(id, k, sizeof k);
  pthread_mutex_lock(&trava);
  t = achar(k);
  if (t) { n = t->n; t->uso = ++relogio; }   // the title on screen is never the one dropped
  pthread_mutex_unlock(&trava);
  return n;
}

int equipe_pessoa(const char *id, int i, EquipePessoa *out) {
  char k[40];
  Titulo *t;
  int ok = 0;
  chave(id, k, sizeof k);
  pthread_mutex_lock(&trava);
  t = achar(k);
  if (t && out && i >= 0 && i < t->n) { *out = t->p[i]; ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

const char *equipe_papel(int papel) {
  if ((papel & EQUIPE_DIRECAO) && (papel & EQUIPE_ROTEIRO)) return "Direção e roteiro";
  if (papel & EQUIPE_DIRECAO) return "Na direção";
  if (papel & EQUIPE_ROTEIRO) return "No roteiro";
  if (papel & EQUIPE_CRIACAO) return "Na criação";
  return "";
}
