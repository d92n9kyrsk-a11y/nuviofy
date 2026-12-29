// Drawing layer: a single shader with a rounded-rectangle SDF, able to draw a
// card with texture, soft shadow, colour rectangle and the hero with gradient.
// One GL program avoids a state change for each primitive, which is what costs
// the most on this GPU.
#ifndef NV_GFX_H
#define NV_GFX_H
#include "gl_compat.h"
extern int gfx_hdr_output; // 0 SDR, 1 PQ, 2 linear scRGB, 3 HLG, 4 linear BT.2020, 5 limited PQ.

typedef enum {
  GFX_CARD   = 0,  // textura com cantos, parallax e especular
  GFX_SOMBRA = 1,  // mancha difusa (cor de uCor; `foco` = intensidade)
  GFX_COR    = 2,  // retangulo/pill de cor solida
  GFX_HERO   = 3,  // art with gradient for the background (accepts alpha for crossfade)
  GFX_VEU    = 4,  // dark veil at the base of the card, under overlaid text
  GFX_TEXTO  = 5,  // glyph: the shape comes from the texture's alpha, not from the RGB
  GFX_FUNDO  = 6,  // arte desfocada por mipmap; `foco` carrega o bias
  GFX_VEU_TOPO = 7,// dark gradient from top to bottom (header bar)
  GFX_SNAP   = 8,  // image already ready: no SDF, no effect, just the quad
  GFX_PLAY   = 9,  // triangulo de "reproduzir", apontando para a direita
  GFX_BLUR   = 10, // one pass of gaussian blur; uPar gives the direction
  // Background of the DETAIL screen: the art in "cover" already merged into the
  // horizontal vignette of the web app. One mode only, not art plus a veil on
  // top, because these are two FULL-SCREEN layers: on this GPU the cost is fill,
  // and the second pass alone brought the frame rate down.
  GFX_DETALHE = 11,
  // Full-screen hero. Same idea as GFX_HERO, with the ramps of the OTHER state of
  // the preference: they cover more of the screen and are deeper. Two modes and
  // not one parameterized, because the stops are annotated next to the
  // measurements, and that is how this shader has been maintained.
  GFX_HERO_CHEIO = 12,
  // Outline without fill, solid or dashed. It uses the same SDF as the other
  // modes: the stroke is `-thickness < d < 0`, INSIDE the rect, so it works for a
  // rounded rectangle as well as for a circle (radius 0.5 = circle). Prefer
  // gfx_anel / gfx_anel_fora, which take the thickness in pixels.
  //
  // Pass the thickness in `parx`, on the same normalized scale as `raio`, and the
  // number of dashes in `pary` (0 = continuous ring). Example, the dashed circle
  // of "unwatched episode":
  //
  //   gfx_rect(r, 0, GFX_ANEL, 0, 0.06f, 12.0f, 0.5f, 1,1,1, 0.55f);
  //
  // Do not paint the centre with the background colour to simulate a ring: where
  // the veil is at 0.06 the background shows through it and the cap looks like a
  // light patch.
  GFX_ANEL = 13,
  // Icons of the round buttons on the title screen. They exist as SDF for the
  // same reason as GFX_PLAY: the glyphs are SVG on the web and the embedded font
  // does not guarantee any symbol. Before, the three buttons were "+" and two
  // "...", which did not say what they did.
  //
  // GFX_OLHO: "mark as watched". Lens (two arcs), solid iris and, with
  // `parx > 0.5`, the diagonal stroke of the "unwatched" state.
  GFX_OLHO = 14,
  // GFX_FONTES: three stacked bars, the "source list" symbol. It took the place
  // of the YouTube glyph: this app does not play YouTube trailers (there is no
  // stream extractor), and a button that promises what it does not do is worse
  // than a button with another function. Sources are something the app actually
  // DOES.
  GFX_FONTES = 15,
  // GFX_MARCA: single-colour logo: the shape comes from the ALPHA of the texture
  // and the colour comes from uCor. It is the opposite of GFX_TEXTO, which keeps
  // the RGB of the texture.
  //
  // It exists for the title logo. TMDB serves light and dark logos without
  // marking which is which, and a black logo over a dark backdrop disappears.
  // Tinting through GFX_TEXTO does not work: there the RGB of the texture passes
  // straight through, and it MUST pass, otherwise the IMDb logo turns into a white
  // silhouette and all the coloured text on the screen loses its colour, which
  // is already baked in by SDL_ttf.
  //
  // Use ONLY with single-colour art. A coloured logo (the gold, the red) goes
  // through GFX_CARD, otherwise it becomes a flat blotch.
  GFX_MARCA = 16,
  // GFX_VEU_BAIXO: a PURELY VERTICAL gradient, transparent at the top and opaque
  // at the base. It is the pair of GFX_VEU_TOPO.
  //
  // THE BASE COLOUR IS THE ONE YOU PASS (uCor.rgb). To darken, pass 0,0,0. To
  // ERASE an art against the page background, pass the page background colour
  // with alpha 1: converging to black where the page is #0D0D0D leaves a straight
  // seam at the height where the art ends.
  //
  // The player used GFX_VEU here, which darkens the base AND THE LEFT SIDE. That
  // veil was made for the home hero, where the text sits in the bottom-left
  // corner; in the player the side component left the top-left corner of the dark
  // rectangle dark while the right one was transparent, and the edge between the
  // two read as a plate: the "straight rectangle" the owner pointed out.
  //
  // The curve is the smoothstep SQUARED: a plain smoothstep still leaves a visible
  // band where the ramp starts, because the eye sees the second derivative.
  // Squared, the start is almost flat and the transition disappears.
  GFX_VEU_BAIXO = 17,
  GFX_SOCIAL = 18, // static wine/coral ambient background, no texture or blur
  // Circular photo without the card SDF. The disc has its own radial mask, so the
  // edge stays uniform and free of burrs at any size.
  GFX_AVATAR = 19,
  // Editorial portrait: clean photo anchored to the right, desaturated and
  // dissolved into the background. Made for people, not for 16:9 backdrops with
  // embedded text.
  GFX_RETRATO = 20,
  // Solid geometric disc. Used as the base of the avatar and of the focus so that
  // the outline is always concentric, instead of being painted over the photo.
  GFX_DISCO = 21,
  GFX_EDITORIAL = 22, // unmodified cinematic art, edge fade only; caller fits aspect
  // GFX_VEU_CARD: the veil of the episode card, with the ramp EVALUATED PER PIXEL
  // and respecting the rounded corners.
  //
  // It used to exist as 14 stacked rectangles, one per step of the ramp. On a 55"
  // TV that is visible: the owner sent the photo of the card with the bands
  // counted by eye, "you can see the gradation of the gradient". Raising the
  // number of steps does not help: the eye sees the SECOND derivative, and the
  // seam between bands keeps showing (same reason GFX_VEU_BAIXO squares the
  // smoothstep). Each band was still a full-width quad with SDF, so there were
  // 14 fill passes per card.
  //
  // The ramp is the SAME as before, that of the web app's `linear-gradient`: alpha
  // 0.06 at the top, 0.18 at 22%, 0.62 at 52%, 0.86 at 82% and 0.95 at the base,
  // only now interpolated in the fragment.
  GFX_VEU_CARD = 23,
  // GFX_BRILHO_TOPO: LIGHT highlight at the top of the card, with the per-pixel
  // ramp and respecting the rounded corners. It is the light pair of
  // GFX_VEU_CARD.
  //
  // It exists because the "depth effect" (cardDepth* of the web) was drawn with
  // TWO FLAT RECTANGLES: a white one from 12 to 30 px at the top and another
  // covering 28% of the height. The owner described the result as "a thick bar at
  // the top, looks strange", and that was literally it, including passing over the
  // rounded corners, because gfx_cor with its own radius does not follow the
  // card's corner at the bottom.
  //
  // uPar.x = how far the ramp goes, as a fraction of the HEIGHT OF THIS rectangle.
  // The colour comes from uCor.rgb (white for the highlight), the alpha from uCor.a.
  // uPar.y > 0 reverses the direction: solid from the BASE up to uPar.y, zero at
  // uPar.x (measured from the base), which is the dark veil of the caption on a
  // landscape card.
  GFX_BRILHO_TOPO = 24,
  // GFX_ARTE: the image as it is, only with ROUNDED CORNERS.
  //
  // It exists because of the channel logo that comes with its own background (the
  // black square of HBO Max, the grey of Disney+): it was drawn by GFX_TEXTO, which
  // has no SDF at all, so the file's square showed a sharp corner inside a rounded
  // card. That is what the owner saw.
  //
  // None of the modes that already had SDF fit: GFX_CARD darkens the art by 20%
  // when `foco` is 0 and also cuts 3% from each edge for the parallax (over-scan),
  // which for a logo eats the margin the file itself reserves; GFX_MARCA throws
  // away the RGB and paints one colour. Here the RGB and the alpha go through in
  // full, multiplied only by the SDF mask.
  GFX_ARTE = 25,
  // GFX_LUZ: diffuse light INSIDE a rounded rectangle: the radial falloff of
  // GFX_SOMBRA, only cut by the panel's corners (uRaio) instead of by the scissor.
  // It exists for the "light coming in through the corner" of the floating panels
  // (menu.c, 21/09/2026): with gfx_recorte the blotch painted the corner outside
  // the rounded shape and the card came out with a SQUARE corner, which is what
  // the capture of the reminder card showed. Here a single drawing the size of the
  // panel does both, and it also costs less fill than a blotch 1.3x the width
  // under the scissor.
  //
  //   uPar.xy = centre of the light, as a fraction of the rectangle (may lie outside it)
  //   uFoco   = reach of the light, as a fraction of the rectangle's HEIGHT
  //   uCor    = colour and alpha at the centre; the soft falloff uses highp when
  //             available, and a cubic smoothstep squared to open the penumbra.
  //
  // Use gfx_luz_canto, which does this maths in pixels.
  GFX_LUZ = 26,
  // GFX_SINO: vector glyph of the warnings toast. The toast appears before the
  // texture cache has necessarily finished loading, so the bell cannot depend on
  // an async PNG to exist in the first frame.
  GFX_SINO = 27,
  // GFX_ESQUELETO: surface of a CARD LOADING, with a band of light crossing the
  // screen (skeleton shimmer). Use gfx_esqueleto, which computes the wave and falls
  // back to the still GFX_COR with reduced animations.
  GFX_ESQUELETO = 28,
  // GFX_LINHA: line segment with core and halo, resolved in the fragment. It exists
  // for the constellation on the Explore screen: there was no line primitive (only
  // axis-aligned rectangles), and dotting with dozens of discs cost one draw per
  // point. The segment goes from one corner to the opposite corner of the
  // rectangle, minus the halo margin:
  //   uPar.x = 0 -> from top-left to bottom-right; 1 -> bottom-left to top-right
  //   uFoco  = half thickness of the core, as a fraction of the rectangle's HEIGHT
  //   uRaio  = reach of the halo (and margin), in the same unit
  // The rectangle is the envelope of the segment: the caller splits long lines into
  // pieces so the envelope does not become a full-screen area (see explorar.c).
  GFX_LINHA = 29,
  // GFX_CEU: procedural sky of Explore in one pass: dark base, nebula tinted by
  // uCor and stars per grid cell with twinkling.
  //   uPar  = grid drift (parallax), in cells
  //   uFoco = time in seconds (0 = still, for reduced animations)
  // It replaces the background fill of the screen, so it does not add a full layer.
  GFX_CEU = 30,
  // LIVE COLOUR (corviva.h). The first two are NOT requested by name: gfx_rect
  // swaps GFX_COR and GFX_ANEL for them when the colour passed is exactly the live
  // highlight and the theme is "Dinâmica gradiente" or "imersiva". That is how the
  // button, the focused line and the ring of about 40 files become a gradient
  // without any of them changing. The stops come from nv_grad_viva, and the light
  // moves slowly with nv_tempo_viva (the gradient "breathes"; it stays still with
  // reduced animations).
  GFX_COR_GRAD = 31,
  GFX_ANEL_GRAD = 32,
  // GFX_AMBIENTE: the colour of the art LEAKING into the interface: four large soft
  // lights (left, right, top, bottom) with the region colours of the art, in a
  // single full-screen pass, with dither against banding. Use gfx_ambiente.
  GFX_AMBIENTE = 33,
  // GFX_COPIA: the WHOLE texture, RGB and ALPHA, no SDF and no effect. It is the
  // enlargement of the internal 1280x720 target (gpunivel.h, level 2): the alpha
  // has to pass along, otherwise the hole of the video plane disappears.
  // uPar.y > 0.5 = the source is an FBO (origin at the bottom), as in GFX_SNAP.
  GFX_COPIA = 36,
  // GFX_VITRINE: the art of the highlight in the STANDARD and DINAMICA layouts of the
  // home (ajustes_home_layout). Cover with vertical ANCHOR, corners by SDF, the
  // reading veil (left and base) BAKED into the same pass, and an optional fade of
  // the base in ALPHA. One mode only, not art plus a veil on top, for the same
  // reason as GFX_DETALHE: the cost of this GPU is fill, and each extra layer of an
  // end-to-end highlight is one more full-screen area.
  //
  //   uPar.x  = vertical anchor of the crop, 0 (top) to 1 (bottom); 0.5 = centre
  //   uPar.y  = 1 dissolves the base in alpha (the background behind shows);
  //             0 keeps the whole art
  //   uCor.r  = start of the lower veil in 0..1; 0 uses the default 0.38
  //   uCor.a  = alpha of the art; uCor.g/b are not used
  //   uFoco   = strength of the reading veil, 0 to 1 (0 = pure art, over the trailer)
  //   uRaio   = corner, as in GFX_CARD (fraction of the height)
  //   uTexAsp = w/h of the texture (gfx_tex_aspect_atual)
  GFX_VITRINE = 34,
  // GFX_FUNDO_DIN: the background of the DYNAMIC home: COLOUR ONLY, a vertical
  // gradient of one colour (that of the focused title). No texture and no blurred
  // art.
  //   uCor.rgb = top colour; uCor.a = alpha
  //   uFoco    = how much of the colour is left at the base (0..1)
  //   uPar.x   = 0 = full alpha down to the base; > 0 = where the ALPHA starts to
  //              fade (fraction of the height, 1-smoothstep down to the base)
  //   uPar.y   = fade endpoint when > uPar.x; otherwise the bottom edge
  GFX_FUNDO_DIN = 35,
  // GFX_HERO_CAM / GFX_HERO_CHEIO_CAM: the layers of the highlight in one pass
  // (the crossfade). Only through gfx_hero_camadas.
  GFX_HERO_CAM = 37,
  GFX_HERO_CHEIO_CAM = 38,
  // GFX_JANELA: the CAROUSEL CARD of the Dinamica (detail.c): the art in "cover" at
  // FULL SCREEN, seen through a rounded window. The art never scales: the rect is
  // the opening, and gfx_janela_atual says where it sits in the art's frame (x, y,
  // w, h as a fraction of the screen). Stretching the card only enlarges the
  // opening. It takes the vignette of GFX_DETALHE (same curve, measured on the
  // art's frame) with the strength in uFoco, and the fade of the scrolled page in
  // uPar.x (blend with the background, opaque); uPar.y picks the veil: 0 = only the
  // bottom-left corner (card), 1 = the page vignette. On a card the size of the
  // screen the two modes give the same pixel, so the switch between them is not
  // visible.
  // Colour with r < 0.5 = ONLY THE VEIL (background colour with alpha, no art): on top of the trailer hole that plays on the card.
  GFX_JANELA = 39,
  // CSS GRADIENT VEIL (player's Glass UI, 03/10): black (or uCor.rgb) solid at one edge of the rect and zero at the other, through the dither of nv_dither. The mockup's veils are linear-gradients with several stops; here they become a single curve: (1-d)^uFoco with uFoco > 0, or 1-smoothstep(d) with uFoco = 0. `d` is the distance from the solid edge, as a fraction of the rect, divided by uPar.y (the point where the veil reaches zero; 1 = the opposite edge). uPar.x picks the solid edge: 0 = bottom, 1 = top, 2 = left, 3 = right. Use it through gfx_veu_css.
  GFX_VEU_CSS = 40,
  // GFX_MINI: the target of a thumbnail (gfx_mini_desenhar): FBO read upright, corners by SDF.
  GFX_MINI = 41,
  // GFX_TEXTURA: the crop of the title in a pill/bar (highlight colour "Textura"). It is not requested directly: gfx_rect swaps every solid GFX_COR in the exact highlight colour for it while gfx_textura_definir has a texture.
  GFX_TEXTURA = 42,
  // GFX_VIDRO: the glass of PlxNative (fs_glass): the screen's own blurred backdrop (uTex, half resolution, screen coordinates) with lens, edge light, rim and scrim; without uTex it comes out flat. It is not requested directly: use gfx_vidro.
  GFX_VIDRO = 43,
  // GFX_VITRINE_DIN: the OPAQUE GFX_VITRINE over the Dinamica background (GFX_FUNDO_DIN), computed in the fragment itself: the highlight and the background in one pass. It is not requested directly: gfx_rect swaps GFX_VITRINE for it when the Dinamica background is pending and the highlight covers the top of the screen (see gfx_fundo_din_desenhar). uDin = top colour and falloff.
  GFX_VITRINE_DIN = 44,
  // GFX_HOLOFOTE — the Stage row spotlight in ONE full-screen pass: a tinted
  // dark veil everywhere except a soft ellipse, plus a faint beam from the top
  // edge down to the lit poster. No texture, no blur.
  //   uPar     = ellipse centre (fraction of the rect)
  //   uRaio    = ellipse x radius, uFoco = y radius (fractions of the HEIGHT)
  //   uCor.a   = veil alpha outside the light
  //   uCor.r   = poster floor y (fraction of height)
  //   uCor.g   = beam x (fraction of width), uCor.b = floor pool radius
  //              (fraction of height). uAcento = current app accent.
  GFX_HOLOFOTE = 45,
  // Selected internally for GFX_CARD while the Hero reading tint is active.
  GFX_CARD_HERO = 46,
  GFX_PALCO_CHAO = 47, // Stage floor glow without a fullscreen veil.
  // GFX_PALCO_ARTE — Stage backdrop art, one pass, alpha-faded into the page.
  //   uPar.x = 0 Cortina (left/bottom mask), 1 Aura (saturated, vignette;
  //            pass the gfx_desfocado copy), 2 Triptych centre panel,
  //            3 Triptych side panel (grey, dim), 4 Monument (accent duotone)
  //   uPar.y = horizontal cover anchor, 0 left .. 1 right
  //   uFoco  = Triptych skew: top edge shift, in fractions of the rect width
  //   uCor.a = alpha; uTexAsp = texture w/h
  GFX_PALCO_ARTE = 48,
  // Integer prescale with a bilinear transition. uPar=inverse source size,
  // uFoco=integer scale; alpha remains the original bilinear sample.
  GFX_COPIA_NITIDA = 49,
// Opt-in upscalers (Settings > This TV > Upscaling algorithm), compiled on demand
  // on first use. Source = internal FBO: uPar = source size in texels.
  GFX_COPIA_EASU = 50,     // FSR 1 EASU
  GFX_COPIA_LANCZOS = 51,  // Lanczos3
  GFX_RCAS = 52,           // FSR 1 RCAS (sharpening after upscale)
  GFX_HDR_OUTPUT = 53,     // Final SDR UI to HDR conversion; preserves all color accuracy
  // Casa (2026-12-12): GFX_PLASMA: one liquid ring of the buffering mark, in a 200 x 200 box, compiled on
  // first use. uPar = phases of the two waves, uFoco = phase of the thickness (all in radians, already
  // wrapped), uRaio = mean radius. A black uCor draws the soft shadow of that ring instead.
  GFX_PLASMA = 54,
  // Casa (2026-12-13): GFX_AURA: the haze along the screen's border while a source opens, one full-screen
  // pass that skips the middle. uFoco, uPar = phases of three slow waves (radians, already wrapped);
  // uCor.a = strength.
  GFX_AURA = 55,
  GFX_NMODOS = 56
} GfxModo;

