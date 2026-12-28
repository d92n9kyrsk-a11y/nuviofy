// Casa (2026-12-22): THE VISUAL RULES OF NUVIOFY, in one place. PROPOSAL, not approved by the owner yet.
//
// Why this file exists: the owner looked at the app and said it all felt a bit random. The inventory of 22/12
// agrees: 46 text sizes, 10 ways to draw the focus, 7 side margins (64, 65, 80, 96, 104, 180, 220), 24 corner
// radii, 12 button heights, and every screen with its own reduction of the text. Each screen was measured against
// a different mockup. From here on a screen takes its sizes from these names and invents none.
//
// THE VALUES ARE REAL PIXELS ON 1920x1080, that is, AFTER every scale. Most screens draw on a virtual screen
// (escala.h: the text scale is 85% out of the box), so a "24" typed in the code comes out as 20 on the TV. Do not
// type these numbers into a scaled layer directly: use the TXT_R_* styles for the text (text.h), nv_r_medida for
// boxes and ANC()/the scale for screen anchors.
//
// Pure header: no GL, no state, so the tests can include it alone.
#ifndef NV_REGRAS_UI_H
#define NV_REGRAS_UI_H

// --- 1. TEXT: four sizes: 56, 36, 29, 24 -----------------------------------
#define NV_R_TXT_PAGINA   56   // page title, Bold
#define NV_R_TXT_SECAO    36   // section and window title, Bold
// Casa (2026-12-22): the MAIN text of panels and windows (owner, 16/12: at least as tall as the settings rows, "the 34
// px"). That 34 is the body typed in the code (TXT_V2_ROT, ajustes_ux_apoio.inc:91), inside the settings layer: at the
// 85% out of the box it reaches the TV as 28.9 px, and the rows themselves (TXT_V3_LN, 32) as 27.2. So 29 is the least
// it may measure on the TV, and the body never goes below 34, so it grows with the text scale like the settings do.
#define NV_R_TXT_PAINEL     29
#define NV_R_TXT_PAINEL_COD 34
#define NV_R_TXT_CORPO    NV_R_TXT_PAINEL   // items, buttons, synopsis: the same 29, not a second size next to it (it was 28)
#define NV_R_TXT_APOIO    24   // secondary text, the smallest allowed
#define NV_R_TXT_MIN_REAL 24.0f

// The NOMINAL body to ask for so that the glyph comes out at `real` px under the active scale: real / escala,
// rounded UP so it never lands below the rule (24 at 0.85 -> 29; 24 at 0.77 -> 32; 29 at 1.0 -> 29).
static inline int nv_r_corpo_nominal(int real, float escala) {
  float v;
  int n;
  if (!(escala > 0.0f)) return real;
  v = (float)real / escala;
  n = (int)v;
  return v - (float)n > 0.001f ? n + 1 : n;   // the slack swallows the float noise of an exact division
}

// The same for a box (row, button, field): a layer that SHRINKS does not take it below its real size, so the text
// of the rule always fits; a layer that ENLARGES keeps enlarging it together with its text.
static inline float nv_r_medida(float real, float escala) {
  return escala > 0.0f && escala < 1.0f ? real / escala : real;
}

// --- 2. MARGINS ---------------------------------------------------------------
// NV_MARGEM_X in layout.h is 80 (the tvOS safe area) and is left alone. The rule proposes 96 because the Mi Box is
// Android TV (5% margin) and Search, Library, the ratings and the lower part of the title page already use 96.
// TO BE CONFIRMED with the owner. TO GO BACK TO 80 change only the next line to 80.0f: Search, Library, the profiles,
// the TV guide and the channel number of the live TV read it from here.
#define NV_R_MARGEM_X 96.0f
#define NV_R_MARGEM_Y 54.0f

// --- 3. SPACING ---------------------------------------------------------------
#define NV_R_ESP_1  8.0f
#define NV_R_ESP_2 16.0f
#define NV_R_ESP_3 24.0f
#define NV_R_ESP_4 48.0f
#define NV_R_ESP_5 96.0f

