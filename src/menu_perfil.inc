// Casa (2026-12-27): R85. THE PROFILE MENU OF THE TOP BAR, part of menu.c.
//
// Asked by a user ("the date next to the hour") and settled by the owner on 27/12: the date under the hour, "with the
// profile there on the right too", "and make it clickable". The profile circle is the last thing on the right of the
// bar; OK on it opens this small menu right under it: the account's profiles, then the profile's settings.
//
// NOTHING HERE OPENS A PROFILE. Choosing one only says which (menu_pediu_perfil): app.c takes the screen to the choice
// screen, already on that profile, and there the rule is the one of always (perfis_acao): a profile with a PIN asks for
// it, every time. The settings entry opens the same page as the gear, with the same lock for a children's profile.
//
// Measures are of the approved picture, in REAL px; the layer follows the interface size as the clock beside it does,
// and shrinks when the list would not fit on the screen.
#define PFM_W        440.0f
#define PFM_W_MAX    600.0f
#define PFM_PAD       16.0f
#define PFM_LINHA     80.0f
#define PFM_SEP       17.0f
#define PFM_AVATAR    56.0f
#define PFM_AV_X      28.0f
#define PFM_TXT_X    104.0f
#define PFM_ICONE     30.0f
#define PFM_VAO       16.0f   // circle -> menu
#define PFM_FOCO_REC  12.0f   // the focus pill inside the panel, each side
#define PFM_ROT_AJ   "Ajustes do perfil"

static int pfmAberto, pfmFoco;
static float pfmLuz[CONTA_PERFIL_MAX + 1];
static GfxJanela pfmJan;

static int pfmN(void) { int n = perfis_n(); return n < 0 ? 0 : n > CONTA_PERFIL_MAX ? CONTA_PERFIL_MAX : n; }
static void pfmZerar(void) { pfmAberto = 0; memset(&pfmJan, 0, sizeof pfmJan); }
static void pfmFechar(void) { pfmAberto = 0; }
static void pfmAbrir(void) {
  const ContaPerfil *at = perfis_item_ativo();
  int i, n = pfmN();
  pfmFoco = 0;
  for (i = 0; i < n; i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && at && p->indice == at->indice) pfmFoco = i;
  }
  for (i = 0; i <= CONTA_PERFIL_MAX; i++) pfmLuz[i] = i == pfmFoco ? 1.0f : 0.0f;
  pfmAberto = 1;
}
static void pfmEscolher(void) {
  const int n = pfmN();
  if (pfmFoco >= n) { pediuPerfilAj = 1; escolheu = 1; }
  else {
    const ContaPerfil *p = perfis_item(pfmFoco), *at = perfis_item_ativo();
    // The one in use: there is nothing to change, the menu and the bar close.
    if (p && !(at && at->indice == p->indice)) { pediuPerfil = p->indice; escolheu = 1; }
  }
  menu_fechar();
}
static int pfmTecla(SDL_Keycode k, int repete) {
  if (!pfmAberto) return 0;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE) pfmFechar();
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!repete) pfmEscolher(); }   // the OK that opened it, still held
  else if (k == SDLK_DOWN) { if (pfmFoco < pfmN()) pfmFoco++; }
  else if (k == SDLK_UP) { if (pfmFoco > 0) pfmFoco--; else if (!repete) pfmFechar(); }   // up from the first: the circle
  return 1;
}
static void pfmAtualizar(float dt) {
  int i;
  if (pfmAberto && pfmFoco > pfmN()) pfmFoco = pfmN();   // the list came back shorter from the account
  for (i = 0; i <= CONTA_PERFIL_MAX; i++) {
    float alvo = pfmAberto && i == pfmFoco ? 1.0f : 0.0f;
    if (!pfmAberto) continue;   // on its way out it keeps the row that was lit
    pfmLuz[i] = anim_mola(pfmLuz[i], alvo, dt, alvo > pfmLuz[i] ? NV_MOLA_FOCO : NV_MOLA_MENU_DESFOCO);
  }
}
static void pfmPontLinha(int i, int b) { (void)b; if (pfmAberto) pfmFoco = i; }
static void pfmPontFora(int a, int b) { (void)a; (void)b; pfmFechar(); }

static void pfmFocoCru(GfxRect r, float raioPx, float f, float a) {
  gfx_cor(r, raioPx / (r.h > 1.0f ? r.h : 1.0f), NV_R_FOCO_R, NV_R_FOCO_G, NV_R_FOCO_B, f * a);
}