typedef struct {
  float x, y, w, h;
} GfxRect;

// The title's texture for the Texture mode (ajustes_textura_quadro): `janela` is the crop (x, y, w, h as a fraction of the image), `aspecto` the w/h of the texture, `forca` 1 or 0.35 (subtle), `veu` the alpha of the veil behind the label, and `veuBranco` 1 when the ink is dark. tex 0 turns it off.
void gfx_textura_definir(GLuint tex, const float janela[4], float aspecto,
                         float forca, float veu, int veuBranco);
int  gfx_textura_ativa(void);
// Casa (2026-12-18): crop (u, v, du, dv in UV; dv < 0 = upside down) of any texture inside the rounded rect `r`.
void gfx_textura_uv(GfxRect r, float raio, GLuint tex, float u, float v, float du, float dv, float a);
// The Imersiva hue on top of a glass core (16% of the highlight's light, with the strength of the ambient light). gfx_vidro_painel/folha already call it.
void gfx_vidro_matiz(GfxRect r, float raio, float a);
// Casa: the glyph as a glass cipher (ranking numeral); `aro` in layout units.
void gfx_texto_vidro(GfxRect r, GLuint tex, float aro, float a);
// The solid colour core (cr,cg,cb,ca) AND the hue above in a single pass: the same pixel as gfx_cor(core) + gfx_vidro_matiz(r, raio, a), one layer fewer.
void gfx_vidro_miolo(GfxRect r, float raio, float cr, float cg, float cb, float ca, float a);

