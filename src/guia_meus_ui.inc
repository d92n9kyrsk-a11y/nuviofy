// Casa (2026-12-24): MY GROUPS (R69), the card and the keyboard. The way in is the last item of the channel's options (held
// OK on a channel): the list of groups, with a tick on those that hold the channel, then "New group". OK puts in or takes
// out, RIGHT on a group opens rename and delete. See guia_meus.inc for the data.
#include "sistexto.h"
#define GM_TECLAS "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -+&!."
static int gmGrupo, gmCheio, gmTecla;   // group being edited; group full; keyboard: 1 new, 2 rename
static Uint32 gmOkEm;                              // held OK repeats: the press that opened the card must not act on it
static GFav gmAlvo;                                // the channel, by key: the list may be published again under the keyboard

static void materialPainelGuia(GfxRect p, float raioPx, float a);
// The guide left the screen: the keyboard is shared, so it must not stay open taking the keys of the other screens.
// BACK is the only way to close it from outside, and it goes to the system keyboard first if that one is on.
static void gmFechar(void) {
  SDL_Event e;
  if (!gmTecla) return;
  gmTecla = 0;
  if (teclado_aberto()) {
    st_fechar(ST_TECLADO);
    memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE;
    teclado_evento(&e);
  }
  (void)teclado_resultado();   // nobody is left to read the answer
  teclado_esquecer();
}
static int gmModo(void) { return fopAberto && (fopModo == FOP_MEUS || fopModo == FOP_MEU); }
static int gmLinhas(void) { return fopModo == FOP_MEU ? 2 : gmQ + (gmQ < GM_MAX); }
static void gmListaAbrir(int foco) {
  fopAberto = 1; fopModo = FOP_MEUS; fopFoco = foco;
  gmCheio = 0; gmOkEm = SDL_GetTicks();
}

// Applies a change keeping the focus on the row it was on: a group that appears or goes away shifts the rows below it.
static void gmRefazer(int saiu) {
  int tinha = focoLin >= 0 && focoLin < nLinhas(), linha = tinha ? linhaCatDe(focoLin) : 0, l;
  if (saiu >= 0 && linha <= -2) {
    if (linha == -2 - saiu) tinha = 0;
    else if (-2 - linha > saiu) linha++;
  }
  gmGravar();
  vistaMontar();
  for (l = 0; tinha && l < nLinhas(); l++) if (linhaCatDe(l) == linha) { focoLin = l; break; }
  focoValido();
}
static int gmPor(int g, const char *chave, const char *id) {
  if (gmGuardar(g, chave, id)) return 1;
  gmCheio = 1;
  return 0;
}
static void gmAlternar(int g, const GCanal *c) {
  int i = gmAchar(g, c);
  if (i >= 0) { memmove(&gmIt[i], &gmIt[i + 1], (size_t)(gmNIt - i - 1) * sizeof *gmIt); gmNIt--; }
  else if (!gmPor(g, chaveDo(c), c->id)) return;
  gmRefazer(-1);
}
static void gmExcluir(int g) {
  int i, w = 0;
  for (i = 0; i < gmNIt; i++) {
    if (gmIt[i].g == g) continue;
    gmIt[w] = gmIt[i];
    if (gmIt[w].g > g) gmIt[w].g--;
    w++;
  }
  gmNIt = w;
  memmove(&gmNome[g], &gmNome[g + 1], (size_t)(gmQ - g - 1) * sizeof gmNome[0]);
  gmQ--;
  gmRefazer(g);
}

