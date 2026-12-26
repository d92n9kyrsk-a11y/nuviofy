// "More options" on the title page, see detmais.h.
#include "detmais.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "text.h"
#include <string.h>

// Casa (2026-12-22): the measures every menu of the app shares now: rows of 72, corner 36 with 12 inside it (so the
// row's own corner is 24, concentric, as in glass-menu.tsx), text of 28.
#define DM_W      420.0f    // at least; as wide as the longest name asks
#define DM_LINHA   72.0f
#define DM_PAD     12.0f
#define DM_RAIO    36.0f
#define DM_RAIO_LINHA 24.0f
#define DM_ICONE   28.0f
#define DM_AR      24.0f    // from the row's edge to the icon, and from the text to the edge
#define DM_ICONE_VAO 18.0f
#define DM_VAO     16.0f    // from the circular to the island
#define DM_BORDA   40.0f    // minimum margin from the screen
#define DM_LENTE   0x444d    // Casa (2026-12-22): the id of the rows' travelling lens (gfx_vidro_lente_linhas)

static int aberto, n, foco, okArmado;
static int linhas[DMAIS_N];
static float focoAnim[DMAIS_N], larg = DM_W;
static Uint32 tickAnt;
// Casa (2026-12-22): LIQUID GLASS UI's MENU (glass-menu.tsx over glass-popup.tsx, `opening: 'grow'`,
// github.com/bilalgursen/liquid-glass, MIT, (c) 2026 Bilal Abdullah Gursen): the "..." itself becomes the menu, one glass
// that leaves the button's outline, swells into the island and goes back into it (gfx_menu_vidro). It takes the place of
// the 150 ms scale and fade (their default way for a popup), which did not say where the menu came from.
static GfxMenuVidro cresce;

void detmais_abrir(const int disp[DMAIS_N]) {
  int i;
  n = 0;
  for (i = 0; i < DMAIS_N; i++) if (disp && disp[i]) linhas[n++] = i;
  if (!n) return;
  aberto = 1; foco = 0; okArmado = 0;
  // Every name counts, also those this title does not have: the island is as wide on one title as on the next.
  for (larg = DM_W, i = 0; i < DMAIS_N; i++) {
    float w = DM_PAD * 2.0f + DM_AR * 2.0f + DM_ICONE + DM_ICONE_VAO + 2.0f +
              (float)txt_largura(TXT_CW_TITULO, i18n(detmais_rotulo(i)));
    if (w > larg) larg = w;
  }
  if (larg > NV_TELA_W * 0.5f) larg = NV_TELA_W * 0.5f;
  for (i = 0; i < DMAIS_N; i++) focoAnim[i] = 0.0f;
}
void detmais_fechar(void) { aberto = 0; okArmado = 0; }
void detmais_zerar(void) { detmais_fechar(); memset(&cresce, 0, sizeof cresce); }
int detmais_aberto(void) { return aberto; }
float detmais_gatilho(void) { return cresce.viva ? cresce.rotulo : 1.0f; }
int detmais_n(void) { return n; }
int detmais_acao(int l) { return l >= 0 && l < n ? linhas[l] : -1; }
int detmais_foco(void) { return foco; }

const char *detmais_rotulo(int acao) {
  switch (acao) {
    case DMAIS_TRAILER:    return "Assistir trailer";
    case DMAIS_EXPLORAR:   return "Explorar a partir daqui";
    case DMAIS_ARTE:       return "Trocar arte";
    case DMAIS_RECOMENDAR: return "Recomendar a um amigo";
    case DMAIS_SINOPSE:    return "Ler sinopse";
    case DMAIS_ESTRELAS:   return "Avaliar com estrelas";   // Casa (2026-12-15): item 50
  }
  return "";
}
// The same glyphs the circulars had in the row: whoever knew the trailer by the clapperboard finds
// it by the clapperboard.
const char *detmais_icone(int acao) {
  switch (acao) {
    case DMAIS_TRAILER:    return "aj_clapperboard";
    case DMAIS_EXPLORAR:   return "aj_compass";
    case DMAIS_ARTE:       return "arte";
    case DMAIS_RECOMENDAR: return "recomendar";
    case DMAIS_SINOPSE:    return "aj_file-text";
    case DMAIS_ESTRELAS:   return "aj_star";   // Casa (2026-12-15): item 50, the star of the rating card
  }
  return "";
}

int detmais_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return -1;
  k = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP ? e->key.keysym.sym : 0;
  if (e->type == SDL_KEYUP && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    // Only the OK pressed down HERE counts: the KEYUP of the OK that opened the island does not choose.
    if (!okArmado) return -1;
    okArmado = 0; aberto = 0;
    return detmais_acao(foco);
  }
  if (e->type != SDL_KEYDOWN) return -1;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { okArmado = 1; return -1; }
  if (k == SDLK_UP && foco > 0) foco--;
  else if (k == SDLK_DOWN && foco + 1 < n) foco++;
  else if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
           k == SDLK_DELETE || k == SDLK_LEFT ||
           e->key.keysym.scancode == NV_SCANCODE_BACK) detmais_fechar();
  return -1;
}