// Aspect ratio (w/h) of the texture to draw. 0 = map directly (text, veil). Set it BEFORE gfx_rect so the art is cropped, never stretched.
extern float gfx_tex_aspect_atual;
// 1 = the texture of the next GFX_ARTE has alpha 255 at every pixel (tex_opaca). With it, a full-screen GFX_ARTE with sharp corners and alpha 1 hides everything underneath, and the pending ambient light (gfx_ambiente) is not painted. Whoever turns it on turns it off right after the drawing, as with gfx_tex_aspect_atual.
extern int gfx_arte_opaca_atual;
int gfx_arte_veu(GfxRect r, GLuint tex, float base, float aEsq, float aDir, float a);
// Slide of the highlight's art inside its own rectangle, as a fraction of the width (only GFX_HERO, GFX_HERO_CHEIO and GFX_VITRINE). Whoever sets it returns it to 0.
extern float gfx_desliza_atual;
// 1 = GFX_CARD must always fill the frame with cover. Used by the editorial 4:3 shape, which cannot fall back to contain when it receives 16:9 art.
extern float gfx_card_forcar_cover_atual;
// 1 = GFX_CARD darkens the art with the two edge veils of the profiles screen (the same GFX_VEU_TOPO 330 px / 0.92 and GFX_VEU_BAIXO 300 px / 0.95, in screen coordinates). On a black background it is the same pixel as the two veils drawn on top, without the two full-width passes. Only the wall of covers (psestilos.c) turns it on; whoever turns it on turns it off.
extern float gfx_card_veu_tela_atual;
// Hero A horizontal tint inside GFX_CARD; callers reset alpha to zero after drawing.
extern float gfx_card_heroi_veu_atual[4];
// 1 = the focused poster gets the light rim on the GFX_CARD; 0 = it does not. It is a user setting (Ajustes > Foco no cartaz), read once per frame by the screen that draws; the focus brightness and specular do not depend on it.
extern float gfx_borda_foco_atual;
// Offset of the focus light on the GFX_CARD (revela.h, revela_varre): 0 = specular band at rest. Whoever sets it for a card returns it to 0 right after.
extern float gfx_varre_atual;
// THE BASE VEIL INSIDE THE CARD'S ART. {fraction1, alpha1, fraction2, alpha2}: the gfx_veu_base veils that the NEXT GFX_CARD already applies in its own fragment. As a separate pass, the veil shared the border coverage with the art and, on the border pixel, left art with almost no veil: a light line at the base of the card. Caller: clear, set the veils (gfx_veu_card_por), draw the art, turn on gfx_veu_na_arte (gfx_veu_base then skips the same veils) and clear at the end.
// Draw a rectangle except for opaque interiors that will be painted later.
void gfx_rect_furos(GfxRect r, GLuint tex, GfxModo modo, float foco,
                    float parx, float pary, float raio, float cr, float cg,
                    float cb, float ca, const GfxRect *furos, int n);
extern float gfx_veu_card_atual[4];
extern int gfx_veu_na_arte;
int  gfx_veu_card_por(float fracao, float alfa);
void gfx_veu_card_limpar(void);
// Group opacity: must return to 1 when the group ends.
extern float gfx_opacidade_grupo;
// Opt-in for axis-aligned card rows; restores legacy submission elsewhere.
extern int gfx_cortar_invisiveis;
// Group transform (Ajustes v2: the list that grows over the menu): every rectangle and clip drawn until gfx_sem_transformar comes out scaled by `s` around (ox, oy) and shifted by (dx, dy), in layout coordinates. Does not nest. Thumbnails and internal passes are left out.
void gfx_transformar(float ox, float oy, float s, float dx, float dy);
void gfx_sem_transformar(void);
// Casa (2026-12-15): horizontal slide of the whole screen drawing (layout units), on top of gfx_transformar. 0 = off.
void gfx_deslocar_tela(float dx);
// Casa (2026-12-22): the same for a page that travels whole, next to the photo of the other: its background goes too.
void gfx_deslocar_pagina(float dx);
void gfx_deslocar_tela_y(float dy);   // Casa (2026-12-15): vertical twin, for the hero row change
// Is a gfx_transformar active? During a transition the drawing comes out scaled and the functions' rectangles are not the screen's; whoever records pointer/touch targets waits for it to return 0.
int  gfx_transformado(void);
// GROUP ROTATION: every rectangle drawn until gfx_sem_girar comes out rotated by `rad` radians around (cx, cy), in layout coordinates. It exists for the tilted wall of the profile choice and the projector beam (perfilsel.c). The clip (scissor) does NOT rotate. Does not nest; internal passes are left out.
void gfx_girar(float rad, float cx, float cy);
void gfx_sem_girar(void);
// Window of GFX_JANELA: x, y, w, h of the rect in the full-screen art's frame, as a fraction (0..1). Whoever draws returns it to {0,0,1,1}.
extern float gfx_janela_atual[4];

// Snapshot: renders a whole screen to a texture, so it can be redrawn as a single quad. It exists because the home stays visible through the frame of the detail screen, and redrawing the hero plus ~20 cards on every frame just to fill a 120px border dropped the app to 30fps. The home does not change while the detail screen is open, so keeping its image is enough.
//
// The half resolution is deliberate: the snapshot appears dimmed and only at the edges, and nobody can tell, but the fill cost falls to a quarter.
// Scissor clip: limits the drawing to a rectangle of the screen. It is used to paint only the part that shows: on the detail screen the card covers the centre and the home behind it is seen only through the frame, so painting the whole screen underneath it is wasted work.
void gfx_recorte(float x, float y, float w, float h);
// Casa (2026-12-29): a picture that fills `r` (cut in the middle where the shape differs), with round corners and at its full
// light: a GFX_CARD at rest is at 80% of it, and with focus it has a reflection. `aspecto` = tex_aspecto of the picture.
void gfx_arte_plena(GfxRect r, GLuint tex, float aspecto, float raio, float alfa);
// Casa (2026-12-29): a picture (cover) whose left and right edges fade into what is underneath, over `borda` of its width.
void gfx_arte_solta(GfxRect r, GLuint tex, float aspecto, float raio, float borda, float a);

// --- ICONS ------------------------------------------------------------------
//
// The interface glyphs used to be DRAWN IN THE SHADER (GFX_OLHO, GFX_FONTES, the "+" made of two rectangles). Each one was a hand-made approximation of the original SVG, and the owner summed up the result like this: "these icons are really ugly, don't invent this crap, use real SVGs".
//
// Now they are the REAL FILES. The .svg files of the web app were rasterized at 128px into deploy/app/art/icones/ (script /tmp/svg2png.py: injects width/height, swaps currentColor for white and calls sips). The PNG keeps the shape in the ALPHA, so gfx_icone draws with GFX_MARCA and the COLOUR comes from the caller: the same file serves black on a white pill and white on a dark circle.
//
// `nome` is the basename without extension: "mais", "visto", "naovisto", "fontes", "play", "pause", "legenda", "audio", "aspecto", "avancar", "episodios", "trailer".
// Exception: aj_smartphone ships with the core as the same embedded PNG. The TPK can update only the .so and keep old art that lacks this file.
// Lazy loading, one 128x128 texture; gfx_encerrar returns the texture.
void gfx_icones_dir(const char *dirArte);
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca);
void gfx_sem_recorte(void);
// Casa (2026-12-22): a clip inside the one already on (a row of the list being scrolled): what is drawn stays in both,
// and gfx_recorte_volta gives the previous one back. gfx_recorte alone replaces it and gfx_sem_recorte drops it.
void gfx_recorte_dentro(GfxRect r, int antes[5]);
void gfx_recorte_volta(const int antes[5]);
// Casa (2026-12-27): everything drawn between the two is cut to `r` with round corners (raio in px of r): the Home's highlight,
// whose pictures and texts slide inside a card that stays still. Do not nest; gfx_recorte inside it meets it.
void gfx_moldura_abrir(GfxRect r, float raio);
void gfx_moldura_fechar(void);

int  gfx_snap_iniciar(int w, int h);

