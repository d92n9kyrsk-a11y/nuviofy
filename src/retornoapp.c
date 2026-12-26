// Casa (2026-12-22): return from another app, see retornoapp.h.
#include "retornoapp.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef NV_RETORNO_TESTE
#include "dados.h"
#include "perfis.h"
#endif

static int imdbValido(const char *s) {
  size_t n;
  if (!s || s[0] != 't' || s[1] != 't') return 0;
  for (n = 2; s[n]; n++) if (!isdigit((unsigned char)s[n])) return 0;
  return n >= 4 && n < 24;
}

int retorno_formatar(char *buf, unsigned tam, const RetornoApp *r) {
  char serv[48];
  size_t i, j = 0;
  int n;
  if (!buf || !tam || !r || !imdbValido(r->imdb) || r->perfil < 1) return 0;
  // The service name is the last field and is read to the end of the line: no line breaks in it.
  for (i = 0; r->servico[i] && j + 1 < sizeof serv; i++) {
    unsigned char c = (unsigned char)r->servico[i];
    serv[j++] = (c < 32) ? ' ' : (char)c;
  }
  serv[j] = 0;
  n = snprintf(buf, tam, "1 %ld %d %d %s %s\n", r->quando, r->perfil, r->serie ? 1 : 0, r->imdb,
               j ? serv : "-");
  return n > 0 && (unsigned)n < tam;
}

int retorno_ler_linha(const char *txt, long agora, RetornoApp *out) {
  RetornoApp r;
  int versao = 0, usado = 0;
  memset(&r, 0, sizeof r);
  if (out) memset(out, 0, sizeof *out);
  if (!txt || !out) return 0;
  if (sscanf(txt, "%d %ld %d %d %23s %n", &versao, &r.quando, &r.perfil, &r.serie, r.imdb, &usado) < 5)
    return 0;
  if (versao != 1 || r.perfil < 1 || (r.serie != 0 && r.serie != 1) || !imdbValido(r.imdb)) return 0;
  // A clock that went backwards (or a mark from the future) does not count as recent.
  if (r.quando <= 0 || agora < r.quando || agora - r.quando > RETORNO_VALIDADE_S) return 0;
  if (usado > 0) {
    size_t i = 0;
    const char *s = txt + usado;
    while (s[i] && s[i] != '\n' && s[i] != '\r' && i + 1 < sizeof r.servico) { r.servico[i] = s[i]; i++; }
    r.servico[i] = 0;
  }
  *out = r;
  return 1;
}

#ifndef NV_RETORNO_TESTE
static RetornoTitulo fonteTitulo;
static RetornoApp pendente;
static int temPendente;

void retorno_registrar(RetornoTitulo fn) { fonteTitulo = fn; }

void retorno_marcar(const char *servico, const char *imdb) {
  RetornoApp r;
  char linha[160], tela[24];
  int telaSerie = 0, temTela;
  memset(&r, 0, sizeof r);
  temTela = fonteTitulo && fonteTitulo(tela, sizeof tela, &telaSerie);
  if (imdb && imdb[0]) {
    snprintf(r.imdb, sizeof r.imdb, "%.*s", (int)strcspn(imdb, ":"), imdb);
    // The type comes from the page when it is the same title; an episode id says series by itself.
    r.serie = (temTela && !strcmp(tela, r.imdb)) ? telaSerie : strchr(imdb, ':') != NULL;
  } else if (temTela) {
    snprintf(r.imdb, sizeof r.imdb, "%s", tela);
    r.serie = telaSerie;
  } else return;
  r.quando = (long)time(NULL);
  r.perfil = perfis_ativo();
  if (servico) snprintf(r.servico, sizeof r.servico, "%s", servico);
  if (!retorno_formatar(linha, sizeof linha, &r)) return;
  // Synchronous: Android may kill the process a few seconds after the other app comes up.
  if (dados_gravar(RETORNO_ARQ, linha)) {
    printf("[retorno] mark written before opening %s: %s %s, profile %d\n",
           r.servico[0] ? r.servico : "another app", r.serie ? "series" : "movie", r.imdb, r.perfil);
    fflush(stdout);
  }
}

void retorno_arranque(void) {
  char *v = dados_ler(RETORNO_ARQ);
  if (!v) return;
  dados_apagar(RETORNO_ARQ);   // once only, whatever happens next
  temPendente = retorno_ler_linha(v, (long)time(NULL), &pendente);
  printf("[retorno] mark from the previous session: %s\n",
         temPendente ? "the process was killed while another app was open, the title page will reopen"
                     : "too old or invalid, ignored");
  fflush(stdout);
  free(v);
}

void retorno_voltou(void) {
  char *v = dados_ler(RETORNO_ARQ);
  if (!v) return;
  free(v);
  dados_apagar(RETORNO_ARQ);
  printf("[retorno] back from the other app with the process alive: mark erased\n");
  fflush(stdout);
}

int retorno_pegar(int perfilAtivo, DeepLink *out) {
  if (!temPendente || !out) return 0;
  temPendente = 0;
  if (perfilAtivo != pendente.perfil) {
    printf("[retorno] mark of profile %d, profile %d chosen: not reopened\n", pendente.perfil, perfilAtivo);
    fflush(stdout);
    return 0;
  }
  memset(out, 0, sizeof *out);
  out->tipo = DL_TITULO;
  out->serie = pendente.serie;
  snprintf(out->imdb, sizeof out->imdb, "%s", pendente.imdb);
  printf("[retorno] reopening %s after %s\n", pendente.imdb, pendente.servico[0] && strcmp(pendente.servico, "-") ? pendente.servico : "another app");
  fflush(stdout);
  return 1;
}
#endif
