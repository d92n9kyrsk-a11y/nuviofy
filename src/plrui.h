// PLAYER PIECES IN THE GLASS UI (mockup approved on 03/10, player-mockup.html).
//
// The player had three sheets with three drawings, three progress bars, two accent formulas
// and two veil systems (inventory of the mockup, section 10). These pieces are the ONLY ones
// the player screens use for the island's material, the focus, the key hints, the kicker,
// the segmented control, the bar and the veils: one calculation for each thing, in both
// materials (ajustes_vidro()).
#ifndef NV_PLRUI_H
#define NV_PLRUI_H
#include "gfx.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <stddef.h>

// ISLAND MATERIAL. Glass: rgba(14,15,18,.80) + a wide light in the top corner; solid: #15161A
// opaque. Short shadow (GFX_SOMBRA) in both, never an outline. `raioPx` in pixels; `modal` = 1
// leaves the core one step denser (.86), like the island that becomes a modal.
void plrui_material(GfxRect r, float raioPx, int modal, float a);
// Same material; semSombra = 1 drops the drop shadow (Sources sheet).
void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra);
// The title-page card material (shared glass, GFX_VIDRO_DENS): what the
// "..." more menu draws, so it matches cast / trailers / comments cards.
void plrui_cartao(GfxRect r, float raioPx, float a);
// Casa (2026-12-19): the same drop shadow over Liquid Glass UI's popup glass, for a list that opens from a trigger.
void plrui_popup(GfxRect r, float raioPx, float gatilhoH, float a);
// FOCUS surface of a line/cell: white glass 12%, solid #2B2D34 (with the light top edge and
// the shadow from the mockup).
void plrui_linha_foco(GfxRect r, float raioPx, float a);
// Casa (2026-12-26): the same surface with no word to the list's liquid selection (gfx_foco_grupo): for the `des` of a
// row whose focus is this surface and something more. f: strength, a: opacity (drawn at f * a).
void plrui_linha_foco_cru(GfxRect r, float raioPx, float f, float a);
// Casa (2026-12-20): ink for the text on plrui_linha_foco (only the accent plate takes the accent's contrast ink).
int plrui_linha_foco_tinta(void);
// BUTTON FOCUS: a full pill in the accent with the colored light underneath (the mockup's
// box-shadow 0 8 28 accent 35%), in both materials.
void plrui_pilula_foco(GfxRect r, float a);
// Video variant: live frame keeps shining through the focused accent pill.
void plrui_pilula_foco_video(GfxRect r, float a);
// Island over live video (post-play / error cards): the shared material where
// glass exists; glass off keeps the opacity-adjustable tint, never #15161A.
void plrui_material_video(GfxRect r, float raioPx, float a);
// Button at rest inside an island: white 8% (solid #24262C).
void plrui_botao_repouso(GfxRect r, float a);
// Video variant: glass off keeps the live frame visible through the fill.
void plrui_botao_repouso_video(GfxRect r, float a);
// OSD disc: shared glass at 52%; glass off uses an opacity-dependent tint.
void plrui_disco_osd(GfxRect r, float a);
// Casa (2026-12-18): LIQUID GLASS of the Netflix-style player bar (version D, approved by the owner).
// plrui_vidro_liquido_ok: the Netflix style with "Glass interface" on and without minimum effects; otherwise
// the callers keep the previous material (the "reduce transparency" fallback).
int plrui_vidro_liquido_ok(void);
// The capsule: white 7% body, 135-degree luminous rim, inner glows and the drop shadow 0 18 48 at 32%.
void plrui_vidro_liquido(GfxRect r, float raioPx, float a);
// Casa (2026-12-22): the same under a row of buttons: id, corpo and luzX come from gfx_lg_grupo_corpo (gfx.h).
void plrui_vidro_liquido_grupo(int id, GfxRect r, GfxRect corpo, float raioPx, float luzX, float a);

// Island button (.btn of the mockup: 60 high, 21/600, icon 22): returns the width. `foco`
// 0..1 (spring). Draws at (x, y).
float plrui_botao_largura(const char *rotulo, const char *icone);
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a);
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a);

// Kicker: 15/700 em caixa alta espacada, `cinza` 0..255 (115 = .45, 158 = .62).
// Devolve a largura. x < 0 so mede.
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a);

// KEY HINTS (kbd + label), side by side with a gap of 22. Are `teclas` and `rotulos` already
// translated by the caller? No: both pass through i18n here. `alinhaDir` = 1 makes x the RIGHT
// edge. Returns the total width. x < 0 measures only, using the same translated text and spacing.
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a);
// Casa (2026-12-22): the same hints for the Audio and Subtitles sheets, read from the sofa (24, the app-wide minimum).
float plrui_dicas_g(const char *const *teclas, const char *const *rotulos, int n,
                    float x, float yc, int alinhaDir, float a);
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a);