GfxRect detmais_caixa(GfxRect anc) {
  GfxRect r;
  r.w = larg; r.h = DM_PAD * 2.0f + (float)n * DM_LINHA;
  r.x = anc.x;
  if (r.x + r.w > NV_TELA_W - DM_BORDA) r.x = NV_TELA_W - DM_BORDA - r.w;
  // BELOW the circular, like a menu that drops from the button; near the foot of the screen (a film
  // with the four actions) it rises and covers the logo, which is not read right now.
  r.y = anc.y + anc.h + DM_VAO;
  if (r.y + r.h > NV_TELA_H - DM_BORDA) r.y = anc.y - DM_VAO - r.h;
  return r;
}

static void ptrFocar(int a, int b) { (void)b; if (aberto && a >= 0 && a < n) foco = a; }
static void ptrFora(int a, int b) { (void)a; (void)b; detmais_fechar(); }

// Casa (2026-12-22): the menu is drawn in the iOS look of the glass (gfx_lg_estilo, gfx.h), whoever calls it; the
// wrapper puts back what was set, on every way out of the drawing.
static void desenhaMenu(GfxRect anc, float a);
void detmais_desenhar(GfxRect anc, float a) {
  const int est = gfx_lg_estilo(1);
  desenhaMenu(anc, a);
  gfx_lg_estilo(est);
}
static void desenhaMenu(GfxRect anc, float a) {
  Uint32 agora = gfx_lg_ms();   // Casa (2026-12-22): the glass's clock, so the row's focus follows the one pace (VIDRO_RITMO, gfx.c)
  float dt = tickAnt ? (float)(Uint32)(agora - tickAnt) * 0.001f : 0.0f, pc;
  GfxRect r;
  int i, vivo, ini;
  tickAnt = agora;
  if (dt > 0.05f) dt = 0.05f;
  for (i = 0; i < DMAIS_N; i++) {
    float alvo = aberto && i == foco ? 1.0f : 0.0f;
    focoAnim[i] = ajustes_animacoes_reduzidas() ? alvo
                  : focoAnim[i] + (alvo - focoAnim[i]) * anim_clamp(dt * 18.0f, 0.0f, 1.0f);
  }
  r = detmais_caixa(anc);
  vivo = gfx_menu_vidro(&cresce, anc, anc.h * 0.5f, r, DM_RAIO, aberto && n > 0);
  if (!vivo || n == 0 || a <= 0.002f) return;
  ponteiro_camada();
  if (aberto) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFora, 0, 0);
  // Casa (2026-12-12): a dark base, or the line of text behind shows through the last entry. Only over the trailer since
  // 2026-12-22: everywhere else their frost hides it, and the base made the glass look like a black slab.
  if (gfx_vidro_ha_video(cresce.r))
    gfx_cor(cresce.r, cresce.raio / cresce.r.h, 0.05f, 0.05f, 0.06f, 0.62f * a * cresce.fosco);
  gfx_menu_vidro_corpo(&cresce, a);
  pc = cresce.conteudo * a;
  ini = gfx_menu_vidro_dentro(&cresce);
  if (!ini) return;
  // Casa (2026-12-22): iOS look: the highlighted row is ONE lens that slides from row to row (the preview the owner
  // approved on 22/12), drawn here, before the icons and the names of every row, so nothing written is ever under it.
  // It took the place of a veil that faded out on one row and in on the next.
  if (gfx_lg_glisse() && foco >= 0 && foco < n) {
    GfxRect l = { r.x + DM_PAD, r.y + DM_PAD + (float)foco * DM_LINHA, r.w - DM_PAD * 2.0f, DM_LINHA };
    gfx_menu_vidro_linha(&cresce, l);
    gfx_vidro_lente_linhas(DM_LENTE, aberto, l, DM_RAIO_LINHA / l.h, r.x, r.y, pc);
  }
  for (i = 0; i < n; i++) {
    GfxRect l = { r.x + DM_PAD, r.y + DM_PAD + (float)i * DM_LINHA, r.w - DM_PAD * 2.0f, DM_LINHA };
    // Casa (2026-12-24): the Pearl's board writes every row of its menu in full white (engine.js): the row one is on is
    // told by the lens alone.
    float f = focoAnim[i], lum = gfx_lg_perla() ? 1.0f : .72f + .28f * f, tx = l.x + DM_AR + DM_ICONE + DM_ICONE_VAO;
    TxtLinha t;
    gfx_menu_vidro_linha(&cresce, l);
    // Their highlighted row is a flat veil of the text's colour (bg-current/10), a little stronger here: read from the sofa.
    // Casa (2026-12-22): in the iOS look the highlight is the lens drawn above, before the rows: the app's focus plate
    // (its top shine and ring are ours) added light on top of the library's glass.
    if (f > 0.01f && !gfx_lg_glisse() && !gfx_foco_placa(l, DM_RAIO_LINHA / l.h, f, pc))
      gfx_cor(l, DM_RAIO_LINHA / l.h, 1.0f, 1.0f, 1.0f, .14f * f * pc);
    gfx_icone((GfxRect){ l.x + DM_AR, l.y + (l.h - DM_ICONE) * 0.5f, DM_ICONE, DM_ICONE },
              detmais_icone(linhas[i]), .953f, .949f, .937f, lum * pc);
    t = txt_linha_corta(TXT_CW_TITULO, i18n(detmais_rotulo(linhas[i])), 243, 242, 239, 255, l.x + l.w - DM_AR - tx + 2.0f);
    txt_desenhar_alpha(t, tx, l.y + (l.h - t.h) * 0.5f, lum * pc);
    if (aberto) ponteiro_alvo(l.x, l.y, l.w, l.h, ptrFocar, NULL, i, 0);
  }
  gfx_menu_vidro_fora(&cresce, ini);
}