static void gmExcluirSim(int g) {
  if (g < 0 || g >= gmQ || !fopAberto || fopModo != FOP_MEU) return;
  gmExcluir(g);
  gmListaAbrir(g < gmQ ? g : gmQ ? gmQ - 1 : 0);
}
static void gmTeclado(int qual) {
  gmTecla = qual;
  snprintf(gmAlvo.chave, sizeof gmAlvo.chave, "%s", chaveDo(fopCanal));
  snprintf(gmAlvo.id, sizeof gmAlvo.id, "%s", fopCanal->id);
  fopAberto = 0;
  teclado_abrir_com("Nome do grupo", "Por exemplo: Esportes de domingo", 30, GM_TECLAS, qual == 2 ? gmNome[gmGrupo] : NULL);
  teclado_aceitar_utf8(1);
}
// The keyboard closed: takes the name, then goes back to the card, where the tick shows what happened.
static void gmNomePronto(const char *t) {
  char nome[GM_NOME];
  size_t n;
  int g, novo = gmTecla == 1;
  while (*t == ' ') t++;
  for (n = 0; t[n] && n + 1 < sizeof nome; n++) nome[n] = (unsigned char)t[n] < 32 ? ' ' : t[n];
  while (n && ((unsigned char)t[n] & 0xC0) == 0x80) n--;   // never half a character
  while (n && nome[n - 1] == ' ') n--;
  nome[n] = 0;
  if (!n) return;
  for (g = 0; g < gmQ && strcmp(gmNome[g], nome); g++) {}
  if (novo) {
    if (g == gmQ) {
      if (gmQ >= GM_MAX) return;
      snprintf(gmNome[gmQ++], sizeof gmNome[0], "%s", nome);
    }
    gmGrupo = g;
    { int i;   // the name of a group that is already there adds the channel to it
      for (i = 0; i < gmNIt; i++)
        if (gmIt[i].g == g && !strcmp(gmIt[i].f.id, gmAlvo.id) && !strcmp(gmIt[i].f.chave, gmAlvo.chave)) break;
      if (i == gmNIt) gmPor(g, gmAlvo.chave, gmAlvo.id); }
  } else if (g == gmQ && gmGrupo < gmQ) snprintf(gmNome[gmGrupo], sizeof gmNome[0], "%s", nome);
  gmRefazer(-1);
}
static void gmAtualizar(float dt, Uint32 agora) {
  int r, i, cheio;
  if (!gmTecla) return;
  teclado_atualizar(dt, agora);
  r = teclado_resultado();
  if (r == TECLADO_NADA) return;
  if (r == TECLADO_PRONTO) gmNomePronto(teclado_texto());
  gmTecla = 0;
  for (i = 0; i < nCanais; i++)
    if (!strcmp(canais[i].id, gmAlvo.id) && !strcmp(chaveDo(&canais[i]), gmAlvo.chave)) {
      cheio = gmCheio;
      fopCanal = &canais[i];
      gmListaAbrir(gmGrupo <= gmQ ? gmGrupo : 0);
      gmCheio = cheio;
      return;
    }
}

// 1 = the event belonged to the keyboard or to the card.
static int gmEvento(const SDL_Event *e) {
  SDL_Keycode k;
  Uint32 agora = SDL_GetTicks();
  if (gmTecla) { teclado_evento(e); return 1; }
  if (!gmModo() || !fopCanal || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  dirSeg = 0;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK || (k == SDLK_LEFT && fopModo == FOP_MEU)) {
    if (e->key.repeat) return 1;
    if (fopModo == FOP_MEU) gmListaAbrir(gmGrupo);
    else fopAberto = 0;
    return 1;
  }
  if (k == SDLK_UP || k == SDLK_DOWN) {
    int f = fopFoco + (k == SDLK_DOWN ? 1 : -1);
    if (f >= 0 && f < gmLinhas()) { fopFoco = f; gmCheio = 0; }
    return 1;
  }
  if (k == SDLK_RIGHT && fopModo == FOP_MEUS && fopFoco < gmQ && !e->key.repeat) {
    gmGrupo = fopFoco; fopModo = FOP_MEU; fopFoco = 0; gmCheio = 0; gmOkEm = agora;
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    int rep = e->key.repeat || agora - gmOkEm < 350u;
    gmOkEm = agora;
    if (rep) return 1;
    if (fopModo == FOP_MEUS) {
      if (fopFoco < gmQ) gmAlternar(fopFoco, fopCanal);
      else { gmGrupo = gmQ; gmTeclado(1); }
    } else if (fopFoco == 0) gmTeclado(2);
    else {   // Casa (2026-12-27): the one confirmation window instead of a second OK
      char p[200];
      snprintf(p, sizeof p, i18n("Remover %s?"), gmNome[gmGrupo]);
      confirma_abrir("Guia", p, "O grupo sai da lista. Os canais continuam no Guia.", "Remover", gmExcluirSim, gmGrupo);
    }
  }
  return 1;
}

