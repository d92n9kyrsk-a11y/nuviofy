// Search, aligned with the web app's screen (MEASURED while running, owner's profile).
//
// ------------------------------------------------------------------------
// WHAT CHANGED, AND WHY
//
// The port had a GRID keyboard on the left and a 4-column GRID of posters on the right.
// Measured against the web screen, neither of the two matches:
//
//   1. The web has no results grid. It has horizontal ROWS, one per addon catalog, with
//      the catalog name at 48/600 and the origin ("from Xperience") at 20/400 just below.
//      Card 248 wide, poster 248x372, name 28/500 and year 20/400 underneath; step 280
//      between cards and 562.4 between rows.
//   2. The web has no keyboard at all: it has a wide <input> at the top, and whoever raises
//      the keyboard is the TV's SYSTEM.
//
// (1) was ported in full. (2) CANNOT be ported: this app is pure SDL and there is no IME to
// call. Without an on-screen keyboard there is no way to type, and a search where you cannot
// type is not a search. The keyboard stays, now BELOW the header and on the left, taking the
// band where the web draws the empty state; the result rows run to the right of it. It is the
// only deliberate divergence of this screen, and it is noted here so it is not mistaken for carelessness.
//
// DESIGN DECISION: the keyboard is a GRID, not the single line of tvOS.
// The tvOS horizontal strip is pretty and fits in little height, but it is expensive on the
// D-pad: 38 keys in ONE dimension, so the average distance between two letters is ~13 presses
// and the worst case goes past 37. The 6x7 grid puts any key at most 5+6 presses away and ~5 on average.
#include "menu.h"
#include "busca.h"
#include "posterprov.h"
#include "idioma.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "sagoma.h"   // Casa (2026-12-27)
#include "cartazcor.h"
#include "imdbnota.h"
#include "idiomacod.h"
#include "regras_ui.h"
#include "artehero.h"
#include "focus.h"
#include "teclado.h"
#include "anim.h"
#include "revela.h"
#include "layout.h"
#define NV_TXT_TELA
#include "escala.h"
#include "segurar.h"
#include "ajustes.h"
#include "idadefiltro.h"   // Casa (2026-12-27): R81
#include "confirma.h"   // Casa (2026-12-27)
#include "catalogo.h"
#include "descoberta.h"
#include "buscasrec.h"
#include "buscanorm.h"
#include "botoes.h"
#include "foco_comando.h"
#include "sistexto.h"
#include "ponteiro.h"
#include "celbotao.h"
#include "spotpessoa.h"
#include "spotlight.h"
#include "ctxlista.h"
#include "generocat.h"
#include "addons.h"
#include "badges.h"
#include "detail.h"
#include "vertudo.h"
#include "plrui.h"
#include "rtl.h"
#include <string.h>
#include <stdio.h>

// --- GLASS UI "ILHA" (approved mockup, section 10 of design/glass-ilha) ---------
// The field and the keyboard are TWO ISLANDS in the left column (520 wide); on the right are the
// best result, the titles and the recent searches. Margin 96 (the mockup's .pg), the fixed rail goes in first.
// No outline: focus = a lighter surface (rows, cards) or a pill in the accent (key, chip).
//   field   520 x 76, radius 38, padding 28, magnifier 28, text 28/500
//   keyboard island 520, radius 32, padding 20, keys 62 (radius 18) with a gap of 12
//   hint    16, 16 below the keyboard
// Discovery does not appear: there is no discovery action on this native screen. WHERE THE TV
// HAS A SYSTEM KEYBOARD AND VOICE (Android, sistexto.h) the field becomes a focus target (ABOVE
// the first row of the keyboard), and OK on it calls the TV's keyboard; the microphone (Falar) and
// the phone (Celular) come inside the field, at the end.
#define BU_MARG        NV_R_MARGEM_X
#define BU_COL_W      buColW()
#define BU_COL_GAP     56.0f
#define BU_CAMPO_H     buCampoH()
#define BU_ILHA_GAP    22.0f
#define BU_KB_PAD      20.0f
#define BU_CAMPO_PADX  28.0f
static int buRetrato(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}
static int buTelefone(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static int buRetratoTelefone(void) { return buRetrato() && buTelefone(); }
static int buTecladoNativo(void) { return buTelefone() && st_ime_disponivel(); }
static int buUmaColuna(void) { return buRetrato() || buTecladoNativo(); }
// Casa (2026-12-22): the field is a command, 72 REAL px (regras_ui.h); the 76 of the layer came out as 65 on the TV.
static float buCampoH(void) { return buTecladoNativo() ? 104.0f : buTelefone() ? 76.0f : nv_r_medida(NV_R_ALT_COMANDO, gfx_escala_tela_txt()); }
static float buMargem(void) { return buTelefone() ? 48.0f : ANC(BU_MARG); }
static float buX(void)   { return ANC(ajustes_rail_largura_fixa()) + buMargem(); }
static float buDir(void) { return NV_TELA_W - (buRetratoTelefone() ? buX() : buMargem()); }
static float buColW(void) { return buUmaColuna() ? buDir() - buX() : fminf(520.0f, ANC(520.0f)); }
// RTL: the keyboard column stands at the right and the results run
// right-to-left in the column beside it; logical columns/scroll unchanged.
static float buKbX(void) { return rtl_ativo() && !buUmaColuna() ? buDir() - buColW() : buX(); }
static float buResX(void) {
  return buUmaColuna() || rtl_ativo() ? buX() : buX() + ANC(520.0f + BU_COL_GAP);
}
static float buResDir(void) {
  return rtl_ativo() && !buUmaColuna() ? buDir() - buColW() - ANC(BU_COL_GAP) : buDir();
}
static float buResY(void);
// The left column moves down when the Dinamica pill occupies the corner. The pill comes in REAL px
// and this screen measures in virtual px (real / text scale): without the conversion the field stuck
// to the pill with text smaller than 100%.
#define BU_TOPO_VAO 28.0f
static float buTopoEsq(void) {
  float px, py, pw, ph;
  if (menu_pilula_rect(&px, &py, &pw, &ph)) return ANC(fmaxf(64.0f, py + ph + BU_TOPO_VAO));
  return ANC(64.0f);
}

// --- Teclado -----------------------------------------------------------------
#define BU_FILTRO_EST (buTelefone() ? TXT_AJ_SEG : TXT_R_APOIO_B)   // Casa (2026-12-27): the filter chips, one style for measure and drawing
#define BU_AIUTO_EST  (buTelefone() ? TXT_G22M : TXT_R_APOIO)       // Casa (2026-12-27): the lines that explain a button
#define BU_TECLA_W     66.0f
#define BU_TECLA_GAP   10.0f
#define BU_KB_COLS      6
// LETTER KEY ROWS, at most (the Latin layout uses 6; the Cyrillic, 7) plus the bottom one
// (space/delete/clear/layout). The live number is kbFil.
#define BU_KB_MAX_FIL   8
#define BU_KB_PASSO   (BU_TECLA_W + BU_TECLA_GAP)
#define BU_KB_W       (BU_KB_COLS * BU_TECLA_W + (BU_KB_COLS - 1) * BU_TECLA_GAP)
#define BU_KB_X       buKbX()
#define BU_KB_Y       (buTopoEsq() + BU_CAMPO_H + BU_ILHA_GAP)   // top of the keyboard island
#define BU_TECLA_RAIO   20.0f
#define BU_MAX_CONSULTA 48

// --- Coluna da direita --------------------------------------------------------
#define BU_RES_X       buResX()
#define BU_RES_Y       buResY()
#define BU_DIR         buResDir()
// Casa (2026-12-27): on the TV the posters run to the bottom of the screen, so the next row shows and says there is more.
#define BU_RES_AREA_H  (NV_TELA_H - (buTelefone() ? 48.0f : ANC(NV_R_ESP_3)) - BU_RES_Y)
// 32 fixed, not FOCUS_MAX_FILEIRAS: that cap went up so the Library grid fits whole, and search
// does not need more rows for that.
#define BU_MAX_FILEIRAS 32
#define BU_MAX_POR_FIL  DESC_BUSCA_POR_ALVO
// Rotulo em caixa alta (15/700) 18 acima do conteudo; melhor resultado 226 de
// altura (capa 330x186 + padding 20); cartaz 180x270, nome 17 a 10 abaixo.
// Casa (2026-12-22): on the TV the label is now a section title of 36 real px (it was 19 px letter-spaced capitals),
// so it takes 70 instead of 34; the phone keeps its own.
//
// Casa (2026-12-27): THE NEW PAGE OF THE TV, from the drawings the owner approved ("best result horizontal and well divided, bigger
// posters"). REAL px on a 1920 x 1080 screen: chips at y 135; best result at 215, 1152 x 240; section title at 491; posters
// 270 x 405, four in a row 24 apart, at 555, one row every 525; title and year under them in two lines at most, always
// reserved. The phone keeps its own measures.
#define BU_LOC_W        270.0f
#define BU_LOC_VAO      NV_R_ESP_3
#define BU_LOC_RIGA     36.0f   // one line of the caption
static float buR(float real) { return nv_r_medida(real, gfx_escala_tela_txt()); }   // real px that grow with the text over 100%
#define BU_KICK_H       (buTelefone() ? 34.0f : buR(64.0f))
#define BU_MELHOR_H     (buTelefone() ? fmaxf(226.0f, 186.0f * gfx_poster_k() + 40.0f) : buR(240.0f))
#define BU_CARTAZ_W    ((buTelefone() ? 180.0f : BU_LOC_W) * gfx_poster_k())
#define BU_CARTAZ_H    (BU_CARTAZ_W * 1.5f)
// Casa (2026-12-15): room for TWO title lines under the poster (long titles were cut with "…" on one line).
#define BU_NOME_ALT     (buTecladoNativo() ? 74.0f : buTelefone() ? 58.0f : buR(18.0f + 2.0f * BU_LOC_RIGA))
#define BU_SECAO_GAP    (buTelefone() ? 34.0f : buR(30.0f))   // Casa (2026-12-27): 405 + 90 + 30 = a row every 525
// Casa (2026-12-14): the focus of a result (the owner: "zoom a bit more, more fluid, and a white outline"). The same
// white ring on the best result, a person and a poster, so the three read as one gesture.
#define BU_MOLA_RES     16.0f
#define BU_ZOOM_FOCO    0.08f
#define BU_ANEL_FOLGA   3.0f
#define BU_ANEL_ESP     3.0f

// --- Recent searches (empty field; rules in buscasrec.h) ---------------------
// Chips of 56 (the mockup's .chip) starting at BU_RES_Y + 34, in LINES that wrap at the right edge,
// because ten terms of free size do not fit in a scrollable row without hiding "Limpar" (clear) at the end.
#define BU_REC_Y       (BU_RES_Y + BU_KICK_H)
#define BU_REC_H       nv_r_medida(NV_R_ALT_FILTRO, gfx_escala_tela_txt())   // Casa (2026-12-22): 56 REAL px
#define BU_REC_PADX    22.0f
#define BU_REC_GAP     14.0f
#define BU_REC_LINHA   (BU_REC_H + 16.0f)
#define BU_REC_ITENS   (BUSCASREC_MAX + 1)   // termos + "Limpar"

// --- Estado ------------------------------------------------------------------
static Foco  focoKb;
static Foco  focoRes;
// 0 = keyboard, 1 = results, 2 = recent searches (only with the field empty).
// Casa (2026-12-22): 3 = the genre pills, 4 = "try again" under them (a list that could not be read).
static int   painel = 0;
static char  consulta[BU_MAX_CONSULTA];
static int   nConsulta = 0;
static char consultaFiltrada[BU_MAX_CONSULTA];
// Results grouped by CATALOG, as on the web: one row per catalog that had at least one title matching.
// We keep indices of the global catalog.
static struct {
  const char *titulo;      // nome do catalogo ("Top 100 Today - Filme")
  const char *origem;      // "from <addon>"; empty when not known
  int itens[BU_MAX_POR_FIL];
  int n;
  int melhor;              // 1 = a entrada do MELHOR RESULTADO (1 item, tile grande)
  int pessoas;             // 1 = PEOPLE row: itens[] indexes pess[], not the catalog
  int filtro;              // Casa (2026-12-14): 1 = the filter chips of the unified layout; itens[] = chip number
  int grade;               // Casa (2026-12-14): 1 = one line of the unified grid: no header, up/down keep the column
  int vago;                // Casa (2026-12-27): a place kept with nothing in it (n = 0, the focus skips it): 1 = still coming, 2 = there is nobody
} fil[BU_MAX_FILEIRAS], filTroca;
// Casa (2026-12-14): UNIFIED LAYOUT (ajustes_busca_estilo). Instead of one row per catalog: the filter chips,
// the best result, the people, and every other title in ONE grid ordered by how well the title answers the
// text (busca_pontuar), each title once. The chips keep to one kind. The classic layout only gains the
// scored best result. A row that is not a list of catalog titles is "special" for whoever reads itens[].
enum { BU_F_TUDO = 0, BU_F_FILMES, BU_F_SERIES, BU_F_PESSOAS, BU_F_N };
static int   filtroSel = BU_F_TUDO;
static const char *const BU_F_ROT[BU_F_N] = { "Tudo", "Filmes", "Séries", "Pessoas" };
static float filtX[BU_F_N], filtW[BU_F_N];   // filled in by the drawing, as pessX/pessW
#define filEspecial(r) (fil[r].pessoas || fil[r].filtro)
// PEOPLE: actors and directors matching the query. The cast of the titles already loaded comes first;
// TMDB (spotpessoa.h, the same search as Spotlight) completes it when its answer arrives. Opening a
// person returns the SAME request that Spotlight returns (SpotPedido), and the app opens the filmography by the same path.
#define BU_MAX_PESS 8
static struct {
  long tmdb, tituloTmdb;
  char tituloTipo[8];
  int  ref2;               // catalog index from where the cast came; -1 = TMDB
  char nome[96];
  char foto[200];
} pess[BU_MAX_PESS];
static int nPess = 0;
static unsigned gerPessoa = 0;
// 1 = empty field (or 1 letter): fil[] holds SUGGESTIONS (Populares), not results. Both use the same
// focus, scrolling and opening machinery.
static int sugestao = 0;
// Height that the recent searches block occupies above the suggestions (filled in by the drawing, read by the scrolling).
static float sugDesloc = 0.0f;
static int   pedidoPessoa = 0;
static SpotPedido pedidoP;
static int nFil = 0;
static int sair = 0;
static int pedido = -1;             // indice de catalogo escolhido, -1 = nenhum
static float animTecla[BU_KB_MAX_FIL + 1][BU_KB_COLS];
static float animRes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
// Arriving artwork and the focus light, the same as on the home (revela.h).
static RevelaArte  revRes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
static RevelaVarre revVarre = { -1, 0, 0 };
// WAVE of the result rows (revela.h). A row enters ONCE, the first time it appears for the query: its
// identity is the title + origin, so a letter typed that only refines a row already on screen does not make
// it enter again. Only the new row (an addon that answered just now) enters.
static char   filChave[BU_MAX_FILEIRAS][96];
static int    filNova[BU_MAX_FILEIRAS];
static Uint32 filEntraEm[BU_MAX_FILEIRAS];
static float scrollY = 0.0f, scrollAlvo = 0.0f;
static float scrollX[BU_MAX_FILEIRAS];
#ifdef NV_TOUCH_UI
static int toqueLivreY, toqueLivreX[BU_MAX_FILEIRAS], toqueFileira = -1;
static void toqueBuscaLimpar(void) {
  toqueLivreY = 0; toqueFileira = -1;
  memset(toqueLivreX, 0, sizeof toqueLivreX);
}
static void toqueBuscaRetomarFoco(void);
#endif
// Speed of the scrolling's second-order spring (anim_mola2): a soft start and an exponential tail, the SAME
// curve the home measures. The first-order one that was here started at full speed and the first frame already jumped 12%.
static float velY = 0.0f, velX[BU_MAX_FILEIRAS];
// Casa (2026-12-22): BROWSE BY GENRE (R68, asked on Reddit; the owner approved the layout). With the field empty, three
// pills of fixed width at the top of the results column: Type, Catalog, Genre. OK opens a glass menu under the pill, and
// a choice replaces the recent searches and Populares with a grid read by the reader of "See all" (desc_vertudo_*). What
// there is to choose comes from the manifests (generocat.h). TV only: on the phone the page is as it was. The titles of
// the grid stay HERE (genItens) and enter the global catalog one by one, when opened, as "See all" does: a page of 100
// put in the catalog at once would copy the whole of it on the drawing thread. In itens[] title k is written -(k + 2).
enum { BU_G_TIPO = 0, BU_G_CAT, BU_G_GENERO, BU_G_N };
// Sizes, text and focus follow regras_ui.h: same height as the search field beside them, 72 real px.
#define BU_GEN_H       nv_r_medida(NV_R_ALT_COMANDO, gfx_escala_tela_txt())
#define BU_GEN_VAO     16.0f
#define BU_GEN_BLOCO  (BU_GEN_H + (buTelefone() ? 36.0f : ANC(32.0f)))   // the pills and the space under them (Casa 2026-12-27: more than the poster in focus grows)
#define BU_GEN_RH      nv_r_medida(NV_R_ALT_COMANDO, gfx_escala_tela_txt())   // one row of the menu
#define BU_GEN_VIS     12      // rows of the menu before it scrolls
static GencatVista genVista;
static unsigned genVistaRev, genVistaAddons;
static int   genTipo, genCat, genGen;    // type, catalog of that type, genre: row of the menu (0 = every genre, if offered)
static int   genAtivo;                   // 1 = something was chosen: the grid is on screen
static int   genNova;                    // 1 = the list on screen changes: focus and scrolling start over
static int   genFoco, genAberto, genMenu, genCur, genTopo;
static float genAnim[BU_G_N], genAnimErro;
static CatItem *genItens;
static int   genN, genCap;
static unsigned genGeracao, genRevLeitor;
static int   genLido;                    // 1 = genRevLeitor is of this list
static int   genAlvoN;                   // titles to have again before replacing the grid (the reader was taken by another page)
static int   genVazias;
// Casa (2026-12-27): FAST AND WITHOUT MOVING. The add-ons answer one after the other and each answer rebuilt the page: the best
// result, the people and the posters came in waves and pushed each other. The page is now made of fixed places. Until the first
// answer it is a skeleton; then every answer fills at once the first places still empty, and what has been seen never moves.
// The titles still under the screen, which nobody has seen, are sorted again at every answer, so the order depends less on who
// answers first. The best result is taken by the first title equal to the text, or by the best one BU_MIGLIORE_MS after the first
// answer, and stays. The people keep their row even when there is nobody. The skeletons left over are always at the end.
#define BU_MIGLIORE_MS     1000u
#define BU_MIGLIORE_MAX_MS 3000u   // titles of the home are on screen and no source has answered yet
static int    buMostrato;       // 1 = something of this text is on screen (or everybody answered with nothing)
static Uint32 buPartito;        // when the request of this text went out
static Uint32 buPrima;          // when its first answer came (0 = none yet)
static unsigned buStadio;       // buStadioOra() at the last rebuild
static int    buRifai;          // the request has just gone out: rebuild now
static int    buFocoPend;       // the person asked for the results before they were there: the focus goes there with them
static int    buSagomaVista;    // a skeleton is on screen: what replaces it appears in its place, without sliding in
static int    popFerme;         // the home rows are all here: no more skeletons for Populares and the genre pills
static int    filtroMostrato = -1;
// What has been seen: [0] the page with everything, [1] the one of the filter chosen now.
#define BU_FERMI 768
static unsigned buMigl[2];              // the best result (or the title that would be it now)
static int      buMiglOk[2];            // 1 = it is on screen and does not change any more
static unsigned fermo[2][BU_FERMI];     // unified: the titles of the grid in their order
static int      nFermo[2];
static int      buViste[2];             // how many rows of titles have been on screen
static unsigned buScarti[8];            // classic: titles that were about to be the best result: they enter their row at its end
static int      nScarti;
static char     rigaNota[BU_MAX_FILEIRAS][96];   // classic: the rows of titles in their order
static int      rigaFine[BU_MAX_FILEIRAS];       // and where the titles of each one end in fermo[0]
static int      nRigheNote;
// Casa (2026-12-27): on the TV the people come after the titles (before them when the text is the name of a person). They have no
// place of their own while the titles are still arriving: once seen, this is how many rows of titles stay above them (-1 = not seen).
static int      buPersVista = -1;
static float animCampo = 0.0f;
static HomeItem itemFoco;
static int   temItemFoco = 0;
// HOLDING OK ON A RESULT = the poster menu (ctxlista.h). Title only: the people row opens the filmography, which has no menu.
static CtxHold holdRes;

// Recent searches. focoRec goes from 0 to n (n = the "Limpar"). recRect/recLin are filled in by the DRAWING (the
// width of each pill depends on the rasterized text) and read by the navigation: up/down look for the pill with the
// closest x on the neighboring line, and that can only be known with the real geometry.
static int     focoRec = 0;
static float   animRec[BU_REC_ITENS];
static GfxRect recRect[BU_REC_ITENS];
static int     recLin[BU_REC_ITENS];
static int     nRecLayout = 0;
// Long press on the pill: the timer runs from the KEYDOWN and the removal FIRES in busca_atualizar when NV_HOLD_MS is
// crossed, with the finger still on the button, as in the guide (guia.c). Waiting for the KEYUP would leave the owner
// holding without knowing whether they can let go. okLongo makes the KEYUP of that press not also turn into a short OK.
static int     okPress = 0, okLongo = 0;
static Uint32  okDesde = 0;
// Focus on the bar: 0 = keyboard, 1 = field, 2 = Falar (these two only with sistexto), 3 = Digitar from the phone (celbotao.h, where there is a server).
static int     campoFoco = 0;
static float   animFocoCampo = 0.0f, animMic = 0.0f;

// Lowercase as on the device: the field shows what was typed, and a query in capitals reads as shouting. The comparison
// ignores case in any case.
//
// THE ALPHABET LIVES IN teclado.c since the typing modal exists. It was written here, and this file was the reference
// that the recommendations server cites to say the pairing code is `a-z0-9` (servidor/recomendacoes/src/index.js): with two
// copies, the second one to gain a letter would leave a code that cannot be typed on one of the two screens.

// KEYBOARD LAYOUTS OF THE SCREEN. The Latin (a-z0-9) is the usual one; the Cyrillic (Russian + Ukrainian) exists because
// a person who has a metadata addon in Russian or Ukrainian and a keyboard of only a-z had no way to write the name the addon
// knows (#176: "para achar um filme romeno preciso do nome em ingles", to find a Romanian film I need the English name). The
// layout key only appears when the metadata language is Cyrillic. The keys live in kbTeclas as UTF-8, one per cell.
#define BU_KB_MAX_TECLAS (BU_KB_MAX_FIL * BU_KB_COLS)
static const char LAYOUT_CIRILICO[] =
  "\xd0\xb0" "\xd0\xb1" "\xd0\xb2" "\xd0\xb3" "\xd2\x91" "\xd0\xb4"   /* а б в г ґ д */
  "\xd0\xb5" "\xd1\x94" "\xd0\xb6" "\xd0\xb7" "\xd0\xb8" "\xd1\x96"   /* е є ж з и і */
  "\xd1\x97" "\xd0\xb9" "\xd0\xba" "\xd0\xbb" "\xd0\xbc" "\xd0\xbd"   /* ї й к л м н */
  "\xd0\xbe" "\xd0\xbf" "\xd1\x80" "\xd1\x81" "\xd1\x82" "\xd1\x83"   /* о п р с т у */
  "\xd1\x84" "\xd1\x85" "\xd1\x86" "\xd1\x87" "\xd1\x88" "\xd1\x89"   /* ф х ц ч ш щ */
  "\xd1\x8c" "\xd1\x8e" "\xd1\x8f" "\xd1\x8b" "\xd1\x8d" "\xd1\x8a"   /* ь ю я ы э ъ */
  "\xd1\x91";                                                              /* ё */
// Arabic (36 keys, the same 6x6 as the Latin grid, so the page does not jump when switching):
// the 28 letters + ة ى and the hamza forms. Each row is written in VISUAL left-to-right order,
// i.e. reversed: the first letter of a row (ا, خ, ش...) stands at the RIGHT, where an Arabic
// reader starts, and the next letters run leftwards. Digits stay on the English layout.
static const char LAYOUT_ARABE[] =
  "حجثتبا"   /* ا ب ت ث ج ح */
  "سزرذدخ"   /* خ د ذ ر ز س */
  "عظطضصش"   /* ش ص ض ط ظ ع */
  "ملكقفغ"   /* غ ف ق ك ل م */
  "ىةيوهن"   /* ن ه و ي ة ى */
  "ئؤآإأء";  /* ء أ إ آ ؤ ئ */
static int  layoutAlt = 0;                 // 0 latino/ingles, 1 layout alternativo (cirilico ou arabe)
static int  layoutAltInit = 0;             // o padrao (arabe na interface arabe) so vale na 1a entrada; depois vale a escolha
// Accents and signs page (key ?!#): the accents the catalog uses in titles ("Amélie") and the punctuation of "WALL·E" and
// "Spider-Man: ...". Typing the accent goes in as UTF-8; buscanorm folds it to the base when matching.
static const char SIMBOLOS[] =
  "\xc3\xa1\xc3\xa0\xc3\xa2\xc3\xa3\xc3\xa9\xc3\xaa\xc3\xad\xc3\xb3\xc3\xb4\xc3\xb5\xc3\xba\xc3\xa7\xc3\xb1\xc3\xbc"
  ".,:;'\"!?-_&()/@#+=*\xc2\xb7";
static char kbTeclas[BU_KB_MAX_TECLAS][5];
static int  kbN;                           // teclas de letra do layout ativo
static int  kbFil = 6;                     // fileiras de letra do layout ativo
static int  kbTemLayout;                   // a tecla de layout aparece?
static int  pagSim;                        // 1 = pagina de acentos e sinais (?!#)
static int  KB_COLUNAS[BU_KB_MAX_FIL + 1] = { 6, 6, 6, 6, 6, 6, 3 };
// Casa (2026-12-22): are the genre pills on screen? While the field is empty (or has one letter: same page).
static int genVisivel(void) {
  return sugestao && !buTelefone() && !buUmaColuna() &&
         genVista.n[GENCAT_FILMES] + genVista.n[GENCAT_SERIES] + genVista.n[GENCAT_ANIME] > 0;
}
// Casa (2026-12-27): the pills are on their way: their line is kept, or the whole column stepped down when they appeared.
static int genPosto;
static int genVaiChegar(void) {
  // Kept for the whole visit, also when no catalog has genres: letting the line go moved the column up under the eyes.
  if (!sugestao || buTelefone() || buUmaColuna() || genVisivel()) return 0;
  if (!popFerme && desc_montando()) genPosto = 1;
  return genPosto;
}
static float genY(void) { return ajustes_menu_topo() ? buTopoEsq() : ANC(64.0f); }
static float buResY(void) {
  if (buTecladoNativo()) return buTopoEsq() + BU_CAMPO_H + 44.0f;
  // Casa (2026-12-15): with the top bar (y 32..92) the results column starts below it, like the field and the keyboard.
  // Casa (2026-12-22): and, with the field empty, below the genre pills.
  if (!buRetrato()) return genY() + (genVisivel() || genVaiChegar() ? BU_GEN_BLOCO : 0.0f);
  return BU_KB_Y + 2.0f * BU_KB_PAD + (kbFil + 1) * BU_TECLA_W
       + kbFil * BU_TECLA_GAP + 92.0f;
}

// O idioma dos metadados usa cirilico? (ru, uk, be, bg, sr, mk)
static int idiomaCirilico(void) {
  const char *l = desc_tmdb_idioma();
  return l && (!strncmp(l, "ru", 2) || !strncmp(l, "uk", 2) || !strncmp(l, "be", 2) ||
               !strncmp(l, "bg", 2) || !strncmp(l, "sr", 2) || !strncmp(l, "mk", 2));
}

// Arabic keyboard: offered when the interface is Arabic (rtl) or the metadata language is,
// so searching an Arabic title never needs the TV's system keyboard.
static int idiomaArabe(void) {
  const char *l = desc_tmdb_idioma();
  return rtl_ativo() || (l && !strncmp(l, "ar", 2));
}

// The toggle key names the layout it SWITCHES TO: عربي on the English grid, EN on the Arabic.
static const char *kbRotuloLayout(void) {
  if (idiomaArabe()) return layoutAlt ? "EN" : "عربي";
  return layoutAlt ? "ABC" : "\xd0\x90\xd0\x91\xd0\x92";
}

// Splits `texto` (UTF-8) into keys of one cell each.
static void kbCarregar(const char *texto) {
  const unsigned char *p = (const unsigned char *)texto;
  kbN = 0;
  while (*p && kbN < BU_KB_MAX_TECLAS) {
    int len = *p < 0x80 ? 1 : (*p >= 0xF0 ? 4 : (*p >= 0xE0 ? 3 : 2)), i;
    for (i = 0; i < len; i++) kbTeclas[kbN][i] = (char)p[i];
    kbTeclas[kbN][len] = 0;
    kbN++;
    p += len;
  }
}

// Builds the keys and columns of the active layout. Leaves the layout key when it stops existing (the metadata language
// changed outside this screen).
static void kbMontar(void) {
  int r, resto;
  kbTemLayout = idiomaCirilico() || idiomaArabe();
  if (!kbTemLayout) layoutAlt = 0;
  if (ajustes_busca_grade()) pagSim = 0;   // Casa (2026-12-29): that page has no key for the signs, and its numbers end with 0
  kbCarregar(pagSim ? SIMBOLOS
             : layoutAlt ? (idiomaArabe() ? LAYOUT_ARABE : LAYOUT_CIRILICO)
             : ajustes_busca_grade() ? "abcdefghijklmnopqrstuvwxyz1234567890" : teclado_alfabeto());
  kbFil = (kbN + BU_KB_COLS - 1) / BU_KB_COLS;
  resto = kbN - (kbFil - 1) * BU_KB_COLS;
  for (r = 0; r < kbFil; r++) KB_COLUNAS[r] = (r == kbFil - 1) ? resto : BU_KB_COLS;
  KB_COLUNAS[kbFil] = kbTemLayout && !pagSim ? 5 : 4;
}

// --- Normalization -----------------------------------------------------------
// Lives in buscanorm.c (tested on its own). Here only the short name.
#define normalizar busca_normalizar

// --- People and suggestions -------------------------------------------------------
// The name matches when the query is the start of the name or of some word in it (name or surname), as Spotlight does.
// Both already come normalized.
static int nomeCasa(const char *nome, const char *alvo) {
  const char *p;
  size_t n = strlen(alvo);
  if (!n) return 0;
  if (!strncmp(nome, alvo, n)) return 1;
  for (p = nome; (p = strstr(p, alvo)) != NULL; p++)
    if (p > nome && (p[-1] == ' ' || p[-1] == '-' || p[-1] == ':')) return 1;
  return 0;
}

static int pessoaJa(long tmdb) {
  for (int i = 0; i < nPess; i++) if (pess[i].tmdb == tmdb) return 1;
  return 0;
}

static void pessoaAcrescentar(long tmdb, const char *nome, const char *foto, int ref2,
                              long tituloTmdb, const char *tituloTipo) {
  if (nPess >= BU_MAX_PESS) return;
  pess[nPess].tmdb = tmdb;
  pess[nPess].tituloTmdb = tituloTmdb;
  snprintf(pess[nPess].tituloTipo, sizeof pess[nPess].tituloTipo, "%s", tituloTipo ? tituloTipo : "");
  pess[nPess].ref2 = ref2;
  snprintf(pess[nPess].nome, sizeof pess[nPess].nome, "%s", nome);
  snprintf(pess[nPess].foto, sizeof pess[nPess].foto, "%s", foto ? foto : "");
  nPess++;
}

// What matches: first the cast of the titles that are already in the catalog (opens instantly), then TMDB in its popularity
// order (spotpessoa.h). With no answer yet (debounce, network) only the cast ones stay, and the row is rebuilt when the answer
// arrives (busca_atualizar watches spotpessoa_geracao).
static void montarPessoas(const char *alvo) {
  int n = cat_n(), i, j, deElenco = 0;
  char nome[160];
  // Casa (2026-12-27): who is on screen stays there and the others come after (nPess is reset with the text). `ref2` is an index of the
  // catalog: when the whole catalog is swapped the list is made again.
  static unsigned rev;
  if (rev != cat_revisao()) { rev = cat_revisao(); nPess = 0; }
  for (i = 0; i < nPess; i++) deElenco += pess[i].ref2 >= 0;
  for (i = 0; i < n && deElenco < 4; i++) {
    const CatItem *ci = cat_item(i);
    if (!ci || ci->nElenco <= 0) continue;
    for (j = 0; j < ci->nElenco && deElenco < 4; j++) {
      if (ci->elenco[j].tmdb <= 0 || !ci->elenco[j].nome[0] || pessoaJa(ci->elenco[j].tmdb)) continue;
      busca_normalizar(ci->elenco[j].nome, nome, sizeof nome);
      if (!nomeCasa(nome, alvo)) continue;
      pessoaAcrescentar(ci->elenco[j].tmdb, ci->elenco[j].nome, ci->elenco[j].foto, i, 0, NULL);
      deElenco++;
    }
  }
  { int nt = spotpessoa_n(consulta);
    for (i = 0; i < nt && nPess < SPP_MAX && nPess < BU_MAX_PESS; i++) {
      SpotPessoa sp;
      if (!spotpessoa_item(consulta, i, &sp)) break;
      if (pessoaJa(sp.tmdb)) continue;
      pessoaAcrescentar(sp.tmdb, sp.nome, sp.foto, -1, sp.tituloTmdb, sp.tituloTipo);
    } }
}

// EMPTY FIELD: no empty space in the middle of the screen. The POPULARES are the first film/series rows the catalog already has
// (the same as on the home), with the same machinery as the results: focus, scrolling, opening. The first one carries the label
// "Populares"; the second, the catalog's own name.
// Casa (2026-12-22): one of these rows, on its own, so that busca_aquecer asks for the art of the very same titles.
// Returns how many of the catalogue row's titles go in `itens`; under 3 the row is not shown.
static int sugestaoLinha(const CatFileira *cf, int itens[BU_MAX_POR_FIL]) {
  int achou = 0, i;
  if (!cf || !cf->titulo[0] || !strcmp(cf->tipo, "channel") || !strcmp(cf->tipo, "tv") ||
      !strcmp(cf->tipo, "channels") || !strcmp(cf->tipo, "live") || !strcmp(cf->tipo, "iptv") ||
      !strcmp(cf->tipo, "scout")) return 0;   // Casa (05/12/2026): hidden row that only feeds the hero
  // Casa (2026-12-12): under "Popular" the person found their own Continue watching.
  if (!strcmp(cf->chave, "continue_watching")) return 0;
  for (i = 0; i < cf->n && achou < BU_MAX_POR_FIL; i++) {
    const CatItem *ci = cat_item(cf->ini + i);
    if (!ci || !ci->titulo[0] || (!ci->poster[0] && !ci->backdrop[0])) continue;
    if (!strcmp(ci->tipo, "channel")) continue;
    if (nv_idade_oculta(ci)) continue;   // Casa (2026-12-27): R81
    itens[achou++] = cf->ini + i;
  }
  return achou;
}
static void montarSugestoes(void) {
  int nCat = cat_n_fileiras(), r;
  for (r = 0; r < nCat && nFil < 2; r++) {
    const CatFileira *cf = cat_fileira(r);
    int achou = sugestaoLinha(cf, fil[nFil].itens);
    if (achou < 3) continue;
    fil[nFil].titulo = nFil == 0 ? i18n("Populares") : cf->titulo;
    fil[nFil].origem = NULL;
    fil[nFil].n = achou;
    fil[nFil].melhor = 0; fil[nFil].pessoas = 0; fil[nFil].filtro = 0; fil[nFil].grade = 0; fil[nFil].vago = 0;
    nFil++;
  }
}

// --- Browse by genre (R68): what is chosen and its list ------------------------
static int buGradeCols(void);
static void refiltrar(void);
static const GencatItem *genItem(void) {
  return genCat >= 0 && genCat < genVista.n[genTipo] ? &genVista.v[genTipo][genCat] : NULL;
}
// The text that goes to the add-on for row `linha` of the genre menu.
static const char *genValor(const GencatItem *it, int linha) {
  if (!it) return "";
  if (!it->soGenero && linha-- == 0) return it->todos;
  return gencat_opcao(it, linha);
}
// The row of `genero` in this catalog; without it, the first one.
static int genLinhaDe(const GencatItem *it, const char *genero) {
  int i = gencat_opcao_indice(it, genero);
  return i < 0 ? 0 : i + (it->soGenero ? 0 : 1);
}
static void genPadrao(void) {
  genTipo = genCat = genGen = 0;
  while (genTipo < GENCAT_TIPOS - 1 && !genVista.n[genTipo]) genTipo++;
}
static void genFechar(void) {
  genAtivo = genAberto = 0;
  genN = genCap = genAlvoN = genLido = 0;
  genNova = 1; temItemFoco = 0;   // itemFoco keeps pointers to the texts of the titles
  free(genItens); genItens = NULL;
}
static const char *genAddonNome(const char *base) {
  for (int a = 0, n = addons_n(); a < n; a++) {
    const char *b = addons_base(a);
    if (b && !strcmp(b, base)) return addons_nome(a);
  }
  return NULL;
}
// Follows the manifests and the add-on list. The choice is found again by identity, never by position. 1 = changed.
static int genVistaSeguir(void) {
  unsigned rev = gencat_revisao(), ads = addons_versao();
  const GencatItem *it;
  char *base = NULL, id[96] = "", genero[128] = "";
  int achou = 0;
  if (rev == genVistaRev && ads == genVistaAddons) return 0;
  genVistaRev = rev; genVistaAddons = ads;
  if ((it = genItem()) != NULL) {
    base = strdup(it->base);
    snprintf(id, sizeof id, "%s", it->id);
    snprintf(genero, sizeof genero, "%s", genValor(it, genGen));
  }
  gencat_vista_soltar(&genVista);
  for (int a = 0, n = addons_n(); a < n; a++) if (addons_ativo(a)) gencat_vista_addon(&genVista, addons_base(a));
  gencat_vista_nomes(&genVista, genAddonNome);
  genAberto = 0;
  for (int i = 0; base && i < genVista.n[genTipo] && !achou; i++) {
    it = &genVista.v[genTipo][i];
    if (strcmp(it->id, id) || strcmp(it->base, base)) continue;
    // The genre itself may be gone from the catalog: then the list on screen no longer has a name.
    achou = !genero[0] || !strcmp(genero, it->todos) || gencat_opcao_indice(it, genero) >= 0;
    if (achou) { genCat = i; genGen = genLinhaDe(it, genero); }
  }
  free(base);
  if (!achou) { genPadrao(); if (genAtivo) genFechar(); }
  return 1;
}
static void genPedir(void) {
  const GencatItem *it = genItem();
  if (!it) return;
  genAtivo = genNova = 1;
  genN = genAlvoN = genLido = genVazias = 0;
  genGeracao++;
  desc_vertudo_filtro(it->base, it->tipo, it->id, genValor(it, genGen));
  refiltrar();
}
static int genMeu(void) {
  const GencatItem *it = genItem();
  return it && desc_vertudo_e(it->base, it->tipo, it->id, genValor(it, genGen));
}
static int genMaximo(void) { return buGradeCols() * BU_MAX_FILEIRAS; }
// Casa (2026-12-27): R81: in a kids profile the reader is empty while the page loads AND while the ages of its titles are
// coming: what is on screen stays, and nothing is rebuilt.
static int genEsperaIdades(int n) {
  return !n && genN && nv_idade_ativa() &&
         (desc_vertudo_carregando() || (desc_vertudo_n_bruto() > 0 && !desc_vertudo_fim()));
}
// Copies what the reader has. What is on screen stays while the reader is still empty or behind it.
static void genLer(void) {
  unsigned rev;
  int n, max = genMaximo(), i, w = 0;
  if (!genMeu()) return;
  rev = desc_vertudo_revisao();
  n = desc_vertudo_n();
  // Casa (2026-12-27): R81: in a kids profile the same pages show more titles as their ages come in.
  static unsigned genRevIdade;
  if (genLido && rev == genRevLeitor && nv_idade_revisao() == genRevIdade) return;
  if (n < genAlvoN && !desc_vertudo_fim()) return;
  if (genEsperaIdades(n)) return;
  genRevLeitor = rev; genLido = 1; genAlvoN = 0; genRevIdade = nv_idade_revisao();
  if (n > max) n = max;
  if (n > genCap) {
    CatItem *novo = realloc(genItens, sizeof *novo * (size_t)n);
    if (!novo) return;
    genItens = novo; genCap = n; temItemFoco = 0;
  }
  for (i = 0; i < n; i++)
    if (desc_vertudo_item(i, &genItens[w]) && genItens[w].imdb[0] && genItens[w].titulo[0]) w++;
  genN = w;
}
static void genMontarGrade(void) {
  int cols = buGradeCols(), k = 0;
  genLer();
  while (k < genN && nFil < BU_MAX_FILEIRAS) {
    int c = 0;
    memset(&fil[nFil], 0, sizeof fil[nFil]);
    fil[nFil].grade = 1;
    for (; c < cols && k < genN; c++, k++) fil[nFil].itens[c] = -(k + 2);
    fil[nFil++].n = c;
  }
}
// The title behind a position of the results, wherever it is kept.
static const CatItem *buItem(int v) {
  if (v <= -2) return -v - 2 < genN ? &genItens[-v - 2] : NULL;
  return cat_item(v);
}
// Where a title is in the global catalog, or -1. (cat_item wraps a negative index around: never pass it one.)
static int genNoCatalogo(const CatItem *ci) {
  int idx = ci ? cat_indice_por_imdb_tipo(ci->imdb, ci->tipo) : -1;
  if (ci && idx < 0) {   // that one knows movies and series only; an anime is found by the exact type
    const CatItem *cj;
    idx = cat_indice_por_imdb(ci->imdb);
    cj = idx >= 0 ? cat_item(idx) : NULL;
    if (!cj || strcmp(cj->tipo, ci->tipo)) idx = -1;
  }
  return idx;
}
// Its index in the global catalog, where the title page and the poster menu look for it. A title of the grid enters the
// catalog here, on being opened. fil[] keeps the grid's own number: a swap of the catalog cannot make it stale.
static int buResolver(int r, int c) {
  int v = fil[r].itens[c], idx;
  const CatItem *ci;
  if (v > -2) return v;
  if (!(ci = buItem(v))) return -1;
  idx = genNoCatalogo(ci);
  return idx >= 0 ? idx : cat_acrescentar(ci);
}

// --- Filter ------------------------------------------------------------------
// One row per CATALOG, exactly as the web builds `.search-results-row`.
// Before, this was a flat list of the whole stock, which lost the information of WHERE each result was found, and that is the
// information the subtitle "from <addon>" shows.
// NETWORK DEBOUNCE (#368). Each key press called desc_buscar: new generation, counts reset, ALL the targets (up to 16 + Nuvio)
// redone in 3 threads. On an old TV that made typing stutter. Now refiltering only NOTES the term; the request goes out when the
// text settles (BU_ESPERA_REDE_MS). The LOCAL filter stays immediate.
#define BU_ESPERA_REDE_MS 300
#define BU_COALESCE_MS    150
// Casa (2026-12-27): the wait for the answers to settle (20/12) is gone: what is on screen no longer moves, so each answer shows at once.
static int    redeImediata;        // 1 = this call fires the network without waiting
static int    redePend;            // there is a noted term that has not fired yet
static Uint32 redePendDesde;
static char   redePendTermo[BU_MAX_CONSULTA];
static char   redeDisparado[BU_MAX_CONSULTA];   // ultimo termo entregue a desc_buscar
// Casa (2026-12-28): 1 = the rows on screen are the ones montarSugestoes would make now.
static int nbSugestoesUguali(void);
static int popUguali(void) {
  if (ajustes_busca_grade()) return nbSugestoesUguali();   // Casa (2026-12-29)
  int v[BU_MAX_POR_FIL], q = 0;
  for (int r = 0, nCat = cat_n_fileiras(); r < nCat && q < 2; r++) {
    const int n = sugestaoLinha(cat_fileira(r), v);
    if (n < 3) continue;
    if (q >= nFil || fil[q].n != n || memcmp(fil[q].itens, v, sizeof *v * (size_t)n)) return 0;
    q++;
  }
  return q == nFil;
}
// Addon rows of the PREVIOUS term, kept until the first answer of the new one.
static struct { const char *titulo, *origem; int itens[BU_MAX_POR_FIL]; int n; } velho[BU_MAX_FILEIRAS];
static int    nVelho;
static Uint32 ultimoRefiltro;

static void refiltrar(void);
static int  buGradeCols(void);
static void refiltrarJa(void) { redeImediata = 1; refiltrar(); redeImediata = 0; }

// Casa (2026-12-27): 1 = nothing of this text to show yet, and something may still come.
static int buAttende(void) {
  if (sugestao || buMostrato || nConsulta < 1) return 0;
  return 1;   // buMostrato is set also when everybody answered with nothing
}
// Casa (2026-12-28): the sources, or in a kids profile the ages of what they brought.
static IdadeAttesa buEta;
static int buVem(void) { return nv_idade_attesa(&buEta, desc_buscando(), SDL_GetTicks()); }
// How far this search is: 1 = the best result can be decided, 2 = every source has answered, 4 = the people too.
static unsigned buStadioOra(void) {
  const Uint32 ora = SDL_GetTicks();
  const int fine = !buVem();
  return (fine || (buPrima && ora - buPrima >= BU_MIGLIORE_MS) || ora - buPartito >= BU_MIGLIORE_MAX_MS ? 1u : 0u) |
         (fine ? 2u : 0u) | (spotpessoa_pendente(consulta) ? 0u : 4u) |
         (buPrima && ora - buPrima >= BU_MIGLIORE_MS ? 8u : 0u);   // the page waits no longer for the people (buAttendePersone)
}
// The titles look unlike the text and TMDB has not said yet whether it is a person: showing the titles now would push them away
// a moment later. Never longer than the best result waits.
static int buAttendePersone(void) {
  const Uint32 ora = SDL_GetTicks();
  if (buTelefone() || filtroSel != BU_F_TUDO || !spotpessoa_pendente(consulta)) return 0;
  return buPrima ? ora - buPrima < BU_MIGLIORE_MS : ora - buPartito < BU_MIGLIORE_MAX_MS;
}
static int buMigliorePronto(void) {
  for (int r = 0; r < nFil; r++) if (fil[r].melhor) return fil[r].vago != 1;
  return 1;
}
// Onto the results, now or as soon as they are there.
static int buIrResultados(void) {
  if (!sugestao && nFil > 0 && buMigliorePronto() && fil[focoRes.fileira].n > 0) {
    buscasrec_registrar(consulta); painel = 1;
    return 1;
  }
  if (!buAttende() && !(buMostrato && nFil > 0)) return 0;
  buFocoPend = 1;
  return 1;
}
// Nothing of this search has been seen yet.
static void buAzzeraVisti(void) {
  memset(buMigl, 0, sizeof buMigl); memset(buMiglOk, 0, sizeof buMiglOk);
  memset(nFermo, 0, sizeof nFermo); memset(buViste, 0, sizeof buViste);
  nScarti = nRigheNote = 0; filtroMostrato = -1; buPersVista = -1;
}
static void redeDisparar(void) {
  redePend = 0;
  // Casa (2026-12-27): the text has settled: the results of the previous one leave and the skeleton takes their place.
  buPartito = SDL_GetTicks(); buPrima = 0; buStadio = 0; buRifai = 1;
  if (!sugestao) {
    nFil = 0; nPess = 0; nVelho = 0; buMostrato = 0;
    buAzzeraVisti();
    memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX);
    scrollY = scrollAlvo = 0.0f; velY = 0.0f;
    if (painel == 1) { painel = 0; buFocoPend = 1; }
  }
  snprintf(redeDisparado, sizeof redeDisparado, "%s", consulta);
  desc_buscar(consulta);
}

