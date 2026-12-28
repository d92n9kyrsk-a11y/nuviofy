#include "pessoa.h"
#include "descoberta.h"
#include "ajustes.h"
#include "idbase.h"
#include "rede.h"
#include "tmdbtit.h"
#include "js.h"
#include "equipe.h"
#include "idioma.h"
#include "idadefiltro.h"   // Casa (2026-12-27): R81
#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define TMDB "https://api.themoviedb.org/3"

// Named because sorting by popularity needs a temporary variable of the same type, and an
// anonymous struct does not allow declaring another.
typedef struct {
  char t[120], p[80], y[8], po[160], im[16];
  // The combined_credits credit has NO imdb_id, that field only exists in the title's
  // detailed endpoint. Without keeping the TMDB id and the type, there was no way to
  // translate the credit into anything Cinemeta understands, and OK did nothing at all
  // (the `im` was always empty).
  long tmdb;
  char tipo[8];          // "movie" ou "tv"
  double pop;
  int equipe;            // Casa (2026-12-23): EQUIPE_* bits when the credit is direction or writing, 0 for a part
  int ospite;            // Casa (2026-12-22): appears as themselves (talk show, news) or in one or two episodes
} Credito;
static Credito cred[PES_MAX];
static int nCred;

static char nome[80], foto[200], bio[1400], area[24];
static char fotoAlt[sizeof foto];   // Casa (2026-12-27): TMDB's portrait, only for a first photo that fails
static long idPedido;
static unsigned geracao;
typedef struct {
  long id;
  unsigned geracao;
  char nome[80], foto[200], imdb[24], tipo[16];
} Pedido;
static char nomeSemente[80], fotoSemente[200];
static char ctxImdb[24], ctxTipo[16];
static int  pronta, fioVivo, falhou;
static pthread_t fio;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

void pessoa_contexto_titulo(const char *imdb, const char *tipo) {
  pthread_mutex_lock(&trava);
  snprintf(ctxImdb, sizeof ctxImdb, "%s", imdb ? imdb : "");
  snprintf(ctxTipo, sizeof ctxTipo, "%s", tipo ? tipo : "");
  pthread_mutex_unlock(&trava);
}

// Casa (2026-12-22): the part is the person as themselves ("Self", "Self - Guest").
static int papelProprio(const char *papel) {
  static const char *P[] = { "Self", "Himself", "Herself" };
  for (int i = 0; i < 3; i++) {
    size_t n = strlen(P[i]);
    if (strncmp(papel, P[i], n)) continue;
    char f = papel[n] | 32;
    if (!(f >= 'a' && f <= 'z')) return 1;   // "Self - Guest", not "Selfridge"
  }
  return 0;
}

// Casa (2026-12-22): a talk show or news programme, or a part as themselves. TMDB counts these as acting credits and
// daily shows have a huge popularity: with the whole list read, they would push the real films down.
static int creditoOspite(const char *p, const char *fim, const char *papel) {
  char g[160] = "";
  if (papelProprio(papel)) return 1;
  if (!js_bruto(p, fim, "genre_ids", g, sizeof g)) return 0;
  return strstr(g, "10767") || strstr(g, "10763");   // Talk, News
}

static int creditoAntes(const Credito *a, const Credito *b) {
  return a->ospite != b->ospite ? a->ospite < b->ospite : a->pop > b->pop;
}

// Casa (2026-12-22): puts the credit in its place in the sorted list of at most PES_MAX and returns the new count.
// The same work can come twice (two characters, or a series credited again): the bigger part stays, the first one
// when they are equal.
static int guardarCredito(Credito *v, int n, const Credito *novo) {
  Credito copia = *novo, *c = &copia;
  int i, j;
  if (c->tmdb > 0)
    for (i = 0; i < n; i++)
      if (v[i].tmdb == c->tmdb && !strcmp(v[i].tipo, c->tipo)) {
        if (v[i].equipe && c->equipe) {   // Casa (2026-12-23): directed AND written, one card with both
          v[i].equipe = c->equipe |= v[i].equipe;
          snprintf(v[i].p, sizeof v[i].p, "%s", equipe_papel(c->equipe));
          snprintf(c->p, sizeof c->p, "%s", equipe_papel(c->equipe));
        }
        // Direction or writing wins over a part in the same work: it is what this person is known for.
        if (!(c->equipe && !v[i].equipe) && !creditoAntes(c, &v[i])) return n;
        for (n--; i < n; i++) v[i] = v[i + 1];
        break;
      }
  for (i = n; i > 0 && creditoAntes(c, &v[i - 1]); i--) {}
  if (i >= PES_MAX) return n;
  if (n < PES_MAX) n++;
  for (j = n - 1; j > i; j--) v[j] = v[j - 1];
  v[i] = *c;
  return n;
}