// Blur by DOWNSCALING, in place of the mipmap. The mipmap looked like the cheap way out, but the art textures do not have power-of-two sides, and in GLES2 the pyramid of a NPOT texture is badly defined: the result was a pattern of vertical stripes on the page background, very visible against the reference. Here the art is drawn onto a tiny target and then stretched with linear filtering: the blur comes out smooth and costs one read per pixel.
// `via` picks the target: 0 = detail page, 1 = home background. Two targets because the two screens coexist: the detail covers the home, but the home is still drawn behind it, and a single target would make the two fight over the same texture on every frame.
int  gfx_borrao_iniciar(int w, int h);
void gfx_borrao_gerar(int via, unsigned int tex, float texAspecto);
void gfx_borrao_desenhar(int via, GfxRect r, float alpha);
void gfx_borrao_encerrar(void);
// Small BLURRED copy (96x54) of an art texture, for the "Desfocar nao assistidos" setting (#133). Generated on the first call and kept; the following calls return the same texture. `chave` is the art's path, and together with the GL name it identifies the copy (the name alone comes back from glGenTextures with another image after an eviction). Draw it like any art, through GFX_CARD and with gfx_tex_aspect_atual = tex_aspecto(path): the copy keeps the WHOLE image and already comes out ready to use.
//
// Returns 0 while there is no copy (per-frame generation limit, or render target unavailable). In that case do NOT draw the sharp art in its place: the setting exists to hide the spoiler, so paint the card's background.
GLuint gfx_desfocado(GLuint src, const char *chave);
// One pixel of the blurred copy (u from the left, v from the top). Diagnostics only.
int gfx_desfocado_px(GLuint tex, float u, float v, unsigned char rgb[3]);
int  gfx_snap_ok(void);        // 1 when the snapshot FBO exists
void gfx_snap_comecar(void);   // redireciona o desenho para o snapshot
void gfx_snap_terminar(void);   // back to the screen
int  gfx_snap_vazio(int *maxCanal);   // 1 = o snapshot (alvo ligado) saiu preto
void gfx_snap_desenhar(void);  // pinta o snapshot ocupando a tela toda
void gfx_snap_encerrar(void);
// Casa (2026-12-15): the photo of the outgoing section for the card slide between top-bar sections (app.c, trTela).
int  gfx_foto_comecar(void);      // the drawing goes to the photo (0 = no FBO: no slide)
void gfx_foto_terminar(void);
int  gfx_foto_ok(void);
void gfx_foto_desenhar(float dx); // the photo over the whole screen, moved by dx layout units
void gfx_foto_liberar(void);
void gfx_furos_suprimir(int on);  // 1 = gfx_furo* paint nothing (the native video stays hidden under the UI)
int  gfx_snap_ativo(void);     // 1 while the drawing goes to the snapshot
// Increases with each gfx_snap_comecar: whoever stored something in the FBO knows whether another drawing has gone over it since then (explorar.c, the baked sky).
unsigned gfx_snap_geracao(void);

void gfx_tamanho_alvo(int w, int h);
void gfx_tamanho_tela(int *w, int *h);   // current drawable, excluding internal render passes
float gfx_px_por_unidade(void);   // screen target pixels per layout unit (assrender.c, #335)

// THUMBNAIL: a REAL screen drawn on its own target and shown reduced (preview of the 1.8.0 What's New, the Guia de uso inspector). Between starting and finishing, the drawing stays in layout coordinates: the point (x0, y0) falls on the top corner of the target and each unit is worth `esc` pixels. No gfx_desfocado/gfx_ambiente/snapshot inside it.
typedef struct { GLuint fbo, tex; int w, h; } GfxMini;
int  gfx_mini_alvo(GfxMini *m, int w, int h);   // creates or recreates; 0 = no FBO
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc);
void gfx_mini_terminar(void);
int  gfx_mini_ativo(void);
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a);
void gfx_mini_liberar(GfxMini *m);
// Inside the thumbnail: the base of `r` disappears down to `alfa` (the .gv.fade of the mockup).
void gfx_mini_esvanecer(GfxRect r, float alfa);   // drawable real, para restaurar viewport
// INTERFACE SIZE (Ajustes > Aparencia). The layers that are neither the home nor the detail (Ajustes, player, sheets, islands, menus, modals) draw on a VIRTUAL SCREEN of 1920/s x 1080/s, and gfx scales everything by s at rasterization time: rectangles, clips, holes and pointer targets. The text of these layers is rasterized ALREADY at the enlarged size (text.c), never stretched.
//   gfx_escala_ui      the configured factor (1, 1.2, 1.3, 1.5)
//   gfx_escala         the factor ACTIVE now (1 outside an enlarged layer)
//   gfx_escala_entrar  turns on the configured factor; returns the previous one
//   gfx_escala_sair    returns the previous one (nesting is safe: it does not multiply)
// With s = 1 no path changes: it is the same pixel as before.
void  gfx_escala_ui_definir(float s);
float gfx_escala_ui_reforcar(float k);   // Casa: devolve o anterior
void  gfx_escala_ui_restaurar(float anterior);
float gfx_escala_ui(void);
float gfx_escala(void);
float gfx_escala_entrar(void);
void  gfx_escala_sair(float anterior);
// TEXT AND COMPONENT SCALE (Ajustes > Aparencia). Covers what Interface size does not cover: home, detail, library. The posters keep their own controls (rows, FIL_ESTILO_TAMS): gfx_poster_k() is the factor that the poster constants of layout.h multiply to get back the px of before inside a text layer.
//   gfx_escala_ui       now returns the PRODUCT (interface x text): the enlarged layers that already exist follow both
//   gfx_escala_ui_base  only the Interface size
//   gfx_escala_txt      only the text scale (1 = as always)
//   gfx_escala_txt_entrar turns on only the text scale; sair is the same
void  gfx_escala_txt_definir(float s);
float gfx_escala_ui_base(void);
float gfx_escala_txt(void);
float gfx_escala_txt_entrar(void);
// The virtual-screen factor of a text layer: the text scale when the active layer is exactly it, otherwise 1 (the usual screen).
float gfx_escala_tela_txt(void);
float gfx_poster_k(void);
int  gfx_iniciar(void);
void gfx_tex_aquecer(GLuint tex); // amostra offscreen antes de publicar arte nova
void gfx_encerrar(void);

// gfx_rect remembers the last texture it bound itself and skips repeated rebinds. Whoever binds or destroys a texture OUTSIDE it must tell it: pass the destroyed name, or 0 for "forget everything" (after an upload).
void gfx_tex_esquecer(GLuint tex);

// Draws a rectangle. `foco` 0..1 controls specular/shadow; `parx/pary` only shift the light; the art is never cut or shifted (#176); `raio` is a fraction of the smaller side.
// FRAME TELEMETRY. Zeroed by gfx_novo_quadro, once per frame.
//
// WHAT THESE NUMBERS ALREADY ANSWERED (measured on the TV, home scrolling, 1920x1080): the worst frame spent ~20ms inside app_desenhar and the suspicion was GL crossing. It was not: with 123 draws per frame, gfx_rect added up to 1.9ms, less than 10% of the frame. The cost was in layout/text CPU, outside this file.
//
// `gfx_fill` is what is left that is useful day to day: the note at the top of gfx.c says that TWO full-screen layers brought this Mali down to ~40fps, and without measuring the area, "how many full layers does this screen have" is a guess. Measured: home 1.4-1.9 screens of fill; DETAIL 2.2-3.5 screens, with 2 draws each covering more than half a screen. The detail screen is the one that runs close to the limit.
//
// The fine clocks (gfx_ms_rect, tex_ms_busca) stay behind NV_PERF_FINO because they cost TWO clock reads per draw, about 250 calls per frame just to measure. Turn it on with -DNV_PERF_FINO when the question comes back.
extern int    gfx_n_rect;   // chamadas de gfx_rect
// Casa (2026-12-17): this frame opened a straight video hole (gfx_furo) at gfx_furo_ret; main.c skips the
// swap of a frame that is only that hole (plus the letterbox black of player_fundo_fora_do_furo, whose
// draw counts are in gfx_barras_rect/gfx_barras_outros so they can be left out).
extern int    gfx_furo_reto;
extern GfxRect gfx_furo_ret;
extern int    gfx_barras_rect, gfx_barras_outros;
// Casa (2026-12-29): 1 = this frame draws exactly what the one before it drew: the video hole, its black bars, text and
// plain colours (a subtitle that stays), with no glass, picture, clip or animation. Once per frame, after the drawing.
int gfx_quadro_igual(void);
extern int    gfx_n_prog;   // trocas de programa GL (glUseProgram)
extern int    gfx_n_bind;   // trocas de textura (glBindTexture)
extern double gfx_ms_rect;  // ms de CPU dentro de gfx_rect
extern int    gfx_n_outros;  // chamadas de recorte/FBO/desfoque
extern double gfx_ms_outros; // ms de CPU nesses pontos de GL
extern double gfx_fill;      // area submetida no quadro, em telas cheias
// The same, CLIPPED to the screen: a rectangle that runs off the edges (the shelf that bleeds, the scrolled highlight) counts only what shows. It is the closest one can get to the real fill without a GPU; it does not account for the scissor.
extern double gfx_fill_vis;
// THE FILL THE GPU PAYS: the quad in pixels of the target, cut by the target and by the scissor. Small targets (baked light 320x180, snapshot) count by their own size, and the flat colour clear (full-screen opaque gfx_rect, gfx_furo) does not count: it is a glClear. `_mist` is the part drawn WITH blending (it reads the screen; the Mali does not discard what is underneath). `_ult` = that of the previous frame (the log reads these).
extern double gfx_fill_gpu, gfx_fill_gpu_mist;
extern double gfx_fill_gpu_ult, gfx_fill_gpu_mist_ult;
extern int    gfx_n_cheio;   // drawings covering >= 50% of the screen
extern int    gfx_n_cheio_mistura;   // of those, with blending (only -DNV_FLUIDEZ_PERF)
// The same gfx_fill split by mode (program): says WHICH shader covers the screen, which is the question for a GPU stuck on fill (gpunivel.h).
extern double gfx_fill_modo[GFX_NMODOS];
extern int gfx_n_assados;
extern int gfx_rastro_grandes;   // trace: prints every drawing >= 12% of the screen
// FIELD INSTRUMENT: bit N set = mode N is not drawn. main.c reads the list from /tmp/nuvio-gfx-off every 3 s (space-separated numbers). It is used to measure on the TV how many fps each type of drawing costs, without recompiling.
extern unsigned long long gfx_modos_desligados;
extern double gfx_fill_modo_ult[GFX_NMODOS];
// Frames started: whoever animates by reappearance compares with the last frame in which it drew (a wall clock confuses a stutter with a reappearance).
extern unsigned gfx_quadro_n;
// Casa (2026-12-24): set to 1 around the gfx_rect of a label or an icon (GFX_TEXTO, GFX_MARCA): under the selection of
// the "Perla" glass its ink is dark, by pixel (gfx.c FS_TINTA). A logo or a picture in those modes leaves it at 0.
extern int gfx_tinta_sob_lente;
// Casa (2026-12-24): the glass in use is the owner's choice in the settings ("Stile del vetro", ajustes_vidro_estilo):
// 0 Classico (the library's glass of before), 1 Perla, 2 Bolla, followed at once. This fixes it from the code (a test);
// -1 gives it back to the settings. Returns the one before.
int gfx_vidro_estilo(int e);
int gfx_lg_perla(void);   // Casa (2026-12-24): 1 = the Pearl glass draws here (gfx_lg.inc)
extern unsigned gfx_lg_copias;
// Casa (2026-12-20): marks a screen area (layout px) drawn without gfx_rect (glClear), for the shared glass copy.
void gfx_lg_sujar(float x, float y, float w, float h);   // Casa (2026-12-20): frame copies taken by the Liquid Glass (shared, gfx_lg.inc)
void gfx_novo_quadro(void);