// Casa (2026-12-27): keeping what has been seen where it is when another answer comes in.
static unsigned buSegno(const CatItem *ci) { return ci ? (sagoma_hash(ci->imdb) * 31u + sagoma_hash(ci->tipo)) | 1u : 0u; }
static int buPagina(void) { return filtroMostrato > BU_F_TUDO; }   // which of the two memories the page on screen uses
// Row `r` has been on screen: with it, every row of titles above it.
static void buVista(int r) {
  int n = 0;
  if (sugestao || r < 0 || r >= nFil || fil[r].filtro || fil[r].melhor || (fil[r].pessoas && fil[r].vago)) return;
  for (int i = 0; i <= r; i++) n += !filEspecial(i) && !fil[i].melhor;
  if (fil[r].pessoas) {
    if (buTelefone() || filtroMostrato != BU_F_TUDO) return;
    if (buPersVista < 0) buPersVista = n;
  }
  if (n > buViste[buPagina()]) buViste[buPagina()] = n;
}
static int buFermi(int u, int cols) {   // cols = 0: classic layout
  if (!cols) return buViste[0] < 1 || nRigheNote < 1 ? 0 : rigaFine[(buViste[0] < nRigheNote ? buViste[0] : nRigheNote) - 1];
  return buViste[u] * cols < nFermo[u] ? buViste[u] * cols : nFermo[u];
}
static int buGiaVisto(int u, int cols, const CatItem *ci) {
  const unsigned s = buSegno(ci);
  if (buMiglOk[u] && s == buMigl[u]) return 1;
  for (int k = 0, n = buFermi(u, cols); k < n; k++) if (fermo[u][k] == s) return 1;
  return 0;
}
// The title that is the best one now: 1 = it takes the place of the best result.
static int buScegli(int u, unsigned segno, int esatto) {
  if (!buMiglOk[u]) {
    if (buMigl[u] && buMigl[u] != segno && nScarti < 8) buScarti[nScarti++] = buMigl[u];
    buMiglOk[u] = esatto || u || (buStadioOra() & 1u);
  }
  buMigl[u] = segno;
  return buMiglOk[u];
}
static void filTitoloChave(int r, char *dst, size_t cap) {
  snprintf(dst, cap, "%s|%s", fil[r].titulo ? fil[r].titulo : "", fil[r].origem ? fil[r].origem : "");
}
// Unified layout: `v` (catalog indices) gets the titles already seen first, in their order, and then the others as they are.
static void buTenerOrdine(int *v, int n, int u, int cols) {
  static int novo[BU_FERMI];
  static unsigned segno[BU_FERMI];
  static unsigned char preso[BU_FERMI];
  int w = 0, visti = buFermi(u, cols);
  if (n > BU_FERMI) n = BU_FERMI;
  for (int i = 0; i < n; i++) { segno[i] = buSegno(cat_item(v[i])); preso[i] = 0; }
  for (int k = 0; k < visti; k++)
    for (int i = 0; i < n; i++) if (!preso[i] && segno[i] == fermo[u][k]) { preso[i] = 1; novo[w++] = v[i]; break; }
  for (int i = 0; i < n; i++) if (!preso[i]) novo[w++] = v[i];
  memcpy(v, novo, sizeof *v * (size_t)n);
  for (nFermo[u] = 0; nFermo[u] < n; nFermo[u]++) fermo[u][nFermo[u]] = buSegno(cat_item(v[nFermo[u]]));
}
// Classic layout, with only the rows of titles in fil[]: the ones already seen first, in their order.
static void filTenerOrdine(void) {
  int w = 0, visti = buViste[0] < nRigheNote ? buViste[0] : nRigheNote;
  for (int k = 0; k < visti && w < nFil; k++) {
    // Two catalogs can have the same name: the row is the one that also holds the first title seen in it.
    const unsigned primo = fermo[0][k ? rigaFine[k - 1] : 0];
    int qual = -1;
    for (int r = w; r < nFil; r++) {
      char chave[96];
      int c;
      filTitoloChave(r, chave, sizeof chave);
      if (strcmp(chave, rigaNota[k])) continue;
      for (c = 0; c < fil[r].n; c++) if (buSegno(cat_item(fil[r].itens[c])) == primo) break;
      if (qual < 0) qual = r;
      if (c < fil[r].n) { qual = r; break; }
    }
    if (qual < 0) continue;
    if (qual != w) {
      filTroca = fil[qual];
      memmove(&fil[w + 1], &fil[w], (size_t)(qual - w) * sizeof fil[0]);
      fil[w] = filTroca;
    }
    w++;
  }
  nFermo[0] = 0;
  for (nRigheNote = 0; nRigheNote < nFil; nRigheNote++) {
    filTitoloChave(nRigheNote, rigaNota[nRigheNote], sizeof rigaNota[0]);
    for (int c = 0; c < fil[nRigheNote].n && nFermo[0] < BU_FERMI; c++) fermo[0][nFermo[0]++] = buSegno(cat_item(fil[nRigheNote].itens[c]));
    rigaFine[nRigheNote] = nFermo[0];
  }
}

// Casa (2026-12-27): the row of the people, at row `r`.
static void buFilaPersone(int r) {
  memset(&fil[r], 0, sizeof fil[r]);
  fil[r].titulo = i18n("Pessoas");
  fil[r].pessoas = 1; fil[r].n = nPess;
  for (int i = 0; i < nPess; i++) fil[r].itens[i] = i;
  if (!nPess) fil[r].vago = spotpessoa_pendente(consulta) ? 1 : 2;
}
// Casa (2026-12-27): the places that do not depend on who answers, from row `r` on: the best result (`melhorIdx`, -1 = nobody yet,
// -2 = no such place) and, on the phone, the people. Returns how many rows they take.
static int buPostiFissi(int r, int melhorIdx, int titoli, int persone) {
  int n = 0;
  if (melhorIdx != -2) {
    memset(&fil[r], 0, sizeof fil[r]);
    fil[r].melhor = 1;
    if (melhorIdx >= 0) { fil[r].itens[0] = melhorIdx; fil[r].n = 1; }
    else fil[r].vago = titoli || buVem() ? 1 : 2;
    r++; n++;
  }
  if (persone) { buFilaPersone(r); n++; }
  return n;
}
static void buPedirPessoa(int q) {   // the filmography of person `q`, opened by app.c
  memset(&pedidoP, 0, sizeof pedidoP);
  pedidoP.tipo = SPOT_PESSOA; pedidoP.indice = pess[q].ref2; pedidoP.tmdb = pess[q].tmdb;
  pedidoP.tituloTmdb = pess[q].tituloTmdb;
  snprintf(pedidoP.tituloTipo, sizeof pedidoP.tituloTipo, "%s", pess[q].tituloTipo);
  snprintf(pedidoP.nome, sizeof pedidoP.nome, "%s", pess[q].nome);
  snprintf(pedidoP.arte, sizeof pedidoP.arte, "%s", pess[q].foto);
  pedidoPessoa = 1;
}
// Is the text the name of one of the people found? The whole name, or the start of it once the surname has begun.
static int buPersonaScritta(const char *alvo) {
  const size_t n = strlen(alvo);
  for (int i = 0; i < nPess; i++) {
    char nome[160];
    normalizar(pess[i].nome, nome, sizeof nome);
    if (!strcmp(nome, alvo) || (strchr(alvo, ' ') && !strncmp(nome, alvo, n))) return 1;
  }
  return 0;
}
// TV: how many of the `righe` rows of titles stay above the people; -1 = no people (yet). `esatto` = a title is equal to the text.
static int buPersPosto(const char *alvo, int righe, int esatto) {
  if (!nPess) return -1;
  if (buPersVista >= 0) return buPersVista < righe ? buPersVista : righe;
  if (!esatto && buPersonaScritta(alvo)) return buViste[0] < righe ? buViste[0] : righe;
  return desc_buscando() ? -1 : righe;   // after the last title, and which one is the last is known only at the end
}
// TV: is there a place for the best result? Not when the only thing found is people, unless they are already standing under it.
static int buPostoMigliore(int titoli) { return titoli || desc_buscando() || buPersVista >= 0; }

#include "busca_newflix.inc"