static void codificar(const char *s, char *dst, size_t cap) {
  size_t z = 0;
  for (const unsigned char *c = (const unsigned char *)s; *c && z + 4 < cap; c++) {
    if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9'))
      dst[z++] = *c;
    else if (*c == ' ') dst[z++] = '+';
    else { snprintf(dst + z, 4, "%%%02X", *c); z += 3; }
  }
  dst[z] = 0;
}

static char normDobra(unsigned char c) {
  switch (c) {
    case 0xA0: case 0xA1: return 'a'; case 0xA2: return 'a'; case 0xA3: return 'a';
    case 0xA7: return 'c'; case 0xA9: return 'e'; case 0xAA: return 'e';
    case 0xAD: return 'i'; case 0xB3: return 'o'; case 0xB5: return 'o';
    case 0xBA: return 'u'; default: return 0;
  }
}

static void normNome(const char *s, char *dst, size_t tam) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  size_t k = 0;
  while (*p && k + 1 < tam) {
    unsigned char c = *p++;
    char o = 0;
    if (c >= 'A' && c <= 'Z') o = (char)(c + 32);
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o = (char)c;
    else if (c == 0xC3 && *p && (o = normDobra(*p))) p++;
    else if (c >= 0x80) { dst[k++] = (char)c; continue; }
    if (o) dst[k++] = o;
  }
  dst[k] = 0;
}

static int mesmoNome(const char *a, const char *b) {
  char na[64], nb[64];
  if (!a[0] || !b[0]) return 0;
  if (!strcmp(a, b)) return 1;
  normNome(a, na, sizeof na);
  normNome(b, nb, sizeof nb);
  return na[0] && !strcmp(na, nb);
}

// Casa (2026-12-16): opening a person is an explicit OK on a face, not background enrichment, so it uses the
// app's TMDB key even when "TMDB data" is off (the same rule as the artwork fallback, desc_chave_tmdb_reserva).
// Accounts coming from the Nuvio web app often have tmdb_enabled off: every face then answered "try again"
// (Reddit FoldLive4725, 16/12).
static long resolverId(const char *nomeAlvo, const char *imdb, const char *tipo) {
  const char *chave = desc_chave_tmdb_reserva();
  char url[700], enc[300], *corpo = NULL;
  long idPessoa = 0, idTitulo = 0;
  int serie = !strcmp(tipo, "series");
  if (!chave || !chave[0] || !nomeAlvo[0]) return 0;
  if (idbase_e_imdb(imdb)) {
    snprintf(url, sizeof url, "%s/find/%s?api_key=%s&external_source=imdb_id",
             TMDB, imdb, chave);
    corpo = rede_baixar(url, 20);
    if (corpo) {
      const char *p = js_array(corpo, NULL, serie ? "tv_results" : "movie_results");
      if (p) idTitulo = (long)js_num(p, js_fim(p), "id", 0);
      free(corpo);
    }
  }
  if (idTitulo > 0) {
    snprintf(url, sizeof url, "%s/%s/%ld/credits?api_key=%s&language=%s",
             TMDB, serie ? "tv" : "movie", idTitulo, chave, desc_tmdb_idioma());
    corpo = tmdb_baixar(url, 20);
    if (corpo) {
      const char *p = js_array(corpo, NULL, "cast");
      while (p && !idPessoa) {
        const char *f = js_fim(p);
        char nome[96] = "";
        js_texto(p, f, "name", nome, sizeof nome);
        if (mesmoNome(nome, nomeAlvo)) idPessoa = (long)js_num(p, f, "id", 0);
        p = js_prox(f);
      }
      free(corpo);
    }
  }
  if (!idPessoa) {
    codificar(nomeAlvo, enc, sizeof enc);
    snprintf(url, sizeof url, "%s/search/person?api_key=%s&language=%s&query=%s",
             TMDB, chave, desc_tmdb_idioma(), enc);
    corpo = tmdb_baixar(url, 20);
    if (corpo) {
      const char *r = js_array(corpo, NULL, "results");
      int correspondencias = 0;
      while (r) {
        const char *fr = js_fim(r);
        char nome[96] = "";
        js_texto(r, fr, "name", nome, sizeof nome);
        if (mesmoNome(nome, nomeAlvo)) {
          if (++correspondencias > 1) { idPessoa = 0; break; }
          idPessoa = (long)js_num(r, fr, "id", 0);
        }
        r = js_prox(fr);
      }
      free(corpo);
    }
  }
  return idPessoa;
}