static void pfmDesenhar(void) {
  const float ant = gfx_escala(), hReal = TOPO_CHROME_H, topoReal = menu_topo_centro() + hReal * 0.5f + PFM_VAO;
  const int n = pfmN(), linhas = n + 1;
  const float base = 2.0f * PFM_PAD + (float)linhas * PFM_LINHA + (n ? PFM_SEP : 0.0f);
  const ContaPerfil *at;
  float s = gfx_escala_ui(), a = 1.0f, ini, y;
  GfxRect m;
  int i;
  // The bar can stop being drawn on the very press that closes the menu (the profile choice takes the screen): on its next
  // draw, seconds later, the menu is already gone and must not fade out over the new page.
  { static Uint32 visto;
    const Uint32 agora = SDL_GetTicks();
    if (!pfmAberto && pfmJan.viva && (Uint32)(agora - visto) > 250u) pfmZerar();
    visto = agora; }
  if (!pfmAberto && !pfmJan.viva) return;
  if (s > 1.0f && base * s > NV_LAYOUT_REAL_H - topoReal - NV_R_ESP_3) s = fmaxf(1.0f, (NV_LAYOUT_REAL_H - topoReal - NV_R_ESP_3) / base);
  gfx_escala_sair(s);
#define PM(v) nv_r_medida((v), s)
  m.w = PM(PFM_TXT_X) + (float)txt_largura(TXT_R_CORPO, PFM_ROT_AJ) + 4.0f + PM(PFM_AV_X);
  if (m.w < PM(PFM_W)) m.w = PM(PFM_W);
  if (m.w > PM(PFM_W_MAX)) m.w = PM(PFM_W_MAX);
  m.h = PM(base);
  // Casa (2026-12-29): in Newflix the profile is at the left end of the bar.
  m.x = ajustes_home_newflix() ? TOPO_NFX_X / s : (NV_LAYOUT_REAL_W - NV_CHROME_EDGE) / s - m.w;
  m.y = topoReal / s;
  // It opens out of the circle: from the middle of the circle's lower edge.
  ini = gfx_submenu_ini(&pfmJan, (ajustes_home_newflix() ? TOPO_NFX_X + TOPO_NFX_AV * 0.5f : NV_LAYOUT_REAL_W - NV_CHROME_EDGE - hReal * 0.5f) / s, m.y - PFM_VAO / s, pfmAberto, &a);
  if (ini <= 0.0f || a <= 0.002f) { if (ini > 0.0f) gfx_janela_fim(ini); gfx_escala_sair(ant); return; }
  if (pfmAberto && ponteiro_ativo()) {
    ponteiro_alvo(0.0f, 0.0f, NV_LAYOUT_REAL_W / s, NV_LAYOUT_REAL_H / s, NULL, pfmPontFora, 0, 0);
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  }
  { const int vid = ajustes_vidro();
    const float raio = PM(NV_R_RAIO_PAINEL);
    gfx_sombra_sob((GfxRect){ m.x - 18.0f, m.y - 8.0f, m.w + 36.0f, m.h + 40.0f }, 1.0f, 0, 0.5f, 0, 0, 0, .42f * a,
                   m, raio, vid ? 0.0f : .98f * a);
    if (vid) gfx_vidro_material_popup(m, raio / m.h, PM(PFM_LINHA), a);
    else gfx_cor(m, raio / m.h, NV_R_PAINEL_CHEIO, .98f * a); }
  at = perfis_item_ativo();
  gfx_foco_grupo(GFX_FOCO_PERFIL_TOPO, m.x, m.y);
  y = m.y + PM(PFM_PAD);
  for (i = 0; i < linhas; i++) {
    const ContaPerfil *p = i < n ? perfis_item(i) : NULL;
    const float h = PM(PFM_LINHA), f = limita01(pfmLuz[i]), t = anim_mistura(1.0f, NV_R_FOCO_TINTA, f), ic = PM(PFM_ICONE);
    float fim = m.x + m.w - PM(PFM_AV_X), cy;
    GfxRect r;
    if (i == n && n) {
      gfx_cor((GfxRect){ m.x + PM(PFM_AV_X), y + PM(8.0f), m.w - 2.0f * PM(PFM_AV_X), 1.0f }, 0.0f, NV_R_DIVISOR, .18f * a);
      y += PM(PFM_SEP);
    }
    cy = y + h * 0.5f;
    r = (GfxRect){ m.x + PM(PFM_FOCO_REC), y, m.w - 2.0f * PM(PFM_FOCO_REC), h };
    if (pfmAberto && ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, pfmPontLinha, NULL, i, 0);
    if (f > 0.01f && !gfx_foco_viaja(r, PM(NV_R_RAIO_CARD), f, a, pfmFocoCru)) pfmFocoCru(r, PM(NV_R_RAIO_CARD), f, a);
    if (i < n && p) {
      const float av = PM(PFM_AVATAR);
      const int atual = at && at->indice == p->indice;
      avatarDe(p, (GfxRect){ m.x + PM(PFM_AV_X), cy - av * 0.5f, av, av }, TXT_R_APOIO_B, a);
      if (p->temPin) { fim -= ic; gfx_icone((GfxRect){ fim, cy - ic * 0.5f, ic, ic }, "aj_lock", t, t, t, a); fim -= PM(NV_R_ESP_1); }
      if (atual)     { fim -= ic; gfx_icone((GfxRect){ fim, cy - ic * 0.5f, ic, ic }, "aj_check", t, t, t, a); fim -= PM(NV_R_ESP_1); }
    } else if (i == n) {
      const float g = PM(40.0f);
      gfx_icone((GfxRect){ m.x + PM(PFM_AV_X + (PFM_AVATAR - 40.0f) * 0.5f), cy - g * 0.5f, g, g }, "mt_ajustes", t, t, t, a);
    }
    { const char *rot = i == n ? i18n(PFM_ROT_AJ) : p ? p->nome : "";
      TxtLinha l = txt_linha_corta_crua(TXT_R_CORPO, rot, 255, 255, 255, 255, fim - (m.x + PM(PFM_TXT_X)));
      txt_desenhar_tom(l, m.x + PM(PFM_TXT_X), cy - (float)l.h * 0.5f, t, t, t, a); }
    y += h;
  }
  gfx_foco_grupo_fim();
#undef PM
  gfx_janela_fim(ini);
  gfx_escala_sair(ant);
}
