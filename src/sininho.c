// See sininho.h. The bell diffs agenda records against a per-profile
// baseline; the panel is a Netflix-style list (poster, title, "حلقة جديدة" /
// "موسم جديد", S/E, date), newest first, RTL-aware, Cairo via text.c.
#include "sininho.h"
#include "agenda.h"
#include "dados.h"
#include "perfis.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "layout.h"
#include "idioma.h"
#include "rtl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SN_MAX_NOTIF 60
#define SN_MAX_BASE  200
#define SN_JANELA_DIAS 7          // first-seen episodes this fresh still announce
#define SN_RECHECAR_MS (6u * 60u * 60u * 1000u)

typedef struct {
  char imdb[24];
  char titulo[160];
  char poster[2048];
  int  temporada, episodio;       // of the episode that aired (0 = unknown)
  int  novaTemporada;             // 1 = season premiere / new season
  char data[12];                  // ISO air date
  int  lida;
} SnNotif;

typedef struct {
  char imdb[24];
  char dataUlt[12];               // last-aired date already accounted for
  int  temporadas;                // season count already accounted for
} SnBase;

static SnNotif notifs[SN_MAX_NOTIF];
static int nNotifs;
static SnBase bases[SN_MAX_BASE];
static int nBases;
static int carregadoPerfil = -1;
static int aberto, foco;
static float entrada;
static int versaoVista = -1;
static Uint32 ultimaChecagem;
static char pediuAbrir[24];

static const char *arquivo(void) {
  static char nome[64];
  int p = perfis_ativo();
  if (p <= 0) snprintf(nome, sizeof nome, "sininho.txt");
  else snprintf(nome, sizeof nome, "sininho-p%d.txt", p);
  return nome;
}

static void limpo(char *dst, size_t tam, const char *src) {
  size_t i;
  if (!src) src = "";
  for (i = 0; src[i] && i + 1 < tam; i++)
    dst[i] = (src[i] == '\t' || src[i] == '\n' || src[i] == '\r') ? ' ' : src[i];
  dst[i] = 0;
}

static const char *campo(const char *p, char *dst, size_t tam) {
  size_t i = 0;
  if (!tam) return NULL;
  if (!p) { dst[0] = 0; return NULL; }
  while (p[i] && p[i] != '\t' && p[i] != '\n') i++;
  { size_t n = i < tam - 1 ? i : tam - 1;
    memcpy(dst, p, n); dst[n] = 0; }
  return p[i] == '\t' ? p + i + 1 : NULL;
}

// File: "B\timdb\tdataUlt\ttemporadas" baseline lines, then
// "N\timdb\ttitulo\tposter\ttemp\tep\tnovaTemp\tdata\tlida" newest first.
static void gravar(void) {
  size_t cap = (size_t)nBases * 96 + (size_t)nNotifs * 2400 + 64, usado = 0;
  char *txt = malloc(cap);
  int i;
  if (!txt) return;
  txt[0] = 0;
  for (i = 0; i < nBases; i++)
    usado += (size_t)snprintf(txt + usado, cap - usado, "B\t%s\t%s\t%d\n",
                              bases[i].imdb, bases[i].dataUlt, bases[i].temporadas);
  for (i = 0; i < nNotifs; i++) {
    char t[160], po[2048];
    limpo(t, sizeof t, notifs[i].titulo);
    limpo(po, sizeof po, notifs[i].poster);
    usado += (size_t)snprintf(txt + usado, cap - usado,
                              "N\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%d\n",
                              notifs[i].imdb, t, po, notifs[i].temporada,
                              notifs[i].episodio, notifs[i].novaTemporada,
                              notifs[i].data, notifs[i].lida);
  }
  dados_gravar(arquivo(), txt);
  free(txt);
}