// known_for_department comes in English from TMDB even with language=pt-BR.
static const char *traduzArea(const char *s) {
  if (!strcmp(s, "Acting"))    return "Atua\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Directing")) return "Dire\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Writing"))   return "Roteiro";
  if (!strcmp(s, "Production"))return "Produ\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Sound"))     return "Som";
  if (!strcmp(s, "Camera"))    return "Fotografia";
  return s;
}

static void buscarPedido(const Pedido *pedido) {
  char url[400], *corpo;
  long id = pedido->id;
  const char *chave = desc_chave_tmdb_reserva();   // Casa (2026-12-16): see resolverId

  if (!chave || !chave[0]) return;
  if (id <= 0)
    id = resolverId(pedido->nome, pedido->imdb, pedido->tipo);
  if (id <= 0) return;
  pthread_mutex_lock(&trava);
  int atual = pedido->geracao == geracao;
  pthread_mutex_unlock(&trava);
  if (!atual) return;

  // The SAME request as the web (castDetailScreen.js:204): the profile and the combined
  // credits in a single call. Separate, it would be two requests to draw one screen, and
  // the second only makes sense if the first worked.
  snprintf(url, sizeof url,
           "%s/person/%ld?api_key=%s&language=%s"
           "&append_to_response=combined_credits", TMDB, id, chave, desc_tmdb_idioma());
  corpo = tmdb_baixar(url, 20);
  if (!corpo) return;

  {
    char n[80] = "", f[160] = "", b[1400] = "", a[24] = "";
    Credito ach[PES_MAX];
    int k = 0;

    js_texto(corpo, NULL, "name", n, sizeof n);
    js_texto(corpo, NULL, "biography", b, sizeof b);
    js_texto(corpo, NULL, "known_for_department", a, sizeof a);
    { char caminho[128] = "";
      if (js_texto(corpo, NULL, "profile_path", caminho, sizeof caminho) &&
          caminho[0] == '/')
        snprintf(f, sizeof f, "https://image.tmdb.org/t/p/w342%s", caminho); }

    // `combined_credits.cast`, the array comes after the key, and js_array finds the first
    // "cast" in the document. The root object has no other "cast", so it is this one.
    //
    // Casa (2026-12-22): EVERY credit is read and the best PES_MAX stay, by popularity as the web does
    // (`right.popularity - left.popularity`). The loop used to stop at the first 24 of TMDB's own order and sort only
    // those, so an actor with a long career lost well-known films. guardarCredito keeps the list sorted.
    //
    // Casa (2026-12-23): the Title page now opens directors and writers too (equipe.h). For whoever TMDB does not know
    // as an actor, the works directed or written come from `crew`; an actor's page stays as it was.
    { int lista, listas = a[0] && strcmp(a, "Acting") ? 2 : 1;
      for (lista = 0; lista < listas; lista++)
      for (const char *p = js_array(corpo, NULL, lista ? "crew" : "cast"); p; ) {
        const char *fim = js_fim(p);
        Credito c;
        char data[16] = "", caminho[128] = "";
        if (!fim) break;
        memset(&c, 0, sizeof c);
        if (lista) {
          char job[48] = "";
          js_texto(p, fim, "job", job, sizeof job);
          c.equipe = equipe_papel_do_trabalho(job);
          if (!c.equipe) { p = js_prox(fim); continue; }
        }
        // Film has "title"/"release_date"; series has "name"/"first_air_date".
        if (!js_texto(p, fim, "title", c.t, sizeof c.t))
          js_texto(p, fim, "name", c.t, sizeof c.t);
        if (lista) snprintf(c.p, sizeof c.p, "%s", equipe_papel(c.equipe));
        else js_texto(p, fim, "character", c.p, sizeof c.p);
        if (!js_texto(p, fim, "release_date", data, sizeof data))
          js_texto(p, fim, "first_air_date", data, sizeof data);
        if (strlen(data) >= 4) { memcpy(c.y, data, 4); c.y[4] = 0; }
        if (js_texto(p, fim, "poster_path", caminho, sizeof caminho) &&
            caminho[0] == '/')
          snprintf(c.po, sizeof c.po, "https://image.tmdb.org/t/p/w342%s", caminho);
        js_texto(p, fim, "imdb_id", c.im, sizeof c.im);
        c.tmdb = (long)js_num(p, fim, "id", 0.0);
        js_texto(p, fim, "media_type", c.tipo, sizeof c.tipo);
        c.pop = js_num(p, fim, "popularity", 0.0);
        c.ospite = creditoOspite(p, fim, c.p);
        // Casa (2026-12-22): TMDB's popularity is the SERIES', not the part's. One episode of That '70s Show put it
        // before the actor's films, and one of The Simpsons before Breaking Bad. One or two episodes count as a guest
        // part; from there the popularity grows with the episodes and is whole at eight, a short season.
        if (!strcmp(c.tipo, "tv")) {
          int eps = (int)js_num(p, fim, "episode_count", 0.0);
          if (eps > 0 && eps <= 2) c.ospite = 1;
          if (eps > 0 && eps < 8) c.pop *= eps / 8.0;
        } else {
          // Casa (2026-12-22): the same for films, by the place in the cast. The first eight count in full, then the
          // popularity goes down with the place: the voice of one creature in Star Wars (64th) and of a detective on
          // TV in Knives Out (24th) came before the films Joseph Gordon-Levitt leads. Without "order" nothing changes.
          int posto = (int)js_num(p, fim, "order", 0.0);
          if (posto >= 8) c.pop *= 8.0 / (posto + 1);
        }
        if (c.t[0]) k = guardarCredito(ach, k, &c);
        p = js_prox(fim);
      } }

    pthread_mutex_lock(&trava);
    if (pedido->geracao == geracao && n[0]) {
      idPedido = id;
      int i;
      // Casa (2026-12-27): the page is fixed from its first frame, so the name and the photo it opened with stay. TMDB's only fill
      // what was missing; its photo is kept aside for a first one that does not load.
      if (!nome[0]) snprintf(nome, sizeof nome, "%s", n);
      if (!foto[0]) snprintf(foto, sizeof foto, "%s", f);
      else snprintf(fotoAlt, sizeof fotoAlt, "%s", f);
      snprintf(bio,  sizeof bio,  "%s", b);
      snprintf(area, sizeof area, "%s", a[0] ? traduzArea(a) : "");
      for (i = 0; i < k; i++) {
        snprintf(cred[i].t, sizeof cred[i].t, "%s", ach[i].t);
        snprintf(cred[i].p,  sizeof cred[i].p,  "%s", ach[i].p);
        snprintf(cred[i].y,    sizeof cred[i].y,    "%s", ach[i].y);
        snprintf(cred[i].po, sizeof cred[i].po, "%s", ach[i].po);
        snprintf(cred[i].im,   sizeof cred[i].im,   "%s", ach[i].im);
        cred[i].tmdb = ach[i].tmdb;
        snprintf(cred[i].tipo, sizeof cred[i].tipo, "%s", ach[i].tipo);
        cred[i].equipe = ach[i].equipe;
      }
      nCred = k;
      pronta = 1;
    }
    pthread_mutex_unlock(&trava);
    printf("[pessoa] %ld %s -> %d creditos\n", id, n, k); fflush(stdout);
  }
  free(corpo);
}