// LIGHT EFFECTS (level 1 of gpunivel.h). 1 = no dither on the gradients (the highp noise per pixel on every veil, the highlight ramp and the light) and no two purely decorative highlights (the LIGHT GFX_BRILHO_TOPO and GFX_LUZ; the dark veil of gfx_veu_base stays, it carries the text). It is a uniform, not another compilation: switching level in the middle of a session must not cost the whole shader compilation (0.7-2 s on a weak TV).
// BASE-ONLY VEIL of a card: vertical gradient that reaches zero at `fracao` of the height (measured from the base), with the bottom corners of the card. `raio` is the card's (fraction of ITS height). It replaces the whole-card GFX_VEU, which covered art where there is no text and cost fps on the C9 (29/09: 48 -> 60 without it).
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa);
// TOP LIGHT HIGHLIGHT of a card (GFX_BRILHO_TOPO): ramp of `alcance` (fraction of the height) from the top, with the card's corners. Draws only the strip of the ramp: the same pixel as asking for the whole card, with ~90% less fill (see gfx.c).
void gfx_brilho_topo(GfxRect r, float raio, float alcance,
                     float cr, float cg, float cb, float ca);
// Veu em degrade (GFX_VEU_CSS): `borda` 0 = cheio embaixo, 1 = em cima,
// 2 = a esquerda, 3 = a direita; `curva` > 0 e o expoente de (1-d), 0 = a
// queda suave; `fim` (0..1] e onde zera. Preto a `a`.
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a);
// gfx_veu_css with a solid black of alpha `base` underneath, composited in the same pass (one full-screen blended draw instead of gfx_cor + gfx_veu_css).
void gfx_veu_css_base(GfxRect r, int borda, float curva, float fim, float a, float base);
void gfx_definir_efeitos_leves(int leves);
int  gfx_efeitos_leves(void);
// MINIMUM EFFECTS (level 2 of gpunivel.h), on top of the light ones: no full-screen light of the immersive theme (gfx_ambiente) and no shadow/halo (GFX_SOMBRA). Native resolution: removes the layers that only decorate instead of blurring the text.
void gfx_definir_efeitos_minimos(int minimos);
int  gfx_efeitos_minimos(void);

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float parx, float pary, float raio,
              float cr, float cg, float cb, float ca);

// Atalhos legiveis para os casos comuns.
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca);
// COLOUR multiplier (not alpha) applied to GFX_COR/TEXTO/ANEL/MARCA: the brightness of the player's interface (esmaecer.h). 1 = no effect; whoever changes it restores it.
extern float gfx_osd_mult;
// HDR UI (esmaecer.h): HDR_UI_BRILHO while the player video is in HDR/DV, 1 otherwise. Applies to text, colour and logos; whoever changes it restores it.
extern float gfx_hdr_ui;
// The GFX_SOMBRA blotch at `s` without the `furo` centre, which an OPAQUE panel painted next covers entirely (same pixel, less fill). See gfx.c.
void gfx_sombra_vazada(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb, float ca,
                       GfxRect furo);
// The shadow `s` of a panel that comes on top with alpha `alfaPainel` and a corner of `raioPx` pixels: hollowed out when the panel is opaque (>= 0.98), whole otherwise.
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel);
// Highlight in layers in a single pass (the crossfade): returns 0 without drawing if it cannot guarantee the same pixel as the two-pass path.
int gfx_hero_camadas(GfxRect r, GfxModo modo, GLuint texA, float aspA, float alfaA,
                     GLuint texB, float aspB, float alfaB);
// The ambient light of the "Dinâmica imersiva" theme, full screen, with `alfa` on top of the strength that corviva already animates. Draws nothing outside it: the cost is zero in the other themes. main.c calls it right after the glClear.
// Bakes the immersive light into the small frame. Call it BEFORE the screen clear (see gfx.c).
void gfx_ambiente_preparar(void);
// THE GLASS (port of PlxNative, see gfx.c): what is ALREADY painted behind `r` is captured, blurred at half resolution and read by the surface, with the scrim on top. One backdrop per frame, shared between the surfaces and reused between frames while nothing painted before them changes. `cinza` = the scrim tone (R = G = B); `dens` = its alpha on the panel (the bar uses its own profile, scaled by "Opacidade do vidro"). Flat (only the scrim) with "Vidro fosco" off, minimum effects, video underneath, or over another glass.
enum { GFX_VIDRO_PAINEL = 0, GFX_VIDRO_BARRA = 1 };
void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a);
// A27 TOP CHROME (avatar chip, top bar, clock island): one material, one tint.
// gfx_chrome_tinta = scrim alpha from "Opacidade do vidro", >= the floor;
// gfx_chrome = the glass (BARRA), or opaque #1A1C21 + 1 px rim .22 without vidro.
// gfx_chrome_dens = the density solve for that glass (luma ceiling, top cap,
// bottom cap). Higher opacity lowers the ceiling and raises the caps, so the
// scrim over bright art thickens. 78% stays 0.125 / 0.72 / 0.82.
#define GFX_CHROME_TINTA_MIN 0.30f
float gfx_chrome_tinta(void);
void gfx_chrome(GfxRect r, float raio, float a);
void gfx_chrome_dens(float out[3]);
// THE STANDARD MATERIAL of every popup/dialog/panel/island in glass: the gfx_vidro of grey 0.06 at density `dens` (GFX_VIDRO_DENS, GFX_VIDRO_DENS_MODAL) times "Opacidade do vidro". It shares the frame's backdrop; never a gfx_cor.
#define GFX_VIDRO_DENS       0.80f
#define GFX_VIDRO_DENS_MODAL 0.86f
// Casa (2026-12-18): strength of the iridescent rim on every glass surface (0 = plain white rim).
// Casa (2026-12-19): 0. The owner rejected it ("sembra che ci sia un contorno finto arcobaleno intorno ai tasti");
// the approved Liquid Glass UI look has a white rim light only.
#define GFX_VIDRO_IRIS       0.0f
void gfx_vidro_material(GfxRect r, float raio, float dens, float a);
// Casa (2026-12-19): a card lying on the page (Liquid Glass UI's GlassCard glass); gfx_vidro_material is their dialog's.
void gfx_vidro_material_cartao(GfxRect r, float raio, float a);
int gfx_lg_cartao(GfxRect r, float raio, float a);   // Casa (2026-12-20): their GlassCard or 0 (nothing drawn)
// Casa (2026-12-19): a list or popup opening from a trigger gatilhoH px tall (Liquid Glass UI's popup glass).
void gfx_vidro_material_popup(GfxRect r, float raio, float gatilhoH, float a);
// 1 while drawing a glass LAYER above the screen (sidebar): earlier glasses it
// covers no longer force it flat (set/cleared by the caller around the draw).
extern int gfx_vidro_camada;
// Casa (2026-12-12): for a layer that must not change material while it moves (side panel), the
// caller decides once. 1 = flat tint, dense enough to hide the text below; 2 = frost, even if a
// video starts under it. 0 = the usual choice per frame. gfx_vidro_ha_video answers for a rect.
extern int gfx_vidro_liso;
int gfx_vidro_ha_video(GfxRect r);
// The same with "Interface de vidro" turned off: the solid colour (sr,sg,sb) at `sa`.
void gfx_vidro_ou_solido(GfxRect r, float raio, float dens, float a,
                         float sr, float sg, float sb, float sa);