// --- 4. HEIGHTS AND CORNERS ---------------------------------------------------
#define NV_R_ALT_COMANDO 72.0f   // buttons and rows
#define NV_R_ALT_FILTRO  56.0f   // filter pills
#define NV_R_RAIO_PEQ    12.0f   // badges, cells
#define NV_R_RAIO_CARD   24.0f   // posters, cards, rows
#define NV_R_RAIO_PAINEL 36.0f   // panels, windows
#define NV_R_RAIO_PILULA 0.5f    // fraction of the height

// --- 5. FOCUS, one per role ---------------------------------------------------
// COMMANDS (buttons, keys, filters). The owner has an open question: a solid white pill with dark text, or clear glass
// with a white border and white text. NV_R_FOCO_VIDRO is the ONLY line to change: 0 = white pill, 1 = clear glass; the
// ink follows by itself. The screens draw it through foco_comando.h and never name a colour. The chosen item without
// the focus stays gfx_vidro_botao_sel, and a list row stays plrui_linha_foco.
#define NV_R_FOCO_VIDRO 0
#define NV_R_COMANDO_REPOUSO_A 0.08f    // white, at rest
#define NV_R_COMANDO_ESCOLHA_A 0.20f    // white, the chosen item without the focus
#define NV_R_FOCO_R     0.957f          // the white of the app, F4F2EE
#define NV_R_FOCO_G     0.949f
#define NV_R_FOCO_B     0.933f
#if NV_R_FOCO_VIDRO
#define NV_R_FOCO_TINTA  1.0f           // ink on the focused command
#define NV_R_FOCO_TINTA2 0.80f          // counts and small labels on it
#else
#define NV_R_FOCO_TINTA  0.067f
#define NV_R_FOCO_TINTA2 0.314f         // the ink at NV_R_TXT_A2 over the white, 7:1
#endif
#define NV_R_FOCO_BORDA  3.0f           // white border, only with the clear glass
// CARDS (posters, episodes, profiles): they grow and take a white border. foco_anel/foco_zoom in focoprof.h are the
// shared pieces, and they follow Settings > focus on the poster.
#define NV_R_CARD_FOCO_ESCALA 1.06f     // same as 1 + FOCO_ZOOM
#define NV_R_CARD_FOCO_BORDA  4.0f

// --- 6. COLOUR ----------------------------------------------------------------
#define NV_R_FUNDO 0.043f, 0.043f, 0.051f
#define NV_R_SUPERFICIE_A 0.07f         // white over the background, for panels and cards
#define NV_R_PAINEL_CHEIO 0.071f, 0.075f, 0.086f   // Casa (2026-12-27): a small panel or menu with the glass off, drawn at 0.98
#define NV_R_DIVISOR 1.0f, 1.0f, 1.0f          // Casa (2026-12-27): the line between two groups of a menu, drawn at 0.18
#define NV_R_TXT_A1 1.00f               // text: main
#define NV_R_TXT_A2 0.72f               // text: secondary
#define NV_R_TXT_A3 0.55f               // text: faint, only from 24 px up
#define NV_R_VERMELHO 0.898f, 0.282f, 0.302f   // E5484D, the only red: LIVE and errors
#define NV_R_VERDE    0.180f, 0.816f, 0.478f   // 2ED07A, the only green: the score and "ready now"
// The theme colour stays the one of ajustes_acento and is only for what is ON (switches, ticks, progress), never
// for the focus.

// Casa (2026-12-27): PLAY AND PROGRESS, the same in the hero and on every Continue watching card: the owner asked why
// one of the play discs was grey. A full white disc with a dark triangle, never another colour.
#define NV_R_PLAY_DISCO 1.0f, 1.0f, 1.0f     // drawn at 0.96
#define NV_R_PLAY_DISCO_A 0.96f
#define NV_R_PLAY_TINTA 0.07f, 0.07f, 0.08f
#define NV_R_CAPSULA    0.24f, 0.245f, 0.26f // the dark capsule over a picture, drawn at 0.76
#define NV_R_CAPSULA_A  0.76f
#define NV_R_CHEIO      1.0f, 1.0f, 1.0f     // the part already watched inside a capsule, and the track of a bar
#define NV_R_CHEIO_A    0.28f

// --- 7. SEPARATOR AND GLASS ---------------------------------------------------
#define NV_R_SEP " \xC2\xB7 "           // space, middle dot U+00B7, space
// GLASS has no constant on purpose: there is one recipe, the library's Liquid Glass (gfx_lg.inc), and only on what
// floats above the page.

#endif