static void *buscar(void *arg) {
  (void)arg;
  pthread_mutex_lock(&trava);
  for (;;) {
    Pedido pedido = { .id = idPedido, .geracao = geracao };
    snprintf(pedido.nome, sizeof pedido.nome, "%s", nomeSemente);
    snprintf(pedido.foto, sizeof pedido.foto, "%s", fotoSemente);
    snprintf(pedido.imdb, sizeof pedido.imdb, "%s", ctxImdb);
    snprintf(pedido.tipo, sizeof pedido.tipo, "%s", ctxTipo);
    pthread_mutex_unlock(&trava);
    buscarPedido(&pedido);
    pthread_mutex_lock(&trava);
    if (pedido.geracao != geracao) continue;
    falhou = !pronta;
    fioVivo = 0;
    pthread_mutex_unlock(&trava);
    return NULL;
  }
}

// Casa (2026-12-27): "why does it load the picture and then change it?" The cast row knows the portrait in a small TMDB size and
// the sheet answered with the same portrait in w342, so the photo was drawn twice, the second time after the network. The size
// the sheet wants is asked for from the start. Addresses that are not TMDB's are left alone.
static void fotoDaFicha(char *o, size_t n, const char *url) {
  const char *t = url ? strstr(url, "image.tmdb.org/t/p/") : NULL;
  const char *nomeArq = t ? strchr(t + 19, '/') : NULL;
  if (nomeArq) snprintf(o, n, "https://image.tmdb.org/t/p/w342%s", nomeArq);
  else snprintf(o, n, "%s", url ? url : "");
}

