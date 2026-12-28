// Casa (2026-12-27): THE DROP GOING UP AND DOWN. Included by gfx_lg.inc, right after lgGotaForma.
// The owner, on the title page's row of buttons and then on its menu: "I would like the cool effect it does from one
// button to the next sideways to be done going up and down too. See that it does not?". He was right. What the eye
// follows sideways is the UNION: the selection runs into the glass of the button it leaves, a neck stretches between the
// two and breaks. The rows of a list have no glass of their own, so there was nothing to run into, and the jelly
// alone is a share of the row's HEIGHT going down: 14 px of 72 on a row 900 wide, which reads as a rigid bar.
// So a selection that goes to another row draws a TAIL out of the place it leaves, joined to it by the same union with
// the same radius (sdf.glsl of flutter_liquid_glass, see lgFusaoDesenha), and takes it back in with the jelly's own times
// (indicator_jelly.dart: held 0.12 s, then 0.325 s critically damped).
// The first way of it left the drop where it was, to draw in on itself and fade. The owner, on that film: "it seems to me
// a bit less natural than the sideways one". Frame by frame: sideways there is ONE lit mass, and what it leaves behind is
// a button that was there before; going down there were two, and the one behind ended as a thin bar over the words, parted
// from the other all along the row at once. So now there is one here too: the back edge stays, then follows; the tail is
// always part of the selection and never fades; it is over once it is all inside.
// Then, on the film of that: "yes, but I would make it rounder: going down or up there seem to be rectangular corners".
// The tail ended at the selection's middle, thinner than it, with the row's own corners: a flat top on two shoulders. Now
// it is as wide as the selection and goes on to its front edge, so nothing narrows in between, and its corners grow by
// as much as it is stretched, up to a full half circle; the selection's too, by the union's radius at most. Both are
// the row's own corners at rest, so there is no step where the tail begins and ends. Nothing else is new: no colour, no outline, no light, and
// a selection with no tail is drawn by the very same code as before. Sideways nothing of this happens: the bodies are
// there already (lgFusao).
//   lgRastroDeixa / lgRastroAnda  keep the tails of one selection (LgViajaPosto), from the point its rows scroll with;
//   lgRastroAbre / lgRastroFecha  say, around the drawing of that selection, where it and its tails are (lgRastro);
//   lgRastroEm                    gives them to whoever draws a glass in that same box (gfx_lg_cristal.inc);
//   lgRastroPlano                 is that drawing for what is not glass: a tint, a ring, the light on top.
#define LG_RASTRO_TENUTO 0.12f
#define LG_RASTRO_RILASCIO 0.325f
// `mudou` has just been said and the new place is not in the slot yet: what is on the screen now stays there.
static void lgRastroDeixa(LgViajaPosto *g, float nx, float ny, float nw) {
  float cx, cy, w, h;
  int i;
  if (lgFusaoRaio() < 1.0f || g->w <= 1.0f || g->h <= 1.0f || g->jw != -1.0f) return;
  // Sideways: the bodies' own union, or a plain jelly. (A small button right above a wide row is not beside it, however
  // far apart their centres are: the sources' order and their list.)
  if (fabsf(ny - g->y) <= fabsf(nx - g->x) && fabsf(nx - g->x) >= 0.49f * (g->w + nw)) return;
  if (fabsf(ny - g->y) < 0.25f * g->h) return;        // it was on its way there: it left no place
  for (i = 0; i < g->nRa; i++) g->ra[i].hold = 0.0f;   // DOWN held: the ones before go at once, so there is one neck to read
  if (g->nRa == LG_RASTRO_N) return;
  lgGotaForma(g, &cx, &cy, &w, &h);
  i = g->nRa++;
  g->ra[i].x = cx; g->ra[i].y = cy; g->ra[i].w = fmaxf(g->w, w); g->ra[i].h = h;   // (as wide as its row: squeezed on its way it made a waist, one row after the other)
  g->ra[i].k = 1.0f; g->ra[i].kV = 0.0f; g->ra[i].hold = LG_RASTRO_TENUTO;
}
static void lgRastroAnda(LgViajaPosto *g, int repousa, float dt) {
  int i, n = 0;
  if (repousa) { g->nRa = 0; return; }
  for (i = 0; i < g->nRa; i++) {
    if (g->ra[i].hold > 0.0f) g->ra[i].hold -= dt;
    else lgMolaRepousoEm(&g->ra[i].k, &g->ra[i].kV, 0.0f, 2.0f * 3.14159265f / LG_RASTRO_RILASCIO, 1.0f, dt, 0.004f);
    if (g->ra[i].k > 0.004f) g->ra[n++] = g->ra[i];
  }
  g->nRa = n;
}
static void lgRastroFecha(void) { lgRastro.n = 0; }
static void lgRastroAbre(const LgViajaPosto *g, GfxRect s, float ax, float ay) {
  int i;
  lgRastro.n = 0;
  if (lgFora() || giroOn || s.w <= 1.0f || s.h <= 1.0f) return;
  for (i = 0; i < g->nRa; i++) {
    // From its back edge, on its way from where it was to just inside the selection's, to the selection's front edge.
    const float p = 1.0f - lgClamp(g->ra[i].k, 0.0f, 1.0f), ow = fminf(g->ra[i].w, s.w), oh = g->ra[i].h;
    const float ocy = ay + g->ra[i].y, scx = s.x + s.w * 0.5f, scy = s.y + s.h * 0.5f, giu = scy >= ocy ? 1.0f : -1.0f;
    const float dietro = scy - giu * s.h * 0.5f;
    // It ends as far inside the selection all around, so the union swells nothing on the last frames.
    const float dentro = 0.15f * s.h * p * p, davanti = scy + giu * (s.h * 0.5f - dentro), w = fmaxf(ow - 2.0f * dentro, 1.0f);
    float f = ocy - giu * oh * 0.5f, lungo, cx;
    f += (dietro + giu * 0.15f * s.h - f) * p;
    lungo = giu * (dietro - f);
    if (lungo > oh) { lungo = oh; f = dietro - giu * oh; }   // a long way: it does not lie over all there is between
    cx = lgClamp(ax + g->ra[i].x, scx - (s.w - w) * 0.5f, scx + (s.w - w) * 0.5f);
    lgRastro.tondo[lgRastro.n] = fmaxf(lungo, 0.0f);
    lgRastro.c[lgRastro.n++] = (GfxRect){ cx - w * 0.5f, fminf(f, davanti), w, fabsf(davanti - f) };
  }
  lgRastro.s = s; lgRastro.quadro = gfx_quadro_n;
}
// The tails of the selection drawn in `alvo` (on the screen, layout px, as GFX_TR_RECT and the UI scale put it), or 0
// when that is not the selection's box. A piece laid a few px inside or outside of it has its tails so too.
// tondo: how much rounder than the piece's own corners each tail's are, and, last, the piece's.
static int lgRastroEm(GfxRect alvo, GfxRect *c, float *tondo, float *R) {
  GfxRect s = lgRastro.s;
  float k, piu = 0.0f;
  int i;
  if (!lgRastro.n || lgRastro.quadro != gfx_quadro_n) return 0;
  GFX_TR_RECT(s.x, s.y, s.w, s.h);
  if (escAtiva != 1.0f) { s.x *= escAtiva; s.y *= escAtiva; s.w *= escAtiva; s.h *= escAtiva; }
  k = s.h / lgRastro.s.h;
  if (fabsf(alvo.x - s.x) > 4.0f || fabsf(alvo.y - s.y) > 4.0f || fabsf(alvo.w - s.w) > 8.0f || fabsf(alvo.h - s.h) > 8.0f) return 0;
  for (i = 0; i < lgRastro.n; i++) {
    const GfxRect *o = &lgRastro.c[i];
    c[i].x = alvo.x + (o->x - lgRastro.s.x) * k; c[i].y = alvo.y + (o->y - lgRastro.s.y) * k;
    c[i].w = fmaxf(o->w * k + alvo.w - s.w, 1.0f); c[i].h = fmaxf(o->h * k + alvo.h - s.h, 1.0f);
    tondo[i] = lgRastro.tondo[i] * k; piu = fmaxf(piu, tondo[i]);
  }
  *R = lgFusaoRaio() * NV_TELA_H / 1080.0f * k;
  tondo[lgRastro.n] = fminf(piu, *R);
  // Every tail goes on to the front edge: one just born (DOWN again on the way) is still the row itself, and its own small
  // corners would show there under the selection's round ones, for as long as it takes to stretch. With one tail: nothing.
  for (i = 0; i < lgRastro.n; i++) tondo[i] = fmaxf(tondo[i], tondo[lgRastro.n]);
  return lgRastro.n;
}
// Per body: its distance joined with the selection's (the shader of lgFusaoDesenha, no normals needed at the end). The
// light on top starts from the top of the whole: over the tail where there is one above.
static const char LG_RP_FS[] =
  "#version 300 es\nprecision highp float;\nprecision highp int;\nin highp vec2 vUv;\nout vec4 o;\n"
  "uniform vec2 uS;\nuniform int uN;\nuniform vec4 uBc[4], uBr[4], uSc, uSr, uC;\n"   // uSr: corner, union radius, px of light on top (0: none), px of ring (0: filled)
  "float sdn(vec2 p, vec2 b, float r, out vec2 n) {\n"
  "  r = clamp(r, 0.0, min(b.x, b.y));\n"
  "  vec2 q = abs(p) - b + r, m = max(q, 0.0);\n"
  "  float l = length(m);\n"
  "  n = l > 1e-4 ? m / l : (q.x > q.y ? vec2(1.0, 0.0) : vec2(0.0, 1.0));\n"
  "  n *= vec2(p.x < 0.0 ? -1.0 : 1.0, p.y < 0.0 ? -1.0 : 1.0);\n"
  "  return l + min(max(q.x, q.y), 0.0) - r;\n"
  "}\n"
  "float cob(float d) { return clamp(0.5 - d, 0.0, 1.0); }\n"
  "float topo(float y) { float t = 1.0 - smoothstep(0.0, max(uSr.z, 0.5), y); return t * t; }\n"
  "void main() {\n"
  "  vec2 f = vec2(vUv.x * uS.x, (1.0 - vUv.y) * uS.y), ns, nb;\n"
  "  float s = sdn(f - uSc.xy, uSc.zw, uSr.x, ns), d = s, z = 1.0, t0 = uSc.y - uSc.w;\n"
  "  for (int i = 0; i < 4; i++) {\n"
  "    if (i >= uN) break;\n"
  "    float a = sdn(f - uBc[i].xy, uBc[i].zw, uBr[i].x, nb);\n"
  "    float bl = uSr.y * min(0.5 * length(nb - ns), 1.0), e = max(bl - abs(a - s), 0.0), h = 0.5 * e / max(bl, 1e-4);\n"
  "    z = min(z, smoothstep(0.35, 0.95, length(a < s ? mix(nb, ns, h) : mix(ns, nb, h))));\n"   // a ring: no line where the two edges face each other (gN, gfx_lg_cristal.inc)
  "    a = min(a, s) - e * e * 0.25 / max(bl, 1e-4);\n"
  "    d = min(d, a);\n"
  "    t0 = mix(t0, min(t0, uBc[i].y - uBc[i].w), 1.0 - smoothstep(-uSr.y, 0.0, abs(f.x - uBc[i].x) - uBc[i].z));\n"
  "  }\n"
  "  float k = cob(d);\n"
  "  if (uSr.w > 0.0) k *= clamp(0.5 + d + uSr.w, 0.0, 1.0) * z;\n"
  "  if (uSr.z > 0.0) k *= topo(f.y - t0);\n"
  "  float a = uC.a * k;\n"
  "  o = vec4(uC.rgb * a, a);\n"
  "}\n";