static void carregar(void) {
  char *s;
  const char *p;
  nNotifs = 0; nBases = 0;
  s = dados_ler(arquivo());
  if (!s) return;
  p = s;
  while (*p) {
    char tipo[4], n[24];
    const char *q = campo(p, tipo, sizeof tipo);
    if (tipo[0] == 'B' && nBases < SN_MAX_BASE) {
      SnBase *b = &bases[nBases];
      memset(b, 0, sizeof *b);
      q = campo(q, b->imdb, sizeof b->imdb);
      q = campo(q, b->dataUlt, sizeof b->dataUlt);
      q = campo(q, n, sizeof n); b->temporadas = atoi(n);
      if (b->imdb[0]) nBases++;
    } else if (tipo[0] == 'N' && nNotifs < SN_MAX_NOTIF) {
      SnNotif *nt = &notifs[nNotifs];
      memset(nt, 0, sizeof *nt);
      q = campo(q, nt->imdb, sizeof nt->imdb);
      q = campo(q, nt->titulo, sizeof nt->titulo);
      q = campo(q, nt->poster, sizeof nt->poster);
      q = campo(q, n, sizeof n); nt->temporada = atoi(n);
      q = campo(q, n, sizeof n); nt->episodio = atoi(n);
      q = campo(q, n, sizeof n); nt->novaTemporada = atoi(n);
      q = campo(q, nt->data, sizeof nt->data);
      q = campo(q, n, sizeof n); nt->lida = atoi(n);
      if (nt->imdb[0]) nNotifs++;
    }
    (void)q;
    while (*p && *p != '\n') p++;
    if (*p == '\n') p++;
  }
  free(s);
}

static SnBase *baseDe(const char *imdb, int criar) {
  int i;
  for (i = 0; i < nBases; i++)
    if (!strcmp(bases[i].imdb, imdb)) return &bases[i];
  if (!criar || nBases >= SN_MAX_BASE) return NULL;
  memset(&bases[nBases], 0, sizeof bases[nBases]);
  snprintf(bases[nBases].imdb, sizeof bases[nBases].imdb, "%s", imdb);
  return &bases[nBases++];
}

static int jaExiste(const char *imdb, const char *data, int novaTemp) {
  int i;
  for (i = 0; i < nNotifs; i++)
    if (!strcmp(notifs[i].imdb, imdb) && !strcmp(notifs[i].data, data) &&
        notifs[i].novaTemporada == novaTemp)
      return 1;
  return 0;
}

static void anunciar(const AgItem *it, int novaTemp) {
  SnNotif *nt;
  if (jaExiste(it->imdb, it->dataUlt, novaTemp)) return;
  if (nNotifs >= SN_MAX_NOTIF) nNotifs = SN_MAX_NOTIF - 1;   // drop the oldest
  memmove(&notifs[1], &notifs[0], (size_t)nNotifs * sizeof notifs[0]);
  nNotifs++;
  nt = &notifs[0];
  memset(nt, 0, sizeof *nt);
  snprintf(nt->imdb, sizeof nt->imdb, "%s", it->imdb);
  snprintf(nt->titulo, sizeof nt->titulo, "%s", it->titulo);
  snprintf(nt->poster, sizeof nt->poster, "%s", it->poster);
  nt->temporada = it->ultTemporada > 0 ? it->ultTemporada : it->temporadas;
  nt->episodio = it->ultEpisodio;
  nt->novaTemporada = novaTemp;
  snprintf(nt->data, sizeof nt->data, "%s", it->dataUlt);
  nt->lida = 0;
}

// Diff every followed series against its baseline. Main thread; the agenda
// list is rebuilt from catalog+progress+cache (no network here).
static void conferir(void) {
  int i, n, mudou = 0;
  agenda_montar();
  n = agenda_n();
  for (i = 0; i < n; i++) {
    const AgItem *it = agenda_lista(i);
    SnBase *b;
    int primeira, dias;
    if (!it || !it->imdb[0] || !it->dataUlt[0]) continue;
    dias = agenda_dias(it->dataUlt);          // negative = already aired
    if (dias == AG_SEM_DATA || dias > 0) continue;   // future/unknown: not aired yet
    b = baseDe(it->imdb, 0);
    primeira = !b;
    if (primeira) b = baseDe(it->imdb, 1);
    if (!b) continue;
    if (primeira) {
      // Seed silently, except a genuinely fresh episode (last 7 days).
      if (dias >= -SN_JANELA_DIAS)
        anunciar(it, it->ultEpisodio == 1 && it->ultTemporada > 1);
    } else if (strcmp(it->dataUlt, b->dataUlt) > 0) {
      int novaTemp = (it->temporadas > b->temporadas && b->temporadas > 0) ||
                     (it->ultEpisodio == 1 && it->ultTemporada > 1);
      anunciar(it, novaTemp);
    } else if (it->temporadas > b->temporadas && b->temporadas > 0 &&
               dias >= -SN_JANELA_DIAS) {
      anunciar(it, 1);
    }
    if (strcmp(b->dataUlt, it->dataUlt) || b->temporadas != it->temporadas) {
      snprintf(b->dataUlt, sizeof b->dataUlt, "%s", it->dataUlt);
      if (it->temporadas > 0) b->temporadas = it->temporadas;
      mudou = 1;
    }
  }
  if (mudou) gravar();
}