static void refiltrar(void) {
  char alvo[BU_MAX_CONSULTA * 2];
  int anterior = -1, mesmaConsulta = !strcmp(consultaFiltrada, consulta);
  const int nFilAntes = sugestao ? 0 : nFil, nPessAntes = nPess;   // Casa (2026-12-27): see buAttende
  const Foco focoAntes = focoRes;
  int seguito = 0;                                                 // the results of this text are already on screen
  if (painel == 1) buVista(focoRes.fileira);
  // Casa (2026-12-14): the focus was on a filter chip: keep it there.
  int chipAntes = -1;
  // Casa (2026-12-22): the genre grid keeps the focus by position; the next page only adds lines under it.
  const int genSegue = genAtivo && !genNova && sugestao;
  const int genLinha = genSegue && painel == 1 ? focoRes.fileira : -1, genColuna = focoRes.coluna;
  if (mesmaConsulta && painel == 1 && focoRes.fileira < nFil && fil[focoRes.fileira].filtro)
    chipAntes = focoRes.coluna;
  if (mesmaConsulta && painel == 1 && focoRes.fileira < nFil && !filEspecial(focoRes.fileira) &&
      focoRes.coluna < fil[focoRes.fileira].n)
    anterior = fil[focoRes.fileira].itens[focoRes.coluna];
  snprintf(consultaFiltrada, sizeof consultaFiltrada, "%s", consulta);
  // Casa (2026-12-14): a changed text starts unfiltered, or "People" kept from the last search would leave
  // the new one looking empty with nothing on screen explaining why.
  if (!mesmaConsulta) { filtroSel = BU_F_TUDO; buMostrato = 0; buFocoPend = 0; }
  normalizar(consulta, alvo, sizeof alvo);
  nFil = 0; if (!buMostrato) nPess = 0;
  // Fewer than 2 characters = empty state, as on the web ("Digite ao menos 2 caracteres", type at least 2 characters). Searching
  // with one letter returns the whole stock and does not help. Instead of empty, the SUGGESTIONS (Populares). It only drops the
  // RESULTS panel: the recent-searches one lives precisely with the field empty.
  if (busca_codepoints(alvo) < 2) {
    if (painel == 1 && !sugestao) painel = 0;
    sugestao = 1;
    filtroSel = BU_F_TUDO;   // Casa (2026-12-14): a new search starts unfiltered
    redePend = 0; nVelho = 0; redeDisparado[0] = 0; buMostrato = 0; buFocoPend = 0;
    if (genAtivo) genMontarGrade();
    else if (ajustes_busca_grade()) nbMontarSugestoes();   // Casa (2026-12-29)
    else montarSugestoes();
    goto montado;
  }
  sugestao = 0;
  // Casa (2026-12-22): text can come from the phone or by voice with the focus on the pills, which now leave.
  genAberto = 0;
  if (painel >= 3) painel = 0;
  spotpessoa_pedir(consulta, SDL_GetTicks());
  gerPessoa = spotpessoa_geracao();

  // NETWORK SEARCH. The screen only filtered what was already in memory (the first ~12 rows of each home catalog), so any title
  // outside that simply did not exist for the search. It fires and returns at once; the result appears by itself when it arrives,
  // because refiltering runs on every key and desc_busca_n only answers for the current term.
  // THE TERM THAT GOES TO THE ADDONS IS WHAT THE PERSON WROTE (#176), not the folded one. `alvo` is the form without accent and
  // without case, good for the LOCAL filter; sent to a localized addon it loses precisely what the addon indexes ("Ștefan",
  // "Друзья"). The addon does its own matching.
  if (!strcmp(consulta, redeDisparado)) { redePend = 0; desc_buscar(consulta); }   // same term: only checks the switch
  else if (redeImediata) redeDisparar();
  else {
    // The clock only restarts when the TEXT changes; an answer that redraws the screen with the same text may not postpone the request.
    if (!redePend || strcmp(consulta, redePendTermo)) {
      redePendDesde = SDL_GetTicks();
      snprintf(redePendTermo, sizeof redePendTermo, "%s", consulta);
    }
    redePend = 1;
  }
  // Casa (2026-12-27): not ready. While the person is still typing the previous results stay as they are; once the request is out
  // the page is empty and the skeleton is drawn in it.
  if (redePend) {
    if (nFilAntes) { nFil = nFilAntes; nPess = nPessAntes; return; }
    goto montado;
  }
  seguito = buMostrato && mesmaConsulta;
  buMostrato = 1; buRifai = 0; buStadio = buStadioOra();
  if (!seguito) buAzzeraVisti();

  // ONE ROW PER QUERIED CATALOG, with the origin underneath, the same as the web, which builds a `.search-results-row` per catalog
  // instead of a single list.
  //
  // Before, only Cinemeta was queried and everything fell into one row called "Resultados da busca". With ten targets in one list the
  // owner could not tell where anything came from, and the results of the slow addon seemed never to arrive (they did arrive; they
  // sat at the end of a row of 12 that was already full of Cinemeta).
  //
  // The items enter the global catalog through cat_acrescentar_lote because the screen opens a title by CATALOG INDEX: a result that lived
  // only here would not be openable.
  // #311: the Nuvio catalog can go to the END of the targets (step 1) or not be queried at all (desc_busca_*); Continuar assistindo, which comes
  // from the local rows below, does not change place. The "source" under the group disappears with the setting or when there is only one active search source.
  // ONE cat_acrescentar_lote PER refilter (#368): each call copies the whole catalog (CatItem = 16 KB) under the lock, on the drawing thread.
  // Before, it was one per target with a new title. Phase A builds the rows and gathers the new ones from ALL the targets (marker -(k+2) in itens[]);
  // phase B appends them all at once and resolves.
  { int alvoIdx, passo, nAlvos = desc_busca_n_alvos();
    // Only the remote targets add items in this batch. The local rows use existing indices: do not reserve 32 rows of CatItem for them.
    int capNovos = (nAlvos < BU_MAX_FILEIRAS ? nAlvos : BU_MAX_FILEIRAS) * BU_MAX_POR_FIL;
    int nuvioDepois = ajustes_busca_nuvio() == 1;
    int mostraFonte = ajustes_busca_origem() && desc_busca_n_fontes() > 1;
    int chegou = desc_busca_chegou(consulta);
    int fil0 = nFil, nNovos = 0, k;
    CatItem *novos = NULL;
    int *idxNovos = NULL;
    for (passo = 0; passo < (nuvioDepois ? 2 : 1); passo++)
     for (alvoIdx = 0; alvoIdx < nAlvos && nFil < BU_MAX_FILEIRAS; alvoIdx++) {
      int nRem = desc_busca_alvo_n(alvoIdx, consulta), i, achou = 0;
      if (nRem <= 0) continue;
      if (nuvioDepois && (desc_busca_alvo_nuvio(alvoIdx) != 0) != (passo == 1)) continue;
      for (i = 0; i < nRem && achou < BU_MAX_POR_FIL; i++) {
        CatItem it;
        int idx;
        if (!desc_busca_alvo_item(alvoIdx, i, &it)) continue;
        idx = it.imdb[0] ? cat_indice_por_imdb(it.imdb) : -1;
        if (idx < 0 && it.imdb[0]) {   // ja juntado por outro alvo neste refiltrar?
          for (k = 0; k < nNovos; k++)
            if (!strcmp(novos[k].imdb, it.imdb)) { idx = -(k + 2); break; }
        }
        if (idx >= 0 || idx <= -2) {
          fil[nFil].itens[achou++] = idx;
        } else {
          if (!novos) {
            novos = malloc(sizeof(CatItem) * (size_t)capNovos);
            idxNovos = malloc(sizeof(int) * (size_t)capNovos);
            if (!novos || !idxNovos) { free(novos); free(idxNovos); novos = NULL; idxNovos = NULL; break; }
          }
          if (nNovos >= capNovos) break;
          novos[nNovos] = it;
          fil[nFil].itens[achou++] = -(nNovos + 2);
          nNovos++;
        }
      }
      if (achou > 0) {
        fil[nFil].titulo = desc_busca_alvo_titulo(alvoIdx);
        fil[nFil].origem = mostraFonte ? desc_busca_alvo_addon(alvoIdx) : NULL;
        fil[nFil].n = achou;
        nFil++;
      }
    }
    if (nNovos > 0) {
      int entraram = cat_acrescentar_lote(novos, nNovos, idxNovos);
      for (k = fil0; k < nFil; k++) {
        int r, w = 0;
        for (r = 0; r < fil[k].n; r++) {
          int v = fil[k].itens[r];
          if (v <= -2) { int q = -v - 2; v = q < entraram ? idxNovos[q] : -1; }
          // The ones that did not fit (catalog at the cap) come out COMPACTED: a hole in the middle would point the card at the wrong item.
          if (v >= 0) fil[k].itens[w++] = v;
        }
        fil[k].n = w;
      }
      { int w = fil0;
        for (k = fil0; k < nFil; k++) if (fil[k].n > 0) { if (w != k) fil[w] = fil[k]; w++; }
        nFil = w; }
    }
    free(novos); free(idxNovos);
    // WITHOUT FLICKERING: until the first answer of the new term, the rows of the previous term stay. With an answer (even an empty one), only what belongs to the current term.
    if (chegou) {
      nVelho = 0;
      for (k = fil0; k < nFil && nVelho < BU_MAX_FILEIRAS; k++, nVelho++) {
        velho[nVelho].titulo = fil[k].titulo; velho[nVelho].origem = fil[k].origem;
        velho[nVelho].n = fil[k].n;
        memcpy(velho[nVelho].itens, fil[k].itens, sizeof velho[nVelho].itens);
      }
    } else if (nFil == fil0) {
      for (k = 0; k < nVelho && nFil < BU_MAX_FILEIRAS; k++, nFil++) {
        fil[nFil].titulo = velho[k].titulo; fil[nFil].origem = velho[k].origem;
        fil[nFil].n = velho[k].n;
        memcpy(fil[nFil].itens, velho[k].itens, sizeof velho[k].itens);
      }
    }
  }

  int nCat = cat_n_fileiras();
  for (int r = 0; r < nCat && nFil < BU_MAX_FILEIRAS; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf) break;
    if (!strcmp(cf->tipo, "scout")) continue;   // Casa (05/12/2026): hidden hero row, its titles are already elsewhere
    if (desc_busca_base_oculta(cf->base)) continue;   // "Buscar no Cinemeta" desligado
    int achou = 0;
    for (int i = 0; i < cf->n && achou < BU_MAX_POR_FIL; i++) {
      const CatItem *ci = cat_item(cf->ini + i);
      if (!ci) continue;
      char titulo[320];
      normalizar(ci->titulo, titulo, sizeof titulo);
      if (strstr(titulo, alvo) && !nv_idade_oculta(ci)) fil[nFil].itens[achou++] = cf->ini + i;
    }
    if (!achou) continue;
    fil[nFil].titulo = cf->titulo;
    // `catalogAddonNameEnabled` decides the "de <addon>" line under the row's title. The data does NOT exist on this side: `CatFileira` holds the key,
    // title, type and the window in the vector; the addon name stays in addons.c and the row does not carry it. Until descoberta.c passes this field on,
    // the line is not drawn; writing the TYPE ("movie") in its place would be worse than the absence, because it would read as if it were the origin.
    fil[nFil].origem = NULL;
    fil[nFil].n = achou;
    nFil++;
  }

  // THE BEST RESULT (mockup): one title leaves its row and becomes an entry of its own, of one item, drawn like the large tile.
  // Focus, opening and wave treat this entry like any row.
  // Casa (2026-12-14): it used to be the first title of the first row, whatever it was. Now every title is scored against the
  // text (same text, starts with it, a word starts with it...) and the best one wins; a tie goes to whoever its addon listed
  // first, which is the addon's own relevance. With no title matching the text (the addon matched on something else) that is
  // again the first title of the first row.
  for (int i = 0; i < nFil; i++) { fil[i].melhor = 0; fil[i].pessoas = 0; fil[i].filtro = 0; fil[i].grade = 0; fil[i].vago = 0; }
  if (!buUnida()) {
    int br = -1, bc = 0, bp = -1, melhorIdx = -1, voto = 0;
    filtroSel = BU_F_TUDO;
    if (nFil > BU_MAX_FILEIRAS - 2) nFil = BU_MAX_FILEIRAS - 2;
    for (int r = 0; r < nFil; r++)
      for (int c = 0; c < fil[r].n; c++) {
        const CatItem *ci = cat_item(fil[r].itens[c]);
        char titulo[320];
        int p;
        if (!ci) continue;
        normalizar(ci->titulo, titulo, sizeof titulo);
        p = busca_pontuar(titulo, alvo);
        if (p > voto) voto = p;
        p = p * 100000 - c * 100 - r;
        if (buMiglOk[0] && buSegno(ci) == buMigl[0]) p = 0x7fffffff;   // Casa (2026-12-27): the best result stays the one on screen
        else if (!buMiglOk[0] && buGiaVisto(0, 0, ci)) p -= 100000000;                 // and a poster already seen does not leave its row for it
        if (br < 0 || p > bp) { br = r; bc = c; bp = p; }
      }
    if (!seguito && voto < 3 && buAttendePersone()) { nFil = 0; buMostrato = 0; goto montado; }   // Casa (2026-12-27)
    if (br >= 0) {
      const int cand = fil[br].itens[bc];
      int w = 0;
      if (buScegli(0, buSegno(cat_item(cand)), bp > 400000)) melhorIdx = cand;
      // The chosen title leaves EVERY row it was in, and a row left empty goes away.
      // Casa (2026-12-27): also while it is not decided yet, or deciding would move the rest. A title that gave its place to a better
      // one enters its row at the end.
      for (int r = 0; r < nFil; r++) {
        int k = 0, fondo[BU_MAX_POR_FIL], nf = 0;
        for (int c = 0; c < fil[r].n; c++) {
          const int v = fil[r].itens[c];
          int j;
          if (v == cand) continue;
          for (j = 0; j < nScarti; j++) if (buSegno(cat_item(v)) == buScarti[j]) break;
          if (j < nScarti) fondo[nf++] = v; else fil[r].itens[k++] = v;
        }
        for (int j = 0; j < nf; j++) fil[r].itens[k++] = fondo[j];
        fil[r].n = k;
        if (k > 0) { if (w != r) fil[w] = fil[r]; w++; }
      }
      nFil = w;
    }
    filTenerOrdine();
    montarPessoas(alvo);
    // PEOPLE. Casa (2026-12-27): right under the best result, as in the unified layout: a place that does not depend on how many
    // rows have arrived. Both places are kept also while they are empty.
    // On the TV they come after the titles (buPersPosto).
    if (!buTelefone()) {
      const int pers = buPersPosto(alvo, nFil, voto >= 5);
      if (pers >= 0) {
        memmove(&fil[pers + 1], &fil[pers], (size_t)(nFil - pers) * sizeof fil[0]);
        buFilaPersone(pers); nFil++;
      }
      if ((br >= 0 || nFil > 0) && buPostoMigliore(br >= 0)) {   // the only title found is the best result, with no row under it
        memmove(&fil[1], &fil[0], (size_t)nFil * sizeof fil[0]);
        nFil += buPostiFissi(0, melhorIdx, br >= 0, 0);
      }
    } else if (br >= 0 || nPess > 0) {
      memmove(&fil[2], &fil[0], (size_t)nFil * sizeof fil[0]);
      nFil += 2;
      buPostiFissi(0, melhorIdx, br >= 0, 1);
    }
  } else {
    // UNIFIED: flatten the rows into one list (each catalog index once), keep the chosen kind, order by score.
    static int plano[BU_MAX_FILEIRAS * BU_MAX_POR_FIL], pontos[BU_MAX_FILEIRAS * BU_MAX_POR_FIL];
    // Casa (2026-12-14): the same film arrives from two addons under two ids ("tt1160419" and "tmdb:438631") and so as
    // two catalog entries: "dune" showed the 2021 film four times. What was kept, in arrival order, for
    // busca_mesma_obra (cautious on purpose: see buscanorm.h). vistoTit is the normalised title.
    static int vistoIdx[BU_MAX_FILEIRAS * BU_MAX_POR_FIL], vistoAno[BU_MAX_FILEIRAS * BU_MAX_POR_FIL];
    static char vistoTit[BU_MAX_FILEIRAS * BU_MAX_POR_FIL][160];
    const int cols = buGradeCols();
    int nPl = 0, pl, u;
    if (filtroSel < 0 || filtroSel >= BU_F_N || ajustes_busca_grade()) filtroSel = BU_F_TUDO;
    u = filtroSel != BU_F_TUDO;
    if (u && filtroMostrato != filtroSel) { buMigl[1] = 0; buMiglOk[1] = nFermo[1] = buViste[1] = 0; }   // Casa (2026-12-27): another page
    if (filtroSel != BU_F_PESSOAS)
      for (int r = 0; r < nFil; r++)
        for (int c = 0; c < fil[r].n; c++) {
          int idx = fil[r].itens[c], k, p;
          const CatItem *ci = cat_item(idx);
          char titulo[320];
          if (!ci) continue;
          if (filtroSel == BU_F_FILMES && strcmp(ci->tipo, "movie")) continue;
          if (filtroSel == BU_F_SERIES && strcmp(ci->tipo, "series") && strcmp(ci->tipo, "anime")) continue;
          for (k = 0; k < nPl; k++) if (plano[k] == idx) break;
          if (k < nPl) continue;
          normalizar(ci->titulo, titulo, sizeof titulo);
          { int ano = busca_ano(ci->meta), j;
            for (j = 0; j < nPl; j++) {
              const CatItem *cj = cat_item(vistoIdx[j]);
              if (cj && busca_mesma_obra(cj->imdb, cj->tipo, cj->tmdb, vistoTit[j], vistoAno[j],
                                         ci->imdb, ci->tipo, ci->tmdb, titulo, ano)) break;
            }
            if (j < nPl) {
              // The copy with an IMDb id wins the place of the one without: it is the id every addon answers to, so
              // the detail and the sources open best from it. The position (the score) stays that of the first.
              const CatItem *cj = cat_item(vistoIdx[j]);
              // Casa (2026-12-27): unless one of the two has been seen: that one stays, or its poster would change under the eyes.
              if (cj && !buGiaVisto(u, cols, cj) &&
                  (buGiaVisto(u, cols, ci) || (strncmp(cj->imdb, "tt", 2) && !strncmp(ci->imdb, "tt", 2)))) {
                for (k = 0; k < nPl; k++) if (plano[k] == vistoIdx[j]) { plano[k] = idx; break; }
                vistoIdx[j] = idx;
              }
              continue;
            }
            vistoIdx[nPl] = idx; vistoAno[nPl] = ano;
            snprintf(vistoTit[nPl], sizeof vistoTit[nPl], "%s", titulo); }
          p = busca_pontuar(titulo, alvo) * 100000 - c * 100 - r;
          // Insertion keeps the list ordered; equal scores cannot happen (row and column are in the score).
          for (k = nPl; k > 0 && pontos[k - 1] < p; k--) { plano[k] = plano[k - 1]; pontos[k] = pontos[k - 1]; }
          plano[k] = idx; pontos[k] = p;
          nPl++;
        }
    // Casa (2026-12-27): the best result first (see buScegli), then the grid: what has been seen keeps its place.
    int deciso = 0;
    const int uguale = nPl > 0 && pontos[0] > 400000;
    if (!seguito && (nPl < 1 || pontos[0] <= 200000) && buAttendePersone()) { nFil = 0; buMostrato = 0; goto montado; }
    if (nPl > 0) {
      int b = 0;
      if (buMiglOk[u])
        for (int k = 0; k < nPl; k++) if (buSegno(cat_item(plano[k])) == buMigl[u]) { b = k; break; }
      if (!buMiglOk[u])   // a poster already seen does not leave the grid for it
        while (b < nPl - 1 && buGiaVisto(u, cols, cat_item(plano[b]))) b++;
      deciso = buScegli(u, buSegno(cat_item(plano[b])), pontos[b] > 400000);
      { const int v = plano[b]; memmove(&plano[1], &plano[0], (size_t)b * sizeof plano[0]); plano[0] = v; }
      // Casa (2026-12-29): in the Newflix page the best result is the first of the grid.
      { const int fora = !ajustes_busca_grade(); buTenerOrdine(plano + fora, nPl - fora, u, cols); }
    }
    montarPessoas(alvo);
    nFil = 0;
    if (ajustes_busca_grade()) {
      // Casa (2026-12-29): only the titles, the best one first; the people are in the list on the left. Until the first place is
      // decided the page stays a skeleton, or the first poster would change under the eyes.
      if (nPl > 0 && !deciso) { buMostrato = 0; goto montado; }
      nbLinhas(plano, nPl);
    } else
    // Nothing at all and no filter chosen: the empty state of the screen, as in the classic layout. With a filter chosen
    // the chips stay, or there would be no way back to "Tudo".
    if (!buTelefone()) {
      // Casa (2026-12-27): the page of the TV: chips, best result, the other titles under their own name, people (buPersPosto).
      const int titoli = filtroSel != BU_F_PESSOAS, righe = nPl > 1 ? (nPl - 1 + cols - 1) / cols : 0;
      const int pers = !titoli ? 0 : filtroSel == BU_F_TUDO ? buPersPosto(alvo, righe, uguale) : -1;
      if (nPl > 0 || pers >= 0 || filtroSel != BU_F_TUDO) {
        int riga = 0;
        memset(&fil[0], 0, sizeof fil[0]);
        fil[0].filtro = 1; fil[0].n = BU_F_N;
        for (int i = 0; i < BU_F_N; i++) fil[0].itens[i] = i;
        nFil = 1;
        if (titoli && (filtroSel != BU_F_TUDO || buPostoMigliore(nPl > 0)))
          nFil += buPostiFissi(nFil, deciso ? plano[0] : -1, nPl > 0, 0);
        for (pl = 1; nFil < BU_MAX_FILEIRAS; riga++) {
          int k = 0;
          // The people at their place, and in the last row there is if the titles are too many.
          if (pers >= 0 && (riga == pers || (riga < pers && nFil == BU_MAX_FILEIRAS - 1))) { buFilaPersone(nFil++); riga = pers; if (nFil >= BU_MAX_FILEIRAS) break; }
          if (pl >= nPl) break;
          memset(&fil[nFil], 0, sizeof fil[nFil]);
          fil[nFil].grade = 1;
          if (pl == 1) fil[nFil].titulo = i18n("Outros resultados");
          while (k < cols && pl < nPl) fil[nFil].itens[k++] = plano[pl++];
          fil[nFil++].n = k;
        }
      }
    } else if (nPl > 0 || nPess > 0 || filtroSel != BU_F_TUDO) {
      const int persone = filtroSel == BU_F_TUDO || filtroSel == BU_F_PESSOAS, titoli = filtroSel != BU_F_PESSOAS;
      memset(&fil[0], 0, sizeof fil[0]);
      fil[0].filtro = 1; fil[0].n = BU_F_N;
      for (int i = 0; i < BU_F_N; i++) fil[0].itens[i] = i;
      nFil = 1 + buPostiFissi(1, titoli ? (deciso ? plano[0] : -1) : -2, nPl > 0, persone);
      pl = 1;
      while (pl < nPl && nFil < BU_MAX_FILEIRAS) {
        int k = 0;
        memset(&fil[nFil], 0, sizeof fil[nFil]);
        fil[nFil].grade = 1;
        while (k < cols && pl < nPl) fil[nFil].itens[k++] = plano[pl++];
        fil[nFil].n = k;
        nFil++;
      }
    }
  }
  // Casa (2026-12-27): nothing yet and somebody has still to answer: that is not "nothing found".
  if (!nFil && (buVem() || spotpessoa_pendente(consulta))) buMostrato = 0;
montado:
  // Whoever was already on screen inherits the wave state; whoever was not is new.
  { char chaveAntes[BU_MAX_FILEIRAS][96];
    Uint32 entraAntes[BU_MAX_FILEIRAS];
    int novaAntes[BU_MAX_FILEIRAS];
#ifdef NV_TOUCH_UI
    int livresAntes[BU_MAX_FILEIRAS], toqueAntes = toqueFileira;
    float scrollAntes[BU_MAX_FILEIRAS];
    memcpy(livresAntes, toqueLivreX, sizeof livresAntes);
    memcpy(scrollAntes, scrollX, sizeof scrollAntes);
    memset(toqueLivreX, 0, sizeof toqueLivreX); toqueFileira = -1;
#endif
    memcpy(chaveAntes, filChave, sizeof chaveAntes);
    memcpy(entraAntes, filEntraEm, sizeof entraAntes);
    memcpy(novaAntes, filNova, sizeof novaAntes);
    for (int r = 0; r < BU_MAX_FILEIRAS; r++) {
      filChave[r][0] = 0; filNova[r] = 0; filEntraEm[r] = 0;
      if (r >= nFil) continue;
      // Casa (2026-12-14): the chips and the grid lines have no title; they get a key of their own so a line already on
      // screen does not enter again on every letter.
      if (fil[r].filtro) snprintf(filChave[r], sizeof filChave[r], "#chips");
      else if (fil[r].grade && genAtivo && sugestao) snprintf(filChave[r], sizeof filChave[r], "#gen%u-%d", genGeracao, r);
      else if (fil[r].grade) snprintf(filChave[r], sizeof filChave[r], "#grade%d", r);
      else filTitoloChave(r, filChave[r], sizeof filChave[r]);
      filNova[r] = 1;
      for (int k = 0; k < BU_MAX_FILEIRAS; k++)
        if (chaveAntes[k][0] && !strcmp(chaveAntes[k], filChave[r])) {
          filNova[r] = novaAntes[k]; filEntraEm[r] = entraAntes[k];
#ifdef NV_TOUCH_UI
          if (buTelefone() && mesmaConsulta && livresAntes[k]) {
            toqueLivreX[r] = 1; scrollX[r] = scrollAntes[k]; velX[r] = 0.0f;
          }
          if (buTelefone() && mesmaConsulta && k == toqueAntes) toqueFileira = r;
#endif
          break;
        }
    }
    // Casa (2026-12-27): the skeleton was already standing there: the rows take its place where they are.
    if ((buSagomaVista || seguito) && nFil > 0 && !buAttende()) {
      for (int r = 0; r < nFil; r++) { filNova[r] = 0; filEntraEm[r] = 0; }
      buSagomaVista = 0;
    } }

  int cols[BU_MAX_FILEIRAS];
  for (int i = 0; i < nFil; i++) cols[i] = fil[i].n;
  focus_iniciar(&focoRes, nFil > 0 ? nFil : 1, nFil > 0 ? cols : (int[]){ 1 });
  // Casa (2026-12-27): the rows seen keep their number: the focus stays where it is, on a person too.
  if (seguito && filtroMostrato == filtroSel && painel == 1 && focoAntes.fileira < nFil && fil[focoAntes.fileira].n > 0) {
    memcpy(focoRes.colunaLembrada, focoAntes.colunaLembrada, sizeof focoRes.colunaLembrada);
    focoRes.fileira = focoAntes.fileira;
    focoRes.coluna = focoAntes.coluna < fil[focoRes.fileira].n ? focoAntes.coluna : fil[focoRes.fileira].n - 1;
  }
  if (anterior >= 0) {
    int encontrado = 0;
    for (int r = 0; r < nFil && !encontrado; r++)
      for (int c = 0; c < (filEspecial(r) ? 0 : fil[r].n); c++)   // Casa (2026-12-27): chips and people hold no catalog index
        if (fil[r].itens[c] == anterior) {
          focoRes.fileira = r; focoRes.coluna = c;
          focoRes.colunaLembrada[r] = c;
          encontrado = 1; break;
        }
  }
  // Casa (2026-12-14): unified layout. The focus that was on a chip stays on it; otherwise the first time the chips
  // show up the focus waits on the row below them, so coming from the keyboard lands on the best result, not on a filter.
  if (nFil > 0 && fil[0].filtro) {
    if (chipAntes >= 0) { focoRes.fileira = 0; focoRes.coluna = chipAntes < fil[0].n ? chipAntes : 0; }
    else if (focoRes.fileira == 0) {
      int r = 1;
      while (r < nFil && fil[r].n <= 0) r++;   // Casa (2026-12-27): not on a place still empty
      if (r < nFil) { focoRes.fileira = r; focoRes.coluna = 0; }
    }
    // Going back up to the chips lands on the one that is selected.
    focoRes.colunaLembrada[0] = chipAntes >= 0 ? focoRes.coluna : filtroSel;
  }
  if (nFil > 0 && fil[focoRes.fileira].n <= 0)   // Casa (2026-12-27): classic layout: the first place is still empty
    for (int r = 0; r < nFil; r++) if (fil[r].n > 0) { focoRes.fileira = r; focoRes.coluna = 0; break; }
  if (genLinha >= 0 && genAtivo && sugestao && nFil > 0) {
    focoRes.fileira = genLinha < nFil ? genLinha : nFil - 1;
    focoRes.coluna = genColuna < fil[focoRes.fileira].n ? genColuna : fil[focoRes.fileira].n - 1;
    focoRes.colunaLembrada[focoRes.fileira] = focoRes.coluna;
  }
  if (nFil == 0 && painel == 1) painel = genAtivo && sugestao ? 3 : 0;
  // Casa (2026-12-22): a page added to the genre grid leaves the posters already there as they are (no second fade).
  // Casa (2026-12-27): nor does a late answer: the rows on screen kept their places, and so do the focus and the pictures.
  if (!(genSegue && genAtivo && sugestao) && !(seguito && filtroMostrato == filtroSel) &&
      !(ajustes_busca_grade() && sugestao && mesmaConsulta && !genNova)) { memset(animRes, 0, sizeof animRes); memset(revRes, 0, sizeof revRes); }
  if (!mesmaConsulta || genNova) {
    genNova = 0;
#ifdef NV_TOUCH_UI
    toqueBuscaLimpar();
#endif
    memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX);
    scrollY = scrollAlvo = 0.0f; velY = 0.0f;
  }
  if (buMostrato) filtroMostrato = filtroSel;
  if (buFocoPend && buMostrato && (!nFil || (buMigliorePronto() && fil[focoRes.fileira].n > 0))) {
    buFocoPend = 0;
    if (nFil > 0 && painel == 0) { buscasrec_registrar(consulta); painel = 1; campoFoco = 0; }
  }
  if (ajustes_busca_grade()) nbMontarLista();   // Casa (2026-12-29)
}