static void gmDesenhar(float a, float x, float y) {
  int k, n = gmLinhas(), tf = plrui_linha_foco_tinta(), lista = fopModo == FOP_MEUS;
  // The height is always that of the list, so the card does not change size on the way to rename and back.
  // With few groups it is that of the channel's options (3 rows), where it comes from.
  GfxRect c = { x, y, 760.0f, fmaxf(234.0f, 104.0f + (float)(gmQ + (gmQ < GM_MAX)) * 58.0f) };
  const char *apoio = !lista ? "" : gmCheio ? i18n("Este grupo já está cheio.") :
                      fopFoco < gmQ ? i18n("OK coloca ou tira o canal  \xc2\xb7  Direita: renomear ou excluir") : "";
  if (c.y + c.h > NV_TELA_H - 40.0f) c.y = NV_TELA_H - 40.0f - c.h;
  materialPainelGuia(c, 22.0f, a);
  gfx_cor(c, 22.0f / c.h, 0.071f, 0.075f, 0.086f, 0.92f * a);   // the hero does not leak through the glass
  { TxtLinha t = txt_linha_corta(GE_ROTULO, lista ? fopCanal->nome : gmNome[gmGrupo], 150, 153, 162, 255, c.w - 40.0f);
    txt_desenhar_alpha(t, c.x + 24.0f, c.y + 18.0f, a); }
  for (k = 0; k < n; k++) {
    GfxRect r = { c.x + 12.0f, c.y + 52.0f + (float)k * 58.0f, c.w - 24.0f, 50.0f };
    int foc = k == fopFoco, cc = foc ? tf : 225, dentro = lista && k < gmQ && gmAchar(k, fopCanal) >= 0;
    float tx = r.x + 14.0f, dir = r.x + r.w - 14.0f;
    const char *txt;
    char num[16];
    TxtLinha t;
    if (foc) plrui_linha_foco(r, 18.0f, a);
    if (lista) {
      // The tick column is always there, so the names do not move when a channel goes in or out.
      if (dentro || k == gmQ) {
        t = txt_linha(TXT_BODY, dentro ? "\xe2\x9c\x93" : "+", cc, cc, cc, 255);
        txt_desenhar_alpha(t, tx + (30.0f - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f, a);
      }
      tx += 44.0f;
      if (k < gmQ) {
        snprintf(num, sizeof num, "%d", gmConta(k));
        t = txt_linha(GE_META, num, foc ? tf : 150, foc ? tf : 153, foc ? tf : 162, 255);
        dir -= (float)t.w;
        txt_desenhar_alpha(t, dir, r.y + (r.h - (float)t.h) * 0.5f, a);
        dir -= 14.0f;
      }
      txt = k < gmQ ? gmNome[k] : i18n("Novo grupo");
    } else txt = i18n(k == 0 ? "Renomear" : "Excluir");
    t = txt_linha_corta(TXT_BODY, txt, cc, cc, cc, 255, dir - tx);
    txt_desenhar_alpha(t, tx, r.y + (r.h - (float)t.h) * 0.5f, a);
  }
  if (apoio[0]) {
    TxtLinha t = txt_linha_corta(GE_APOIO, apoio, 170, 173, 182, 255, c.w - 48.0f);
    txt_desenhar_alpha(t, c.x + 24.0f, c.y + c.h - 24.0f - (float)t.h * 0.5f, a);
  }
}