void sininho_iniciar(void) {
  int p = perfis_ativo();
  if (carregadoPerfil != p) {
    carregadoPerfil = p;
    carregar();
    aberto = 0; foco = 0; entrada = 0.0f;
    versaoVista = -1;
  }
  agenda_iniciar();
  agenda_atualizar_seguidas();      // TMDB thread; no key = fallbacks, no crash
  ultimaChecagem = SDL_GetTicks();
}

void sininho_atualizar(float dt, Uint32 agora) {
  (void)dt;
  if (carregadoPerfil != perfis_ativo()) { sininho_iniciar(); return; }
  if (agenda_versao() != versaoVista && !agenda_atualizando()) {
    versaoVista = agenda_versao();
    conferir();
  }
  if (agora - ultimaChecagem > SN_RECHECAR_MS) {
    ultimaChecagem = agora;
    agenda_atualizar_seguidas();
  }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt, aberto ? 220.0f : 150.0f);
}

int sininho_nao_lidas(void) {
  int i, n = 0;
  for (i = 0; i < nNotifs; i++) if (!notifs[i].lida) n++;
  return n;
}

void sininho_abrir(void) {
  if (carregadoPerfil != perfis_ativo()) sininho_iniciar();
  aberto = 1;
  foco = 0;
  conferir();                        // whatever the cache already knows
}

int sininho_aberto(void) { return aberto; }

const char *sininho_pediu_abrir(void) {
  static char copia[24];
  if (!pediuAbrir[0]) return NULL;
  snprintf(copia, sizeof copia, "%s", pediuAbrir);
  pediuAbrir[0] = 0;                 // consumed once
  return copia;
}

static void fechar(void) {
  int i, mudou = 0;
  // Viewing the panel marks what was on screen as read.
  for (i = 0; i < nNotifs; i++)
    if (!notifs[i].lida) { notifs[i].lida = 1; mudou = 1; }
  if (mudou) gravar();
  aberto = 0;
}

void sininho_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_DOWN) { if (foco + 1 < nNotifs) foco++; }
  else if (k == SDLK_UP) { if (foco > 0) foco--; }
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (foco >= 0 && foco < nNotifs) {
      snprintf(pediuAbrir, sizeof pediuAbrir, "%s", notifs[foco].imdb);
      notifs[foco].lida = 1;
      gravar();
    }
    aberto = 0;
  } else if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    fechar();
  }
}

// Netflix panel: dark sheet from the start edge (right in Arabic), poster
// rows, red unread dot, white focus ring.
#define SN_W    760.0f
#define SN_PAD  44.0f
#define SN_LINHA 132.0f
#define SN_POSTER_W 76.0f