// Content changed without going through gfx_rect (texture re-sent in place): the next frame recaptures.
void gfx_vidro_sujar(void);
// Detail title <-> episodes (#205): this frame's glass backdrop may reuse the
// capture of the same crossfade step (>= 0); -1 (reset every frame) = exact.
void gfx_vidro_fundo_passo(int passo);
// Capturas e passadas de desfoque do quadro corrente (zeradas em gfx_novo_quadro).
extern int gfx_vidro_capturas, gfx_vidro_passadas;
// Blur writes and framebuffer copy area, in drawable screens per frame.
extern double gfx_vidro_fill, gfx_vidro_copia;
// The frame has live video (a hole) underneath: the glass comes out flat until the next gfx_novo_quadro (there the screen is the hole, not what plays on the video).
void gfx_vidro_fosco_bloquear(void);
// Call right after a full-screen veil: glass drawn earlier no longer makes a
// glass over it go flat (modal islands over the Home sidebar).
void gfx_vidro_cobrir(void);
// Glass drawn with a blur source this frame (zeroed in gfx_novo_quadro).
extern int gfx_vidro_com_fonte;
// Smoked (flat tinted) glasses drawn this frame: no capture, no blur (zeroed in gfx_novo_quadro).
extern int gfx_vidro_chapados;
extern int gfx_vidro_area;                                // glass area (px^2) drawn this frame (governor workload signature)
int  gfx_vidro_degradado(void);                           // governor dropped the glass to smoked glass (sticky)
void gfx_vidro_governar_zerar(void);                      // tests: forget the governor state
void gfx_vidro_governar(double ms, double alvo_ms);       // once per frame, after the swap
// BACKGROUND CHANNELS OF THE BAKED LIGHT (fundo.c, "Arte borrada" and "Frost" full-screen): the small frame (320x180, GL_RGB) of the `canal` (0..1), painted by `pintar(ctx)` in full-screen layout coordinates by the SAME bake as the immersive light, only when `chave` (n <= 24 floats) changes. Returns the texture (0 = no FBO: draw directly).
GLuint gfx_luz_canal(int canal, const float *chave, int n, void (*pintar)(void *), void *ctx);
// The SAME full-screen background (alpha 1, no veil), DEFERRED like the pending immersive light: the first drawing decides. Art with a full-screen gradient (GFX_DETALHE, GFX_HERO*) reads the background through uAmb and comes out opaque in a single pass; a full-screen colour veil goes along in the background pass; any other drawing paints the background first, as gfx_luz_canal_desenhar would do. Returns 0 (and does not defer) inside snapshot/thumbnail, with a scissor or group opacity. Whoever needs to READ the screen right after the background (a check) does not defer.
int gfx_luz_canal_adiar(GLuint tex, int pontilhar);
// The screen pass of the immersive light (full-screen GFX_SNAP, opaque and without blending at alpha 1). `veu` = { r, g, b, forca } applied in the same pass, or NULL; `pontilhar` = the colour through nv_dither.
void gfx_luz_canal_desenhar(GLuint tex, float a, const float *veu, int pontilhar);
extern int gfx_n_fundo_assados;
// 1 = the usual direct drawing, without the small frame (tests compare both).
extern int gfx_fundo_assado_desligado;
// ONE-TIME DIAGNOSTIC (fundo.c): reads one pixel of the small frame `tex` or of the current target (u from the left, v from the top, 0..1), and writes the small frame (320x180) or the current target (half size) to BMP. Returns 0 if it did not work.
int gfx_luz_canal_px(GLuint tex, float u, float v, unsigned char rgb[3]);
int gfx_tela_px(float u, float v, unsigned char rgb[3]);
// Casa (2026-12-28): 1 = what is drawn now lands on the screen where it was asked, whole: no page sliding, no scale,
// no turn, no cut, no photo. Whoever draws something and reads it back must ask first.
int gfx_tela_lisa(void);
int gfx_luz_canal_bmp(GLuint tex, const char *caminho);
int gfx_tela_bmp(const char *caminho);
// Glass opacity factor: 1.0 = the 78% of always (ajustes_vidro_opacidade / 0.78).
float gfx_vidro_opacidade(void);
// A luz de borda unica de todo vidro (gfx_vidro painel e gfx_vidro_chip ja a
// desenham; ver gfx.c).
void gfx_vidro_luz(GfxRect r, float raio, float a);
// Flat glass for chip/badge/rail/focus background: tone and alpha (`fundo` x opacity) from gfx_vidro_painel, rim and edge light, with no background pass.
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a);
void gfx_ambiente(float alfa);
// Paints the light that gfx_ambiente left pending, if there is still any (see the note in gfx.c). main.c calls it at the end of the frame drawing; repeating it is harmless.
void gfx_ambiente_descarregar(void);
// The same, without painting inside the `n` (<= 4) holes that opaque panels cover next with alpha 1 (the SAME quad in uSub strips: same pixel outside them).
void gfx_ambiente_descarregar_fora(const GfxRect *furos, int n);
// --- DYNAMIC HOME BACKGROUND (GFX_FUNDO_DIN) ---------------------------------
// A full-screen, OPAQUE and blend-free quad, with a vertical gradient of one colour: `topo` at the top and topo*`queda` at the base. It is the only cost of the background: nothing is baked or decoded per title change. It replaces the clear.
// DEFERRED until the first drawing of the frame: if that is the highlight (GFX_VITRINE) at full width, from the top and with alpha 1, both come out in one opaque pass (GFX_VITRINE_DIN) and the background is painted only where the highlight does not reach; otherwise the background is painted before it, as always. Same pixel.
void          gfx_fundo_din_desenhar(const float topo[3], float queda);
// An OPAQUE poster drawn over the deferred Dynamic background (Android): marks the rectangle (without the `raioPx` corners) on the depth buffer so the background is not shaded underneath it. No-op outside that regime. See dinAdiado in gfx.c.
void          gfx_mascara_opaca(GfxRect r, float raioPx);
// Outline of `esp` PIXELS inside r: the outer edge of the ring is the edge of r, so ring and centre in the same rect give a single edge. `raio` is that of r, normalized by the height, as in gfx_cor.
void gfx_anel(GfxRect r, float raio, float esp,
              float cr, float cg, float cb, float ca);
// Casa (2026-12-18): the Liquid Glass rim of the player bar: a white ring whose alpha follows a 135-degree gradient (0.95 at the top-left, 0.06 in the middle, 0.70 at the bottom-right), times `ca`.
void gfx_anel_luz(GfxRect r, float raio, float esp, float ca);
// Arc of the circle inscribed in r: `esp` px inside, from `ini` (fraction of a turn, 0 = top) for `frac` turns clockwise. One quad (GFX_ANEL).
void gfx_arco(GfxRect r, float esp, float ini, float frac,
              float cr, float cg, float cb, float ca);
// Large opaque colour panel with a rounded corner: clear with scissor in the centre, border strip by the shader (same pixel as gfx_cor; much cheaper on the GPU).
void gfx_cor_painel(GfxRect r, float raio, float cr, float cg, float cb, float ca);
// Focus ring OUTSIDE a piece: `folga` px of gap and `esp` px of stroke, concentric with it (the radius in pixels grows by folga + esp). `raio` is the PIECE's. It is the way to draw a ring around a button, card or cell.
void gfx_anel_fora(GfxRect peca, float raio, float folga, float esp,
                   float cr, float cg, float cb, float ca);
// Focused card with a glass-like material: accent glow behind, translucent dark base, per-pixel gradient wash and a very light top reflection. The extra area is limited to a single focused item, never the whole screen.
void gfx_cartao_foco_vidro(GfxRect r, float raio, float foco, float alfa,
                           float cr, float cg, float cb);
