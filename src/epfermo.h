// One step per episode, from its skeleton to its final card.
#ifndef NV_EPFERMO_H
#define NV_EPFERMO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SDL.h"
#include "catalogo.h"
#include "chegada.h"
#include "descoberta.h"
#include "layout.h"
#include "revela.h"

// Casa (2026-12-27): owner, video of MasterChef Italia: "why does it load the picture and then change it?". The list reaches the
// catalogue up to four times in three seconds (Cinemeta, the Nuvio sheet, the metadata addon, TMDB) and each time the cards on
// screen changed name, synopsis and photo. A card now stays a skeleton until its season is final (desc_ep_pronto), and what it
// shows then is what it shows for the whole visit: the fields are copied here and the drawing reads the copy. If the best source
// is too slow (EPFERMO_ATTESA_MS) the screen shows what it has and still does not change it: the better text stays in the
// catalogue for the next opening.
// Only what comes from those sources is copied. Watched state, progress and ratings are live, in places of their own.
// Used by the title page and by the player's episode panel, one EpFermi each.
#define EPFERMO_ATTESA_MS 5000u
#define EPFERMO_ORFA_MS    500u   // provisional list and nobody working on it (no network): enough to see whether a request starts

#define EPF_CAMPO(c) char c[sizeof ((CatEp *)0)->c]
typedef struct { int t, e, dia; EPF_CAMPO(nome); EPF_CAMPO(duracao); EPF_CAMPO(data); EPF_CAMPO(sinopse); EPF_CAMPO(thumb); } EpFermo;
#undef EPF_CAMPO
typedef struct {
  EpFermo *v; int n, cap;
  int t[CAT_TEMP_MAX], nt;                  // the seasons already shown
  int sagoma;                               // 1 = the season on screen still waits
  int attende, attesaT; Uint32 attesaDe;
  int entraT; Uint32 entraEm;               // the season that has just left its skeleton: it fades in over it
} EpFermi;

static inline void epfermo_zerar(EpFermi *f) {
  free(f->v);
  memset(f, 0, sizeof *f);
}
static inline int epfermo_tem(const EpFermi *f, int t) {
  for (int i = 0; i < f->nt; i++) if (f->t[i] == t) return 1;
  return 0;
}
// Day of the first showing, on a scale good only for differences; 0 = unknown.
static inline int epfermo_dia(const CatEp *e) {
  int a = 0, m = 0, d = 0;
  return sscanf(e->dataIso, "%4d-%2d-%2d", &a, &m, &d) == 3 ? a * 372 + m * 31 + d : 0;
}
static inline void epfermo_copiar(EpFermo *d, const CatEp *e) {
  snprintf(d->nome, sizeof d->nome, "%s", e->nome);
  snprintf(d->duracao, sizeof d->duracao, "%s", e->duracao);
  snprintf(d->data, sizeof d->data, "%s", e->data);
  snprintf(d->sinopse, sizeof d->sinopse, "%s", e->sinopse);
  snprintf(d->thumb, sizeof d->thumb, "%s", e->thumb);
}
static inline void epfermo_fermare(EpFermi *f, int idx, int t) {
  const int n = cat_n_episodios(idx);
  if (f->nt >= CAT_TEMP_MAX) return;
  f->t[f->nt++] = t;
  for (int i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e || e->temporada != t) continue;
    if (f->n == f->cap) {
      const int cap = f->cap ? f->cap * 2 : 32;
      EpFermo *v = (EpFermo *)realloc(f->v, sizeof *v * (size_t)cap);
      if (!v) return;   // the rest of the season is drawn live, as before
      f->v = v; f->cap = cap;
    }
    f->v[f->n].t = e->temporada; f->v[f->n].e = e->episodio; f->v[f->n].dia = epfermo_dia(e);
    epfermo_copiar(&f->v[f->n++], e);
  }
}
// The episode as this visit shows it: `buf` receives the live one with the frozen fields on top. An episode that joined a season
// already shown is drawn live. NULL stays NULL.
static inline const CatEp *epfermo_mostrato(const EpFermi *f, const CatEp *e, CatEp *buf) {
  if (!e) return NULL;
  for (int i = 0; i < f->n; i++) {
    const EpFermo *d = &f->v[i];
    if (d->t != e->temporada || d->e != e->episodio) continue;
    // The slow list may number the seasons in another way (anime): same number, another episode. Its own text then, or OK would
    // play something else than what the card says. A week apart is not a time zone.
    { const int dia = epfermo_dia(e); if (d->dia && dia && abs(dia - d->dia) > 7) return e; }
    *buf = *e;
    snprintf(buf->nome, sizeof buf->nome, "%s", d->nome);
    snprintf(buf->duracao, sizeof buf->duracao, "%s", d->duracao);
    snprintf(buf->data, sizeof buf->data, "%s", d->data);
    snprintf(buf->sinopse, sizeof buf->sinopse, "%s", d->sinopse);
    snprintf(buf->thumb, sizeof buf->thumb, "%s", d->thumb);
    return buf;
  }
  return e;
}
// Once per frame. `t` = season on screen, -1 when there is no list; `incerta` = the season itself may still change.
static inline void epfermo_passo(EpFermi *f, int idx, int t, int incerta, Uint32 agora) {
  const CatItem *ci = t >= 0 ? cat_item(idx) : NULL;
  Uint32 da;
  int pronto;
  desc_ep_temporada_vista(ci ? t : -1);
  if (!ci || epfermo_tem(f, t)) { f->attende = f->sagoma = 0; return; }
  if (!f->attende || f->attesaT != t) {
    // The history may move the page to another season: that is still the same wait.
    if (!f->attende || !incerta) f->attesaDe = agora;
    f->attende = 1; f->attesaT = t;
  }
  da = agora - f->attesaDe;
  pronto = !incerta && desc_ep_pronto(idx, t) && !(ci->epsParciais && da < EPFERMO_ORFA_MS);
  if (!pronto && da < EPFERMO_ATTESA_MS) { f->sagoma = 1; return; }
  if (f->sagoma) { f->entraT = t; f->entraEm = agora ? agora : 1u; }
  epfermo_fermare(f, idx, t);
  f->sagoma = f->attende = 0;
}
// How much of the card has taken over from its skeleton.
static inline float epfermo_entra(const EpFermi *f, int t, Uint32 agora, int reduzida) {
  if (f->sagoma) return 0.0f;
  if (!f->entraEm || f->entraT != t) return 1.0f;
  return revela_saida(chegada_t(f->entraEm, agora, NV_REVELA_MS, reduzida));
}
#endif