void sininho_desenhar(Uint32 agora) {
  float a = anim_suave(entrada), x, y = 0.0f, h = NV_TELA_H;
  int i, visiveis;
  (void)agora;
  if (a <= 0.004f) return;
  x = rtl_ativo() ? NV_TELA_W - SN_W * a : -SN_W * (1.0f - a);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.55f * a);
  gfx_cor((GfxRect){ x, y, SN_W, h }, 0.0f, 0x14 / 255.0f, 0x14 / 255.0f, 0x14 / 255.0f, a);

  { TxtLinha t = txt_linha(TXT_TITULO1, i18n("Notificações"), 255, 255, 255, 255);
    float tx = rtl_ativo() ? x + SN_W - SN_PAD - (float)t.w : x + SN_PAD;
    // Red bar at the start edge, as the Library header.
    gfx_cor((GfxRect){ rtl_ativo() ? x + SN_W - SN_PAD - 56.0f : x + SN_PAD, 52.0f, 56.0f, 6.0f },
            0.5f, 0xe5 / 255.0f, 0x09 / 255.0f, 0x14 / 255.0f, a);
    txt_desenhar_alpha(t, tx, 76.0f, a); }

  if (!nNotifs) {
    TxtLinha t = txt_linha(TXT_BODY, i18n("Nada por aqui ainda"), 179, 179, 179, 255);
    float tx = rtl_ativo() ? x + SN_W - SN_PAD - (float)t.w : x + SN_PAD;
    txt_desenhar_alpha(t, tx, 220.0f, a);
    return;
  }

  visiveis = (int)((h - 210.0f) / SN_LINHA);
  { int ini = foco >= visiveis ? foco - visiveis + 1 : 0;
    for (i = ini; i < nNotifs && i < ini + visiveis; i++) {
      const SnNotif *nt = &notifs[i];
      float ry = 190.0f + (float)(i - ini) * SN_LINHA;
      float px = rtl_ativo() ? x + SN_W - SN_PAD - SN_POSTER_W : x + SN_PAD;
      float txEdge = rtl_ativo() ? px - 24.0f : px + SN_POSTER_W + 24.0f;
      float tw = SN_W - SN_PAD * 2.0f - SN_POSTER_W - 24.0f;
      GLuint tex = nt->poster[0] ? tex_obter_larg(nt->poster, SN_POSTER_W) : 0;
      char linha[160], quando[80];
      if (i == foco)
        gfx_anel((GfxRect){ x + SN_PAD - 14.0f, ry - 10.0f, SN_W - SN_PAD * 2.0f + 28.0f, SN_LINHA - 8.0f },
                 0.08f, 4.0f, 1.0f, 1.0f, 1.0f, a);
      if (tex) {
        gfx_tex_aspect_atual = 1.0f / 1.5f;
        gfx_rect((GfxRect){ px, ry, SN_POSTER_W, SN_POSTER_W * 1.5f },
                 tex, GFX_CARD, 0, 0, 0, 0.08f, 0, 0, 0, a);
      } else {
        gfx_cor((GfxRect){ px, ry, SN_POSTER_W, SN_POSTER_W * 1.5f },
                0.08f, 0.16f, 0.16f, 0.16f, a);
      }
      if (!nt->lida) {
        float dx = rtl_ativo() ? x + SN_PAD : x + SN_W - SN_PAD - 14.0f;
        gfx_cor((GfxRect){ dx, ry + 6.0f, 14.0f, 14.0f }, 0.5f,
                0xe5 / 255.0f, 0x09 / 255.0f, 0x14 / 255.0f, a);
      }
      { TxtLinha t = txt_linha_corta(TXT_HEADLINE, nt->titulo[0] ? nt->titulo : i18n("Série"),
                                     255, 255, 255, 255, tw);
        float tx = rtl_ativo() ? txEdge - (float)t.w : txEdge;
        txt_desenhar_alpha(t, tx, ry + 4.0f, a); }
      if (nt->temporada > 0 && nt->episodio > 0)
        snprintf(linha, sizeof linha, "%s · T%dE%d",
                 i18n(nt->novaTemporada ? "Nova temporada" : "Novo episódio"),
                 nt->temporada, nt->episodio);
      else
        snprintf(linha, sizeof linha, "%s",
                 i18n(nt->novaTemporada ? "Nova temporada" : "Novo episódio"));
      { TxtLinha t = txt_linha_corta(TXT_CAPTION, linha, 229, 9, 20, 255, tw);
        float tx = rtl_ativo() ? txEdge - (float)t.w : txEdge;
        txt_desenhar_alpha(t, tx, ry + 52.0f, a); }
      agenda_quando(nt->data, quando, sizeof quando);
      { TxtLinha t = txt_linha_corta(TXT_CAPTION, quando[0] ? quando : nt->data,
                                     179, 179, 179, 255, tw);
        float tx = rtl_ativo() ? txEdge - (float)t.w : txEdge;
        txt_desenhar_alpha(t, tx, ry + 86.0f, a); }
    } }
}