void pessoa_pedir(long tmdbId, const char *nomeConhecido, const char *fotoConhecida) {
  if (tmdbId <= 0 && !(nomeConhecido && nomeConhecido[0])) return;
  pthread_mutex_lock(&trava);
  if (tmdbId > 0 && idPedido == tmdbId && pronta) { pthread_mutex_unlock(&trava); return; }
  geracao++;
  idPedido = tmdbId;
  nCred = 0; pronta = 0; falhou = 0; bio[0] = 0; area[0] = 0;
  // The name and the photo that the cast already had come in at once, so the screen opens
  // with content instead of empty while the network answers.
  snprintf(nomeSemente, sizeof nomeSemente, "%s", nomeConhecido ? nomeConhecido : "");
  fotoDaFicha(fotoSemente, sizeof fotoSemente, fotoConhecida);
  fotoAlt[0] = 0;
  snprintf(nome, sizeof nome, "%s", nomeSemente);
  snprintf(foto, sizeof foto, "%s", fotoSemente);
  // One worker drains the latest selection; older results cannot publish.
  if (!fioVivo) {
    fioVivo = 1;
    if (pthread_create(&fio, NULL, buscar, NULL) != 0) {
      fioVivo = 0;
      falhou = 1;
    } else pthread_detach(fio);
  }
  pthread_mutex_unlock(&trava);
}

int pessoa_falhou(void) {
  pthread_mutex_lock(&trava);
  int erro = falhou;
  pthread_mutex_unlock(&trava);
  return erro;
}
int  pessoa_pronta(void)     { return pronta; }
const char *pessoa_nome(void){ return nome; }
const char *pessoa_foto(void){ return foto; }
// Casa (2026-12-21): read under the lock, the worker resolves a name-only request into an id.
long pessoa_tmdb_atual(void) { long v; pthread_mutex_lock(&trava); v = idPedido; pthread_mutex_unlock(&trava); return v; }
const char *pessoa_foto_reserva(void) { return fotoAlt; }
const char *pessoa_bio(void) { return bio; }
const char *pessoa_area(void){ return area; }

// Casa (2026-12-27): R81: in a kids profile only the titles it may see. The map is made when the count is asked for, which every
// screen does before it reads one.
static int credMapa[PES_MAX], credMapaN;
static int credDe(int i) {
  if (nv_idade_ativa()) return i >= 0 && i < credMapaN && credMapa[i] < nCred ? credMapa[i] : -1;
  return i >= 0 && i < nCred ? i : -1;
}
int pessoa_n_creditos(void) {
  int i, k = 0;
  char id[32];
  if (!nv_idade_ativa()) return nCred;
  for (i = 0; i < nCred && i < PES_MAX; i++) {
    if (cred[i].im[0]) snprintf(id, sizeof id, "%s", cred[i].im);
    else snprintf(id, sizeof id, "tmdb:%ld", cred[i].tmdb);
    if (!nv_idade_oculta_id(id, strcmp(cred[i].tipo, "movie") != 0)) credMapa[k++] = i;
  }
  return credMapaN = k;
}
const char *pessoa_credito_titulo(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].t : "";
}
const char *pessoa_credito_papel(int i) {
  if ((i = credDe(i)) < 0) return "";
  return cred[i].equipe ? i18n(cred[i].p) : cred[i].p;   // Casa (2026-12-23): a role is an interface key, a character is not
}
const char *pessoa_credito_ano(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].y : "";
}
const char *pessoa_credito_poster(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].po : "";
}
const char *pessoa_credito_imdb(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].im : "";
}
long pessoa_credito_tmdb(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].tmdb : 0;
}
const char *pessoa_credito_tipo(int i) {
  return (i = credDe(i)) >= 0 ? cred[i].tipo : "";
}