// --- GLASS INTERFACE (Ajustes > Aparencia; ajustes_vidro()) ---------------------
// The common core of the "glass" look (reference: another fork of the app, in video): a translucent surface that lets the art behind pass through, a hairline border, generous corners, and the focus marked by a WHITE OUTLINE instead of a fill in the highlight colour or a coloured glow. The screen decides whether to use it (ajustes_vidro()); these functions only draw, and with it off none of them is called: the old drawing stays byte for byte the same.
//
// NO BACKGROUND BLUR, on purpose: real glass asks for a copy of the frame BEHIND each panel, and on this GPU (C9) even one full-screen quad with blend brought the frame down (see the immersive light, baked at 320x180). Here it is a single colour with alpha: the art behind shows through it, but sharp. The cost is that of a gfx_cor per panel.
//
// Surface of a panel/pill/line: translucent cool grey + 1.5 px rim at 14% white. `fundo` is the alpha of the core (0.55 on a pill over a dark page; ~0.78 on a floating panel over art, where the text needs contrast). At rest 0.16 x 0.55 over the #0D0D0D background gives 0.11, the grey of the pills in the reference video.
// Scoped pre-blurred full-screen artwork, independent of the glass toggle.
// Returns the previous source; restore it after drawing the owning screen.
GLuint gfx_vidro_fonte_fixa(GLuint tex);
void gfx_vidro_folha(GfxRect r, float raio, float a);
// Glass border (Liquid Glass): 1 px light hairline and the light running down from the top, over the core. Nothing in minimum effects (weak TVs: only the smooth translucent fill).
void gfx_vidro_borda(GfxRect r, float raio, float a);
void gfx_vidro_superficie(GfxRect r, float raio, float a);
// REST hairline of a glass card/panel. Obeys "Contorno do vidro"; the FOCUS ring (gfx_vidro_foco) never goes through here.
void gfx_vidro_aro(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca);
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a);
// Casa (2026-12-19): Liquid Glass UI's TINTED glass (the focused control): colour (cr,cg,cb) with the engine's light stack.
void gfx_vidro_tinto(GfxRect r, float raio, float cr, float cg, float cb, float a);
// FOCUS of a pill/line ALREADY drawn with gfx_vidro_painel: the core brightens (white at 9%) and the 2 px white outline lights up with the `foco` spring.
void gfx_vidro_foco(GfxRect r, float raio, float foco, float a);
// FOCUS of a poster/art card: outline in the highlight colour (white by default) 3 px OUTSIDE, with a 2 px gap. Clean, no coloured glow or shadow.
void gfx_vidro_cartao(GfxRect r, float raio, float foco, float a);
// Accent focus plate: tinted glass or solid tint, using the caller's geometry.
// Returns 0 without drawing when disabled; the caller keeps its legacy gray.
int gfx_foco_placa(GfxRect r, float raio, float foco, float a);
// Alpha of the accent tint in that plate (lower for light accents, for text contrast).
float gfx_foco_placa_alfa(float cr, float cg, float cb);
// FOCUS of an action button and menu item: the pill turns solid WHITE (the spring interpolates the opacity), and the text turns dark at focus >= 0.5. The caller chooses the ink with gfx_vidro_tinta.
// Casa (2026-12-19): with glass too it is the solid white/accent pill with dark ink (approved preview).
#define GFX_VIDRO_ACENTO_ALFA 0.92f
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float foco, float a);
// Casa (2026-12-19): Liquid Glass focus = solid white/accent pill over the glass base, ink from gfx_vidro_tinta;
// the free-standing one swells on OK (gfx_vidro_premir). SELECTED stays the quiet white step + faint ring.
void gfx_vidro_botao_foco(GfxRect r, float raio, float foco, float a);
// Casa (2026-12-19): Liquid Glass UI drop shadow (tight + ambient) under a free-standing glass button; draw it before the glass.
void gfx_vidro_sombra(GfxRect r, float raio, float a);
// Casa (2026-12-19): the content (label, glyph) of the focused free-standing button scales with it, as in Liquid Glass
// UI (1.04 focused, 1.08 held). Call with the same rect given to gfx_vidro_botao_foco, after it, around the content;
// pass the result to gfx_vidro_conteudo_fim. Does nothing for any other rect.
int  gfx_vidro_conteudo_ini(GfxRect r);
void gfx_vidro_conteudo_fim(int ini);
// Casa (2026-12-19): GlassDialog's way in and out (glass-dialog.tsx MOTION, CSS on the pane): in, opacity 0.2 s
// ease-out and scale 0.92 -> 1 on their spring curve in 0.6 s; out, scale 0.97 and opacity 0 in 0.15 s
// cubic-bezier(0.23, 1, 0.32, 1). One GfxJanela per dialog (static, zeroed). Each frame: gfx_janela_ini with the
// dialog's rect and whether it is open; it returns 0 when nothing is to be drawn, else the opacity in *a, and
// scales what follows about the rect's centre until gfx_janela_fim(ini). gfx_janela_veu draws their backdrop
// (black 30 %, its own 200 ms ease-out in, 150 ms out) and must come before gfx_janela_ini.
// Casa (2026-12-22): visto, quadro, real: when it was last stepped (the glass's clock, the frame, the real clock in ms),
// for the frame that takes long while it opens (lgJanelaEstado, gfx_lg.inc). Zeroed with the rest.
typedef struct { unsigned int t0; int aberta, viva; unsigned int visto, quadro; double real; } GfxJanela;
float gfx_janela_ini(GfxJanela *j, GfxRect r, int aberta, float *a);
void  gfx_janela_fim(float ini);
void  gfx_janela_veu(GfxJanela *j, int aberta);
// Casa (2026-12-22): their submenu's way in and out (GlassMenuSubContent, glass-menu.tsx): it fades in where it lies,
// from scale 0.97 about the point (ox, oy) that meets what opened it, in 150 ms on cubic-bezier(0.23, 1, 0.32, 1), and
// out in 100 ms. Same use as gfx_janela_ini, closed by gfx_janela_fim.
float gfx_submenu_ini(GfxJanela *j, float ox, float oy, int aberta, float *a);
// Casa (2026-12-22): a notice's way in and out (GlassToaster, glass-toast.tsx ARRIVE and LEAVE): it rises from 0.8 of its
// size on the dialog's spring, from the middle of its lower edge, while it fades in over 0.2 s; it goes where it stands,
// in 0.15 s, growing to 1.03. Same use as gfx_janela_ini, closed by gfx_janela_fim.
float gfx_aviso_ini(GfxJanela *j, GfxRect r, int aberta, float *a);
// Casa (2026-12-22): the search field's way in (GlassSearch, glass-search.tsx `arrive`): from 1.1 of its size and nothing to its
// place in 149 ms on cubic-bezier(0.2, 0.9, 0.3, 1.12), about the field's centre. Theirs has no way out: it leaves as their
// popups do. Same use as gfx_janela_ini, closed by gfx_janela_fim.
float gfx_busca_ini(GfxJanela *j, GfxRect campo, int aberta, float *a);
// Casa (2026-12-22): one measure that follows its target as a CSS transition does (a new target starts from where it is).
// revela 0: a notice's place and size, 0.45 s on cubic-bezier(0.22, 1, 0.36, 1) (glass-toast.tsx MOTION); 1: glass that
// grows to what it shows, GLASS_REVEAL's 320 ms on cubic-bezier(0.4, 0, 0.6, 1). Zeroed, or gfx_lg_transita_ja, puts it
// on the target at once.
typedef struct { float v, de, alvo; unsigned int t0; int on; } GfxTransita;
float gfx_lg_transita(GfxTransita *g, float alvo, int revela);
float gfx_escala_grupo(float cx, float cy, float s);   // Casa (2026-12-29): what follows at scale s about (cx, cy), until gfx_janela_fim(result)
void  gfx_lg_transita_ja(GfxTransita *g, float alvo);
// Casa (2026-12-22): GlassMenu (glass-menu.tsx over glass-popup.tsx `opening: 'grow'`, MENU in engine.ts): a menu its
// control grows into. One glass: the control's outline is thrown towards where the menu lies, swells into it, lands a
// little past it and settles; the control's label goes and the content comes in under the glass, cut to it. Closing,
// it goes back into the control, and a close turned round half way carries on from where it is.
//   if (gfx_menu_vidro(&m, control, its radius, menu, menu's radius, open)) {     // px of the screen
//     gfx_menu_vidro_corpo(&m, a);                                                // shadow and glass
//     int k = gfx_menu_vidro_dentro(&m);
//     for each row: { gfx_menu_vidro_linha(&m, row); draw the row at its final place, opacity m.conteudo * a }
//     gfx_menu_vidro_fora(&m, k);
//   }
// The control draws itself with opacity m.rotulo. One GfxMenuVidro per menu, zeroed.
typedef struct {
  float p[5], v[5];           // the springs: the pace, then edge and size along the way, edge and size across it
  float conteudo;             // opacity of the content
  float rotulo;               // opacity of the control's own drawing
  float foco;                 // Casa (2026-12-27): of the selected row's surface, over the content's (the shared selections take it themselves)
  float raio, zoom, ox, oy;   // corner in px; the content's scale and the point it is scaled about
  float fosco, sai;           // 0 the control's clear glass .. 1 the menu's; how far it sticks out of the control
  float gatilho;              // the control's height: the unit of the glass
  GfxRect r, menu;
  unsigned int t;
  int aberta, viva;
  int deBarra;                // the caller's: it grows out of the bar's glass (gfx_chrome), not out of a button's
  int peca;                   // Casa (2026-12-27): the caller's: it grows out of a card (ctxmenu.c), see lgMenuPeca
} GfxMenuVidro;
int  gfx_menu_vidro(GfxMenuVidro *m, GfxRect comando, float raioComando, GfxRect menu, float raioMenu, int aberta);
void gfx_menu_vidro_corpo(const GfxMenuVidro *m, float a);
void gfx_menu_vidro_face(const GfxMenuVidro *m, float a);   // the glass alone, for a caller with a shadow of its own
int  gfx_menu_vidro_dentro(const GfxMenuVidro *m);
void gfx_menu_vidro_linha(const GfxMenuVidro *m, GfxRect l);
void gfx_menu_vidro_fora(const GfxMenuVidro *m, int ini);
// Casa (2026-12-19): Liquid Glass UI's Switch (controls/Switch.tsx and its shader) on a track rect, unit = its height /
// 60; the knob crosses with their springs when `ligado` changes. id: any number that stays with the control. 0 = not
// drawn (glass off or no OpenGL ES 3): the caller keeps its own drawing.
int gfx_lg_interruptor(int id, GfxRect trilho, int ligado, int inativo, float ar, float ag, float ab, float a);
// Casa (2026-12-22): Liquid Glass UI's Checkbox (its glass cap over the box, the tick drawing itself in) on a square,
// same rules as the switch; and its RangeSlider on a track (frac = the value, origem = where the filled part starts (0,
// or the middle of a -/+ scale), buf = a paler part already loaded or 0,
// seguro = being moved now, cor = the filled part, *polegar = the thumb's rect, may be NULL). It paints its own track
// and never reads the screen, so it works over a live video too. _aquecer_controles builds their shader beforehand.
int gfx_lg_caixa(int id, GfxRect caixa, int ligada, float ar, float ag, float ab, float a);
int gfx_lg_cursor(int id, GfxRect trilho, float frac, float origem, float buf, int seguro, const float cor[3], float a, GfxRect *polegar);
void gfx_lg_aquecer_controles(void);
// Casa (2026-12-22): Liquid Glass UI's GlassButtonGroup, one clear glass under a row of buttons: _corpo steps its springs
// (foco = one of its items has the focus) and gives the swollen body, gfx_lg_grupo draws it (luzX = the pressed item, from
// the middle of the body). id: any number that stays with the group; 0 = a glass that never moves. Over a live video it is
// their black tint with the picture through it. 0 = not drawn. gfx_lg_ok: their shader draws the glass of the app.
GfxRect gfx_lg_grupo_corpo(int id, GfxRect r, int foco);
int gfx_lg_grupo(int id, GfxRect r, GfxRect corpo, float raio, float luzX, float a);
int gfx_lg_ok(void);
// Casa (2026-12-22): THE LIBRARY'S iOS LOOK (Glisse's bezel optics and dark presets, see LgMat in gfx_lg.inc) instead of
// the "studio" numbers the port forced on its shader. A screen asks for it around its own drawing:
//   int e = gfx_lg_estilo(1); ...draw...; gfx_lg_estilo(e);
// Since the owner approved the second preview (22/12) the look is on EVERYWHERE and these calls change nothing; they
// stay for the way back: files/dados/lg-estilo.txt 1 = only the screens that ask (title page, its "more" menu, synopsis
// window, Home bar), 0 = off everywhere, 2 or no file = everywhere. gfx_lg_glisse: the look is on here (what a screen
// lays out and inks by: in it the focus is a lens, its label stays white and nothing grows).
int gfx_lg_estilo(int e);
int gfx_lg_glisse(void);
// Casa (2026-12-23): the ink and the alpha of secondary text on the glass, lifted where the glass is the milky one
// (grade 3 of files/dados/lg-grau.txt); `base` comes back wherever it is not. foco: it lies on the lens.
int gfx_lg_tinta_sec(int foco, int base);
float gfx_lg_alfa_sec(float base);
// Casa (2026-12-22): one focus at a time in the iOS look. A page with a window open over it:
//   float p = gfx_lg_foco_peso(gfx_lg_foco_sob_janela(window open)); ...draw the page...; gfx_lg_foco_peso(p);
// and the window, drawn inside the page's drawing: p = gfx_lg_foco_peso(1.0f); ...draw...; gfx_lg_foco_peso(p);
// _sob_janela: once a frame, the eased weight of the page's focus (1, or 0 under a window); _peso: lays a weight on the
// lenses drawn from now on and returns the one before.
float gfx_lg_foco_peso(float k);
float gfx_lg_foco_sob_janela(int coberta);
// Casa (2026-12-22): the one clock of the glass (VIDRO_RITMO in gfx.c, files/dados/lg-ritmo.txt), in ms, for a screen
// that animates something of its own on a glass surface: with SDL_GetTicks it would keep its pace when the rest slows.
unsigned int gfx_lg_ms(void);
// GlassReveal, the word of an icon beside it: one GfxRevela per item (zeroed), one call a frame, the share of it shown.
typedef struct { float p; unsigned int t; } GfxRevela;
float gfx_lg_revela(GfxRevela *g, int aberta);
// Casa (2026-12-22): the highlight of a column of rows in the iOS look (a menu): ONE lens of the accent that slides to
// the row that takes the focus, a little larger and clearer on its way. Once a frame, after the menu's glass and before
// what is written on the rows. tem: a row has the focus (`linha`, raio as a share of its height); (ax, ay): a point
// that moves with the rows; id: any number of the caller's, the same every frame.
void gfx_vidro_lente_linhas(int id, int tem, GfxRect linha, float raio, float ax, float ay, float a);
// Casa (2026-12-22): the lens of a strip of tabs in the iOS look (the Home's bar): after the strip's glass, before its
// labels, outside its clip. fraco 0..1: the focus is elsewhere and the lens only marks the chosen tab. See gfx.c.
float gfx_vidro_lente_tira(int id, int tem, GfxRect aba, float raio, float ax, float ay, float fraco, float a, GfxRect *onde);
// Casa (2026-12-22): a row of buttons whose focus is ONE lens that slides from button to button (iOS look), over the
// glass of all of them and under their labels. The row is drawn twice:
//   int duas = gfx_vidro_grupo(id, 1);          // 0: draw it once, as before
//   for (p = duas ? 0 : 1; p < 2; p++) { ...the row...; if (!p) gfx_vidro_grupo(id, 2); }
//   gfx_vidro_grupo(id, 0);
// In the first pass only the buttons' glass reaches the screen; anything else the row does (pointer targets, state
// kept for the next frame) is for the caller to keep for the second pass.
int gfx_vidro_grupo(int id, int fase);
// Casa (2026-12-27): between (id, 1) and the row: the point the lens is kept from, when it is not the row's first
// button (that one may open and close), and the opacity it goes out with.
void gfx_vidro_grupo_ancora(float ax, float ay, float a);
// Casa (2026-12-27): buttons that open with their word (the player's). Before gfx_vidro_lente_tira, or in the first pass
// of a gfx_vidro_grupo: the button the lens is on, or was last on, and where that one is NOW. While it is the same
// button the lens is carried with it, whatever its size; only another button is a new place to go to. (Sent instead to
// the place the button would have once open, the lens got there first and lay over the icons beside it.)
void gfx_vidro_lente_dono(int dono, GfxRect agora);
// Casa (2026-12-25): the focus of a list as ONE liquid selection that goes from row to row (the Bubble's liquid
// movement; elsewhere these do nothing and every row draws its own focus as before). See gfx.c.
//   gfx_foco_grupo(id, ax, ay);   // after the list's clip, before its rows; (ax, ay) scrolls with the rows
//   ...each row: if (!gfx_foco_viaja(r, raioPx, f, a, des)) des(r, raioPx, f, a);
//   gfx_foco_grupo_fim();
// des draws the focus surface of a row in the box it is given (corner in px, strength f, opacity a). id: one per list,
// the same every frame (GFX_FOCO_*, or any number of the caller's above GFX_FOCO_LIVRE).
typedef void (*GfxFocoDesenho)(GfxRect r, float raioPx, float f, float a);
enum { GFX_FOCO_AJ_LISTA = 1, GFX_FOCO_AJ_MENU, GFX_FOCO_AJ_EDITOR, GFX_FOCO_AJ_FOLHA, GFX_FOCO_AJ_DIFS, GFX_FOCO_AJ_SUB,
       GFX_FOCO_AJ_FILEIRAS, GFX_FOCO_AJ_GUIA, GFX_FOCO_NUV_INDICE, GFX_FOCO_NUV_TEMAS,
       GFX_FOCO_NUV_LISTA, GFX_FOCO_NUV_GUIA, GFX_FOCO_NUV_VIDRO,
       // Casa (2026-12-26): the lists outside the settings (side menu, poster menu, sources sheet, player panels,
       // episodes, notices, TV guide, people). FAIXAS and FAIXAS_B are the panel's two lists (audio, subtitles).
       GFX_FOCO_MENU, GFX_FOCO_MENU_TV, GFX_FOCO_CTX, GFX_FOCO_CTX_LISTA, GFX_FOCO_CTX_FORA, GFX_FOCO_FONTES,
       GFX_FOCO_FONTES_PARTES, GFX_FOCO_FAIXAS, GFX_FOCO_FAIXAS_B, GFX_FOCO_LEGENDAS, GFX_FOCO_EPISODIOS,
       GFX_FOCO_AVISOS, GFX_FOCO_GENEROS, GFX_FOCO_GUIA_CAT, GFX_FOCO_GUIA_FONTE, GFX_FOCO_GUIA_FONTE_B,
       GFX_FOCO_GUIA_GRUPOS, GFX_FOCO_GUIA_OPCOES, GFX_FOCO_GUIA_COLUNA, GFX_FOCO_GUIA_ADDONS, GFX_FOCO_GUIA_FILTROS, GFX_FOCO_GUIA_FILTROS_B,
       GFX_FOCO_GUIA_BUSCA, GFX_FOCO_AMIGOS, GFX_FOCO_PESSOAS, GFX_FOCO_NESTE,
       // Casa (2026-12-26): the lists that were left (quick search, log, live TV check, profile, reports, agenda,
       // library, saved panel).
       GFX_FOCO_SPOTLIGHT, GFX_FOCO_REGISTRO, GFX_FOCO_REG_ETAPAS, GFX_FOCO_PERFIL_VISTOS, GFX_FOCO_RECENVIAR, GFX_FOCO_TVDIAG,
       GFX_FOCO_AGENDA, GFX_FOCO_AGENDA_ACOES, GFX_FOCO_AGENDA_NOTICIAS, GFX_FOCO_BIB, GFX_FOCO_BIB_LISTAS, GFX_FOCO_BIB_ITENS,
       GFX_FOCO_SP_ATIVIDADE, GFX_FOCO_SP_AGENDA, GFX_FOCO_SP_SOCIAL, GFX_FOCO_SP_TITULOS, GFX_FOCO_SP_POP,
       // Casa (2026-12-26): the parts of a collection, the tinted rows of the episodes' menus, the subtitles' menu,
       // the sport list.
       GFX_FOCO_COLECAO, GFX_FOCO_EP_PAINEL, GFX_FOCO_EP_MENU, GFX_FOCO_LEG_MENU,
       // Casa (2026-12-27): the new sources screen, one selection per part.
       GFX_FOCO_FN_FILTROS, GFX_FOCO_FN_MELHOR, GFX_FOCO_FN_ORDEM, GFX_FOCO_FN_LISTA, GFX_FOCO_FN_POP,
       GFX_FOCO_PERFIL_TOPO,   // Casa (2026-12-27): R85
       GFX_FOCO_LIVRE = 100 };