static float buPasso(void);
static float buCartazW(void);
static const char *buCartazArte(const CatItem *ci);

// --- Recent searches --------------------------------------------------------
// WHEN A SEARCH COUNTS AS DONE. Not on every letter: refiltering runs per key, and recording there would fill the list with "ma", "mat", "matr".
// It counts when the owner SHOWS that the search served: entered the results, opened a title, left the screen or erased the field with a result on screen
// (saw it and gave up; what they saw is still what they searched), or redid it through the pill. The 2-character limit and the dedupe live in buscasrec.c.
static void registrarConsulta(void) {
  if (nConsulta >= 2 && nFil > 0) buscasrec_registrar(consulta);
}

// Casa (2026-12-22): the genre grid takes their place.
static int recentesVisiveis(void) { return nConsulta == 0 && !genAtivo && buscasrec_n() > 0; }
// REAL results (and not the suggestions of the empty field).
static int temResultados(void) { return !sugestao && nFil > 0; }

static void recentesAjustarFoco(void) {
  int n = buscasrec_n();
  if (focoRec > n) focoRec = n;
  if (focoRec < 0) focoRec = 0;
  if (n == 0 && painel == 2) painel = 0;
}

// Entering the list from the keyboard: the pill of the nearest line, at the height of the focused key, the same continuity the keyboard->results bridge has.
// Without geometry yet (first frame), the first pill.
static void recentesEntrar(void) {
  float ky = BU_KB_Y + BU_KB_PAD + focoKb.fileira * BU_KB_PASSO + BU_TECLA_W * 0.5f;
  float melhor = 1e9f;
  int i;
  painel = 2;
  focoRec = 0;
  for (i = 0; i < nRecLayout; i++) {
    float d = recRect[i].y + recRect[i].h * 0.5f - ky;
    if (d < 0) d = -d;
    if (d < melhor - 0.5f) { melhor = d; focoRec = i; }
  }
  recentesAjustarFoco();
}