enum { LG_RP_S, LG_RP_N, LG_RP_BC, LG_RP_BR, LG_RP_SC, LG_RP_SR, LG_RP_C, LG_RP_NU };
static GLuint lgRpProg;
static GLint lgRpLoc[LG_RP_NU];
// One flat layer of a selection with its tails: esp > 0 a ring that thick, topo > 0 the light on its top (that share
// of its height), else the tint. 1 = drawn; 0 = it is not such a layer, or it cannot be: the caller's own drawing.
static int lgRastroPlano(GfxRect r, float raio, float esp, float topo, float cr, float cg, float cb, float ca) {
  static int falhou;
  static const char *const nomes[LG_RP_NU] = { "uS", "uN", "uBc[0]", "uBr[0]", "uSc", "uSr", "uC" };
  const float dpx = (float)telaW / NV_TELA_W, dpy = (float)telaH / NV_TELA_H;
  struct { float S[2], Bc[16], Br[16], Sc[4], Sr[4], C[4]; int N; } U;
  GfxRect t = r, c[LG_RASTRO_N];
  float R, tondo[LG_RASTRO_N + 1], bx0, by0, bx1, by1, m;
  int x0, y0, x1, y1, devW, devH, i, n;
  if (falhou || r.w <= 1.0f || r.h <= 1.0f || ca * gfx_opacidade_grupo <= 0.0f || lgFora() || giroOn) return 0;
  // An accent that is a gradient or the title's picture is painted by its colour alone (gfx_rect): it stays as it is.
  if ((nv_grad_ativo || txTex) && cr == nv_acento_viva[0] && cg == nv_acento_viva[1] && cb == nv_acento_viva[2]) return 0;
  GFX_TR_RECT(t.x, t.y, t.w, t.h);
  if (escAtiva != 1.0f) { t.x *= escAtiva; t.y *= escAtiva; t.w *= escAtiva; t.h *= escAtiva; }
  if (!(n = lgRastroEm(t, c, tondo, &R))) return 0;
  if (topo > 0.0f && efeitosLeves && cr + cg + cb > 1.5f) return 1;   // (gfx_rect leaves that light out too)
  if (!lgRpProg) {
    if (!lgPronto() || !(lgRpProg = lgPrograma("rastro", LG_COMP_VS, LG_RP_FS))) { falhou = 1; progAtual = -1; return 0; }
    for (i = 0; i < LG_RP_NU; i++) lgRpLoc[i] = glGetUniformLocation(lgRpProg, nomes[i]);
    progAtual = -1;
  }
  if (gfx_osd_mult < 0.999f) { cr *= gfx_osd_mult; cg *= gfx_osd_mult; cb *= gfx_osd_mult; }
  if (gfx_hdr_ui < 0.999f) esmaecer_cor_hdr(gfx_hdr_ui, &cr, &cg, &cb, &ca);
  bx0 = t.x; by0 = t.y; bx1 = t.x + t.w; by1 = t.y + t.h;
  for (i = 0; i < n; i++) {
    bx0 = fminf(bx0, c[i].x); by0 = fminf(by0, c[i].y); bx1 = fmaxf(bx1, c[i].x + c[i].w); by1 = fmaxf(by1, c[i].y + c[i].h);
  }
  m = 2.0f + 0.25f * R * dpx;
  x0 = (int)fmaxf(floorf(bx0 * dpx - m), 0.0f); y0 = (int)fmaxf(floorf(by0 * dpy - m), 0.0f);
  x1 = (int)fminf(ceilf(bx1 * dpx + m), (float)telaW); y1 = (int)fminf(ceilf(by1 * dpy + m), (float)telaH);
  devW = x1 - x0; devH = y1 - y0;
  if (devW < 1 || devH < 1) return 1;
  memset(&U, 0, sizeof U);
  U.N = n; U.S[0] = (float)devW; U.S[1] = (float)devH;
  U.Sc[0] = (t.x + t.w * 0.5f) * dpx - x0; U.Sc[1] = (t.y + t.h * 0.5f) * dpy - y0; U.Sc[2] = t.w * 0.5f * dpx; U.Sc[3] = t.h * 0.5f * dpy;
  U.Sr[0] = fminf((fmaxf(raio, 0.0f) * t.h + tondo[n]) * dpx, fminf(U.Sc[2], U.Sc[3]));
  U.Sr[1] = fmaxf(R * dpx, 1.0f); U.Sr[2] = topo * t.h * dpy; U.Sr[3] = esp * t.h / r.h * dpx;
  for (i = 0; i < n; i++) {
    float *bc = &U.Bc[4 * i], *br = &U.Br[4 * i];
    bc[0] = (c[i].x + c[i].w * 0.5f) * dpx - x0; bc[1] = (c[i].y + c[i].h * 0.5f) * dpy - y0; bc[2] = c[i].w * 0.5f * dpx; bc[3] = c[i].h * 0.5f * dpy;
    br[0] = fminf((fmaxf(raio, 0.0f) * t.h + tondo[i]) * dpx, fminf(bc[2], bc[3]));
  }
  U.C[0] = cr; U.C[1] = cg; U.C[2] = cb; U.C[3] = lgClamp(ca * gfx_opacidade_grupo, 0.0f, 1.0f);
  if (ambPendente) gfx_ambiente_descarregar();
  if (dinPendente && !dinAdiado) dinDescarregar();
  GFX_OUTRO_INI();
  {
    GLint vp[4], vboAnt = 0;   // the same care as lgCrDesenha
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vboAnt);
    glViewport(x0, telaH - y1, devW, devH);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);   // (the brightness is in the colour already)
    glUseProgram(lgRpProg);
    glUniform2fv(lgRpLoc[LG_RP_S], 1, U.S); glUniform1i(lgRpLoc[LG_RP_N], U.N);
    glUniform4fv(lgRpLoc[LG_RP_BC], 4, U.Bc); glUniform4fv(lgRpLoc[LG_RP_BR], 4, U.Br);
    glUniform4fv(lgRpLoc[LG_RP_SC], 1, U.Sc); glUniform4fv(lgRpLoc[LG_RP_SR], 1, U.Sr); glUniform4fv(lgRpLoc[LG_RP_C], 1, U.C);
    glBindBuffer(GL_ARRAY_BUFFER, lgVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    lgSujarLayout(x0 * (float)NV_TELA_W / telaW, y0 * (float)NV_TELA_H / telaH, devW * (float)NV_TELA_W / telaW, devH * (float)NV_TELA_H / telaH);
    lgAnotaVidro(x0, y0, devW, devH, lgJuntaV(2166136261u, &U, sizeof U), U.C[3]);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)vboAnt);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    if (blendLigado) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
    progAtual = -1;
  }
  GFX_OUTRO_FIM();
  return 1;
}