// SEGMENTED (.seg): flat white 8% track (solid #1D1E23), selected item #404040 (solid
// #34363E); `ed` = selected AND focused (full accent). `contagem[i]` < 0 = no number. Returns
// the width. x < 0 only measures. `sel` and `ed` accept FRACTIONS: whoever calls animates
// with a spring and the focus pill slides between the chips (sel) and fades in/out of the
// segmented control (ed).
// Casa (2026-12-22): plrui_seg_g = same control, same height, text 24 instead of 19 (Audio and Subtitles sheets).
float plrui_seg_g(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                  float x, float y, float a);
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a);
// Casa (2026-12-22): the travelling lens of a segmented control with glass on, for who draws its own (see plrui.c).
int plrui_lente_id(const char *const *rotulos, int n, float x);   // the lens's id, once a frame for each control
int plrui_lente(int id, GfxRect alvo, GfxRect *agora);
void plrui_lente_repouso(GfxRect r, int foco, float a);
float plrui_lente_sobre(int id, GfxRect trilho, GfxRect agora, int foco, float a, int antes[5]);

// Casa (2026-12-22): with the Liquid Glass it is the RangeSlider of the library (see plrui.c); foco & 2 = being moved.
// THE PROGRESS BAR, the same everywhere (OSD, pause, live, trailer): white track 20% with
// rounded ends, the buffer at 30%, the played part in the accent. `foco` grows 6 -> 10 and
// adds the white head. `caps` are the cuts of the intro/credits (fractions), `nCaps` how many.
void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a);

// TRILHO FINO (4 px, .trilho): carregando, Seekr carregando, lembrete.
// `cr/cg/cb` < 0 = acento.
void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a);

// 12-point ring of the loading, centered at (cx, cy), diameter `d`. `cinza` = 1 paints white
// 70% (Seekr waiting), otherwise in the accent.
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a);

// Casa (2026-12-27): the same arc, white, with the stroke given in pixels: `d` is the OUTER diameter. For a ring
// drawn around something (the chosen avatar), where plrui_anel's d / 9 would be too thick.
void plrui_anel_esp(float cx, float cy, float d, float esp, Uint32 agora, float a);

// The breathing dot (activity): 10 px in the accent with a halo of 6 to 22%.
void plrui_respira(float cx, float cy, float d, Uint32 agora, float a);

// Separador vertical da pilula (1 x 22, branco 18%).
void plrui_sep(float x, float yc, float a);

// Time "1:12:40" / "32:28" (no hour when under one hour).
void plrui_tempo(char *b, size_t n, double seg);
// Casa (2026-12-14): the same time drawn with every digit in a cell of fixed width, so it does not
// tremble each second. Returns the width; draws only when alpha > 0.
float plrui_tempo_fixo(TxtEstilo est, const char *s, float x, float y, int cr, int cg, int cb, float alpha);
// Casa (2026-12-27): "/ 2:37:00", the dim total after the running time (controls and pause sheet), in the same fixed
// cells: its width depends only on how many digits it has, so the running time to its left stays put when the length
// from the catalog gives way to the real one. Returns the width; draws only when alpha > 0.
float plrui_total_fixo(TxtEstilo est, const char *dur, float x, float y, float alpha);

// Swaps the decimal point for a comma in the languages that write with a comma
// (idioma_ponto_decimal): "18.2 GB" -> "18,2 GB", "+0.25 s" -> "+0,25 s".
void plrui_decimal(char *s);

// Removes loose " · " separators at the ends (and spaces), and joins the repeated ones: an
// empty field in the middle of "a · b · c" never leaves "a ·" or "· b". Edits in place.
void plrui_limpar_sep(char *s);

// Tinta do texto sobre a pilula de foco (0..255).
int plrui_tinta(void);

// Casa (2026-12-22): R47 (Reddit) THE AUDIO AND SUBTITLES SHEETS share one set of measures (faixas.c, legendasui.c):
// sublines of 17 and hints of 16 could not be read from the sofa. Text only at 36 / 28 / 24 (the app-wide scale
// proposed on 22/12, never under 24). The sheet keeps a fixed width whatever the text, and a near-opaque veil:
// over a bright scene the plain glass swallowed the rows.
#define PLRL_W        960.0f
#define PLRL_LN_H     100.0f             // two lines, 28 + 24
#define PLRL_LN_VAO     4.0f
#define PLRL_PE_H      52.0f
#define PLRL_RAIO      24.0f             // corner of a row
#define PLRL_ROSTO_W   84.0f             // tile of the language code / icon ("PT-BR" at 24 fits)
#define PLRL_ROSTO_H   60.0f
#define PLRL_TX       (22.0f + PLRL_ROSTO_W + 18.0f)   // left edge of the texts inside a row
#define PLRL_DISCO     40.0f             // < > buttons
#define PLRL_OPACO      0.72f
#define PLRL_CINZA    176                // sublines (were 122)
#define PLRL_NOME     TXT_G28B
#define PLRL_SUB      TXT_V2_24
#define PLRL_APOIO    TXT_V2_24          // footer, captions under the discs
#define PLRL_FORTE24  TXT_W20_24B        // language code, segmented control, key of a hint
// Rows that fit on the virtual screen of height `tela`: the fixed core of the sheet (188), the clock pill above
// it (~60) and the outer margins.
#define PLRL_CABEM(tela) ((int)(((tela) - 48.0f - 40.0f - 60.0f - 188.0f + PLRL_LN_VAO) / (PLRL_LN_H + PLRL_LN_VAO)))

#endif