// --- Browse by genre (R68): pills, menu and keys --------------------------------
static GfxRect genPilula(int i) {
  static const float L[BU_G_N] = { 268.0f, 484.0f, 368.0f };   // of the 1152 px column; the rest in proportion
  float k = (BU_DIR - BU_RES_X - 2.0f * BU_GEN_VAO) / (L[0] + L[1] + L[2]), x = BU_RES_X;
  for (int j = 0; j < i; j++) x += L[j] * k + BU_GEN_VAO;
  if (rtl_ativo()) x = BU_RES_X + BU_DIR - x - L[i] * k;
  return (GfxRect){ x, genY(), L[i] * k, BU_GEN_H };
}
// Onto the pills: the one nearest to `cx`.
static void genEntrar(float cx) {
  float melhor = 1e9f;
  painel = 3; genAberto = 0;
  for (int i = 0; i < BU_G_N; i++) {
    GfxRect p = genPilula(i);
    float d = fabsf(p.x + p.w * 0.5f - cx);
    if (d < melhor) { melhor = d; genFoco = i; }
  }
}
static int genMenuN(int m) {
  const GencatItem *it = genItem();
  int n = 0;
  if (m == BU_G_CAT) return genVista.n[genTipo];
  if (m == BU_G_GENERO) return it ? it->n + (it->soGenero ? 0 : 1) : 0;
  for (int t = 0; t < GENCAT_TIPOS; t++) n += genVista.n[t] > 0;
  return n;
}
// Row <-> type: a type without catalogs has no row.
static int genTipoDaLinha(int k) {
  for (int t = 0; t < GENCAT_TIPOS; t++) if (genVista.n[t] > 0 && k-- == 0) return t;
  return genTipo;
}
static int genMenuAtual(int m) {
  int k = 0;
  if (m == BU_G_CAT) return genCat;
  if (m == BU_G_GENERO) return genGen;
  for (int t = 0; t < genTipo; t++) k += genVista.n[t] > 0;
  return k;
}
static const char *genMenuTexto(int m, int k) {
  static const char *const TIPO[GENCAT_TIPOS] = { "Filmes", "Séries", "Anime" };
  const GencatItem *it = genItem();
  if (m == BU_G_TIPO) return i18n(TIPO[genTipoDaLinha(k)]);
  if (m == BU_G_CAT) return k < genVista.n[genTipo] ? i18n(genVista.v[genTipo][k].nome) : "";
  if (!it) return "";
  if (!it->soGenero && k == 0) return i18n("Todos os gêneros");
  return i18n(desc_genero_pt(genValor(it, k)));
}
static void genEscolher(int m, int k) {
  char genero[128];
  snprintf(genero, sizeof genero, "%s", genValor(genItem(), genGen));
  if (genAtivo && k == genMenuAtual(m)) return;
  if (m == BU_G_TIPO) {
    int t = genTipoDaLinha(k);
    if (t != genTipo) { genTipo = t; genCat = 0; }
  } else if (m == BU_G_CAT) genCat = k;
  // The genre is kept where the new catalog also has it.
  genGen = m == BU_G_GENERO ? k : genLinhaDe(genItem(), genero);
  genPedir();
}
static int genErroNaTela(void) { return genAtivo && sugestao && nFil == 0 && genMeu() && desc_vertudo_erro(); }
static void genTentar(void) { desc_vertudo_mais(); }
static void genDescer(void) {
  GfxRect p = genPilula(genFoco);
  float cx = p.x + p.w * 0.5f, melhor = 1e9f;
  if (genErroNaTela()) { painel = 4; return; }
  if (recentesVisiveis() && nRecLayout > 0) {
    painel = 2; focoRec = 0;
    for (int i = 0; i < nRecLayout && recLin[i] == 0; i++) {
      float d = fabsf(recRect[i].x + recRect[i].w * 0.5f - cx);
      if (d < melhor) { melhor = d; focoRec = i; }
    }
    recentesAjustarFoco();
  } else if (nFil > 0) {
    int c = (int)((rtl_ativo() ? BU_DIR - cx : cx - BU_RES_X) / buPasso());
    if (c >= fil[0].n) c = fil[0].n - 1;
    painel = 1; focoRes.fileira = 0; focoRes.coluna = c < 0 ? 0 : c; focoRes.colunaLembrada[0] = focoRes.coluna;
  }
}
static void genEvento(SDL_Keycode k, int repete) {
  const int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !repete;
  if (painel == 4) {
    if (ok) genTentar();
    else if (k == SDLK_UP) painel = 3;
    else if (k == (rtl_ativo() ? SDLK_RIGHT : SDLK_LEFT) || k == SDLK_TAB) painel = 0;
    return;
  }
  if (genAberto) {
    if (ok) { genAberto = 0; genEscolher(genMenu, genCur); }
    else if (k == SDLK_UP && genCur > 0) genCur--;
    else if (k == SDLK_DOWN && genCur < genMenuN(genMenu) - 1) genCur++;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_TAB) genAberto = 0;
    return;
  }
  switch (k) {
    case SDLK_LEFT:
      if (rtl_ativo()) { if (genFoco < BU_G_N - 1) genFoco++; }
      else if (genFoco > 0) genFoco--; else painel = 0;
      break;
    case SDLK_RIGHT:
      if (rtl_ativo()) { if (genFoco > 0) genFoco--; else painel = 0; }
      else if (genFoco < BU_G_N - 1) genFoco++;
      break;
    case SDLK_TAB:   painel = 0; break;
    case SDLK_UP:    if (ajustes_menu_topo()) sair = 1; break;
    case SDLK_DOWN:  genDescer(); break;
    default:
      if (ok && genMenuN(genFoco) > 0) {
        genMenu = genFoco; genAberto = 1;
        genCur = genMenuAtual(genMenu);
        genTopo = genCur - BU_GEN_VIS / 2;   // the drawing keeps it inside the list
      }
      break;
  }
}
// Back: closes the menu, then the grid gives its place back to the start page. 0 = not its business.
static int genVoltar(void) {
  if (painel == 3 && genAberto) { genAberto = 0; return 1; }
  if (painel == 4) { painel = 3; return 1; }
  if (painel == 1 && genAtivo && sugestao) { genEntrar(rtl_ativo() ? BU_DIR - focoRes.coluna * buPasso() - buCartazW() * 0.5f : BU_RES_X + focoRes.coluna * buPasso() + buCartazW() * 0.5f); return 1; }
  if (painel == 3 && genAtivo) { genFechar(); painel = 3; refiltrar(); return 1; }
  return 0;
}
static void genAtualizar(float dt) {
  if (buTelefone() || buUmaColuna()) {
    if (painel >= 3) painel = 0;
    if (genAtivo) { genFechar(); refiltrar(); }
    return;
  }
  // With search results on screen the new list waits for the empty field: there is nothing to rebuild here.
  if (genVistaSeguir() && sugestao) refiltrar();
  if (genAtivo && sugestao) {
    if (!genMeu()) {
      // This runs under an open title or "See all" too, and "See all" is the one reading now: wait for it to close.
      if (vertudo_aberta() || detail_aberto()) return;
      // "See all" took the reader while a title was open: ask again for as much as there was. The grid waits as it is.
      const GencatItem *it = genItem();
      genAlvoN = nv_idade_ativa() ? 0 : genN;   // Casa (2026-12-27): R81: hidden titles would keep the count from being reached
      genLido = genVazias = 0;
      if (it) desc_vertudo_filtro(it->base, it->tipo, it->id, genValor(it, genGen));
    } else {
      int n = desc_vertudo_n(), fim = desc_vertudo_fim();
      if (!fim && !desc_vertudo_carregando() && !desc_vertudo_erro()) {
        int mais = n < genAlvoN;
        // Every title of the page was hidden (already watched): a few more pages before saying there is nothing.
        if (n == 0 && genVazias < 5) { genVazias++; mais = 1; }
        if (n > 0 && n < genMaximo() && painel == 1 && focoRes.fileira >= nFil - 3) mais = 1;
        if (mais) desc_vertudo_mais();
      }
      if ((!genLido || desc_vertudo_revisao() != genRevLeitor) && (n >= genAlvoN || fim) && !genEsperaIdades(n)) refiltrar();
    }
  }
  if (painel >= 3 && !genVisivel()) painel = 0;
  if (painel == 4 && !genErroNaTela()) painel = 3;
  if (painel != 3) genAberto = 0;
  for (int i = 0; i < BU_G_N; i++) {
    float alvo = painel == 3 && genFoco == i ? 1.0f : 0.0f;
    genAnim[i] = anim_mola(genAnim[i], alvo, dt, alvo > genAnim[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  genAnimErro = anim_mola(genAnimErro, painel == 4 ? 1.0f : 0.0f, dt, painel == 4 ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
}

// Up/down: the pill of the neighboring line whose CENTER in x is closest.
static int recentesVertical(int dy) {
  int alvoLin, i, melhorI = -1;
  float cx, melhor = 1e9f;
  if (focoRec >= nRecLayout) return 0;
  alvoLin = recLin[focoRec] + dy;
  cx = recRect[focoRec].x + recRect[focoRec].w * 0.5f;
  for (i = 0; i < nRecLayout; i++) {
    float d;
    if (recLin[i] != alvoLin) continue;
    d = recRect[i].x + recRect[i].w * 0.5f - cx;
    if (d < 0) d = -d;
    if (d < melhor) { melhor = d; melhorI = i; }
  }
  if (melhorI >= 0) { focoRec = melhorI; return 1; }
  // Below the last line of pills: the Populares row, in the nearest column. Above the first, nothing (the keyboard is on the left).
  else if (dy > 0 && sugestao && nFil > 0) {
    float passo = buPasso();
    int c = (int)((rtl_ativo() ? BU_DIR - cx + scrollX[0] : cx - BU_RES_X + scrollX[0]) / passo);
    if (c < 0) c = 0;
    if (c >= fil[0].n) c = fil[0].n - 1;
    painel = 1; focoRes.fileira = 0; focoRes.coluna = c;
    return 1;
  } else if (dy < 0 && buTecladoNativo()) {
    painel = 0; campoFoco = 1; return 1;
  } else if (dy < 0 && genVisivel()) { genEntrar(cx); return 1;   // Casa (2026-12-22): the genre pills are above
  } else if (dy < 0 && !ajustes_menu_topo()) { return 1; }
  return 0;
}

// Short OK: redoes the search with the term (and it moves up to the top), or, on "Limpar", erases everything. Focus goes back to the KEYBOARD after redoing: the results
// arrive from the network right after and the bridge -> is the same as always; leaving focus on a list that has just vanished would put it nowhere.
// Casa (2026-12-27): "Limpar" empties the whole list for good, so it asks first (confirma.h). The search panel's list
// (spotlight.c) asks the same thing.
static void recentesLimparSim(int arg) { (void)arg; buscasrec_limpar(); recentesAjustarFoco(); }
static void recentesLimpar(void) {
  confirma_abrir("Buscas recentes", "Limpar as buscas recentes?", "A lista de buscas deste perfil fica vazia.", "Limpar",
                 recentesLimparSim, 0);
  okPress = okLongo = 0; okDesde = 0;   // the release of this OK goes to the window
}
static void recentesAcionar(void) {
  int n = buscasrec_n();
  if (focoRec >= n) { recentesLimpar(); return; }
  snprintf(consulta, sizeof consulta, "%s", buscasrec_termo(focoRec));
  nConsulta = (int)strlen(consulta);
  buscasrec_registrar(consulta);
  painel = 0;
  refiltrarJa();
}

// Long press: removes the focused term; on "Limpar", the same as the short OK.
static void recentesRemover(void) {
  if (focoRec >= buscasrec_n()) { recentesLimpar(); return; }
  buscasrec_remover(focoRec);
  recentesAjustarFoco();
}

// --- Keys ------------------------------------------------------------------
// Appends UTF-8 text to the field if it fits whole (never half a sequence).
static void campoAcrescentar(const char *t) {
  size_t n = strlen(t);
  if ((size_t)nConsulta + n + 1 > BU_MAX_CONSULTA) return;
  memcpy(consulta + nConsulta, t, n);
  nConsulta += (int)n;
  consulta[nConsulta] = 0;
}

static void campoApagar(void) {
  nConsulta = (int)busca_apagar_ultimo(consulta, (size_t)nConsulta);
}

// The WHOLE field coming from the system keyboard/voice. Cut without half a UTF-8 sequence; `aparar` strips the spaces at the ends (voice sometimes sends them).
static void campoDefinir(const char *t, int aparar) {
  size_t i, w = 0;
  if (aparar) while (*t == ' ') t++;
  for (i = 0; t[i] && w + 1 < sizeof consulta; i++)
    consulta[w++] = (t[i] == '\n' || t[i] == '\t') ? ' ' : t[i];
  // cut in the middle of a character: goes back to its start (i == w, copies 1:1)
  if (t[w]) while (w > 0 && ((unsigned char)t[w] & 0xC0) == 0x80) w--;
  if (aparar) while (w > 0 && consulta[w - 1] == ' ') w--;
  consulta[w] = 0;
  nConsulta = (int)w;
}

// A query coming from outside (deeplink): like the typed field, results right away.
void busca_definir_consulta(const char *t) {
  campoDefinir(t, 1);
  refiltrarJa();
  campoFoco = 0;
}

static int vozBusca(void) {
  return st_dono() == ST_BUSCA && (st_estado() == ST_OUVINDO || st_estado() == ST_PERMISSAO ||
                                   st_estado() == ST_VOZ_SISTEMA);
}
static void campoOk(void) {
  if (campoFoco == 3) { st_fechar(ST_BUSCA); celb_abrir(CELB_BUSCA, "Buscar filmes e séries"); }
  else if (campoFoco == 2) st_voz_iniciar(ST_BUSCA);
  else st_ime_abrir(ST_BUSCA, consulta, BU_MAX_CONSULTA - 1);
}
static void focarCampoPonteiro(int a, int b) {
  (void)b;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 0; campoFoco = a;
}

// POINTER (#99) ON THE KEYBOARD AND THE RESULTS: the key or the title under the cursor gains focus through the same variables as the arrows; the OK
// of the click types the key or opens the title, by the usual path.
static void ponteiroTecla(int f, int c) {
  if (f < 0 || f > kbFil || c < 0 || c >= KB_COLUNAS[f]) return;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 0; campoFoco = 0; focoKb.fileira = f; focoKb.coluna = c; focoKb.colunaLembrada[f] = c;
}
static void ponteiroResultado(int r, int c) {
  if (r < 0 || r >= nFil || c < 0 || c >= fil[r].n) return;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 1; focoRes.fileira = r; focoRes.coluna = c; focoRes.colunaLembrada[r] = c;
}
#ifdef NV_TOUCH_UI
static void ponteiroRecente(int i, int b) {
  (void)b;
  if (!buTelefone()) return;
  if (i < 0 || i >= nRecLayout) return;
  toqueBuscaLimpar();
  painel = 2; focoRec = i;
}
#endif

static void aplicarTecla(void) {
  if (focoKb.fileira < kbFil) {
    int k = focoKb.fileira * BU_KB_COLS + focoKb.coluna;
    if (k < kbN) campoAcrescentar(kbTeclas[k]);
  } else if (focoKb.coluna == 0) {
    // A leading space does not get in: it does not change the filter and only piles up junk in the field.
    if (nConsulta > 0) campoAcrescentar(" ");
  } else if (focoKb.coluna == 1) {
    campoApagar();
  } else if (focoKb.coluna == 2) {
    registrarConsulta();
    nConsulta = 0;
  } else {
    // Page switch (?!#/abc, column 3) or layout switch (Arabic/Cyrillic, column 4): the switch key stays in the same place in the bottom row.
    int col = focoKb.coluna;
    if (col == 3) pagSim = !pagSim; else { layoutAlt = !layoutAlt; pagSim = 0; }
    kbMontar();
    focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
    focoKb.fileira = kbFil; focoKb.coluna = col == 3 ? 3 : 4;
    memset(animTecla, 0, sizeof animTecla);
    return;
  }
  consulta[nConsulta] = 0;
  refiltrar();
}

// Casa (2026-12-28): THE BOTTOM ROW, READABLE AND WHOLE. Its words were 20 px, under the 24 of regras_ui.h, and in capitals
// "VERWIJDEREN" or "MELLANSLAG" lost their end. The letter grid does not move, so the room is shared: equal keys where every
// word fits, otherwise each key takes what it needs. Where the words are too long even so, first "delete" becomes the icon the
// other keyboard already uses, then "space" its usual sign: never a smaller size, never a cut word. Measured by desenhaTeclado.
#define BU_FUNDO_EST   (buTelefone() ? TXT_AJ_SEG : TXT_R_APOIO_B)
#define BU_FUNDO_FOLGA 12.0f   // air around the word of a key, both sides together
#define BU_FUNDO_MIN   8.0f    // the least of that air: under it the word would be cut
#define BU_FUNDO_SINAL ANC(28.0f)   // the icon of a key, in real px
static float fundoW[5];        // width of each key, 0 = equal keys
static int   fundoSinais;      // how many of the words are a sign: 0 = none, 1 = delete, 2 = delete and space
static int   fundoSinal(int c) { return (c == 1 && fundoSinais > 0) || (c == 0 && fundoSinais > 1); }
static float buKbFit(void) { return fminf(1.0f, (BU_COL_W - 2.0f * BU_KB_PAD) / BU_KB_W); }
static const char *teclaFundo(int c) {
  return c == 0 ? i18n("espaço") : c == 1 ? i18n("apagar") : c == 2 ? i18n("limpar")
       : c == 3 ? (pagSim ? "abc" : "?!#") : kbRotuloLayout();
}

static GfxRect retanguloTecla(int fileira, int coluna) {
  GfxRect r;
  // The key grid stays centered on the island (the mockup's justify-content:center).
  float fit = buKbFit();
  float gx = BU_KB_X + (BU_COL_W - BU_KB_W * fit) * 0.5f;
  r.y = BU_KB_Y + BU_KB_PAD + fileira * BU_KB_PASSO;
  r.h = BU_TECLA_W;
  if (fileira < kbFil) {
    r.x = gx + coluna * BU_KB_PASSO;
    r.w = BU_TECLA_W;
  } else {
    int n = KB_COLUNAS[kbFil];
    r.w = (BU_KB_W - (n - 1) * BU_TECLA_GAP) / (float)n;
    r.x = gx + coluna * (r.w + BU_TECLA_GAP);
    if (fundoW[0] > 0.0f && coluna >= 0 && coluna < n && n <= 5) {
      r.x = gx + coluna * BU_TECLA_GAP;
      for (int i = 0; i < coluna; i++) r.x += fundoW[i];
      r.w = fundoW[coluna];
    }
  }
  r.x = gx + (r.x - gx) * fit;
  r.w *= fit;
  return r;
}

// --- Lifecycle -----------------------------------------------------------
// The change of interface abandons offsets and editor measured on the other screen.
static void buInterfaceAtualizar(void) {
#ifdef NV_TOUCH_UI
  static int modoAnterior = -1;
  int mobile = buTelefone();
  if (modoAnterior == mobile) return;
  if (modoAnterior == 1 && !mobile) st_fechar(ST_BUSCA);
  modoAnterior = mobile;
  toqueBuscaLimpar();
  scrollY = scrollAlvo = velY = 0.0f;
  memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX);
  nRecLayout = 0; sugDesloc = 0.0f; temItemFoco = 0;
  campoFoco = 0;
#endif
}

int busca_iniciar(void) {
  buInterfaceAtualizar();
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  pagSim = 0;
  // First entry in Arabic starts on the Arabic grid; after that the last layout chosen
  // (عربي or EN) is kept across visits for the whole session.
  if (!layoutAltInit) { layoutAltInit = 1; layoutAlt = idiomaArabe() && !idiomaCirilico(); }
  kbMontar();
  focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
  if (layoutAlt && idiomaArabe()) focoKb.coluna = BU_KB_COLS - 1;   // starts on ا, at the right
  painel = 0; sair = 0; pedido = -1; pedidoPessoa = 0;
  sugestao = 0; nPess = 0; sugDesloc = 0.0f;
  nFil = 0; buMostrato = buFocoPend = buSagomaVista = popFerme = buRifai = genPosto = 0; buAzzeraVisti();   // Casa (2026-12-27)
  nConsulta = 0; consulta[0] = 0;
  consultaFiltrada[0] = 0;
  scrollY = scrollAlvo = 0.0f; velY = 0.0f;
  animCampo = 0.0f;
  temItemFoco = 0;
  memset(animTecla, 0, sizeof animTecla);
  memset(animRes, 0, sizeof animRes); memset(revRes, 0, sizeof revRes);
  memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX);
  memset(animRec, 0, sizeof animRec);
  focoRec = 0; nRecLayout = 0;
  okPress = okLongo = 0; okDesde = 0;
  campoFoco = buTecladoNativo() ? 1 : 0; animFocoCampo = animMic = 0.0f;
  // Casa (2026-12-22): the page always opens on the recent searches and Populares, with the pills already in place.
  genFechar(); genFoco = genNova = 0;
  memset(genAnim, 0, sizeof genAnim); genAnimErro = 0.0f;
  genVistaSeguir(); genPadrao();
  if (ajustes_busca_grade()) nbIniciar();   // Casa (2026-12-29)
  // "Do sistema" in the Teclado setting: opens the IME as soon as you enter the search.
  // Matches: on TV, Automatico keeps the app's keyboard; the system one only with OK on the field (campoOk). On the phone it keeps opening by itself.
  if (st_ime_disponivel() && st_teclado_modo() != 1 &&
      (buTelefone() || st_teclado_modo() == 2)) {
    campoFoco = 1;
    st_ime_abrir(ST_BUSCA, consulta, BU_MAX_CONSULTA - 1);
  }
  refiltrar();
  return 1;
}

void busca_encerrar(void) { temItemFoco = 0; st_fechar(ST_BUSCA); celb_fechar_dono(CELB_BUSCA); }
const char *busca_consulta(void) { return consulta; }
int busca_foco_campo(void) { return painel == 0 ? campoFoco : 0; }
#ifdef NV_TESTE
void busca_teste_layout_recentes(void) {
  int n = buscasrec_n();
  nRecLayout = n + 1 < BU_REC_ITENS ? n + 1 : BU_REC_ITENS;
  for (int i = 0; i < nRecLayout; i++) {
    recRect[i] = (GfxRect){ BU_RES_X + i * 180.0f, BU_REC_Y, 160.0f, BU_REC_H };
    recLin[i] = 0;
  }
}
#endif
// Casa (2026-12-15): the request is consumed when read, like explorar/perfil/agenda. Left set, it
// fired again on the next frame after the top bar had opened over the screen, and with the exit key
// already forgotten the app went back to Home: "in Search, Left or Up at the edge goes back".
int  busca_quer_sair(void) { int v = sair; sair = 0; return v; }

int busca_pediu_abrir(int *indiceCatalogo) {
  if (pedido < 0) return 0;
  if (indiceCatalogo) *indiceCatalogo = pedido;
  pedido = -1;
  return 1;
}

int busca_pediu_pessoa(SpotPedido *p) {
  if (!pedidoPessoa) return 0;
  pedidoPessoa = 0;
  if (p) *p = pedidoP;
  return 1;
}

int busca_item_focado(HomeItem *out) {
  if (!out || painel != 1 || focoRes.fileira < 0 || focoRes.fileira >= nFil ||
      filEspecial(focoRes.fileira) || focoRes.coluna < 0 ||
      focoRes.coluna >= fil[focoRes.fileira].n) return 0;
  const int v = fil[focoRes.fileira].itens[focoRes.coluna];
  int i = v > -2 ? v : genNoCatalogo(buItem(v));
  const CatItem *ci = i >= 0 ? cat_item(i) : NULL;
  if (!ci) return 0;
  // Events can select another card before the next draw. Only reuse its rect
  // when the cached card matches; title identity always comes from selection.
  memset(out, 0, sizeof *out);
  out->indice = i;
  out->rect = temItemFoco && itemFoco.indice == v ? itemFoco.rect
            : (GfxRect){0, 0, NV_TELA_W, NV_TELA_H};
  out->arte = ci->backdrop[0] ? ci->backdrop : ci->poster;
  out->titulo = ci->titulo; out->genero = ci->genero; out->meta = ci->meta;
  return 1;
}

// The OK on a result (short touch). Title: the index request; person: their filmography, which app.c opens.
static void abrirResultado(void) {
  if (focoRes.fileira < nFil && focoRes.coluna < fil[focoRes.fileira].n) {
    // Casa (2026-12-14): OK on a filter chip only changes what the grid shows.
    if (fil[focoRes.fileira].filtro) {
      if (filtroSel != focoRes.coluna) {
        filtroSel = focoRes.coluna;
        refiltrar();
        scrollAlvo = 0.0f;
      }
      return;
    }
    registrarConsulta();
    if (fil[focoRes.fileira].pessoas) {
      buPedirPessoa(fil[focoRes.fileira].itens[focoRes.coluna]);
    } else pedido = buResolver(focoRes.fileira, focoRes.coluna);
  }
}

// Casa (2026-12-14): up and down in the results. Between two lines of the unified grid the column is kept (a grid);
// everywhere else each row remembers its own column, as before.
static int buVertical(int dy) {
  int r = focoRes.fileira, d = r + dy;
  if (r >= 0 && r < nFil && d >= 0 && d < nFil && fil[r].grade && fil[d].grade)
    return focus_mover_grade(&focoRes, 0, dy);
  return focus_mover(&focoRes, 0, dy);
}

// O resultado em foco aceita o menu do cartaz?
static int resultadoAceitaMenu(void) {
  return painel == 1 && temItemFoco && focoRes.fileira >= 0 && focoRes.fileira < nFil &&
         !filEspecial(focoRes.fileira) && focoRes.coluna < fil[focoRes.fileira].n &&
         itemFoco.indice != -1 && itemFoco.indice < cat_n();   // Casa (2026-12-22): under -1, a title of the genre grid
}
static int menuNoResultado(void) {
  const CatItem *ci;
  const char *arte;
  int idx;
  if (!resultadoAceitaMenu()) return 0;
  idx = itemFoco.indice < 0 ? buResolver(focoRes.fileira, focoRes.coluna) : itemFoco.indice;
  ci = idx >= 0 ? cat_item(idx) : NULL;
  if (!ci) return 0;
  // "Melhor resultado" mostra o backdrop deitado; o cartaz em pe usa o poster.
  arte = itemFoco.rect.w > itemFoco.rect.h ? itemFoco.arte
       : buCartazArte(ci);   // portrait: same localized poster as the grid and the home rows
  if (!arte || !arte[0]) arte = itemFoco.arte;
  registrarConsulta();
  return ctxlista_abrir(idx, itemFoco.rect, arte);
}

static void busca_evento_(const SDL_Event *e) {
  buInterfaceAtualizar();
  if (e->type == SDL_QUIT) { sair = 1; return; }
#ifdef NV_TOUCH_UI
  if (buTelefone() && e->type == SDL_KEYDOWN) toqueBuscaRetomarFoco();
#endif
  if (st_evento(e)) return;   // teclado da TV: o valor inteiro vem por sistexto
  // PHYSICAL KEYBOARD OR IME TEXT (#176): what is not ASCII (Cyrillic, ș, ț, ă...) arrives as SDL_TEXTINPUT. The ASCII stays with the SDL_KEYDOWN below:
  // the same character arrives through both, and entering it through both would double the letter.
  if (e->type == SDL_TEXTINPUT) {
    if (painel == 0 && (unsigned char)e->text.text[0] >= 0x80) {
      campoAcrescentar(e->text.text);
      refiltrar();
    }
    return;
  }
  SDL_Keycode k = e->key.keysym.sym;

  // OK ON A RESULT DECIDES ON RELEASE, like the pill: a touch opens the title, holding opens the poster menu.
  switch (ctxhold_evento(&holdRes, e, resultadoAceitaMenu())) {
    case CTXH_LONGO: if (!menuNoResultado()) abrirResultado(); return;
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE: abrirResultado(); return;
    default: break;
  }

  // OK ON THE PILL DECIDES ON RELEASE: only there is it known whether it was a touch or a long press. A KEYUP without a KEYDOWN seen here is not a click (the side bar
  // decides on KEYDOWN and the KEYUP of the same touch lands on this screen: issue #8 of the home).
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && painel == 2) {
    if (e->type == SDL_KEYDOWN) {
      if (!okPress && !e->key.repeat) { okPress = 1; okLongo = 0; okDesde = SDL_GetTicks(); }
    } else if (e->type == SDL_KEYUP && okPress) {
      Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : SDL_GetTicks() - okDesde;
      okPress = 0; okDesde = 0;
      if (okLongo) okLongo = 0;
      else if (ajustes_busca_grade()) { if (dur >= NV_HOLD_MS) nbListaLongo(); else nbListaOk(); }   // Casa (2026-12-29)
      else if (dur >= NV_HOLD_MS) recentesRemover();
      else recentesAcionar();
    }
    return;
  }
  if (e->type == SDL_KEYUP && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    okPress = 0; okLongo = 0; okDesde = 0;
  }
  if (e->type != SDL_KEYDOWN) return;
  buFocoPend = 0;   // Casa (2026-12-27): another key takes back "go to the results"
  okPress = 0; okLongo = 0; okDesde = 0;   // Casa (2026-12-27): any other key gives up the hold (it removed the search the arrow landed on)
  if (buTecladoNativo() && painel == 0 && !campoFoco) campoFoco = 1;

  if (k == SDLK_BACKSPACE && painel == 0) {
    if (nConsulta > 0) { campoApagar(); refiltrar(); }
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    if (ajustes_busca_grade()) { if (!nbVoltar()) { registrarConsulta(); sair = 1; } return; }   // Casa (2026-12-29)
    if (genVoltar()) return;   // Casa (2026-12-22): grid -> pills -> start page
    // On the results, Back returns to the keyboard: it is the reverse of the movement that got there. Only from the keyboard does it close the screen.
    if (painel != 0) painel = 0;
    else { registrarConsulta(); sair = 1; }
    return;
  }

  // Casa (2026-12-29): the page of the Newflix style has its own places and its own moves. A letter of a real keyboard types from
  // the list too, as below.
  if (ajustes_busca_grade()) {
    const int letra = !(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) && e->key.keysym.scancode != NV_SCANCODE_BLUE &&
                      ((k >= SDLK_a && k <= SDLK_z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_SPACE);
    if (letra && painel != 1) {
      if (nConsulta + 1 < BU_MAX_CONSULTA && (k != SDLK_SPACE || nConsulta)) {
        char um[2] = { (char)k, 0 };
        painel = 0; campoAcrescentar(um); refiltrar();
      }
      return;
    }
    nbEvento(k, e->key.repeat);
    return;
  }

  if (painel >= 2) {
    // A PHYSICAL keyboard letter with focus on the pills: goes to the screen's keyboard and types: the owner started a new search, does not want to pick a pill.
    if (!(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) &&
        e->key.keysym.scancode != NV_SCANCODE_BLUE &&   // the remote's BLUE/CH+ arrives with sym "s"
        ((k >= SDLK_a && k <= SDLK_z) || (k >= SDLK_0 && k <= SDLK_9))) {
      painel = 0;
    } else if (painel >= 3) { genEvento(k, e->key.repeat); return;   // Casa (2026-12-22)
    } else {
      switch (k) {
        case SDLK_TAB: painel = 0; break;
        case SDLK_LEFT:
        case SDLK_RIGHT: {
          // RTL: pills run right-to-left; the first pill of the line gives
          // back to the keyboard (on the right) with the visual RIGHT key.
          const int passo = rtl_passo(k == SDLK_RIGHT);
          if (passo < 0) {
            if (focoRec == 0 || focoRec >= nRecLayout || focoRec - 1 >= nRecLayout ||
                recLin[focoRec - 1] != recLin[focoRec]) painel = 0;
            else focoRec--;
          } else if (focoRec + 1 < nRecLayout && recLin[focoRec + 1] == recLin[focoRec])
            focoRec++;
          break;
        }
        case SDLK_UP:
          if (!recentesVertical(-1) && ajustes_menu_topo()) sair = 1;
          break;
        case SDLK_DOWN: recentesVertical(1);  break;
        default: break;
      }
      return;
    }
  }

  if (painel == 0 && campoFoco) {
    switch (k) {
      case SDLK_DOWN:
        if (buTecladoNativo()) {
          if (buIrResultados()) { }
          else if (recentesVisiveis()) recentesEntrar();
          else if (nFil > 0) painel = 1;
        } else campoFoco = 0;
        return;
      // RIGHT moves field -> Falar -> Celular, whichever exist here.
      case SDLK_RIGHT:
        if (campoFoco == 1 && st_voz_disponivel()) campoFoco = 2;
        else if (campoFoco < 3 && celb_disponivel()) campoFoco = 3;
        else if (!rtl_ativo() && genVisivel()) genEntrar(BU_RES_X);   // Casa (2026-12-22): the pills are on the field's own line
        return;
      case SDLK_LEFT:
        if (campoFoco == 3 && st_voz_disponivel()) campoFoco = 2;
        else if (campoFoco >= 2 && st_ime_disponivel()) campoFoco = 1;
        else if (campoFoco >= 2) campoFoco = 0;
        else if (rtl_ativo() && genVisivel()) genEntrar(BU_DIR);
        else { registrarConsulta(); sair = 1; }
        return;
      case SDLK_UP:
        if (ajustes_menu_topo()) sair = 1;
        return;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) campoOk(); return;
      default: break;
    }
  }
  if (painel == 0) {
    if (!(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) &&
        e->key.keysym.scancode != NV_SCANCODE_BLUE &&
        ((k >= SDLK_a && k <= SDLK_z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_SPACE)) {
      if (nConsulta + 1 < BU_MAX_CONSULTA && (k != SDLK_SPACE || nConsulta)) {
        char um[2] = { (char)k, 0 };
        campoAcrescentar(um); refiltrar();
      }
      return;
    }
    if (k == SDLK_TAB && buIrResultados()) return;
    if (k == SDLK_TAB && genVisivel()) { genEntrar(BU_RES_X); return; }   // Casa (2026-12-22)
    if (k == SDLK_TAB && recentesVisiveis()) { recentesEntrar(); return; }
    if (k == SDLK_TAB && nFil > 0) { painel = 1; return; }
    switch (k) {
      case SDLK_LEFT:
        // RTL: the results are left of the keyboard, so the bridge is here.
        if (rtl_ativo() && focoKb.coluna == 0) {
          if (buIrResultados()) { }
          else if (genVisivel()) genEntrar(BU_DIR);
          else if (recentesVisiveis()) recentesEntrar();
          else if (nFil > 0) painel = 1;
        } else if (!focus_mover_grade(&focoKb, -1, 0)) { registrarConsulta(); sair = 1; }
        break;
      case SDLK_RIGHT:
        // Going past the LAST column of the keyboard enters the results. It is the only bridge between the two panels, so it cannot fail silently: with no results at all,
        // focus stays where it is. With the field empty the bridge leads to the recent searches, which occupy the same place as the rows.
        if (!rtl_ativo() && focoKb.coluna >= KB_COLUNAS[focoKb.fileira] - 1) {
          if (buIrResultados()) { }
          else if (genVisivel()) genEntrar(BU_RES_X);   // Casa (2026-12-22): the pills lead to everything under them
          else if (recentesVisiveis()) recentesEntrar();
          else if (nFil > 0) painel = 1;   // Populares
        } else focus_mover_grade(&focoKb, 1, 0);
        break;
      // GRID, not rows: see focus_mover_grade. This is where the jump to a random letter came from when going up or down the keyboard.
      // UP from the first row: the field, where there is the system keyboard.
      case SDLK_UP:
        // Without the system keyboard the field is not a target: up goes to the Samsung microphone, or to the phone where there is no voice. Without those targets,
        // the first row opens the top bar.
        if (!focus_mover_grade(&focoKb, 0, -1)) {
          if (st_ime_disponivel()) campoFoco = 1;
          else if (st_voz_disponivel()) campoFoco = 2;
          else if (celb_disponivel()) campoFoco = 3;
          else if (ajustes_menu_topo()) sair = 1;
          else { /* Up at the top: the clock is not focusable */ }
        }
        break;
      case SDLK_DOWN:   focus_mover_grade(&focoKb, 0,  1); break;
      case SDLK_RETURN: case SDLK_KP_ENTER: aplicarTecla(); break;
      default: break;
    }
    return;
  }

  switch (k) {
    case SDLK_TAB: painel = 0; break;
    case SDLK_LEFT:
    case SDLK_RIGHT: {
      // RTL: LEFT is the next card; RIGHT from the first column returns to
      // the keyboard (which stands on the right).
      const int passo = rtl_passo(k == SDLK_RIGHT);
      if (passo < 0) {
        if (focoRes.coluna == 0) painel = 0;
        else focus_mover(&focoRes, -1, 0);
      } else focus_mover(&focoRes, 1, 0);
      break;
    }
    case SDLK_UP: {
      int moveu = buVertical(-1);
      if (!moveu && sugestao && focoRes.fileira == 0 && recentesVisiveis()) {
        // From the first Populares back to the pills: the nearest in x.
        float cx = rtl_ativo() ? BU_DIR - focoRes.coluna * buPasso() + scrollX[0] - buCartazW() * 0.5f
                               : BU_RES_X + focoRes.coluna * buPasso() - scrollX[0] + buCartazW() * 0.5f;
        float melhor = 1e9f;
        int i;
        painel = 2; focoRec = 0;
        for (i = 0; i < nRecLayout; i++) {
          float d = recRect[i].x + recRect[i].w * 0.5f - cx;
          if (recLin[i] != recLin[nRecLayout - 1]) continue;
          if (d < 0) d = -d;
          if (d < melhor) { melhor = d; focoRec = i; }
        }
        recentesAjustarFoco();
      } else if (!moveu && buTecladoNativo()) { painel = 0; campoFoco = 1; }
      else if (!moveu && genVisivel())   // Casa (2026-12-22): the pills are above the first line
        genEntrar(rtl_ativo() ? BU_DIR - focoRes.coluna * buPasso() + scrollX[focoRes.fileira] - buCartazW() * 0.5f
                              : BU_RES_X + focoRes.coluna * buPasso() - scrollX[focoRes.fileira] + buCartazW() * 0.5f);
      else if (!moveu) { if (ajustes_menu_topo()) sair = 1; }
      break;
    }
    case SDLK_DOWN:
      // Casa (2026-12-22): the next page of the genre grid did not arrive: pressing down on the last line asks again.
      if (!buVertical(1) && genAtivo && sugestao && !e->key.repeat && genMeu() && desc_vertudo_erro()) desc_vertudo_mais();
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER: abrirResultado(); break;
    default: break;
  }
}

// --- Geometry of the right-hand entries ---------------------------------------
// Five columns at 100%; scaled text keeps enough stride for preserved artwork.
static float buPasso(void) {
  float larg = BU_DIR - BU_RES_X;
  if (buTelefone()) {
    if (buTecladoNativo()) {
      int cols = buRetrato() ? 3 : (int)((larg + 22.0f) / 270.0f);
      if (cols < 1) cols = 1;
      if (cols > 8) cols = 8;
      return (fmaxf(1.0f, larg) - (cols - 1) * 22.0f) / cols + 22.0f;
    }
    int cols = (int)((larg + 22.0f) / 182.0f);
    if (cols < 1) cols = 1;
    if (cols > 5) cols = 5;
    return (fmaxf(1.0f, larg) - (cols - 1) * 22.0f) / cols + 22.0f;
  } else {
    return (BU_LOC_W + BU_LOC_VAO) * gfx_poster_k();   // Casa (2026-12-27): 270 + 24, whatever the text size
  }
}
static float buCartazW(void) {
  if (!buTelefone()) return BU_CARTAZ_W;
  if (gfx_escala_txt() != 1.0f) {
    float old = gfx_escala();
    gfx_escala_sair(1.0f);
    float w = buPasso() - 22.0f;
    if (!buTecladoNativo() && w > BU_CARTAZ_W) w = BU_CARTAZ_W;
    gfx_escala_sair(old);
    return w * gfx_poster_k();
  }
  float w = buPasso() - 22.0f;
  return buTecladoNativo() || w < BU_CARTAZ_W ? w : BU_CARTAZ_W;
}
// Casa (2026-12-14): how many posters fit side by side: the width of one line of the unified grid.
static int buGradeCols(void) {
  if (ajustes_busca_grade()) return NB_COLS;   // Casa (2026-12-29)
  float larg = BU_DIR - BU_RES_X, passo = buPasso(), vao = buTelefone() ? 22.0f : BU_LOC_VAO * gfx_poster_k();
  int cols = passo > 1.0f ? (int)((larg + vao + 0.5f) / passo) : 1;
  if (cols < 1) cols = 1;
  if (cols > BU_MAX_POR_FIL) cols = BU_MAX_POR_FIL;
  return cols;
}
// PESSOAS: avatar 64 + 14 + nome (18), vao 26 entre pessoas (o .av do mockup).
#define BU_PESS_AV     (buTecladoNativo() ? 96.0f : 64.0f)
// Casa (2026-12-27): on the TV the pill of the chosen person (12 before the picture, 18 after the name) touched the next picture at 26.
#define BU_PESS_GAP    (buTelefone() ? 26.0f : ANC(40.0f))
#define BU_PESS_NOMEMAX (buTelefone() ? 230.0f : 290.0f)   // Casa (2026-12-22): 24 real px
// x (relative to the column) and width of each person, filled in by the drawing (the name's width comes from the rasterized text) and read by the scrolling.
static float pessX[BU_MAX_PESS], pessW[BU_MAX_PESS];
static float filKickH(int r) {
  // Casa (2026-12-27): on the TV the best result says its name inside, and the first line of the grid has a title.
  if (!buTelefone() && (fil[r].melhor || (fil[r].grade && !fil[r].titulo))) return 0.0f;
  if (fil[r].filtro || (buTelefone() && fil[r].grade)) return 0.0f;   // Casa (2026-12-14): no header above the chips or a grid line
  if (buTelefone()) {
    int origem = !fil[r].melhor && fil[r].origem && fil[r].origem[0];
    if (origem && (buRetrato() || BU_DIR - BU_RES_X < 760.0f))
      return buTecladoNativo() ? 78.0f : 58.0f;
    if (buTecladoNativo()) return 46.0f;
  }
  return BU_KICK_H;
}
// Casa (2026-12-15): splits a result title at the last word that still fits `w`. l2 is empty when the whole
// title fits; a first word wider than `w` alone keeps everything on one cut line. Measured once per title and
// width: a small cache keeps txt_largura out of every frame.
// Casa (2026-12-27): on the TV a title is measured as it is written, never translated; the phone keeps its own.
static float buLargTitolo(TxtEstilo est, const char *t) { return (float)(buTelefone() ? txt_largura(est, t) : txt_largura_crua(est, t)); }
static void buTituloDuasLinhas(TxtEstilo est, const char *t, float w, char *l1, size_t n1, char *l2, size_t n2) {
  static struct { unsigned h; float w; int est; size_t corte; } cache[256];
  unsigned h = 2166136261u;
  for (const char *q = t; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u;
  int i = (int)(h % 256u);
  size_t corte = 0;
  if (cache[i].h == h && cache[i].w == w && cache[i].est == (int)est) corte = cache[i].corte;
  else {
    if (buLargTitolo(est, t) > w) {
      char tent[200];
      for (size_t k = 0; t[k] && k < sizeof tent - 1; k++) {
        if (t[k] != ' ') continue;
        snprintf(tent, sizeof tent, "%.*s", (int)k, t);
        if (buLargTitolo(est, tent) <= w) corte = k; else break;
      }
    }
    cache[i].h = h; cache[i].w = w; cache[i].est = (int)est; cache[i].corte = corte;
  }
  if (!corte) { snprintf(l1, n1, "%s", t); l2[0] = 0; return; }
  snprintf(l1, n1, "%.*s", (int)corte, t);
  while (t[corte] == ' ') corte++;
  snprintf(l2, n2, "%s", t + corte);
}

// Casa (2026-12-27): the space under a row: 16 under the chips, 36 under the best result (its title of section follows), 30 elsewhere.
#define BU_FIL_RIENTRO NV_R_ESP_1   // the chips start 8 under the field beside them
static float buVao(int r) {
  if (buTelefone() || r >= nFil) return BU_SECAO_GAP;
  return fil[r].filtro ? buR(NV_R_ESP_2) : fil[r].melhor ? buR(36.0f) : BU_SECAO_GAP;
}
static float filAlt(int r) {
  // The target and the focus pill arrive 8px below the avatar on the phone.
  if (fil[r].filtro) return buTelefone() ? BU_REC_H : BU_REC_H + 2.0f * ANC(BU_FIL_RIENTRO);
  if (fil[r].pessoas) return filKickH(r) + BU_PESS_AV + (buTelefone() ? 8.0f : 0.0f);
  if (fil[r].melhor) return filKickH(r) + BU_MELHOR_H;
  return filKickH(r) + buCartazW() * 1.5f + BU_NOME_ALT;
}
static float filTopo(int r) {
  float y = sugestao ? sugDesloc : 0.0f;
  for (int i = 0; i < r; i++) y += filAlt(i) + buVao(i);
  return y;
}

#ifdef NV_TOUCH_UI
static float toqueBuscaMaxY(void) {
  float fim = nFil > 0 ? filTopo(nFil - 1) + filAlt(nFil - 1)
                      : recentesVisiveis() ? sugDesloc - BU_SECAO_GAP : 0.0f;
  return fmaxf(0.0f, fim - BU_RES_AREA_H);
}
static float toqueBuscaMaxX(int r) {
  int n = fil[r].n;
  float fim;
  if (n < 1 || fil[r].melhor || fil[r].filtro || fil[r].grade) return 0.0f;
  fim = fil[r].pessoas ? pessX[n - 1] + pessW[n - 1]
                      : (n - 1) * buPasso() + buCartazW();
  return fmaxf(0.0f, fim - (BU_DIR - BU_RES_X));
}
static int toqueBuscaRolar(const PonteiroRolagem *e) {
  if (!buTelefone()) { toqueBuscaLimpar(); return 0; }
  if (e->fase == PONT_ROL_INICIO) {
    if (e->x < BU_RES_X || e->x >= BU_DIR || e->y < BU_RES_Y - 20.0f ||
        e->y >= BU_RES_Y + BU_RES_AREA_H || (nFil < 1 && !recentesVisiveis())) return 0;
    toqueFileira = -1;
    if (!e->eixoY) {
      for (int r = 0; r < nFil; r++) {
        float y = BU_RES_Y + filTopo(r) - scrollY;
        if (e->y >= y && e->y < y + filAlt(r)) { toqueFileira = r; break; }
      }
      if (toqueFileira < 0) return 0;
      toqueLivreX[toqueFileira] = 1; velX[toqueFileira] = 0.0f;
    }
    toqueLivreY = 1; velY = 0.0f; scrollAlvo = scrollY;
    ctxhold_cancelar(&holdRes);
    return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float *s, antes, maximo;
    if (e->eixoY) { s = &scrollY; maximo = toqueBuscaMaxY(); }
    else {
      if (toqueFileira < 0 || toqueFileira >= nFil) return 0;
      s = &scrollX[toqueFileira]; maximo = toqueBuscaMaxX(toqueFileira);
    }
    antes = *s; *s = anim_clamp(*s - e->delta, 0.0f, maximo);
    if (e->eixoY) scrollAlvo = scrollY;
    return fabsf(*s - antes) > 0.001f;
  }
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) toqueFileira = -1;
  return 1;
}
static void toqueBuscaRetomarFoco(void) {
  if (!buTelefone()) { toqueBuscaLimpar(); return; }
  if (toqueLivreY && nFil > 0) {
    float ponto = scrollY + BU_RES_AREA_H * 0.35f;
    int r = 0;
    while (r + 1 < nFil && filTopo(r) + filAlt(r) < ponto) r++;
    painel = 1; focoRes.fileira = r; focoRes.coluna = focoRes.colunaLembrada[r];
  }
  for (int r = 0; r < nFil; r++) if (toqueLivreX[r] && fil[r].n > 0) {
    float ponto = scrollX[r] + (BU_DIR - BU_RES_X) * 0.35f;
    int c = (int)(ponto / buPasso());
    if (fil[r].pessoas) { c = 0; while (c + 1 < fil[r].n && pessX[c] + pessW[c] < ponto) c++; }
    if (c >= fil[r].n) c = fil[r].n - 1;
    if (c < 0) c = 0;
    focoRes.colunaLembrada[r] = c;
    if (focoRes.fileira == r) focoRes.coluna = c;
  }
  toqueBuscaLimpar();
}
#endif

static void busca_atualizar_(float dt, Uint32 agora) {
  buInterfaceAtualizar();
  if (!buTelefone()) cartazcor_passo(0);   // Casa (2026-12-27): the panel of the best result takes the colour of its picture (budget per frame)
  // TECLADO/VOZ DO SISTEMA (sistexto.h): o texto vem inteiro e substitui o campo.
  { char t[BU_MAX_CONSULTA * 2];
    int voz = vozBusca();
    int r;
    // FROM THE PHONE: the whole field, as if the person had typed it; with a result, focus goes to them, as with "Concluir" on the TV keyboard.
    if (celb_pegar(CELB_BUSCA, t, sizeof t)) {
      st_fechar(ST_BUSCA);
      campoDefinir(t, 1);
      memset(t, 0, sizeof t);
      refiltrarJa();
      campoFoco = 0;
      buIrResultados();
    }
    r = st_ler(ST_BUSCA, t, sizeof t);
    if (r == ST_PEDE_TECLADO) { campoFoco = 1; st_ime_abrir(ST_BUSCA, consulta, BU_MAX_CONSULTA - 1); }
    else if (r == ST_TEXTO || r == ST_FIM) {
      campoDefinir(t, voz || r == ST_FIM);
      // Concluir / voz entregam o texto FINAL: sem esperar o debounce.
      if (voz || r == ST_FIM) refiltrarJa(); else refiltrar();
      if (r == ST_FIM && buIrResultados() && painel == 1) campoFoco = 0;
    } }
  // THE NETWORK RESULT ARRIVES AFTER THE KEY. refiltrar() only runs when the owner types, so without this the Cinemeta answer arrived, was stored and NEVER appeared:
  // the screen kept showing the local filter from the moment the last letter was pressed. Here the count of the current term is watched per frame, and a change
  // rebuilds the list once.
  // PEOPLE: the request to TMDB goes out when the text settles (debounce); the answer rebuilds the row. With the field empty, a catalog that arrives after opening
  // rebuilds the Populares.
  // NETWORK DEBOUNCE: has the text settled? Then the request goes out (once per word).
  if (redePend && agora - redePendDesde >= BU_ESPERA_REDE_MS) {
    redeDisparar();
  }
  // Casa (2026-12-14): fil[] keeps indices of the global catalog, and a swap of the whole catalog (cat_revisao) makes
  // every one of them point at another title. Seen on the Mi Box: searching "dune" right after choosing the profile,
  // the account's Continue watching arrived, the catalog was swapped and the best result became a series of the
  // library. Rebuild the list from the new catalog.
  // The rows kept from the previous answer (velho[]) hold old indices too: drop them.
  { static unsigned ultimaRev;
    unsigned rev = cat_revisao();
    if (rev != ultimaRev) {
      ultimaRev = rev; nVelho = 0;
      if (redePend && !sugestao) nFil = 0;   // Casa (2026-12-27): the kept results hold old indices too
      refiltrar();
    } }
  if (!desc_montando()) popFerme = 1;
  // Casa (2026-12-27): R81: titles just found to be fine for a kids profile come in.
  { static unsigned ultimaIdade;
    unsigned rev = nv_idade_revisao();
    // Casa (2026-12-28): not when the rows of Populares stay the same: the rebuild faded their posters in again every 2 s.
    if (rev != ultimaIdade) { ultimaIdade = rev; if (!sugestao || genAtivo || !popUguali()) refiltrar(); } }
  { static int ultimoCat = -1;
    spotpessoa_atualizar(agora);
    if (sugestao && !genAtivo && cat_n() != ultimoCat) {
      ultimoCat = cat_n();
      if (nFil < (ajustes_busca_grade() ? NB_SUG / NB_COLS : 2) && !popUguali()) refiltrar();   // Casa (2026-12-27): with both rows there, a rebuild only blinked the posters
    } }
  { char alvo[BU_MAX_CONSULTA * 2];
    static int ultimoRemoto = -1, ultimoChegou = -1;
    normalizar(consulta, alvo, sizeof alvo);
    if (busca_codepoints(alvo) >= 2) {
      int n = desc_busca_n(consulta);
      // THE COUNT ALONE IS NOT ENOUGH: "matrix" -> "matrixs" stays at 0 items while the answer does not arrive (old rows kept on purpose) and stays 0 when it arrives EMPTY:
      // n does not change, the refilter does not run, and the "matrix" cards would stay clickable forever. Arrival is part of the key: the transition "no answer" -> "empty answer"
      // also rebuilds.
      int chegou = desc_busca_chegou(consulta);
      // Answers from several targets at the same instant become ONE refiltrar per BU_COALESCE_MS; `ultimoRemoto` only advances when it runs, so the rest is not lost
      // (it runs on the next frame after the window).
      // Casa (2026-12-27): each answer shows at once (what has been seen does not move). It is also rebuilt when the people arrive, when it
      // is time to decide the best result and when nobody is left to wait for (buStadioOra).
      static char termoRemoto[BU_MAX_CONSULTA * 2];
      if (strcmp(alvo, termoRemoto)) {   // a new term starts from nothing shown
        snprintf(termoRemoto, sizeof termoRemoto, "%s", alvo);
        ultimoRemoto = ultimoChegou = -1;
      }
      if (chegou && !redePend && !buPrima) buPrima = agora ? agora : 1u;
      if (!redePend && (buRifai ||
          ((n != ultimoRemoto || chegou != ultimoChegou || spotpessoa_geracao() != gerPessoa || buStadioOra() != buStadio) &&
           agora - ultimoRefiltro >= BU_COALESCE_MS))) {
        ultimoRemoto = n; ultimoChegou = chegou; ultimoRefiltro = agora; refiltrar();
      }
    } else {
      ultimoRemoto = -1; ultimoChegou = -1;
    } }
  genAtualizar(dt);
  for (int f = 0; f <= kbFil; f++)
    for (int c = 0; c < KB_COLUNAS[f]; c++) {
      float alvo = (painel == 0 && !campoFoco && !menu_aberto() && focus_indice(&focoKb, f, c)) ? 1.0f : 0.0f;   // Casa (2026-12-22): see animFocoCampo
      animTecla[f][c] = anim_mola(animTecla[f][c], alvo, dt,
                                  alvo > animTecla[f][c] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  for (int r = 0; r < BU_MAX_FILEIRAS; r++)
    for (int c = 0; c < BU_MAX_POR_FIL; c++) {
      float alvo = (painel == 1 && !menu_aberto() && focus_indice(&focoRes, r, c)) ? 1.0f : 0.0f;   // Casa (2026-12-22): see animFocoCampo
      // Casa (2026-12-14): the owner asked for a more fluid focus on the results. The poster now grows 8% and gets a
      // white ring, and at the 120 ms of NV_MOLA_FOCO that read as a jump: BU_MOLA_RES settles in about 190 ms.
      animRes[r][c] = anim_mola(animRes[r][c], alvo, dt, BU_MOLA_RES);
    }
  animCampo = anim_mola(animCampo, painel == 0 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (painel != 0) campoFoco = 0;
  // Casa (2026-12-22): after Back the top bar takes the D-pad over the Search page, and the field kept its focus ring
  // next to the focused bar pill (two focuses at once). Field, microphone, phone and keys show focus only while the page owns the D-pad.
  { int dono = !menu_aberto();
  animFocoCampo = anim_mola(animFocoCampo, dono && painel == 0 && campoFoco == 1 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  animMic = anim_mola(animMic, dono && painel == 0 && campoFoco == 2 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO); }
  if (painel != 1) ctxhold_cancelar(&holdRes);
  else if (ctxhold_passo(&holdRes, agora, 1) && menuNoResultado()) ctxhold_cancelar(&holdRes);
  if (painel == 2 && okPress && !okLongo && segurar_venceu(agora, okDesde ? okDesde : 1, "busca recentes")) {
    okLongo = 1;
    if (ajustes_busca_grade()) nbListaLongo(); else recentesRemover();   // Casa (2026-12-29)
  }
  if (painel != 2) { okPress = 0; okLongo = 0; }
  for (int i = 0; i < BU_REC_ITENS; i++) {
    float alvo = (painel == 2 && i == focoRec && !menu_aberto()) ? 1.0f : 0.0f;   // Casa (2026-12-22): see animFocoCampo
    animRec[i] = anim_mola(animRec[i], alvo, dt,
                           alvo > animRec[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }

  if (ajustes_busca_grade()) { nbAtualizar(dt); return; }   // Casa (2026-12-29)
  // Scrolls only what is needed for the focused row to fit whole in the usable area: proportional scrolling by index would hide the first row before the user had reached it.
  if (painel == 1 && nFil > 0) {
    int r = focoRes.fileira;
    float topo = filTopo(r);
    float base = topo + filAlt(r);
    // Casa (2026-12-27): TV, results and genre grid: the row in focus always stands where the first one is, so the eyes stay still
    // and the page passes under them. The chips and the best result are the top of the page.
    if (!buTelefone() && (!sugestao || genAtivo)) {
      if (fil[r].filtro || fil[r].melhor) scrollAlvo = 0.0f;
      else {
        float primo = 0.0f;   // where the content of the first row of titles is at rest
        for (int i = 0; i < nFil && (fil[i].filtro || fil[i].melhor); i++) primo += filAlt(i) + buVao(i);
        if (!genAtivo || !sugestao) primo += BU_KICK_H;
        primo = fminf(primo, BU_RES_AREA_H - (BU_CARTAZ_H + BU_NOME_ALT));
        scrollAlvo = fmaxf(0.0f, topo + filKickH(r) - primo);
      }
    } else {
#ifdef NV_TOUCH_UI
    if (!buTelefone() || !toqueLivreY) {
#endif
      if (topo - scrollAlvo < 0.0f)             scrollAlvo = topo;
      if (base - scrollAlvo > BU_RES_AREA_H)    scrollAlvo = base - BU_RES_AREA_H;
#ifdef NV_TOUCH_UI
    }
#endif
    }

    // Horizontal scrolling of the focused row, same rule as the home.
    float util = BU_DIR - BU_RES_X;
    float passo = buPasso();
    float esq = focoRes.coluna * passo;
    float dir = esq + buCartazW();
    if (fil[r].pessoas && focoRes.coluna < BU_MAX_PESS) {
      esq = pessX[focoRes.coluna]; dir = esq + pessW[focoRes.coluna];
    }
    if (fil[r].filtro && focoRes.coluna < BU_F_N) {
      esq = filtX[focoRes.coluna]; dir = esq + filtW[focoRes.coluna];
    }
    float alvoX = scrollX[r];
    if (dir - alvoX > util) alvoX = dir - util;
    if (esq - alvoX < 0.0f) alvoX = esq;
    if (alvoX < 0.0f) alvoX = 0.0f;
#ifdef NV_TOUCH_UI
    if (!buTelefone() || !toqueLivreX[r])
#endif
      scrollX[r] = anim_mola2(&velX[r], scrollX[r], alvoX, dt, NV_MOLA2_SCROLL);
  } else {
#ifdef NV_TOUCH_UI
    if (!buTelefone() || !toqueLivreY)
#endif
    scrollAlvo = 0.0f;
  }
  if (scrollAlvo < 0.0f) scrollAlvo = 0.0f;
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
    for (int r = 0; r < nFil; r++)
      scrollX[r] = anim_clamp(scrollX[r], 0.0f, toqueBuscaMaxX(r));
    scrollAlvo = anim_clamp(scrollAlvo, 0.0f, toqueBuscaMaxY());
  }
  if (buTelefone() && toqueLivreY) scrollY = scrollAlvo = anim_clamp(scrollY, 0.0f, toqueBuscaMaxY());
  else
#endif
    scrollY = anim_mola2(&velY, scrollY, scrollAlvo, dt, NV_MOLA2_SCROLL);
#ifdef NV_TOUCH_UI
  if (buTelefone()) scrollY = anim_clamp(scrollY, 0.0f, toqueBuscaMaxY());
#endif
}

// --- Drawing -----------------------------------------------------------------
// Everything in the island material (ajustes_ui_*): glass or solid by the owner's choice.
// No outline anywhere: focus = a lighter surface (field, tile) or a pill in the accent (key, chip). The body text is the mockup's #F3F2EF.
#define BU_TX 243, 242, 239, 255

static void buAlvoResultado(GfxRect r, PonteiroFn focar, int a, int b) {
  if (buTelefone()) {
    float x = fmaxf(r.x, BU_RES_X), y = fmaxf(r.y, BU_RES_Y - 20.0f);
    float dir = fminf(r.x + r.w, BU_DIR);
    float base = fminf(r.y + r.h, BU_RES_Y + BU_RES_AREA_H);
    if (dir > x && base > y) ponteiro_alvo(x, y, dir - x, base - y, focar, NULL, a, b);
  } else {
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, BU_RES_Y - 20.0f,
                        BU_RES_Y + BU_RES_AREA_H + 20.0f, focar, NULL, a, b);
  }
}

// Casa (2026-12-22): section title of the TV, the 36 px bold of regras_ui.h. Returns its width.
static float buTituloSecao(const char *t, float x, float y, float maxW) {
  TxtLinha l = txt_linha_corta(TXT_R_SECAO, t, BU_TX, maxW);
  txt_desenhar(l, rtl_ativo() ? x + maxW - (float)l.w : x, y);
  return (float)l.w;
}

static void buCabecalho(int r, float y, float larg) {
  const char *titulo = fil[r].melhor ? i18n("Melhor resultado") : fil[r].titulo;
  if (!buTelefone() && fil[r].melhor) return;   // Casa (2026-12-27): written inside it
  if (fil[r].filtro || (buTelefone() && fil[r].grade) || !titulo) return;   // Casa (2026-12-14): rows without a header
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
  int origem = !fil[r].melhor && fil[r].origem && fil[r].origem[0];
  int empilhado = origem && (buRetrato() || larg < 760.0f);
  float reserva = origem && !empilhado ? fminf(360.0f, larg * 0.32f) + 16.0f : 0.0f;
  TxtLinha t = txt_linha_corta(buTecladoNativo() ? TXT_ILHA_SECAO : TXT_MINI,
                              titulo, BU_TX, fmaxf(1.0f, larg - reserva));
  txt_desenhar_alpha(t, BU_RES_X, y, 0.45f);
  if (origem) {
    char org[96];
    float x = empilhado ? BU_RES_X : BU_RES_X + fminf((float)t.w, larg - reserva) + 16.0f;
    float w = BU_DIR - x;
    snprintf(org, sizeof org, i18n("de %s"), fil[r].origem);
    if (w > 24.0f) {
      TxtLinha ts = txt_linha_corta(buTecladoNativo() ? TXT_ILHA_CORPO : TXT_ILHA_APOIO,
                                   org, BU_TX, w);
      txt_desenhar_alpha(ts, x, y + (empilhado ? (buTecladoNativo() ? 32.0f : 24.0f) : 0.0f), 0.36f);
    }
  }
  return;
  }
#endif
  {
  int origem = !fil[r].melhor && fil[r].origem && fil[r].origem[0];
  float kw = buTituloSecao(titulo, BU_RES_X, y - 4.0f, origem ? larg * 0.62f : larg);
  if (origem) {
    char org[96];
    snprintf(org, sizeof org, i18n("de %s"), fil[r].origem);
    TxtLinha ts = txt_linha_corta(TXT_R_APOIO, org, BU_TX, larg - kw - 20.0f);
    txt_desenhar_alpha(ts, rtl_ativo() ? BU_DIR - kw - 20.0f - (float)ts.w : BU_RES_X + kw + 20.0f,
                       y + 9.0f, NV_R_TXT_A3);   // on the baseline of the title
  }
  }
}

static void buPilulaAcento(GfxRect r, float raioPx, float a) {
  // Casa (2026-12-22): keys, chips and the microphone take the focus from the shared command pill (foco_comando.h)
  // instead of a flat pill and a coloured halo drawn only here.
  foco_comando(r, raioPx / r.h, 1.0f, a);
}

// Casa (2026-12-27): the two lights of the text of a result on the TV, from the approved drawings.
#define BU_TXT_TITOLO  0.92f
#define BU_TXT_ANNO    0.62f

// Neutral of the key/chip at rest: white 7-8% on glass, #202127/#24262C on solid.
static void buNeutro(GfxRect r, float raioPx, float vidA, float a) {
  const float g = gfx_opacidade_grupo;
  gfx_opacidade_grupo = g * a;
  ajustes_ui_neutro(r, raioPx, vidA);
  gfx_opacidade_grupo = g;
}

static void buArte(GfxRect r, const char *url, float raioPx, float a) {
  float raio = raioPx / r.h;
  GLuint tex = (url && url[0]) ? tex_obter_larg(url, r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else if (url && url[0] && !tex_falhou(url))
    gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  else
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}

// Casa (2026-12-27): the capitals of the TV keyboard and field, in the language of the app (Turkish: i -> \u0130). The phone keeps the text.
static void buMaiusc(char *dst, size_t cap, const char *s) {
  if (buTelefone()) snprintf(dst, cap, "%s", s);
  else idioma_maiusc_em(ajustes_idioma(), dst, cap, s);
}

// Field island: magnifier, text 28/500, cursor in the accent; with the system keyboard/voice (Android) the field is a focus target and the microphone/phone come in at the end.
static void desenhaCampo(Uint32 agora) {
  GfxRect c = { buKbX(), buTopoEsq(), BU_COL_W, BU_CAMPO_H };
  // Casa (2026-12-15): same large style with and without the system keyboard, readable from the sofa (38 px fits the 76 px field).
  TxtEstilo estilo = TXT_HEADLINE;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  // Casa (2026-12-19): with glass on, the field is Liquid Glass UI's GlassSearch field (their clear field glass).
  if (!(ajustes_vidro() && gfx_lg_campo(c, 1.0f))) ajustes_ui_ilha(c, c.h * 0.5f, 0);
  { int temIme = st_ime_disponivel(), temVoz = st_voz_disponivel(), temCel = celb_disponivel();
    float d = c.h - 20.0f, my = c.y + 10.0f;
    float cx = c.x + c.w - 10.0f - d;
    float mx = temCel ? cx - 10.0f - d : cx;
    float fim = temVoz ? mx - 10.0f : temCel ? cx - 10.0f : c.x + c.w;
    if (temIme && animFocoCampo > 0.01f) {
      const float g = gfx_opacidade_grupo;
      gfx_opacidade_grupo = g * animFocoCampo;
      ajustes_ui_foco_linha(c, c.h * 0.5f);
      gfx_opacidade_grupo = g;
    }
    if (temIme && ponteiro_ativo())
      ponteiro_alvo(c.x, c.y, (buUmaColuna() ? fminf(fim + 4.0f, c.x + c.w) : fim + 4.0f) - c.x,
                    c.h, focarCampoPonteiro, NULL, 1, 0);
    if (temCel)
      celb_botao(CELB_BUSCA, (GfxRect){ cx, my, d, d }, painel == 0 && campoFoco == 3 && !menu_aberto(),   // Casa (2026-12-22): see animFocoCampo
                 focarCampoPonteiro, 3, 0, 1.0f);
    if (temVoz) {
      int ouve = vozBusca();
      float k = ouve ? 1.0f : animMic;
      GfxRect m = { mx, my, d, d };
      if (ponteiro_ativo()) ponteiro_alvo(mx - 4, c.y, d + 14, c.h, focarCampoPonteiro, NULL, 2, 0);
      buNeutro(m, d * 0.5f, 0.08f, 1.0f - k);
      if (k > 0.01f) {
        if (ouve) gfx_rect((GfxRect){ mx - 12, my - 12, d + 24, d + 24 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                           ar, ag, ab, 0.4f * st_nivel() * k);
        buPilulaAcento(m, d * 0.5f, k);
      }
      { int t = k > 0.5f ? foco_comando_tinta() : 220;
        gfx_icone((GfxRect){ mx + d * 0.27f, my + d * 0.27f, d * 0.46f, d * 0.46f }, "aj_mic",
                  t / 255.0f, t / 255.0f, t / 255.0f, 1.0f); }
    }
    { float ci = 0.62f + 0.30f * animCampo;
      gfx_icone((GfxRect){ c.x + BU_CAMPO_PADX, c.y + (c.h - 28.0f) * 0.5f, 28.0f, 28.0f },
                "menu_search", ci, ci, ci + 0.01f, 1.0f); }
    { float tx = c.x + BU_CAMPO_PADX + 28.0f + 16.0f;
      float maxW = fim - tx - 14.0f;
      if (buUmaColuna()) gfx_recorte(tx - 8.0f, c.y + 4.0f, fim - tx, c.h - 8.0f);
      const char *av = st_dono() == ST_BUSCA ? st_aviso() : "";
      if (nConsulta && !av[0]) {
        // Casa (2026-12-20): seen on the Mi Box with text at 120%: "the diplomat" showed as "the..." and the end being
        // typed was hidden. A field shows the END of a long text, as any text input does: "…" plus the longest tail
        // that fits. Measured only when the text or the width change (a TTF measure per character).
        // Casa (2026-12-27): on the TV it is shown in capitals like the keys (the owner: "the keyboard all in capitals"). Only what is
        // shown: the search gets the text as it was written, an add-on may index it with its case.
        static char visIn[BU_MAX_CONSULTA], visOut[BU_MAX_CONSULTA * 2 + 4];
        static float visW = -1.0f;
        static TxtEstilo visEst;
        static int visLin = -1;
        if (strcmp(visIn, consulta) || visW != maxW || visEst != estilo || visLin != ajustes_idioma()) {
          char vis[BU_MAX_CONSULTA * 2];
          size_t ini = 0, n;
          buMaiusc(vis, sizeof vis, consulta);
          n = strlen(vis);
          snprintf(visIn, sizeof visIn, "%s", consulta); visW = maxW; visEst = estilo; visLin = ajustes_idioma();
          snprintf(visOut, sizeof visOut, "%s", vis);
          while (ini < n && txt_largura_crua(estilo, visOut) > (int)maxW) {
            do ini++; while (ini < n && ((unsigned char)vis[ini] & 0xC0) == 0x80);   // next UTF-8 character
            snprintf(visOut, sizeof visOut, "\xe2\x80\xa6%s", vis + ini);
          }
        }
        TxtLinha l = txt_linha_corta_crua(estilo, visOut, BU_TX, maxW);   // Casa (2026-12-27): what was typed is never translated
        txt_desenhar(l, tx, c.y + (c.h - l.h) * 0.5f);
        tx += (buUmaColuna() ? fminf((float)l.w, maxW) : (float)l.w) + 2.0f;
      } else {
        const char *ph = vozBusca() ? i18n("Ouvindo…") : av[0] ? i18n(av) : i18n("Buscar filmes e séries");
        // Casa (2026-12-22): seen on the Mi Box: beside the microphone and the phone it read "Cerca film e…". An
        // invitation is never cut: where the whole one does not fit, it is the single word.
        if (!vozBusca() && !av[0] && (float)txt_largura(estilo, ph) > maxW) ph = i18n("Buscar");
        TxtLinha l = txt_linha_corta(estilo, ph, 255, av[0] && !vozBusca() ? 200 : 243,
                                     av[0] && !vozBusca() ? 140 : 239, 255, maxW);
        txt_desenhar_alpha(l, tx, c.y + (c.h - l.h) * 0.5f, av[0] ? 0.9f : 0.42f);
      }
      if (painel == 0 && (nConsulta > 0 || campoFoco == 1) && (agora / 500) % 2 == 0)
        gfx_cor((GfxRect){ nConsulta ? tx + 2.0f : tx - 6.0f, c.y + (c.h - 30.0f) * 0.5f, 2.0f, 30.0f }, 0.5f, ar, ag, ab, 1.0f);
      if (buUmaColuna()) gfx_sem_recorte();
    }
  }
}

// Casa (2026-12-28): the widths of the bottom keys (see fundoW), from the words of the language in use.
static void medirFundo(void) {
  const int n = KB_COLUNAS[kbFil];
  const float fit = buKbFit(), livre = BU_KB_W - (n - 1) * BU_TECLA_GAP;
  float w[5], soma, maior;
  fundoW[0] = 0.0f; fundoSinais = 0;
  if (buTelefone() || n > 5) return;
  for (;; fundoSinais++) {
    soma = maior = 0.0f;
    for (int c = 0; c < n; c++) {
      char g[64];
      buMaiusc(g, sizeof g, teclaFundo(c));
      w[c] = ((fundoSinal(c) ? BU_FUNDO_SINAL : (float)txt_largura_crua(BU_FUNDO_EST, g)) + BU_FUNDO_FOLGA) / fit;
      soma += w[c]; maior = fmaxf(maior, w[c]);
    }
    if (maior <= livre / n) return;
    if (soma <= livre || fundoSinais == 2) break;
  }
  // Casa (2026-12-28): what is missing comes off the air of every key by the same amount. In proportion it all came off the longest
  // word (Greek, five keys, smallest and largest text), one pixel from being cut.
  for (int c = 0; c < n; c++) fundoW[c] = w[c] + (livre - soma) / n;
}
// Keyboard island: keys of 62 (radius 18), the focused one on the accent pill.
static void desenhaTeclado(void) {
  if (buTecladoNativo()) return;
  medirFundo();
  char rotulo[8];
  int linhas = kbFil + 1;
  GfxRect ilha = { BU_KB_X, BU_KB_Y, BU_COL_W,
                   2.0f * BU_KB_PAD + linhas * BU_TECLA_W + (linhas - 1) * BU_TECLA_GAP };
  ajustes_ui_ilha(ilha, NV_R_RAIO_PAINEL, 0);
  for (int f = 0; f <= kbFil; f++) {
    for (int c = 0; c < KB_COLUNAS[f]; c++) {
      float k = animTecla[f][c];
      GfxRect t = retanguloTecla(f, c);
      ponteiro_alvo(t.x, t.y, t.w, t.h, ponteiroTecla, NULL, f, c);
      buNeutro(t, BU_TECLA_RAIO, 0.07f, 1.0f - k);
      buPilulaAcento(t, BU_TECLA_RAIO, k);
      const char *s;
      if (f < kbFil) {
        buMaiusc(rotulo, sizeof rotulo, kbTeclas[f * BU_KB_COLS + c]);
        s = rotulo;
      } else s = teclaFundo(c);
      // The tone eases every frame while focus moves: tint the cached white
      // line at draw time instead of rasterizing one line per tone.
      float tom = anim_mistura(243.0f, (float)foco_comando_tinta(), k) / 255.0f;
      // Casa (2026-12-15): key letters 26 -> 28 px (keys stay 66 px wide).
      // Casa (2026-12-27): the letters never go through the translations ("J" is also the "played" column of the sports table: it showed "G").
      TxtLinha l;
      if (f < kbFil) l = txt_linha_crua(TXT_G28B, s, 255, 255, 255, 255);
      else {
        char grande[64];
        if (fundoSinal(c)) {
          const float d = BU_FUNDO_SINAL;
          gfx_icone((GfxRect){ t.x + (t.w - d) * 0.5f, t.y + (t.h - d) * 0.5f, d, d }, c == 0 ? "aj_space" : "aj_delete", tom, tom, tom, 1.0f);
          continue;
        }
        buMaiusc(grande, sizeof grande, s);
        l = txt_linha_corta_crua(BU_FUNDO_EST, grande, 255, 255, 255, 255, t.w - BU_FUNDO_MIN);
      }
      txt_desenhar_tom(l, t.x + (t.w - l.w) * 0.5f, t.y + (t.h - l.h) * 0.5f, tom, tom, tom, 1.0f);
    }
  }
  // Remote hints, 16 px, 16 below the island (the mockup's muted text).
  { float y = ilha.y + ilha.h + 16.0f;
    const char *d1 = campoFoco == 1 ? i18n("OK   Teclado da TV")
                   : campoFoco == 2 ? i18n("OK   Falar")
                   : campoFoco == 3 ? i18n("OK   Digitar pelo celular")
                   : temResultados() ? i18n(rtl_ativo() ? "←   Resultados" : "→   Resultados")
                   : genVisivel() ? i18n(rtl_ativo() ? "←   Explorar por gênero" : "→   Explorar por gênero")
                   : recentesVisiveis() ? i18n(rtl_ativo() ? "←   Buscas recentes" : "→   Buscas recentes")
                   : nFil ? i18n(rtl_ativo() ? "←   Populares" : "→   Populares")
                   : st_ime_disponivel() ? i18n("↑   Campo de busca")
                   : celb_disponivel() ? i18n("↑   Digitar pelo celular")
                   : i18n("OK   Digitar");
    const char *d2 = i18n("Voltar   Menu");
    // Casa (2026-12-15): alpha 0.78, always cut to the column so a long translation never leaves it; the height comes from the real lines.
    // Casa (2026-12-22): 24 real px.
    TxtLinha a1 = txt_linha_corta(TXT_R_APOIO, d1, BU_TX, BU_COL_W - 12.0f);
    TxtLinha a2 = txt_linha_corta(TXT_R_APOIO, d2, BU_TX, BU_COL_W - 12.0f);
    txt_desenhar_alpha(a1, rtl_ativo() ? BU_KB_X + BU_COL_W - 12.0f - (float)a1.w : BU_KB_X + 12.0f, y, 0.78f);
    txt_desenhar_alpha(a2, rtl_ativo() ? BU_KB_X + BU_COL_W - 12.0f - (float)a2.w : BU_KB_X + 12.0f, y + a1.h + 6.0f, 0.78f); }
}

// Casa (2026-12-27): THE SKELETONS of this page, on the same measures as the real rows (filAlt, buPasso, BU_MELHOR_H).
static float sagTitolo(float y, float larg) {   // the title of a row; returns where its content starts
  float k = buTecladoNativo() ? 46.0f : BU_KICK_H;
  sagoma_linha(rtl_ativo() ? BU_DIR - larg : BU_RES_X, y, larg, fminf(40.0f, k), 1.0f);
  return y + k;
}
#define BU_LOC_RAIO (buTelefone() ? 14.0f : ANC(NV_R_RAIO_CARD))
static float sagManifesti(float y, int da, int cols) {   // one line of posters, from column `da`; returns where the next row starts
  const float passo = buPasso(), cw = buCartazW(), ch = cw * 1.5f;
  for (int c = da; c < cols; c++) {
    float x = rtl_ativo() ? BU_DIR - cw - c * passo : BU_RES_X + c * passo;
    if (rtl_ativo() ? x + cw < BU_RES_X - 30.0f : x > BU_DIR + 30.0f) break;
    sagoma_caixa((GfxRect){ x, y, cw, ch }, BU_LOC_RAIO / ch, 1.0f);
    sagoma_linha(rtl_ativo() ? x + cw - cw * (c % 2 ? 0.62f : 0.80f) : x,
                 y + ch + (buTelefone() ? 10.0f : buR(18.0f)), cw * (c % 2 ? 0.62f : 0.80f), buTelefone() ? 30.0f : buR(BU_LOC_RIGA), 1.0f);
  }
  return y + ch + BU_NOME_ALT + BU_SECAO_GAP;
}
#define BU_MIGL_RAIO (30.0f / 240.0f)   // Casa (2026-12-27): TV: radius 30 of a panel 240 high, a fraction as gfx wants it
static void sagMigliore(float y) {   // the best result
  GfxRect t = { BU_RES_X, y, BU_DIR - BU_RES_X, BU_MELHOR_H };
  if (!buTelefone()) { sagoma_caixa(t, BU_MIGL_RAIO, 1.0f); return; }   // Casa (2026-12-27)
  GfxRect art = { t.x + 20.0f, t.y + 20.0f, 330.0f * gfx_poster_k(), 186.0f * gfx_poster_k() };
  float tx, tw;
  if (buTelefone()) art.w = fminf(art.w, fmaxf(1.0f, (t.w - 68.0f) * 0.45f));
  ajustes_ui_ilha(t, NV_R_RAIO_CARD, 0);
  sagoma_caixa(art, 14.0f / art.h, 1.0f);
  tx = art.x + art.w + 28.0f; tw = t.x + t.w - tx - 26.0f;
  sagoma_linha(tx, t.y + t.h * 0.5f - 62.0f, tw * 0.62f, 48.0f, 1.0f);
  sagoma_linha(tx, t.y + t.h * 0.5f - 8.0f, tw * 0.26f, 32.0f, 1.0f);
  sagoma_linha(tx, t.y + t.h * 0.5f + 28.0f, tw * 0.40f, 32.0f, 1.0f);
}
static void sagPersone(float y) {
  for (float x = BU_RES_X; x < BU_DIR - BU_PESS_AV; x += BU_PESS_AV + 14.0f + 190.0f + BU_PESS_GAP) {
    float ax = rtl_ativo() ? BU_RES_X + BU_DIR - x - BU_PESS_AV : x;
    sagoma_caixa((GfxRect){ ax, y, BU_PESS_AV, BU_PESS_AV }, 0.5f, 1.0f);
    sagoma_linha(rtl_ativo() ? ax - 14.0f - fminf(190.0f, BU_DIR - x - BU_PESS_AV - 14.0f) : x + BU_PESS_AV + 14.0f,
                 y, fminf(190.0f, BU_DIR - x - BU_PESS_AV - 14.0f), BU_PESS_AV * 0.5f + 16.0f, 1.0f);
  }
}
// The lines of titles still to come, down to the end of the screen. `sezione` = the section title of the TV comes first.
static void sagTitoli(float y, int sezione) {
  const float larg = BU_DIR - BU_RES_X, fundo = buTelefone() ? BU_RES_Y + BU_RES_AREA_H : NV_TELA_H;
  const int unida = ajustes_busca_estilo();
  if (sezione && unida && !buTelefone()) y = sagTitolo(y, buR(205.0f));
  while (y < fundo) y = sagManifesti(unida ? y : sagTitolo(y, fminf(260.0f, larg * 0.45f)), 0, unida ? buGradeCols() : BU_MAX_POR_FIL);
}
// Casa (2026-12-27): the window of the results. On the TV it starts under the top bar, with the room the poster in focus grows into
// (1.06 of 405 is 12, and 4 of border), and goes down to the end of the screen. At the sides 24 of the layer: the ring of the
// person in focus ends there (18 of the pill, 6 of the ring), and the next poster of a classic row starts there (BU_LOC_VAO): at 30 it
// showed a strip of 6.
static void sagRitaglio(void) {
  if (!buTelefone()) gfx_recorte(BU_RES_X - 24.0f, BU_RES_Y - ANC(17.0f), (BU_DIR - BU_RES_X) + 48.0f, NV_TELA_H - BU_RES_Y + ANC(17.0f));
  else gfx_recorte(BU_RES_X - 30.0f, BU_RES_Y - 34.0f, (BU_DIR - BU_RES_X) + 60.0f, BU_RES_AREA_H + 54.0f);
}
static void sagomaResultados(void) {
  const int unida = ajustes_busca_estilo();
  const float larg = BU_DIR - BU_RES_X;
  float y = BU_RES_Y;
  buSagomaVista = 1;
  sagRitaglio();
  if (unida) {   // the filter chips
    float x = BU_RES_X;
    for (int c = 0; c < BU_F_N; c++) {
      float w = (float)txt_largura(BU_FILTRO_EST, i18n(BU_F_ROT[c])) + 2.0f * BU_REC_PADX;
      sagoma_caixa((GfxRect){ rtl_ativo() ? BU_RES_X + BU_DIR - x - w : x, buTelefone() ? y : y + ANC(BU_FIL_RIENTRO), w, BU_REC_H }, 0.5f, 1.0f);
      x += w + BU_REC_GAP;
    }
    y += buTelefone() ? BU_REC_H + BU_SECAO_GAP : BU_REC_H + 2.0f * ANC(BU_FIL_RIENTRO) + buR(NV_R_ESP_2);
  }
  if (!buTelefone()) {   // Casa (2026-12-27): no place for the people here: they come after the titles
    if (filtroSel != BU_F_PESSOAS) { sagMigliore(y); sagTitoli(y + BU_MELHOR_H + buR(36.0f), 1); }
    gfx_sem_recorte();
    return;
  }
  y = sagTitolo(y, fminf(300.0f, larg * 0.5f));   // the best result
  sagMigliore(y);
  y += BU_MELHOR_H + BU_SECAO_GAP;
  y = sagTitolo(y, fminf(170.0f, larg * 0.3f));   // the people
  sagPersone(y);
  sagTitoli(y + BU_PESS_AV + (buTelefone() ? 8.0f : 0.0f) + BU_SECAO_GAP, 0);
  gfx_sem_recorte();
}
// The rows of Populares still to come, from row `r` on.
static int popVem(void) { return sugestao && !genAtivo && !popFerme && nFil < 2 && desc_montando(); }
static void sagomaPopulares(int r) {
  float y = BU_RES_Y + filTopo(r) - scrollY;
  buSagomaVista = 1;
  sagRitaglio();
  for (; r < 2; r++) y = sagManifesti(sagTitolo(y, 260.0f), 0, BU_MAX_POR_FIL);
  gfx_sem_recorte();
}

static void desenhaVazio(void) {
  // Casa (2026-12-27): while the add-ons are still answering the page is a skeleton (sagomaResultados): here there is really nothing.
  const char *t1 = nConsulta >= 2 ? "Nenhum título recebido" : "O que vamos assistir?";
  const char *t2 = nConsulta >= 2 ? "Os resultados dos addons aparecem aqui."
                             : "Digite ao menos 2 letras de um filme ou série.";
  float larg = fmaxf(1.0f, BU_DIR - BU_RES_X);
  TxtLinha l1 = buTelefone() ? txt_linha_corta(TXT_ILHA_TITULO, t1, BU_TX, larg)
                            : txt_linha(TXT_R_SECAO, t1, BU_TX);
  TxtLinha l2 = buTelefone() ? txt_linha_corta(TXT_ILHA_CORPO, t2, BU_TX, larg)
                            : txt_linha(TXT_R_CORPO, t2, BU_TX);
  float cx = BU_RES_X + (BU_DIR - BU_RES_X) * 0.5f;
  float y = BU_RES_Y + 220.0f;
  txt_desenhar(l1, cx - l1.w * 0.5f, y);
  txt_desenhar_alpha(l2, cx - l2.w * 0.5f, y + l1.h + 14.0f, 0.72f);
  if (nConsulta >= 2) {
    TxtLinha ajuda = txt_linha_corta(BU_AIUTO_EST,
        "Se não aparecerem, confira a conexão ou tente outro nome.", BU_TX, larg);
    txt_desenhar_alpha(ajuda, cx - ajuda.w * 0.5f, y + l1.h + l2.h + 36.0f, 0.78f);
  }
}

// Recent searches: chips of 56 (the mockup's .chip), in lines that wrap at the edge; focus = pill in the accent; the fillet fills while OK is held.
static void desenhaRecentes(Uint32 agora, float dy) {
  int n = buscasrec_n(), i, lin = 0;
  float x = rtl_ativo() ? BU_DIR : BU_RES_X, y = BU_REC_Y + dy, maxW = BU_DIR - BU_RES_X;
  const char *limpar = i18n("Limpar");
  const TxtEstilo estChip = buTelefone() ? TXT_ILHA_NOME : TXT_R_APOIO_B;
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
    TxtLinha t = txt_linha_corta(TXT_MINI, i18n("Buscas recentes"), BU_TX, maxW);
    txt_desenhar_alpha(t, BU_RES_X, BU_RES_Y + dy, 0.45f);
  } else
#endif
  buTituloSecao(i18n("Buscas recentes"), BU_RES_X, BU_RES_Y + dy, maxW);
  nRecLayout = 0;
  for (i = 0; i <= n && i < BU_REC_ITENS; i++) {
    float f = animRec[i];
    int tinta = f > 0.5f ? foco_comando_tinta() : 235;
    float w;
    TxtLinha l = i < n
      // Casa (2026-12-15): chips 20 -> 24 px (TXT_ILHA_NOME), always cut to the panel width so none leaves it.
      ? txt_linha_corta_crua(estChip, buscasrec_termo(i), tinta, tinta, tinta, 255, maxW - 2.0f * BU_REC_PADX)
      : txt_linha_corta(estChip, limpar, tinta, tinta, tinta, 255, maxW - 2.0f * BU_REC_PADX);
    w = (float)l.w + 2.0f * BU_REC_PADX;
    if (buTelefone()) w = fminf(w, maxW);
    if (rtl_ativo() ? (x < BU_DIR && x - w < BU_RES_X) : (x > BU_RES_X && x + w > BU_DIR)) {
      x = rtl_ativo() ? BU_DIR : BU_RES_X; y += BU_REC_LINHA; lin++;
    }
    recRect[i] = (GfxRect){ rtl_ativo() ? x - w : x, y, w, BU_REC_H };
    recLin[i] = lin;
    nRecLayout = i + 1;
#ifdef NV_TOUCH_UI
    if (buTelefone()) buAlvoResultado(recRect[i], ponteiroRecente, i, 0);
#endif
    buNeutro(recRect[i], BU_REC_H * 0.5f, NV_R_COMANDO_REPOUSO_A, 1.0f - f);
    buPilulaAcento(recRect[i], BU_REC_H * 0.5f, f);
    txt_desenhar_alpha(l, recRect[i].x + BU_REC_PADX, y + (BU_REC_H - l.h) * 0.5f, i < n || f > 0.5f ? 1.0f : 0.85f);
    if (painel == 2 && i == focoRec && okPress && !okLongo) {
      float p = anim_clamp((agora - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);
      int t = foco_comando_tinta();
      GfxRect barra = { rtl_ativo() ? recRect[i].x + w - BU_REC_PADX - (w - 2.0f * BU_REC_PADX) * p
                                    : x + BU_REC_PADX, y + BU_REC_H - 10.0f, (w - 2.0f * BU_REC_PADX) * p, 4.0f };
      if (barra.w > 1.0f) gfx_cor(barra, 0.5f, t / 255.0f, t / 255.0f, t / 255.0f, 0.9f);
    }
    x += (rtl_ativo() ? -1.0f : 1.0f) * (w + BU_REC_GAP);
  }
  {
    // Casa (2026-12-15): alpha 0.78, always cut; sugDesloc below uses the real d.h.
    TxtLinha d = txt_linha_corta(BU_AIUTO_EST, i18n("OK   Buscar de novo      Segure OK   Remover"), BU_TX, maxW);
    txt_desenhar_alpha(d, rtl_ativo() ? BU_DIR - (float)d.w : BU_RES_X, y + BU_REC_H + 22.0f, 0.78f);
    // Where the suggestions start (relative to the top of the column, without the scrolling).
    sugDesloc = (y - dy) + BU_REC_H + 22.0f + d.h + BU_SECAO_GAP - BU_RES_Y; }
}

// Casa (2026-12-22): BROWSE BY GENRE, drawing. The pills are the field's own glass at rest and the accent pill of the
// page in focus; nothing in them follows the length of the text, which is cut inside its own pill.
static void genPonteiroPilula(int i, int b) { (void)b; if (!genAberto) { painel = 3; genFoco = i; } }
static void genPonteiroLinha(int k, int b) { (void)b; painel = 3; genCur = k; }
static void genPonteiroErro(int a, int b) { (void)a; (void)b; painel = 4; }

// The place of the grid while it has no titles.
static void genDesenharEstado(void) {
  const float larg = BU_DIR - BU_RES_X, cx = BU_RES_X + larg * 0.5f, y = BU_RES_Y + 170.0f;
  const char *t;
  if (genErroNaTela()) {
    float tom = anim_mistura(243.0f, (float)foco_comando_tinta(), genAnimErro) / 255.0f;
    TxtLinha l = txt_linha_corta(TXT_R_CORPO_B, "Não foi possível carregar. OK para tentar novamente.", 255, 255, 255, 255, larg - 64.0f);
    GfxRect p = { cx - l.w * 0.5f - 32.0f, y, l.w + 64.0f, BU_GEN_H };
    ponteiro_alvo(p.x, p.y, p.w, p.h, genPonteiroErro, NULL, 0, 0);
    buNeutro(p, p.h * 0.5f, 0.08f, 1.0f - genAnimErro);
    buPilulaAcento(p, p.h * 0.5f, genAnimErro);
    txt_desenhar_tom(l, p.x + 32.0f, p.y + (p.h - l.h) * 0.5f, tom, tom, tom, 1.0f);
    return;
  }
  if (genMeu() && !desc_vertudo_carregando() && (desc_vertudo_fim() || genVazias >= 5)) t = "Nenhum título nesta lista.";
  else {   // Casa (2026-12-27): the grid itself, waiting for its titles, where "Loading titles..." was
    float yg = BU_RES_Y;
    buSagomaVista = 1;
    sagRitaglio();
    while (yg < BU_RES_Y + BU_RES_AREA_H) yg = sagManifesti(yg, 0, buGradeCols());
    gfx_sem_recorte();
    return;
  }
  { TxtLinha l = txt_linha_corta(TXT_R_CORPO, t, BU_TX, larg);
    txt_desenhar_alpha(l, cx - l.w * 0.5f, y, 0.85f); }
}

static void genDesenhar(void) {
  static const char *const ROT[BU_G_N] = { "Tipo", "Catálogo", "Gênero" };
  static GfxJanela jan;
  static Uint32 ultimo;
  const int vidro = ajustes_vidro();
  if (genVaiChegar())
    for (int i = 0; i < BU_G_N; i++) sagoma_caixa(genPilula(i), 0.5f, 1.0f);
  if (!genVisivel()) return;
  for (int i = 0; i < BU_G_N; i++) {
    GfxRect p = genPilula(i);
    const float f = genAnim[i], tom = anim_mistura(243.0f, (float)foco_comando_tinta(), f) / 255.0f;
    float x = rtl_ativo() ? p.x + p.w - 28.0f : p.x + 28.0f, sobra = p.w - 28.0f - 58.0f;
    const char *v = i == BU_G_GENERO && genItem() && !genItem()->soGenero && genGen == 0
                  ? "Todos" : genMenuTexto(i, genMenuAtual(i));
    TxtLinha l = txt_linha(TXT_R_APOIO_B, ROT[i], 255, 255, 255, 255);
    ponteiro_alvo(p.x, p.y, p.w, p.h, genPonteiroPilula, NULL, i, 0);
    if (f < 0.99f && !(vidro && gfx_lg_campo(p, 1.0f))) ajustes_ui_ilha(p, p.h * 0.5f, 0);
    buPilulaAcento(p, p.h * 0.5f, f);
    // A language with a long word for it keeps the value readable: the label gives way.
    if (l.w < sobra * 0.55f) {
      txt_desenhar_tom(l, rtl_ativo() ? x - (float)l.w : x, p.y + (p.h - l.h) * 0.5f, tom, tom, tom, 0.62f);
      x += (rtl_ativo() ? -1.0f : 1.0f) * ((float)l.w + 14.0f); sobra -= l.w + 14.0f;
    }
    l = txt_linha_corta(TXT_R_CORPO_B, v, 255, 255, 255, 255, sobra);
    txt_desenhar_tom(l, rtl_ativo() ? x - (float)l.w : x, p.y + (p.h - l.h) * 0.5f, tom, tom, tom, 1.0f);
    for (int k = 0; k < 6; k++) {   // the arrow, as on the catalog list of "See all"
      float t = 16.0f - 2.8f * k;
      gfx_cor((GfxRect){ rtl_ativo() ? p.x + 36.0f - t * 0.5f : p.x + p.w - 36.0f - t * 0.5f,
                         p.y + p.h * 0.5f - 4.0f + 1.6f * k, t, 1.8f }, 0, tom, tom, tom, 0.85f);
    }
  }
  { GfxRect p = genPilula(genMenu);
    const float py = p.y + p.h + 8.0f, pad = 8.0f;
    int n = genMenuN(genMenu), vis = (int)((NV_TELA_H - py - 24.0f - 2.0f * pad) / BU_GEN_RH), atual = genMenuAtual(genMenu);
    float op, ji, ph;
    if (vis > BU_GEN_VIS) vis = BU_GEN_VIS;
    if (vis > n) vis = n;
    if (vis < 1) return;
    // The page can leave with the menu open: one not drawn for a while starts over.
    if (SDL_GetTicks() - ultimo > 400) memset(&jan, 0, sizeof jan);
    ultimo = SDL_GetTicks();
    if (!(ji = gfx_submenu_ini(&jan, p.x + p.w * 0.5f, py, genAberto, &op))) return;
    if (genCur < genTopo) genTopo = genCur;
    if (genCur >= genTopo + vis) genTopo = genCur - vis + 1;
    if (genTopo > n - vis) genTopo = n - vis;
    if (genTopo < 0) genTopo = 0;
    ph = vis * BU_GEN_RH + 2.0f * pad;
    plrui_popup((GfxRect){ p.x, py, p.w, ph }, NV_R_RAIO_CARD, BU_GEN_H, op);
    // Casa (2026-12-26): one liquid selection for the rows of the menu (gfx_foco_grupo, gfx.c): "the drop movement
    // though will have to be everywhere". The point is the panel's: this list scrolls by whole rows, so at its ends
    // the selection stays where it is and the rows step under it, as before.
    gfx_foco_grupo(GFX_FOCO_GENEROS, p.x + pad, py + pad);
    for (int k = genTopo; k < genTopo + vis; k++) {
      GfxRect row = { p.x + pad, py + pad + (k - genTopo) * BU_GEN_RH, p.w - 2.0f * pad - (n > vis ? 8.0f : 0.0f), BU_GEN_RH };
      const int foco = genAberto && k == genCur;
      const float c = (foco ? plrui_linha_foco_tinta() : k == atual ? 245 : 205) / 255.0f;
      TxtLinha l;
      if (genAberto) ponteiro_alvo(row.x, row.y, row.w, row.h, genPonteiroLinha, NULL, k, 0);
      if (foco) plrui_linha_foco(row, 18.0f, op);
      l = txt_linha_corta(foco || k == atual ? TXT_R_CORPO_B : TXT_R_CORPO, genMenuTexto(genMenu, k), 255, 255, 255, 255, row.w - 20.0f - 52.0f);
      txt_desenhar_tom(l, rtl_ativo() ? row.x + row.w - 20.0f - (float)l.w : row.x + 20.0f,
                       row.y + (row.h - l.h) * 0.5f, c, c, c, op);
      if (k == atual) gfx_icone((GfxRect){ rtl_ativo() ? row.x + 16.0f : row.x + row.w - 42.0f,
                                           row.y + (row.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "aj_check", c, c, c, op);
    }
    gfx_foco_grupo_fim();
    // Where the window is in a long list.
    if (n > vis) {
      float trilho = ph - 4.0f * pad, h = trilho * vis / n;
      gfx_cor((GfxRect){ rtl_ativo() ? p.x + 7.0f : p.x + p.w - 11.0f, py + 2.0f * pad + (trilho - h) * genTopo / (float)(n - vis), 4.0f, h }, 0.5f, 1, 1, 1, 0.30f * op);
    }
    gfx_janela_fim(ji); }
}

// Casa (2026-12-27): THE BEST RESULT OF THE TV: one wide panel of 1152 x 240 in the dark colour of its own picture, the picture on
// the right melting into it (the low hero of the home does the same), three lines on the left. In focus it takes the white border
// and does not grow. The panel stands in the neutral of the skeletons until the picture is there, then both arrive together.
static struct { unsigned h; int esito; Uint32 dal; float rgb[3]; } miglCor;   // esito: 0 = waiting, 1 = the colour is known, 2 = none
#define BU_MIGL_COR_MS 300u
// The first genre after the type ("Filme  ·  Drama  ·  Crime" -> "Drama"), as in vertudo.c.
static int buPrimeiroGenero(const CatItem *it, char *out, size_t cap) {
  const char *p = strstr(it->genero, "\xc2\xb7"), *q;
  size_t n;
  out[0] = 0;
  if (!p) return 0;
  p += 2;
  while (*p == ' ') p++;
  q = strstr(p, "\xc2\xb7");
  n = q ? (size_t)(q - p) : strlen(p);
  while (n && p[n - 1] == ' ') n--;
  if (!n) return 0;
  if (n >= cap) n = cap - 1;
  memcpy(out, p, n);
  out[n] = 0;
  return 1;
}
// Year, first genre and length: only what the catalog knows. "148 min" becomes "2 h 28 min".
static void buDatiMigliore(const CatItem *ci, char *dst, size_t cap) {
  char ano[28], dur[64], gen[64], ore[64] = "";
  size_t u = 0;
  int min;
  char resto[8] = "";
  dst[0] = 0;
  partirMeta(ci->meta, ano, sizeof ano, dur, sizeof dur);
  if (!busca_ano(ano)) { if (!dur[0]) snprintf(dur, sizeof dur, "%s", ano); ano[0] = 0; }   // no year: the whole of it is the length
  if (sscanf(dur, "%d %7s", &min, resto) == 2 && !strcmp(resto, "min") && min >= 60) {
    if (min % 60) snprintf(ore, sizeof ore, i18n("%d h %02d min"), min / 60, min % 60);
    else snprintf(ore, sizeof ore, i18n("%d h"), min / 60);
  } else snprintf(ore, sizeof ore, "%s", dur);
  buPrimeiroGenero(ci, gen, sizeof gen);
  { const char *pezzi[3] = { ano, gen[0] ? i18n(gen) : "", ore };
    for (int i = 0; i < 3; i++)
      if (pezzi[i][0] && u < cap) u += (size_t)snprintf(dst + u, cap - u, "%s%s", u ? NV_R_SEP : "", pezzi[i]); }
}
// Casa (2026-12-27): a picture that scrolls away melts into the dark of the page under the top bar instead of being cut. Only over the
// picture itself: the page behind is not one plain colour, and a band as wide as the column showed as a strip between the posters.
static void buSfuma(GfxRect p, float raggio) {
  const float y = BU_RES_Y - ANC(17.0f), h = fminf(ANC(22.0f), p.y + p.h - raggio - y);
  if (p.y < y && h > 1.0f) gfx_rect((GfxRect){ p.x, y, p.w, h }, 0, GFX_VEU_CSS, 0.0f, 1.0f, 1.0f, 0.0f, NV_R_FUNDO, 1.0f);
}
static void desenhaMigliore(const CatItem *ci, int r, GfxRect t, float f, Uint32 agora) {
  const float k = t.h / 240.0f, gr = gfx_opacidade_grupo;   // the panel grows with the text over 100%: everything keeps its proportion
  const GfxRect art = { rtl_ativo() ? t.x : t.x + t.w - fminf(640.0f * k, t.w * 0.5556f), t.y, fminf(640.0f * k, t.w * 0.5556f), t.h };
  const char *url = posterprov_card_formato(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->backdrop[0] ? ci->backdrop : ci->poster,
                                            ci->backdrop[0] != 0);
  const GLuint tex = url && url[0] ? tex_obter_larg(url, art.w) : 0;
  const unsigned h = url ? sagoma_hash(url) : 0;
  float cor[3] = { NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B }, a;
  if (miglCor.h != h) { memset(&miglCor, 0, sizeof miglCor); miglCor.h = h; }
  if (tex && !miglCor.esito) {
    if (!miglCor.dal) miglCor.dal = agora ? agora : 1u;
    cartazcor_ver(url);
    if (cartazcor_obter(url, miglCor.rgb)) miglCor.esito = 1;
    else if (agora - miglCor.dal >= BU_MIGL_COR_MS) miglCor.esito = 2;   // decided once: the panel does not change colour later
  }
  a = revela_arte(&revRes[r][0], tex && miglCor.esito, agora);
  if (miglCor.esito == 1)   // cartazcor is made for a poster waiting: here a text stands on it, so half of its light
    for (int i = 0; i < 3; i++) cor[i] = anim_mistura(cor[i], miglCor.rgb[i] * 0.5f, a);
  gfx_cor(t, BU_MIGL_RAIO, cor[0], cor[1], cor[2], 1.0f);
  if (tex && a > 0.004f) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.6f;   // fills the wide band (a 16:9 picture would be drawn whole, grey at its sides), a bit above the middle: the faces
    // Picture 1 px inside the panel and veil half a pixel inside: the picture has a soft edge and the veil a hard one, so between
    // two pixels the last row of the picture stayed without its veil and came out as a line under the panel.
    const float px = 1.0f / gfx_escala();
    const GfxRect foto = { rtl_ativo() ? art.x + px : art.x, art.y + px, art.w - px, art.h - 2.0f * px },
                  velo = { rtl_ativo() ? art.x - 0.5f * px : art.x - 0.5f * px, art.y + 0.5f * px, art.w + 0.5f * px, art.h - px };
    gfx_rect(foto, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, (BU_MIGL_RAIO * art.h - px) / foto.h, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
    // It ends well before the round corners on the right: the veil is a plain rectangle.
    gfx_rect(velo, 0, GFX_VEU_CSS, 0.0f, rtl_ativo() ? 3.0f : 2.0f, 0.55f, 0.0f, cor[0], cor[1], cor[2], 1.0f);
  }
  { const float x = rtl_ativo() ? t.x + t.w - ANC(36.0f) : t.x + ANC(36.0f),
                tw = t.w - ANC(36.0f) - art.w * 0.72f;
    const int nota = imdbnota_obter(ci->imdb, ci->nota, !strcmp(ci->tipo, "series"));
    char dati[256];
    float dx = x;
    TxtLinha l = txt_linha_corta(TXT_R_CORPO, i18n("Melhor resultado"), BU_TX, tw);
    txt_desenhar_alpha(l, rtl_ativo() ? x - (float)l.w : x, t.y + 42.0f * k - l.h * 0.5f, BU_TXT_ANNO);
    l = txt_linha_corta_crua(TXT_R_PAGINA, ci->titulo, BU_TX, tw);
    txt_desenhar(l, rtl_ativo() ? x - (float)l.w : x, t.y + 119.0f * k - l.h * 0.5f);
    buDatiMigliore(ci, dati, sizeof dati);
    if (nota > 0) {
      const float ic = buR(30.0f);
      char pct[16];
      snprintf(pct, sizeof pct, "%d%%", nota);
      gfx_icone((GfxRect){ rtl_ativo() ? dx - ic : dx, t.y + 195.0f * k - ic * 0.5f, ic, ic }, "pl_thumbs-up", 46.0f / 255.0f, 208.0f / 255.0f, 122.0f / 255.0f, 1.0f);
      dx += (rtl_ativo() ? -1.0f : 1.0f) * (ic + ANC(NV_R_ESP_1));
      l = txt_linha_crua(TXT_R_CORPO_B, pct, 46, 208, 122, 255);
      txt_desenhar(l, rtl_ativo() ? dx - (float)l.w : dx, t.y + 195.0f * k - l.h * 0.5f);
      dx += (rtl_ativo() ? -1.0f : 1.0f) * ((float)l.w + ANC(NV_R_ESP_1));   // the space of NV_R_SEP
    }
    if (dati[0]) {
      char testo[sizeof dati + sizeof NV_R_SEP];
      snprintf(testo, sizeof testo, "%s%s", nota > 0 ? NV_R_SEP + 1 : "", dati);
      l = txt_linha_corta_crua(TXT_R_CORPO, testo, BU_TX, rtl_ativo() ? dx - (x - tw) : x + tw - dx);
      txt_desenhar_alpha(l, rtl_ativo() ? dx - (float)l.w : dx, t.y + 195.0f * k - l.h * 0.5f, BU_TXT_TITOLO);
    } }
  buSfuma(t, BU_MIGL_RAIO * t.h);
  if (f > 0.01f) {
    gfx_opacidade_grupo = gr * f;
    gfx_anel_fora(t, BU_MIGL_RAIO, 0.0f, ANC(NV_R_CARD_FOCO_BORDA), 1, 1, 1, 1.0f);
    gfx_opacidade_grupo = gr;
  }
  if (painel == 1 && focus_indice(&focoRes, r, 0)) {
    itemFoco.indice = fil[r].itens[0];
    itemFoco.rect   = art;
    itemFoco.arte   = ci->backdrop[0] ? ci->backdrop : ci->poster;
    itemFoco.titulo = ci->titulo;
    itemFoco.genero = ci->genero;
    itemFoco.meta   = ci->meta;
    temItemFoco = 1;
  }
}
// Title and year under a poster of the TV, on the same line; the year goes under when it does not fit. Never more than the two
// lines of BU_NOME_ALT, so nothing moves with the length of a title.
static void desenhaLegenda(const CatItem *ci, float x, float y, float cw, float f) {
  const float riga = buR(BU_LOC_RIGA), vao = ANC(NV_R_ESP_1);
  const int ano = busca_ano(ci->meta);
  char l1[200], l2[200];
  TxtLinha u;
  buTituloDuasLinhas(TXT_R_CORPO, ci->titulo, cw, l1, sizeof l1, l2, sizeof l2);
  y += buR(18.0f);
  u = txt_linha_corta_crua(TXT_R_CORPO, l1, BU_TX, cw);
  txt_desenhar_alpha(u, rtl_ativo() ? x + cw - (float)u.w : x, y + (riga - u.h) * 0.5f, anim_mistura(BU_TXT_TITOLO, NV_R_TXT_A1, f));
  if (l2[0]) {
    y += riga;
    u = txt_linha_corta_crua(TXT_R_CORPO, l2, BU_TX, cw);
    txt_desenhar_alpha(u, rtl_ativo() ? x + cw - (float)u.w : x, y + (riga - u.h) * 0.5f, anim_mistura(BU_TXT_TITOLO, NV_R_TXT_A1, f));
  }
  if (ano) {
    char n[8];
    TxtLinha a;
    snprintf(n, sizeof n, "%d", ano);
    a = txt_linha_crua(TXT_R_CORPO, n, BU_TX);
    if (u.w + vao + a.w <= cw) x += rtl_ativo() ? cw - (float)u.w - vao - (float)a.w : (float)u.w + vao;
    else if (l2[0]) return;   // two lines of title already: the year would be a third
    else { y += riga; if (rtl_ativo()) x += cw - (float)a.w; }
    txt_desenhar_alpha(a, x, y + (riga - a.h) * 0.5f, BU_TXT_ANNO);
  }
}
// The posters of the row under the one in focus, asked for while the page stands: going down finds them there. One request per frame,
// at the size they are drawn at, and only in place of pictures nobody is looking at (tex_precarga_fila).
static void buAnticipa(void) {
  static TexLookahead fermo_;
  static unsigned quadro;
  const float cw = buCartazW();
  int righe = 0;
  if (!tex_lookahead_parado(&fermo_, scrollY)) return;
  if (++quadro % 3) return;   // once every row is in hand this is only cache lookups: not at every frame
  for (int r = painel == 1 ? focoRes.fileira + 1 : 0; r < nFil && righe < 2; r++) {
    if (filEspecial(r) || fil[r].melhor) continue;
    righe++;
    for (int c = 0; c < fil[r].n && c < buGradeCols(); c++) {
      const CatItem *ci = buItem(fil[r].itens[c]);
      const char *arte = ci ? buCartazArte(ci) : NULL;
      if (arte && tex_precarga_fila(arte, cw) >= 0) return;
    }
  }
}

static void desenhaResultados(Uint32 agora) {
  float varreFoco = revela_varre(&revVarre, painel == 1
                                 ? focoRes.fileira * 64 + focoRes.coluna : -1, agora);
  int movel = 0;
  temItemFoco = 0;
#ifdef NV_TOUCH_UI
  // Mobile: drawing, gesture and targets share the same results window.
  movel = buTelefone();
  if (movel) {
    // Casa (2026-12-14): 14 px each side and above, the room of the focus ring and of the poster zoom.
    gfx_recorte(BU_RES_X - 14.0f, BU_RES_Y - 34.0f, BU_DIR - BU_RES_X + 28.0f, BU_RES_AREA_H + 34.0f);
    scrollY = anim_clamp(scrollY, 0.0f, toqueBuscaMaxY());
    scrollAlvo = anim_clamp(scrollAlvo, 0.0f, toqueBuscaMaxY());
    for (int r = 0; r < nFil; r++) scrollX[r] = anim_clamp(scrollX[r], 0.0f, toqueBuscaMaxX(r));
  }
#endif
  if (nFil == 0 && recentesVisiveis()) {
    sugDesloc = 0.0f;
    desenhaRecentes(agora, movel ? -scrollY : 0.0f);
    if (movel) gfx_sem_recorte();
    if (popVem()) sagomaPopulares(0);   // Casa (2026-12-27)
    return;
  }
  nRecLayout = 0;
  if (nFil == 0) {
    if (genAtivo && sugestao) { sugDesloc = 0.0f; genDesenharEstado(); return; }   // Casa (2026-12-22)
    // Casa (2026-12-27): something is still coming: its places, not a sentence.
    if (buAttende()) { sugDesloc = 0.0f; sagomaResultados(); return; }
    if (popVem()) { sugDesloc = 0.0f; sagomaPopulares(0); return; }
    desenhaVazio();
    if (movel) gfx_sem_recorte();
    return;
  }

  if (!movel) sagRitaglio();
  // EMPTY FIELD: the recent-search pills at the top and the Populares just below, in the same column and the same scrolling.
  if (sugestao && recentesVisiveis()) desenhaRecentes(agora, -scrollY);
  else sugDesloc = 0.0f;
  const float grupo = gfx_opacidade_grupo;
  const float larg = BU_DIR - BU_RES_X;
  int ordemFil = 0;
  for (int r = 0; r < nFil; r++) {
    float ry = BU_RES_Y + filTopo(r) - scrollY;
    if (ry > NV_TELA_H + 100.0f || ry + filAlt(r) < -100.0f) {
      filNova[r] = 0; filEntraEm[r] = 0;   // settles off screen
      continue;
    }
    if (filNova[r]) {
      filEntraEm[r] = anim_politica_reduzida ? 0u
                    : (agora ? agora : 1u) + (Uint32)(ordemFil * NV_ENTRA_FIL_MS);
      filNova[r] = 0;
    }
    if (filEntraEm[r]) ordemFil++;
    if (filEntraEm[r] && revela_onda_fim(filEntraEm[r], agora)) filEntraEm[r] = 0;
    gfx_opacidade_grupo = grupo * revela_entra(filEntraEm[r], 0.0f, agora);

    // Label of the entry: "Melhor resultado" (best result) or the catalog's name (+ origin).
    buCabecalho(r, ry + ANC(4.0f), larg);
    gfx_opacidade_grupo = grupo;
    float cy = ry + filKickH(r);
    if (ry < BU_RES_Y + BU_RES_AREA_H) buVista(r);   // Casa (2026-12-27): from now on this row does not change

    // Casa (2026-12-27): a place kept for something still coming, or for which there is nothing.
    if (fil[r].vago) {
      if (fil[r].vago == 1) { if (fil[r].melhor) sagMigliore(cy); else sagPersone(cy); }
      else {
        char frase[BU_MAX_CONSULTA + 160];
        TxtLinha v;
        if (fil[r].melhor) snprintf(frase, sizeof frase, "%s", i18n("Nenhum título recebido"));
        else snprintf(frase, sizeof frase, i18n("Ninguém encontrado para \xe2\x80\x9c%s\xe2\x80\x9d"), consulta);
        v = txt_linha_corta(buTelefone() ? TXT_ILHA_CORPO : TXT_R_APOIO, frase, BU_TX, larg);
        txt_desenhar_alpha(v, rtl_ativo() ? BU_DIR - (float)v.w : BU_RES_X, cy + ((fil[r].melhor ? BU_MELHOR_H : BU_PESS_AV) - v.h) * 0.5f, 0.72f);
      }
      continue;
    }

    if (fil[r].filtro) {
      // Casa (2026-12-14): FILTER CHIPS of the unified layout, the same pill as the recent searches. The chosen one is
      // the bright pill; the focus is the accent pill. Widths come from the words alone, so nothing moves while typing.
      float x = 0.0f;
      for (int c = 0; c < BU_F_N; c++) {
        float f = animRes[r][c];
        int sel = c == filtroSel;
        int tinta = f > 0.5f ? foco_comando_tinta() : 235;
        TxtLinha l = txt_linha(BU_FILTRO_EST, i18n(BU_F_ROT[c]), tinta, tinta, tinta, 255);
        float w = (float)l.w + 2.0f * BU_REC_PADX;
        GfxRect pil = { rtl_ativo() ? BU_DIR - x - w + scrollX[r] : BU_RES_X + x - scrollX[r],
                        buTelefone() ? cy : cy + ANC(BU_FIL_RIENTRO), w, BU_REC_H };
        filtX[c] = x; filtW[c] = w;
        x += w + BU_REC_GAP;
        buAlvoResultado(pil, ponteiroResultado, r, c);
        buNeutro(pil, BU_REC_H * 0.5f, sel ? NV_R_COMANDO_ESCOLHA_A : NV_R_COMANDO_REPOUSO_A, 1.0f - f);
        buPilulaAcento(pil, BU_REC_H * 0.5f, f);
        txt_desenhar_alpha(l, pil.x + BU_REC_PADX, pil.y + (BU_REC_H - l.h) * 0.5f,
                           sel || f > 0.5f ? 1.0f : 0.70f);
      }
      gfx_opacidade_grupo = grupo;
      continue;
    }

    if (fil[r].pessoas) {
      // PEOPLE (mockup): round avatar of 64, name 18 to 14 beside it, gap 26.
      // The focus is the pill of a lighter surface around the group.
      float x = 0.0f;
      for (int c = 0; c < fil[r].n && c < BU_MAX_PESS; c++) {
        int q = fil[r].itens[c];
        float f = animRes[r][c];
        float entra = filEntraEm[r] ? revela_entra(filEntraEm[r], revela_onda_atraso(c, 0), agora) : 1.0f;
        // Casa (2026-12-14): the name at 24 instead of 19 (hard to read on the TV).
        TxtLinha nm = txt_linha_corta_crua(buTecladoNativo() ? TXT_ILHA_NOME : buTelefone() ? TXT_ILHA_CORPO : TXT_R_APOIO,
                                     pess[q].nome, BU_TX, BU_PESS_NOMEMAX);
        float w = BU_PESS_AV + 14.0f + (float)nm.w;
        float px = rtl_ativo() ? BU_DIR - x - w + scrollX[r] : BU_RES_X + x - scrollX[r];
        GfxRect av = { rtl_ativo() ? px + w - BU_PESS_AV : px, cy + (1.0f - entra) * NV_ENTRA_DY, BU_PESS_AV, BU_PESS_AV };
        pessX[c] = x; pessW[c] = w;
        x += w + BU_PESS_GAP;
        if (px > BU_DIR + 30.0f || px + w < BU_RES_X - 30.0f) continue;
        buAlvoResultado((GfxRect){px - 12.0f, cy - 8.0f, w + 30.0f, BU_PESS_AV + 16.0f},
                        ponteiroResultado, r, c);
        gfx_opacidade_grupo = grupo * entra;
        if (f > 0.01f) {
          GfxRect pil = { px - 12.0f, av.y - 8.0f, w + 30.0f, BU_PESS_AV + 16.0f };
          gfx_opacidade_grupo = grupo * entra * f;
          ajustes_ui_foco_linha(pil, pil.h * 0.5f);
          gfx_anel_fora(pil, 0.5f, BU_ANEL_FOLGA, BU_ANEL_ESP, 1, 1, 1, 0.95f);
          gfx_opacidade_grupo = grupo * entra;
        }
        if (pess[q].foto[0] && !tex_falhou(pess[q].foto)) buArte(av, pess[q].foto, BU_PESS_AV * 0.5f, 1.0f);
        else {
          // No photo on TMDB: the disc with the person icon, not a hole.
          gfx_cor(av, 0.5f, 0.20f, 0.205f, 0.225f, 1.0f);
          gfx_icone((GfxRect){ av.x + av.w * 0.25f, av.y + av.h * 0.25f, av.w * 0.5f, av.h * 0.5f },
                    "aj_user-round", 0.78f, 0.79f, 0.82f, 1.0f);
        }
        txt_desenhar_alpha(nm, rtl_ativo() ? av.x - 14.0f - (float)nm.w : av.x + BU_PESS_AV + 14.0f,
                           av.y + (BU_PESS_AV - nm.h) * 0.5f,
                           anim_mistura(0.85f, 1.0f, f));
      }
      gfx_opacidade_grupo = grupo;
      continue;
    }

    if (fil[r].melhor) {
      // THE BEST RESULT: tile of 226 (island), cover 330x186, title 40/700.
      const CatItem *ci = cat_item(fil[r].itens[0]);
      float f = animRes[r][0];
      float entra = filEntraEm[r] ? revela_entra(filEntraEm[r], 0.0f, agora) : 1.0f;
      if (!ci) continue;
      GfxRect t = { BU_RES_X, cy + (1.0f - entra) * NV_ENTRA_DY, larg, BU_MELHOR_H };
      buAlvoResultado((GfxRect){BU_RES_X, cy, larg, BU_MELHOR_H}, ponteiroResultado, r, 0);
      gfx_opacidade_grupo = grupo * entra;
      if (!buTelefone()) {   // Casa (2026-12-27)
        desenhaMigliore(ci, r, t, f, agora);
        gfx_opacidade_grupo = grupo;
        continue;
      }
      ajustes_ui_ilha(t, NV_R_RAIO_CARD, 0);
      if (f > 0.01f) {
        gfx_opacidade_grupo = grupo * entra * f;
        ajustes_ui_foco_linha(t, NV_R_RAIO_CARD);
        gfx_anel_fora(t, NV_R_RAIO_CARD / t.h, BU_ANEL_FOLGA, BU_ANEL_ESP, 1, 1, 1, 0.95f);
        gfx_opacidade_grupo = grupo * entra;
      }
      { const char *url = ci->backdrop[0] ? ci->backdrop : ci->poster;
        GfxRect art = { t.x + 20.0f, t.y + 20.0f, 330.0f * gfx_poster_k(), 186.0f * gfx_poster_k() };
        float tx, ty, bloco;
        if (!ci->backdrop[0]) art.w = art.h * 2.0f / 3.0f;
        if (buTelefone()) art.w = fminf(art.w, fmaxf(1.0f, (t.w - 68.0f) * 0.45f));
        buArte(art, posterprov_card_formato(ci->origem, ci->imdb, ci->tmdb, ci->tipo, url, ci->backdrop[0] != 0),
               14.0f, 1.0f);
        tx = art.x + art.w + 28.0f;
        { float tw = t.x + t.w - tx - 26.0f;
          TxtLinha nome = txt_linha_corta_crua(buTelefone() ? TXT_ILHA_TITULO : TXT_R_SECAO, ci->titulo, BU_TX, tw);
          // Casa (2026-12-14): year and genres at 24 and 19 instead of 19 and 17, and less faded.
          TxtLinha meta = txt_linha_corta(buTelefone() ? TXT_ILHA_CORPO : TXT_R_APOIO, ci->meta, BU_TX, tw);
          TxtLinha gen = { 0, 0, 0 };
          if (ci->genero[0]) gen = txt_linha_corta(buTelefone() ? TXT_ILHA_META : TXT_R_APOIO, ci->genero, BU_TX, tw);
          bloco = nome.h + 6.0f + (ci->meta[0] ? meta.h + 6.0f : 0.0f) + gen.h;
          ty = t.y + (t.h - bloco) * 0.5f;
          txt_desenhar(nome, tx, ty);
          ty += nome.h + 6.0f;
          if (ci->meta[0]) { txt_desenhar_alpha(meta, tx, ty, 0.75f); ty += meta.h + 6.0f; }
          if (gen.h) txt_desenhar_alpha(gen, tx, ty, 0.60f); }
        if (painel == 1 && focus_indice(&focoRes, r, 0)) {
          itemFoco.indice = fil[r].itens[0];
          itemFoco.rect   = art;
          itemFoco.arte   = ci->backdrop[0] ? ci->backdrop : ci->poster;
          itemFoco.titulo = ci->titulo;
          itemFoco.genero = ci->genero;
          itemFoco.meta   = ci->meta;
          temItemFoco = 1;
        } }
      gfx_opacidade_grupo = grupo;
      continue;
    }

    // TITLES: posters 180x270 (radius 14), name 17/400 at 10 below. The focus lifts the poster with a shadow, no outline.
    { float passo = buPasso(), cw = buCartazW(), ch = cw * 1.5f;
      int c0 = (int)(scrollX[r] / passo);
      for (int passe = 0; passe < 2; passe++)
        for (int c = 0; c < fil[r].n && c < BU_MAX_POR_FIL; c++) {
          float f = animRes[r][c];
          if ((passe == 1) != (f > 0.01f)) continue;
          const CatItem *ci = buItem(fil[r].itens[c]);
          if (!ci) continue;
          float px = rtl_ativo() ? BU_DIR - cw - c * passo + scrollX[r]
                                 : BU_RES_X + c * passo - scrollX[r];
          if (px > BU_DIR + 30.0f || px + cw < BU_RES_X - passo) continue;
          if (passe == 0 || f > 0.01f) {
            if (buTelefone()) buAlvoResultado((GfxRect){px, cy - 6.0f, cw, ch + 10.0f + BU_NOME_ALT}, ponteiroResultado, r, c);
            else {
              float ax = px < BU_RES_X - 30.0f ? BU_RES_X - 30.0f : px;
              float aw = (px + cw > BU_DIR + 30.0f ? BU_DIR + 30.0f : px + cw) - ax;
              if (aw > 0.0f) ponteiro_alvo_faixa(ax, cy - 6.0f, aw, ch + 10.0f + BU_NOME_ALT, BU_RES_Y - 20.0f,
                                                 BU_RES_Y + BU_RES_AREA_H + 20.0f, ponteiroResultado, NULL, r, c);
            }
          }
          float entra = filEntraEm[r]
                      ? revela_entra(filEntraEm[r], revela_onda_atraso(c - c0, 0), agora) : 1.0f;
          // Casa (2026-12-14): the poster grows UPWARDS and to the sides, from its bottom edge: the title under it
          // stays where it is (it used to slide with the poster) and the neighbours do not move. 8% of 270 is 22 px,
          // inside the 34 of BU_SECAO_GAP, so it never reaches the title of the line above; capped in pixels
          // because larger posters (gfx_poster_k) keep the same gap.
          float esc = 1.0f + fminf(BU_ZOOM_FOCO, 22.0f / ch) * f;
          GfxRect p = { px - cw * (esc - 1.0f) * 0.5f, cy - ch * (esc - 1.0f)
                          + (1.0f - entra) * NV_ENTRA_DY, cw * esc, ch * esc };
          const int tv = !buTelefone();
          if (tv) {   // Casa (2026-12-27): 1.06 from the centre and a white border of 4: it stays inside the space around the poster
            esc = 1.0f + (NV_R_CARD_FOCO_ESCALA - 1.0f) * f;
            p = (GfxRect){ px - cw * (esc - 1.0f) * 0.5f, cy - ch * (esc - 1.0f) * 0.5f + (1.0f - entra) * NV_ENTRA_DY, cw * esc, ch * esc };
          }
          float raio = BU_LOC_RAIO / p.h;
          gfx_opacidade_grupo = grupo * entra;
          if (f > 0.01f && !tv)
            gfx_rect((GfxRect){ p.x - 16, p.y - 4, p.w + 32, p.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                     0, 0, 0, 0.50f * f);
          { const char *arte = buCartazArte(ci);
            GLuint tex = arte ? tex_obter_larg(arte, tv ? cw : p.w) : 0;   // Casa (2026-12-27): one size, also while it grows
            float aArte = revela_arte(&revRes[r][c], tex != 0, agora);
            if (tex) {
              if (aArte < 0.999f)
                gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
              gfx_tex_aspect_atual = tex_aspecto(arte);
              if (painel == 1 && focoRes.fileira == r && focoRes.coluna == c)
                gfx_varre_atual = varreFoco;
              gfx_rect(p, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, aArte);
              gfx_varre_atual = 0.0f;
              gfx_tex_aspect_atual = 0.0f;
            } else if (arte && !tex_falhou(arte))
              gfx_esqueleto(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
            else
              gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f); }
          if (tv) buSfuma(p, BU_LOC_RAIO);
          if (f > 0.01f && tv) gfx_anel_fora(p, raio, 0.0f, ANC(NV_R_CARD_FOCO_BORDA), 1, 1, 1, f);
          else if (f > 0.01f) gfx_anel_fora(p, raio, BU_ANEL_FOLGA, BU_ANEL_ESP, 1, 1, 1, 0.95f * f);
          if (tv) desenhaLegenda(ci, px, cy + ch + (1.0f - entra) * NV_ENTRA_DY, cw, f);
          else
          // Casa (2026-12-14): the title at 19 instead of 17, at a fixed place (see the zoom above).
          // Casa (2026-12-15): a title wider than the poster wraps onto a second line (cut with "…" only there).
          { TxtEstilo en = buTecladoNativo() ? TXT_ILHA_NOME : buTelefone() ? TXT_ILHA_META : TXT_R_APOIO;
            char l1[200], l2[200];
            float ty = cy + ch + (1.0f - entra) * NV_ENTRA_DY + 10.0f, ta = anim_mistura(0.72f, 1.0f, f);
            buTituloDuasLinhas(en, ci->titulo, cw, l1, sizeof l1, l2, sizeof l2);
            TxtLinha tn = txt_linha_corta(en, l1, BU_TX, cw);
            txt_desenhar_alpha(tn, rtl_ativo() ? px + cw - (float)tn.w : px, ty, ta);
            if (l2[0]) { TxtLinha t2 = txt_linha_corta(en, l2, BU_TX, cw);
                         txt_desenhar_alpha(t2, rtl_ativo() ? px + cw - (float)t2.w : px, ty + (float)tn.h - 2.0f, ta); } }
          if (painel == 1 && focus_indice(&focoRes, r, c)) {
            itemFoco.indice = fil[r].itens[c];
            itemFoco.rect   = p;
            itemFoco.arte   = ci->backdrop[0] ? ci->backdrop : ci->poster;
            itemFoco.titulo = ci->titulo;
            itemFoco.genero = ci->genero;
            itemFoco.meta   = ci->meta;
            temItemFoco = 1;
          }
        }
    }
    gfx_opacidade_grupo = grupo;
  }
  gfx_opacidade_grupo = grupo;
  // Casa (2026-12-27): somebody is still answering: the places its titles can take, after the last one.
  if (!sugestao && buMostrato && desc_buscando() && filtroSel != BU_F_PESSOAS) {
    int u = nFil - 1;
    while (u > 0 && !fil[u].grade) u--;   // Casa (2026-12-27): on the TV the people can come after the titles
    if (fil[u].grade && fil[u].n < buGradeCols()) sagManifesti(BU_RES_Y + filTopo(u) + filKickH(u) - scrollY, fil[u].n, buGradeCols());
    sagTitoli(BU_RES_Y + filTopo(nFil) - scrollY, !fil[u].grade);
  }
  gfx_sem_recorte();
  if (!movel) buAnticipa();
  if (nFil == 1 && popVem()) sagomaPopulares(1);   // Casa (2026-12-27)
}

// Casa (2026-12-15): item 33, the dictation glow "in the Apple style" the owner asked for: while the search
// listens, a band of coloured light breathes along the bottom of the screen with the voice (st_nivel, the
// recogniser's RMS) and the words heard so far appear large above it. Fixed geometry: only heights and
// alphas move, so nothing on the page shifts. On the weakest GPUs (minimum effects) the soft glows are
// skipped by gfx and the thin light line alone carries the level.
static void desenhaOndaVoz(Uint32 agora) {
  static float ondaA, nivelS;
  static Uint32 ant;
  static const float COR[5][3] = {
    { 0.24f, 0.52f, 1.00f }, { 0.62f, 0.36f, 1.00f }, { 1.00f, 0.36f, 0.62f },
    { 1.00f, 0.62f, 0.26f }, { 0.20f, 0.84f, 0.90f } };
  float dt = ant ? (float)(agora - ant) / 1000.0f : 0.016f;
  // Only while the recogniser really listens: the permission dialog and the system voice screen have no level.
  int ouve = st_dono() == ST_BUSCA && st_estado() == ST_OUVINDO;
  ant = agora;
  if (dt > 0.1f) dt = 0.1f;
  ondaA = anim_mola(ondaA, ouve ? 1.0f : 0.0f, dt, ouve ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  { float alvo = ouve ? st_nivel() : 0.0f;
    if (alvo < 0.0f) alvo = 0.0f;
    if (alvo > 1.0f) alvo = 1.0f;
    nivelS += (alvo - nivelS) * fminf(1.0f, dt * (alvo > nivelS ? 14.0f : 5.0f)); }
  if (ondaA < 0.01f) return;
  // Casa (2026-12-15): on the TV the large words landed over the result posters, half transparent, and read
  // as a rendering glitch: dim the page while listening so the glow and the words sit on a calm background.
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.62f * ondaA);
  { const float t = (float)(agora % 600000u) / 1000.0f, base = NV_TELA_H;
    const float lv = 0.18f + 0.82f * nivelS;
    // Light effects (weaker GPUs): three glows instead of five, half the fill.
    const int passo = gfx_efeitos_leves() ? 2 : 1;
    for (int i = 0; i < 5; i += passo) {
      float fase = t * (0.9f + 0.23f * i) + i * 1.7f;
      // Casa (2026-12-15): the owner saw each colour as its own blob with a visible edge. Wider glows that
      // overlap their neighbours by more than half, taller and fainter, so the colours melt into each other
      // and the light fades out slowly instead of ending in a contour.
      float w = NV_TELA_W * (0.52f + 0.08f * sinf(fase * 0.6f));
      float cx = NV_TELA_W * (0.10f + 0.20f * i) + 60.0f * sinf(fase * 0.5f);
      float h = 160.0f + 380.0f * lv * (0.55f + 0.45f * sinf(fase));
      GfxRect g = { cx - w * 0.5f, base - h * 0.5f, w, h };
      gfx_rect(g, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, COR[i][0], COR[i][1], COR[i][2], 0.40f * ondaA);
    }
    // The bright core line at the very bottom, its thickness following the voice.
    // Casa (2026-12-15): it was five solid segments, read on the TV as five separate bars. Now 64 thin slices
    // whose colour is interpolated (smoothstep) around the palette, which drifts slowly sideways, and whose
    // alpha fades out towards both screen edges: one continuous gradient line.
    { const int FATIAS = 64;
      const float lh = 3.0f + 5.0f * nivelS, fw = (float)NV_TELA_W / FATIAS, deriva = t * 0.08f;
      for (int k = 0; k < FATIAS; k++) {
        float u = (k + 0.5f) / FATIAS, p = fmodf(u * 4.0f + deriva * 5.0f, 5.0f);
        int a = (int)p, b = (a + 1) % 5;
        float f = p - a, borda = fminf(1.0f, fminf(u, 1.0f - u) * 6.0f);
        f = f * f * (3.0f - 2.0f * f);
        gfx_cor((GfxRect){ fw * k, base - lh, fw, lh }, 0.0f,
                COR[a][0] + (COR[b][0] - COR[a][0]) * f, COR[a][1] + (COR[b][1] - COR[a][1]) * f,
                COR[a][2] + (COR[b][2] - COR[a][2]) * f, 0.80f * ondaA * (0.35f + 0.65f * borda));
      } }
    // The words heard so far (the recogniser's partials land in the field), large and centred above the glow.
    { const char *frase = nConsulta ? consulta : i18n("Ouvindo…");
      TxtLinha l = txt_linha_corta_crua(TXT_HEADLINE, frase, 255, 255, 255, 255, NV_TELA_W - 320.0f);
      txt_desenhar_alpha(l, (NV_TELA_W - l.w) * 0.5f, base - 250.0f - l.h * 0.5f, (nConsulta ? 1.0f : 0.6f) * ondaA); }
  }
}

// Casa (2026-12-22): the poster a title is drawn with here (its own shape, an add-on's image included); NULL = none.
// Same rule as the home rows (arte_por_formato): a custom poster provider wins; otherwise the poster in the
// metadata language from TMDB (desc_loc_arte, which also queues the fetch for a title the cache does not know
// yet, so visible results localize without a separate prefetch pass); the add-on poster is the fallback while
// it arrives and when the language has no poster. The localized cache never downgrades, so no flicker back.
static const char *buCartazArte(const CatItem *ci) {
  const char *arte = posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster);
  if (!arte || arte == ci->poster) {
    static char loc[64][200];   // several cards per frame: each answer needs its own buffer
    static int vez;
    char pl[160];
    if (desc_loc_arte(ci, pl, sizeof pl, NULL, 0, NULL) && pl[0]) {
      int k; for (k = 0; k < 64 && strcmp(loc[k], pl); k++) {}
      if (k == 64) { k = vez; vez = (vez + 1) % 64; snprintf(loc[k], sizeof loc[k], "%s", pl); }
      return loc[k];
    }
  }
  // Casa (07/12/2026): same rule as the home poster rows, so a Top X image with the printed rank is not squeezed into the portrait card.
  if (arte && arte[0]) arte = artehero_poster_vertical(ci, arte, tex_aspecto(arte));
  if (!arte || !arte[0]) arte = ci->backdrop[0] ? ci->backdrop : NULL;
  return arte;
}

// Casa (2026-12-22): THE PAGE BEFORE IT IS OPENED. Its posters were asked for only once it was on screen, so it slid in
// with a wall of grey cards. While the D-pad is on the menu (app.c), the ones it opens with are asked for at the size
// they are drawn at here, every 12 frames: enough to keep them in the cache. Nothing is drawn.
void busca_aquecer(void) {
  int nCat = cat_n_fileiras(), r, linhas = 0, i, n, itens[BU_MAX_POR_FIL];
  float cw;
  static unsigned quadro;
  if (quadro++ % 12) return;
  TXT_INI();
  if (ajustes_busca_grade()) { nbAquecer(); TXT_FIM(); return; }   // Casa (2026-12-29)
  cw = buCartazW();
  for (r = 0; r < nCat && linhas < 2; r++) {
    if ((n = sugestaoLinha(cat_fileira(r), itens)) < 3) continue;
    linhas++;
    for (i = 0; i < n && BU_RES_X + i * buPasso() < BU_DIR + 30.0f; i++) {
      const CatItem *ci = cat_item(itens[i]);
      const char *arte = ci ? buCartazArte(ci) : NULL;
      if (arte) tex_obter_larg(arte, cw);
    }
  }
  TXT_FIM();
}

static void busca_desenhar_(Uint32 agora) {
  buInterfaceAtualizar();
#ifdef NV_TOUCH_UI
  if (buTelefone()) ponteiro_rolagem(toqueBuscaRolar);
#endif
  if (ajustes_busca_grade()) { nbDesenhar(agora); desenhaOndaVoz(agora); return; }   // Casa (2026-12-29)
  ajustes_ui_fundo();
  // The page .fundo in the mockup (black 70% at the top, 92% at 60%): the results and the keyboard read over the artwork without competing with it.
  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    gfx_cor(tela, 0, 0, 0, 0, 0.45f);
    gfx_veu_css(tela, 0, 1.0f, 1.0f, 0.60f); }
  desenhaCampo(agora);
  desenhaTeclado();
  desenhaResultados(agora);
  genDesenhar();
  desenhaOndaVoz(agora);   // Casa (2026-12-15): item 33, above everything else of the page
}

void busca_evento(const SDL_Event *e) { TXT_INI(); busca_evento_(e); TXT_FIM(); }
void busca_atualizar(float dt, Uint32 agora) { TXT_INI(); busca_atualizar_(dt, agora); TXT_FIM(); }
void busca_desenhar(Uint32 agora) { TXT_INI(); busca_desenhar_(agora); TXT_FIM(); }

#ifdef NV_BUSCA_TESTE
// Test hook (tests/busca_debounce.sh): sum of the items of the title rows.
int busca_teste_itens(void) {
  int i, t = 0;
  for (i = 0; i < nFil; i++) if (!filEspecial(i)) t += fil[i].n;
  return t;
}
// Casa (2026-12-27): the id of the k-th title of the rows or of the grid, in reading order; k = -1: the best result.
int busca_teste_id(int k, char *dst, int cap) {
  for (int i = 0; i < nFil; i++) {
    if (filEspecial(i) || fil[i].melhor != (k < 0) || !fil[i].n) continue;
    if (k < fil[i].n) {
      const CatItem *ci = cat_item(fil[i].itens[k < 0 ? 0 : k]);
      snprintf(dst, (size_t)cap, "%s", ci ? ci->imdb : "");
      return ci != NULL;
    }
    k -= fil[i].n;
  }
  return 0;
}
// How many of them have been seen: they may not move any more.
int busca_teste_visti(void) { return sugestao ? 0 : buFermi(buPagina(), buUnida() ? buGradeCols() : 0); }
// The vertical place of the people row (-1 = none): the same for the whole search.
int busca_teste_persone(void) {
  for (int i = 0; i < nFil; i++) if (fil[i].pessoas) return (int)filTopo(i);
  return -1;
}
#endif