void gfx_foco_grupo(int id, float ax, float ay);
void gfx_foco_grupo_fim(void);
int gfx_foco_viaja(GfxRect r, float raioPx, float f, float a, GfxFocoDesenho des);
// For a list that keeps one focus surface of its own: where the selection is now (1), or 0: keep your own.
int gfx_foco_gota(int id, int tem, GfxRect alvo, float ax, float ay, GfxRect *corpo);
void gfx_foco_gota_fim(void);   // Casa (2026-12-27): that surface is drawn: nothing else is joined with what it leaves behind
// The focused glass of gfx_vidro_botao_foco in a colour of the caller's (a white button whatever the theme).
void gfx_vidro_botao_foco_cor(GfxRect r, float raio, float foco, const float cor[3], float a);
// Casa (2026-12-19): Liquid Glass UI's GlassLens over a row of tabs: _passo moves it towards the chosen tab (1 while it
// is out: hide the flat highlight; *agora = the lens body), _desenha lays it over the drawn row and returns the frost
// (draw the chosen labels over it at that share) or -1. id: one per row.
// Casa (2026-12-19): 1 when the GlassLens can travel (their shader, motion not reduced); see gfx_lg.inc.
int gfx_lg_lente_ok(void);
int gfx_lg_lente_passo(int id, GfxRect alvo, GfxRect *agora);
float gfx_lg_lente_desenha(int id, GfxRect raiz, float cr, float cg, float cb, float a);
// Casa (2026-12-19): Liquid Glass UI's GlassInput/GlassSearch field glass on a pill r. 0 = not drawn (keep your own).
int gfx_lg_campo(GfxRect r, float a);
void gfx_vidro_botao_sel(GfxRect r, float raio, float sel, float a);
// The same pill without the press swell: for pieces clipped inside a bar or a list.
void gfx_vidro_botao_lente(GfxRect r, float raio, float foco, float a);
// Casa (2026-12-19): OK down (1) and up (0), for the Liquid Glass press swell of the focused glass button.
void gfx_vidro_premir(int baixo);
// Casa (2026-12-19): draws the OK press pulse around the last focused glass pill; main.c calls it after app_desenhar.
void gfx_vidro_press_desenhar(void);
// Casa (2026-12-19): a focus pill drawn outside vidroBotaoFoco (menus, Settings) tells the press pulse where it is.
void gfx_vidro_foco_visto(GfxRect r, float raio, float foco);
// Text ink on the glass surface: dark over the white pill of focus, light (235) in the rest.
int  gfx_vidro_tinta(float foco);
// Casa (2026-12-22): for the screens that ink a label over a focus THE GLASS draws (gfx_vidro_pilula_cheia,
// gfx_vidro_botao_*) with ajustes_tinta_foco / ajustes_acento_tinta: in the iOS look that focus is a lens, not a pill
// filled with the accent, so the dark ink of a light accent would sit on dark glass. White there; everywhere else
// the ink they pass, untouched (gfx_vidro_tinta is 255 off the iOS look only when theirs is white too). Not for a
// focus drawn solid (gfx_cor in the accent, gfx_foco_placa): that keeps the accent's ink.
static inline int   gfx_vidro_tinta_sobre(int tinta)     { return gfx_vidro_tinta(1.0f) == 255 ? 255 : tinta; }
static inline float gfx_vidro_tinta_sobre_f(float tinta) { return gfx_vidro_tinta(1.0f) == 255 ? 1.0f : tinta; }
// Like gfx_vidro_painel, but with the wash and rim in the HIGHLIGHT COLOUR: the main action at rest (Play) and the state marks keep the theme visible.
void gfx_vidro_painel_acento(GfxRect r, float raio, float fundo, float a);
// The highlight light of floating panels (see GFX_LUZ): `raio` is that of the panel's corners, in the same fraction of the smaller side that gfx_cor uses; (cx, cy) is the centre of the light in pixels RELATIVE to the top-left corner of `r` (may be negative, so the light enters from outside); `alcance` is where it dies, in pixels. One drawing the size of the panel: count it as such in gfx_fill.
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca);
// Clears colour AND alpha of the rectangle, with blending off, opening the surface to the video plane behind it. See video.h.
void gfx_furo(GfxRect r);
// The same hole with rounded corners (radius as a fraction of the smaller side, like gfx_cor): what falls outside the SDF keeps the surface's alpha, and the video plane shows only through the rounded area.
void gfx_furo_raio(GfxRect r, float raio);
// Furo parcial: cor e alfa do retangulo vezes 1 - a (a >= 0,995 e o gfx_furo).
void gfx_furo_alfa(GfxRect r, float a);
// Hole with corners + veil-only of GFX_JANELA (colour 0) in one pass: see gfx.c.
void gfx_furo_raio_veu(GfxRect r, float raio, float veu, float rolada, float exp, float ca);
void gfx_textura(GfxRect r, GLuint tex);
// Fades the whole frame already drawn to `a` (0 = transparent, shows the video plane below). Used in the dissolve of the island's flight.
void gfx_dissolver_tela(float a);
// Card loading: the skeleton surface with the light passing (GFX_ESQUELETO).
void gfx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float ca);

#endif
