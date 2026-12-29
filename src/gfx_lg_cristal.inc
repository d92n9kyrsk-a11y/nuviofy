// Casa (2026-12-27): THE BUBBLE'S THREE NEW GLASSES (included by gfx_lg.inc, right before lgBolhaBotao).
// The owner, on the Bubble he has on the TV: "I am not crazy about it: I like the animation when it goes from one
// button to the next, but it looks a bit too playful to me and the reflections are fake". Four glasses were drawn for
// him; "crystal and opal are not bad", those two first and the others kept as spares in the settings. So inside the
// Bubble style there are now:
//   1 CRYSTAL (the default): a clear lens. It bends the picture of the page on its rim and brightens it where the
//     selection is;
//   2 SMOKED (spare, and what Crystal falls back to): dark polished glass, one light from above, reads nothing;
//   3 OPAL: satin, opaque, one faint tint, the title's;
//   0 the Bubble as it was (gfx_lg.inc), the one glass with the two white spots, the pink and the cyan.
// The numbers and the shader are those of the approved boards (second version of Crystal), at the TV's own pixels:
// `u` is one pixel of a 1080 line screen. THE MOVEMENT IS NOT HERE and is not touched: these draw the same boxes
// (lgGotaAnda) with the same union (LG_FUSAO_FS's sdf.glsl) as before.
//
// WHAT CRYSTAL READS. Never the live screen: no copy of the frame is ever taken. On the boards the glass is 0.45 of the
// sharp picture and 0.55 of a blurred one. Here the sharp part is the frame itself showing through (this pass is
// laid with ONE, ONE_MINUS_SRC_ALPHA, so `coef` of what is under it stays), and the blurred part is the small copy the
// Bubble already keeps of the page's big picture (lgBA, 96x54). Only the rim, where the picture is bent, reads that
// still picture itself, four times a pixel. Over live video nothing is read: a see-through veil and its lights.
//
// EVERY NUMBER OF THE THREE GLASSES IS IN LG_CR_VALORES, and nowhere else.
static const char LG_CR_VALORES[] =
  // Crystal
  "#define C_SAT 1.45\n"           // saturation of the picture read
  "#define C_GANHO 0.82\n"         // the picture's share at rest ...
  "#define C_BASE 0.060\n"         // ... and the grey added to it
  "#define C_TETO 0.24\n"          // over this luminance it is held back, by C_FREIO
  "#define C_FREIO 2.4\n"
  "#define C_GANHO_S 0.85\n"       // the same four where the selection is
  "#define C_BASE_S 0.215\n"
  "#define C_TETO_S 0.32\n"
  "#define C_FREIO_S 1.75\n"
  "#define C_FAIXA 22.0\n"         // the rim that bends the picture (u), and how far it reaches
  "#define C_DOBRA 52.0\n"
  "#define C_LINHA 0.30\n"         // the dark line inside the rim, at rest and selected
  "#define C_LINHA_S 0.13\n"
  "#define C_VIDEO vec2(0.05, 0.44)\n"     // over live video: grey and cover at rest, selected
  "#define C_VIDEO_S vec2(0.36, 0.46)\n"
  // Smoked
  "#define F_COR vec3(0.050, 0.051, 0.056)\n"
  "#define F_COR_S vec3(0.232, 0.232, 0.238)\n"
  "#define F_COBRE 0.80\n"
  "#define F_COBRE_S 0.88\n"
  // Opal
  "#define O_GANHO 0.42\n"
  "#define O_BASE 0.045\n"
  "#define O_LUZ 0.300\n"
  "#define O_TINTA 0.80\n"
  "#define O_VIDEO vec2(0.09, 0.52)\n"
  "#define O_COBRE_S 0.82\n"
  // the shadow of each: ST 1, 2, 3
  "#define SOMBRA (ST == 1 ? 0.42 : ST == 2 ? 0.50 : 0.34)\n"
  // where the light comes from (upper left), one for the whole app
  "#define LUZ vec2(-0.42, -0.907)\n";
// Opal's tint, made here and not in the shader: how much of the title's colour is kept, and the most colour a tint may
// have for its brightness. The app's accents are pushed further than the boards' average colour was: a neon pink art
// made a pink button, where the board's strongest is about this.
#define LG_CR_TINTA 0.72f
#define LG_CR_TINTA_MAX 0.94f
static const char LG_CR_FS[] =
  "precision highp float;\nprecision highp int;\nin highp vec2 vUv;\nout vec4 o;\n"
  "uniform vec2 uS;\n"                 // the canvas, device px
  "#if FU\n"
  "uniform int uN;\n"
  "uniform vec4 uBc[4], uBr[4];\n"     // the bodies of a row: centre from the canvas's top left (y down), half sizes; corner, -, how far it is joined
  "#endif\n"
  "uniform vec4 uSc, uSr;\n"           // the selection (or, alone, the one shape): centre, half sizes; corner, union radius, how far its colour runs
  "uniform vec4 uQ;\n"                 // u, how deep the dome goes (px), the shadow's radius (px), the shadow's strength
  "uniform vec4 uP;\n"                 // the lights, 1 = over video, the owner's opacity over video, OK held
  "uniform vec4 uW;\n"                 // the frame's share, how much of C_GANHO, 1 = it has a body (0: a lens laid on one), 1 = the outline (the line on the edge and the dark one inside it; the soft lights stay)
  "uniform vec4 uA;\n"                 // opacity of the bodies, of the selection; how lit the selection is; the least cover (menus, windows)
  "uniform vec3 uTin;\n"               // the title's tint, a mere grey without one
  "uniform vec4 uO;\n"                 // the canvas's top left on the screen (px, y down), 1 / the screen's size
  "uniform highp sampler2D uEa, uEb, uEp;\n"  // the picture's blurred copies (from, to) and the picture itself
  "uniform vec4 uRa, uRb, uRp, uEm;\n" // where they lie (uv = screen * zw + xy); how much of each, and of the picture itself; the selection's share of C_GANHO_S
  "uniform vec4 uV[6];\n"              // the page's own veil over its picture on the canvas, 3 x 2 points: what is under it, how much of the picture shows
  "uniform vec4 uCl, uCf;\n"           // the list's cut (lgBolhaCorte)
  "float lum(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }\n"
  "vec3 sat(vec3 c) { return max(mix(vec3(lum(c)), c, C_SAT), 0.0); }\n"
  "float sdn(vec2 p, vec2 b, float r, out vec2 n) {\n"   // a rounded box, and which way its nearest edge faces
  "  r = clamp(r, 0.0, min(b.x, b.y));\n"
  "  vec2 q = abs(p) - b + r, m = max(q, 0.0);\n"
  "  float l = length(m);\n"
  "  n = l > 1e-4 ? m / l : (q.x > q.y ? vec2(1.0, 0.0) : vec2(0.0, 1.0));\n"
  "  n *= vec2(p.x < 0.0 ? -1.0 : 1.0, p.y < 0.0 ? -1.0 : 1.0);\n"
  "  return l + min(max(q.x, q.y), 0.0) - r;\n"
  "}\n"
  // The shape at f: its distance and its normal n; s: the selection alone, b: the bodies (joined), j: how far that one is joined.
  "#if FU\n"
  // Casa (2026-12-27): uSr.w = 1: the bodies are the tails the selection draws out going up or down (gfx_lg_rastro.inc).
  // gN: how lit the edge is. Where two long edges face each other the union leans neither way (its normal is as short as
  // they cancel out) and the lights of an edge drew a white line right across the menu. They come with the normal.
  "float gN;\n"
  "float forma(vec2 f, out vec2 n, out float s, out float b, out float j) {\n"
  "  vec2 ns, nb, nF = vec2(0.0);\n"
  "  s = sdn(f - uSc.xy, uSc.zw, uSr.x, ns);\n"
  "  b = 1e6; j = 0.0;\n"
  "  for (int i = 0; i < 4; i++) {\n"
  "    if (i >= uN) break;\n"
  "    float a = sdn(f - uBc[i].xy, uBc[i].zw, uBr[i].x, nb), g = uBr[i].z;\n"
  "    if (g > 0.0) {\n"               // sdf.glsl's smooth union with its angular radius, and the union's own normal
  "      float bl = uSr.y * min(0.5 * length(nb - ns), 1.0), e = max(bl - abs(a - s), 0.0), h = 0.5 * e / max(bl, 1e-4);\n"
  "      float m = min(a, s) - e * e * 0.25 / max(bl, 1e-4);\n"
  "      vec2 nm = a < s ? mix(nb, ns, h) : mix(ns, nb, h);\n"
  "      a = mix(a, m, g); nb = mix(nb, nm, g);\n"
  "    }\n"
  "    if (a < b) { b = a; nF = nb; j = g; }\n"
  "  }\n"
  "  n = b <= s ? nF : ns;\n"
  "  gN = uSr.w > 0.5 ? smoothstep(0.35, 0.95, length(n)) : 1.0;\n"
  "  n /= max(length(n), 1e-3);\n"
  "  return min(b, s);\n"
  "}\n"
  "#else\n"
  "float forma(vec2 f, out vec2 n, out float s, out float b, out float j) {\n"
  "  s = b = sdn(f - uSc.xy, uSc.zw, uSr.x, n); j = 1.0;\n"
  "  return s;\n"
  "}\n"
  "#endif\n"
  "float edge(float d, float w) { w = max(w, 0.75); return smoothstep(-w, w, d); }\n"
  "float corte(vec2 f) {\n"
  "  vec4 m = clamp(vec4(f - uCl.xy, uCl.zw - f) / uCf, 0.0, 1.0);\n"
  "  m = m * m * (3.0 - 2.0 * m);\n"
  "  return m.x * m.y * m.z * m.w;\n"
  "}\n"
  "vec2 naTela(vec2 s, vec4 r) { return clamp(clamp(s, 0.0, 1.0) * r.zw + r.xy, 0.01, 0.99); }\n"
  // The page's picture around s (0..1 of the screen), blurred, under the page's own veil v.
  "vec3 copia(vec2 s, vec4 v) {\n"
  "  if (v.a <= 0.0) return v.rgb;\n"
  "  vec3 t = vec3(0.0);\n"
  "  if (uEm.x > 0.0) t = textureLod(uEa, naTela(s, uRa), 0.0).rgb;\n"
  "  if (uEm.y > 0.0) { vec3 p = textureLod(uEb, naTela(s, uRb), 0.0).rgb; t = uEm.x > 0.0 ? mix(t, p, uEm.y) : p; }\n"
  "  return mix(v.rgb, t, v.a);\n"
  "}\n"
  "void main() {\n"
  // Casa (2026-12-28): MEIO 1 = the flat middle of a wide glass (lgCrMeio): further in than any of its edge effects
  // reaches, where the lean, the lights, the dark line and the bent picture are all exactly 0. The same text without
  // them, so it gives the same colours: on the Mi Box the title page's episode board (1.1 of its 2 million px) ran the
  // whole edge program on every pixel of every frame, and the page stood at 39 frames a second instead of 55-60.
  "#if MEIO\n"
  "  vec2 f = vec2(vUv.x * uS.x, (1.0 - vUv.y) * uS.y), nx = vec2(0.0);\n"
  "  float op = uA.x, sel = uA.z, t = 1.0;\n"
  "#else\n"
  "  vec2 f = vec2(vUv.x * uS.x, (1.0 - vUv.y) * uS.y), n, n2;\n"
  "  float u = uQ.x, dS, dF, j, d = forma(f, n, dS, dF, j), body = 1.0 - smoothstep(-0.5, 0.5, d);\n"
  "  float cF = 1.0 - smoothstep(-0.5, 0.5, dF);\n"
  "  vec4 ext = vec4(0.0);\n"
  "#if FU\n"
  "  float op = mix(uA.y, uA.x, cF), lz = gN;\n"
  "#else\n"
  "  float op = uA.x;\n"
  "#endif\n"
  "  if (body < 1.0 && uQ.w > 0.0) {\n"
  "    float a, b, c, sh = forma(f - vec2(0.0, uQ.z * 0.45), n2, a, b, c);\n"
  "#if FU\n"
  "    op = mix(op, max(uA.x, uA.y), 1.0 - body);\n"
  "#endif\n"
  "    ext.a = (1.0 - edge(sh + uQ.z * 0.25, uQ.z)) * SOMBRA * uQ.w * corte(f);\n"
  "  }\n"
  "  if (body <= 0.0) { o = ext * op; return; }\n"
  "#if FU\n"
  "  float sel = (1.0 - smoothstep(0.0, max(uSr.z, 1.0), dS)) * max(1.0 - smoothstep(-0.5, 0.5, dS), cF * j) * uA.z\n"
  "            * mix(1.0, min(uA.y / max(uA.x, 0.004), 1.0), cF);\n"
  "#else\n"
  "  float sel = uA.z;\n"
  "#endif\n"
  // The dome: t goes from the edge (0) to its flat top (1), nx is how the surface leans, nz how it faces us.
  "  float inw = max(-d, 0.0), t = clamp(inw / uQ.y, 0.0, 1.0);\n"
  "  vec2 nx = n * (1.0 - t);\n"
  "  float nz = sqrt(max(1.0 - dot(nx, nx), 0.0)), rd = dot(n, LUZ);\n"
  "  float key = pow(max(rd, 0.0), 1.6), back = pow(max(-rd, 0.0), 2.2);\n"
  "#endif\n"
  "  vec2 scr = (f + uO.xy) * uO.zw;\n"
  "  float gx = vUv.x * 2.0, gy = 1.0 - vUv.y;\n"
  "  vec4 v = gx < 1.0 ? mix(mix(uV[0], uV[1], gx), mix(uV[3], uV[4], gx), gy)\n"
  "                    : mix(mix(uV[1], uV[2], gx - 1.0), mix(uV[4], uV[5], gx - 1.0), gy);\n"
  "  vec4 a, s;\n"                      // the glass at rest and selected: colour (premultiplied) and cover
  "  vec3 add;\n"                       // its lights
  "#if ST == 1\n"
  // CRYSTAL
  "#if MEIO\n"
  "  const float dk = 0.0;\n"
  "#else\n"
  "  float dk = smoothstep(0.0, 2.5 * u, inw) * (1.0 - smoothstep(3.0 * u, (uP.y > 0.5 ? 14.0 : 13.0) * u, inw)) * uW.w;\n"
  "  vec3 env = uTin;\n"
  "#endif\n"
  "  if (uP.y < 0.5) {\n"
  "    vec3 bb = sat(copia(scr, v)), b = bb;\n"
  "#if MEIO\n"
  "    float fr = uW.x;\n"
  "#else\n"
  "    float x = 1.0 - clamp(inw / (C_FAIXA * u), 0.0, 1.0), fr = uW.x * (1.0 - 0.6 * x);\n"
  "    env = copia(scr + nx * 130.0 * u * uO.zw, v);\n"
  "    if (uEm.z > 0.0 && x > 0.0) {\n"
  "      vec2 q = scr - n * (1.0 - sqrt(max(1.0 - x * x, 0.0))) * C_DOBRA * u * uO.zw, e = 1.4 * u * uO.zw;\n"
  "      vec3 p = textureLod(uEp, naTela(q + vec2(e.x, 0.4 * e.y), uRp), 0.0).rgb + textureLod(uEp, naTela(q - vec2(e.x, 0.4 * e.y), uRp), 0.0).rgb\n"
  "             + textureLod(uEp, naTela(q + vec2(-0.4 * e.x, e.y), uRp), 0.0).rgb + textureLod(uEp, naTela(q + vec2(0.4 * e.x, -e.y), uRp), 0.0).rgb;\n"
  "      float m = smoothstep(0.0, 0.5, x) * uEm.z;\n"
  "      b = mix(bb, sat(mix(v.rgb, 0.25 * p, v.a)), m);\n"
  "      fr *= 1.0 - m;\n"
  "    }\n"
  "#endif\n"
  // `fr` of the picture is the frame's own, left to show through (1 - alpha); how far it is held back is told by the copy.
  "    float ga = C_GANHO * uW.y, gs = C_GANHO_S * uEm.w, ka = 1.0 / (1.0 + max(lum(b * ga + C_BASE) - C_TETO, 0.0) * C_FREIO);\n"
  "    float ks = 1.0 / (1.0 + max(lum(b * gs + C_BASE_S) - C_TETO_S, 0.0) * C_FREIO_S);\n"
  "    float da = 1.0 - C_LINHA * dk, ds = 1.0 - C_LINHA_S * dk;\n"
  "    a = vec4((b * ga * (1.0 - fr) + C_BASE) * ka * da, 1.0 - ga * fr * ka * da);\n"
  "    s = vec4((mix(b * (1.0 - fr), bb, 0.15) * gs + C_BASE_S) * ks * ds, 1.0 - 0.85 * gs * fr * ks * ds);\n"
  "  } else {\n"
  "    float ca = clamp(max(C_VIDEO.y, uA.w) * uP.z, 0.2, 0.96), cs = clamp(C_VIDEO_S.y * uP.z + 0.14 * dk, 0.2, 0.96);\n"
  "    a = vec4(vec3(C_VIDEO.x) * ca, ca);\n"
  "    s = vec4(vec3(C_VIDEO_S.x) * cs * (1.0 - C_LINHA * dk), cs);\n"
  "  }\n"
  "#if MEIO\n"
  "  add = vec3(0.0);\n"
  "#else\n"
  "  float el = max(env.r, max(env.g, env.b)), up = -2.0 * nz * nx.y, sx = abs(2.0 * nz * nx.x);\n"
  "  float ln = clamp(1.0 - inw / (mix(1.6, 2.1, sel) * u), 0.0, 1.0) * uW.w, l2 = clamp(1.0 - inw / (13.0 * u), 0.0, 1.0), l3 = clamp(1.0 - inw / (15.0 * u), 0.0, 1.0);\n"
  "  add = mix(vec3(1.0), env / max(el, 0.03), 0.45 * smoothstep(0.03, 0.2, el)) * mix(0.86, 1.25, smoothstep(0.02, 0.5, lum(env)))\n"
  "      * (ln * (key * mix(0.60, 1.0, sel) + back * mix(0.34, 0.72, sel) + 0.06) + pow(l2, 1.7) * key * mix(0.17, 0.44, sel)\n"
  "         + pow(l3, 1.8) * back * mix(0.22, 0.80, sel) + smoothstep(0.35, 1.0, up) * (1.0 - smoothstep(0.35, 0.95, sx)) * mix(0.035, 0.05, sel));\n"
  "#endif\n"
  "#elif ST == 2\n"
  // SMOKED
  "  float g = clamp(0.5 - 0.5 * nx.y, 0.0, 1.0);\n"
  "  float ca = uP.y > 0.5 ? clamp(max(F_COBRE, uA.w) * uP.z, 0.2, 0.96) : max(F_COBRE, uA.w), cs = uP.y > 0.5 ? clamp(F_COBRE_S * uP.z, 0.2, 0.96) : F_COBRE_S;\n"
  "  a = vec4(F_COR * mix(0.75, 1.45, g) * ca, ca);\n"
  "  s = vec4(F_COR_S * mix(0.84, 1.14, g) * cs, cs);\n"
  "#if MEIO\n"
  "  add = vec3(0.0);\n"
  "#else\n"
  "  float ln = clamp(1.0 - inw / (mix(1.3, 1.7, sel) * u), 0.0, 1.0) * uW.w;\n"
  "  add = vec3(ln * (key * mix(0.34, 0.86, sel) + back * mix(0.05, 0.16, sel)) + pow(clamp(1.0 - inw / (19.0 * u), 0.0, 1.0), 1.8) * key * mix(0.10, 0.36, sel)\n"
  "             + pow(clamp(1.0 - inw / (12.0 * u), 0.0, 1.0), 2.0) * back * mix(0.03, 0.16, sel));\n"
  "#endif\n"
  "#else\n"
  // OPAL
  "  vec3 b = uP.y > 0.5 ? uTin : copia(scr, v);\n"
  "  vec3 h = mix(vec3(lum(uTin)), uTin, O_TINTA) / max(lum(uTin), 0.02) * mix(0.86, 1.22, smoothstep(0.0, 0.35, lum(b)));\n"
  "  float in1 = 1.0 - (1.0 - t) * (1.0 - t);\n"
  "  vec3 sc = h * O_LUZ;\n"
  "  sc *= min(1.0, 0.62 / max(sc.r, max(sc.g, sc.b))) * mix(1.14, 1.0, in1) * mix(0.86, 1.14, clamp(0.5 - 0.5 * nx.y, 0.0, 1.0));\n"
  "  if (uP.y < 0.5) { a = vec4((b * O_GANHO + O_BASE) * mix(1.12, 1.0, in1), 1.0); s = vec4(sc, 1.0); }\n"
  "  else {\n"
  "    float ca = clamp(max(O_VIDEO.y, uA.w) * uP.z, 0.2, 0.96), cs = clamp(O_COBRE_S * uP.z, 0.2, 0.96);\n"
  "    a = vec4(vec3(O_VIDEO.x) * ca, ca); s = vec4(sc * cs, cs);\n"
  "  }\n"
  "#if MEIO\n"
  "  add = vec3(0.0);\n"
  "#else\n"
  "  float sf = pow(1.0 - t, 2.6), ln = clamp(1.0 - inw / (1.8 * u), 0.0, 1.0) * uW.w;\n"
  "  add = mix(vec3(1.0), h * 0.8, 0.35) * (ln * (0.08 + 0.30 * key + 0.10 * back) * mix(0.8, 2.0, sel) + sf * (0.02 + 0.12 * key + 0.05 * back) * mix(1.0, 1.9, sel));\n"
  "#endif\n"
  "#endif\n"
  "  a *= uW.z;\n"                     // a lens laid on a body that is already there brings its own glass alone
  "  vec4 c = mix(a, s, sel);\n"
  "  add = add * uP.x + vec3(0.10 * uP.w * sel);\n"
  "#if FU\n"
  "  add *= lz;\n"
  "#endif\n"
  "  add = min(add, vec3(1.0));\n"
  "  c.rgb += add * (1.0 - c.rgb);\n"
  "  c.a = 1.0 - (1.0 - c.a) * (1.0 - max(add.r, max(add.g, add.b)));\n"
  "#if MEIO\n"
  "  o = c * op;\n"
  "#else\n"
  "  o = mix(ext, c, body) * op;\n"
  "#endif\n"
  "}\n";
typedef struct {
  float S[2], Bc[16], Br[16], Sc[4], Sr[4], Q[4], P[4], W[4], A[4], Tin[3], O[4], Ra[4], Rb[4], Rp[4], Em[4], V[24], Cl[4], Cf[4];
  Uint32 amb[6];   // the pictures it reads and their versions (for lgAnotaVidro's hash)
  int N, st, fu;
} LgCrU;
enum { LG_CU_S, LG_CU_N, LG_CU_BC, LG_CU_BR, LG_CU_SC, LG_CU_SR, LG_CU_Q, LG_CU_P, LG_CU_W, LG_CU_A, LG_CU_TIN, LG_CU_O, LG_CU_RA, LG_CU_RB, LG_CU_RP,
       LG_CU_EM, LG_CU_V, LG_CU_CL, LG_CU_CF, LG_CU_EA, LG_CU_EB, LG_CU_EP, LG_CU_NU };
static const char *const LG_CR_NOMES[LG_CU_NU] = { "uS", "uN", "uBc[0]", "uBr[0]", "uSc", "uSr", "uQ", "uP", "uW", "uA", "uTin", "uO", "uRa", "uRb", "uRp",
                                                   "uEm", "uV[0]", "uCl", "uCf", "uEa", "uEb", "uEp" };
static struct { GLuint prog; GLint loc[LG_CU_NU]; int falhou; } lgCrProg[4][3];   // [glass][0 alone, 1 joined, 2 the flat middle of a wide one (Casa, 2026-12-28)]
// Built when first asked for: a glass that is not in use costs nothing.
static int lgCrPronto(int st, int fu) {
  static const char *const nome[4][3] = { { "", "", "" }, { "cristal", "cristal-fusao", "cristal-meio" }, { "fume", "fume-fusao", "fume-meio" },
                                          { "opala", "opala-fusao", "opala-meio" } };
  char *fs;
  size_t n;
  int i;
  if (lgCrProg[st][fu].prog) return 1;
  if (lgCrProg[st][fu].falhou || !lgPronto()) return 0;
  n = sizeof LG_CR_VALORES + sizeof LG_CR_FS + 96;
  if ((fs = malloc(n)) != NULL) {
    snprintf(fs, n, "#version 300 es\n#define ST %d\n#define FU %d\n#define MEIO %d\n%s%s", st, fu == 1, fu == 2, LG_CR_VALORES, LG_CR_FS);
    lgCrProg[st][fu].prog = lgPrograma(nome[st][fu], LG_COMP_VS, fs);
    free(fs);
  }
  if (!lgCrProg[st][fu].prog) {
    printf("[lg] %s: the program was not built\n", nome[st][fu]);
    lgCrProg[st][fu].falhou = 1;
    return 0;
  }
  for (i = 0; i < LG_CU_NU; i++) lgCrProg[st][fu].loc[i] = glGetUniformLocation(lgCrProg[st][fu].prog, LG_CR_NOMES[i]);
  glUseProgram(lgCrProg[st][fu].prog);
  glUniform1i(lgCrProg[st][fu].loc[LG_CU_EA], 1); glUniform1i(lgCrProg[st][fu].loc[LG_CU_EB], 2); glUniform1i(lgCrProg[st][fu].loc[LG_CU_EP], 3);
  progAtual = -1;
  // Casa (2026-12-28): with the edge program, on the page that first shows this glass, and not on the frame a title opens.
  if (!fu) (void)lgCrPronto(st, 2);
  return 1;
}
// Which glass the Bubble is made of on this frame: 0 = the Bubble of before, 1 Crystal, 2 Smoked, 3 Opal. The
// settings' "Bubble glass" (ajustes_vidro_bolha, the same numbers), or files/dados/lg-bolha-vetro.txt
// (NUVIO_LG_BOLHA_VETRO), 0..3, to compare them on the TV without touching the settings; 2 forces the light one.
// CRYSTAL GIVES WAY TO SMOKED BY ITSELF, for as long as it lasts, where it would be too much: the app's light effects
// (gpunivel.c, which measures the frames) and a driver that refuses its program (Opal's too). And both Crystal and Opal do when the
// owner asks for it by hand: "Frosted glass" off or "Glass quality" on Performance promise smoked glass (vidroFume).
extern int ajustes_vidro_bolha(void) __attribute__((weak));   // weak, as ajustes_vidro_estilo
static int lgCr(void) {
  static int arq = -2;
  int v;
  if (arq == -2) {
    arq = lgArqInt("lg-bolha-vetro.txt", "NUVIO_LG_BOLHA_VETRO", 0, 3, -1);
    if (arq >= 0) printf("[lg] bolha vetro %d (file)\n", arq);
  }
  if (!lgBolha()) return 0;
  v = arq >= 0 ? arq : ajustes_vidro_bolha ? ajustes_vidro_bolha() : 1;
  if (v < 1 || v > 3) return 0;
  // (either of a glass's two programs refused counts: without the joined one the drop would lose its neck)
  if (vidroFume() || (v == 1 && efeitosLeves) || lgCrProg[v][0].falhou || lgCrProg[v][1].falhou) v = 2;
  return lgCrProg[v][0].falhou || lgCrProg[v][1].falhou ? 0 : v;
}
// THE TITLE'S TINT, for Opal and for every glass over live video: the dominant colour of the page's art (corviva: the
// picture, never the logo), held to 0.72 of its colour. With no picture on the page and no video (the settings) it is a
// plain grey, whatever title was there before. It glides (0.3 s time constant), and is there at once on a page that opens.
static void lgCrTinta(int video, float *o) {
  static float at[3] = { 0.45f, 0.45f, 0.46f };
  static unsigned quadro;
  static Uint32 antes;
  if (quadro != gfx_quadro_n) {
    const Uint32 agora = SDL_GetTicks();
    float alvo[3] = { 0.45f, 0.45f, 0.46f }, k = 1.0f - expf(-(float)(agora - antes) / 300.0f);
    CorvivaPaleta p;
    int i;
    if ((video || (lgBA.quadro == gfx_quadro_n && lgBA.para.tex)) && corviva_cena_paleta(&p)) {
      const float l = 0.2126f * p.acento[0] + 0.7152f * p.acento[1] + 0.0722f * p.acento[2];
      const float mx = fmaxf(p.acento[0], fmaxf(p.acento[1], p.acento[2])), mn = fminf(p.acento[0], fminf(p.acento[1], p.acento[2]));
      const float q = fminf(LG_CR_TINTA, LG_CR_TINTA_MAX * l / fmaxf(mx - mn, 0.001f));
      for (i = 0; i < 3; i++) alvo[i] = lgClamp(l + (p.acento[i] - l) * q, 0.0f, 1.0f);
    }
    if (gfx_quadro_n - quadro > 2u || anim_politica_reduzida) k = 1.0f;
    for (i = 0; i < 3; i++) at[i] = fabsf(alvo[i] - at[i]) < 0.003f ? alvo[i] : at[i] + (alvo[i] - at[i]) * k;
    quadro = gfx_quadro_n; antes = agora;
  }
  memcpy(o, at, sizeof at);
}
// THE PAGE'S OWN VEIL OVER ITS PICTURE at a point of the screen (0..1): how much of the picture shows there. The rules
// are the shaders' of the modes a backdrop is drawn with (gfx.c), written again here; without them the glass would
// read a picture that the page has darkened or faded away around it, and shine on a black corner.
static float lgCrVeu(const LgBolhaFonte *f, float sx, float sy) {
  float x, y, k = 1.0f;
  if (f->w <= 1.0f || f->h <= 1.0f) return 0.0f;
  x = (sx * NV_TELA_W - f->x) / f->w; y = (sy * NV_TELA_H - f->y) / f->h;
  if (x < -0.002f || x > 1.002f || y < -0.002f || y > 1.002f) return 0.0f;
  switch (f->modo) {
    case GFX_DETALHE: {
      const float a = 1.0f - lgSmooth(0.0f, 0.82f, x), b = lgSmooth(0.70f, 1.0f, y) * 0.92f;
      k = 1.0f - (1.0f - (1.0f - a) * (1.0f - b)) * f->foco;
      break;
    }
    case GFX_HERO: case GFX_HERO_CAM: {
      const float t = x / 0.45f;
      const float v = lgClamp((y - 0.820f) / 0.072f, 0, 1) * 0.25f + lgClamp((y - 0.892f) / 0.063f, 0, 1) * 0.40f + lgClamp((y - 0.955f) / 0.045f, 0, 1) * 0.35f;
      const float h = t >= 1.0f ? 0.0f : 1.0f - lgClamp(t / 0.22f, 0, 1) * 0.14f - lgClamp((t - 0.22f) / 0.24f, 0, 1) * 0.30f
                                              - lgClamp((t - 0.46f) / 0.30f, 0, 1) * 0.40f - lgClamp((t - 0.76f) / 0.24f, 0, 1) * 0.16f;
      k = (1.0f - v) * (1.0f - h);
      break;
    }
    case GFX_HERO_CHEIO: case GFX_HERO_CHEIO_CAM: {
      const float t = x / 0.65f;
      const float v = lgClamp((y - 0.64f) / 0.108f, 0, 1) * 0.35f + lgClamp((y - 0.748f) / 0.108f, 0, 1) * 0.40f + lgClamp((y - 0.856f) / 0.144f, 0, 1) * 0.25f;
      const float h = t >= 1.0f ? 0.0f : 1.0f - lgClamp(t / 0.22f, 0, 1) * 0.10f - lgClamp((t - 0.22f) / 0.24f, 0, 1) * 0.10f
                                              - lgClamp((t - 0.46f) / 0.30f, 0, 1) * 0.38f - lgClamp((t - 0.76f) / 0.24f, 0, 1) * 0.42f;
      k = (1.0f - v) * (1.0f - h);
      break;
    }
    case GFX_VITRINE: case GFX_VITRINE_DIN: {   // darkens towards black
      const float e = (1.0f - lgSmooth(0.0f, 0.62f, x)) * 0.80f * f->foco, b = lgSmooth(f->cor > 0.0f ? f->cor : 0.38f, 1.0f, y) * 0.72f * f->foco;
      const float d = lgSmooth(0.66f, 1.0f, y);
      k = (1.0f - e) * (1.0f - b) * (1.0f - f->pary * d * d);
      break;
    }
    case GFX_FUNDO:
      k = lgMix(0.92f, 0.05f, lgSmooth(0.16f, 0.98f, y)) * (1.0f - 0.66f * (1.0f - lgSmooth(0.0f, 0.46f, fminf(x, 1.0f - x))));
      break;
    default: break;
  }
  return lgClamp(k * f->a, 0.0f, 1.0f);
}
// What a glass of these is asked to be. Lengths in layout px on the screen; `ombra` in px of a 1080 line screen.
typedef struct {
  GfxRect s; float raio;          // the shape: the selection of a row, or the one shape
  float rRep;                     // its corner at rest (px of 1080): how domed it is comes from it, not from its size on the way
  float esc, luz, ombra, sombra;  // the scale it is drawn at, its lights, its shadow's radius and strength
  float opac, opacS, sel, tecla;  // opacity (of the bodies; of the selection), how lit the selection is, OK held
  float fr, ganho, cobre;         // the frame's share and the picture's (1 = the board's), the least cover
  float ganhoS, nit;              // the picture's share where it is selected; how much of its rim reads the sharp picture
  float opVideo;                  // the owner's glass opacity over the video (1 = as it is on the boards)
  int video, corpo;               // over live video; 1 = with its body, 0 = a lens on a body that is there
  float R;                        // the union's radius (layout px)
  int n; GfxRect c[4]; float cr[4], g[4];   // the bodies joined with it
  int rastro;                     // Casa (2026-12-27): 1 = they are the tails it draws out
} LgCrPed;
// WHAT LIES ON A MENU OR A WINDOW is not on the page: there the page is a dim shade behind a dark glass, and a lens that
// brought its sharp and bright picture back showed it as a coloured frame around a grey middle. So the surfaces drawn on
// this frame are remembered, and a selection on one of them reads the page as that glass does (0.61 of it), blurred. A
// body at rest loses the sharp rim alone: 0.45 of it is the surface itself showing through, so it is as dark already.
// (f is not scaled by the surface's opacity: what lies on it fades with it, and would show the lit rim while it opens)
static struct { GfxRect r; float f; } lgCrSup[4];
static int lgCrSupN;
static unsigned lgCrSupQuadro;
static void lgCrSupNota(GfxRect r, float f) {
  if (lgCrSupQuadro != gfx_quadro_n) { lgCrSupQuadro = gfx_quadro_n; lgCrSupN = 0; }
  if (f <= 0.0f || r.w <= 1.0f || r.h <= 1.0f) return;
  if (lgCrSupN == 4) { memmove(lgCrSup, lgCrSup + 1, sizeof lgCrSup - sizeof *lgCrSup); lgCrSupN = 3; }
  lgCrSup[lgCrSupN].r = r; lgCrSup[lgCrSupN++].f = f;
}
static void lgCrSobreSup(LgCrPed *p) {
  float f = 0.0f;
  int i;
  if (lgCrSupQuadro != gfx_quadro_n || p->s.w <= 1.0f || p->s.h <= 1.0f) return;
  for (i = 0; i < lgCrSupN; i++) {
    const GfxRect *r = &lgCrSup[i].r;
    const float w = fminf(p->s.x + p->s.w, r->x + r->w) - fmaxf(p->s.x, r->x), h = fminf(p->s.y + p->s.h, r->y + r->h) - fmaxf(p->s.y, r->y);
    if (w > 0.0f && h > 0.0f) f = fmaxf(f, lgCrSup[i].f * w * h / (p->s.w * p->s.h));   // by how much of it lies there: it may cross the edge
  }
  p->nit *= 1.0f - f; p->ganhoS *= lgMix(1.0f, 0.61f, f);
}
static float lgCrBomba(float r) { return fmaxf(fminf(r, 36.0f), 0.875f * r); }   // the boards': 36 of 36, 30 of 30, 26 of 26, 56 of 64
static void lgCrPed(LgCrPed *p, GfxRect s, float raio, float rRep, float esc, float opac, int video) {
  memset(p, 0, sizeof *p);
  p->s = s; p->raio = raio; p->rRep = rRep; p->esc = esc; p->luz = 1.0f; p->sombra = 1.0f; p->opac = p->opacS = opac;
  p->fr = 0.45f; p->ganho = p->ganhoS = p->nit = 1.0f; p->opVideo = vidroVideoAlfa() / 0.65f; p->video = video; p->corpo = 1;
}
// Casa (2026-12-27): the tails this selection draws out going up or down (gfx_lg_rastro.inc), if there are any.
static int lgRastroEm(GfxRect alvo, GfxRect *c, float *tondo, float *R);
static void lgCrRastro(LgCrPed *p) {
  float tondo[LG_RASTRO_N + 1];
  int i;
  if (p->n || !lgRastro.n || !(p->n = lgRastroEm(p->s, p->c, tondo, &p->R))) return;
  p->rastro = 1;
  for (i = 0; i < p->n; i++) { p->cr[i] = fmaxf(p->raio, 0.0f) + tondo[i]; p->g[i] = 1.0f; }
  p->raio = fmaxf(p->raio, 0.0f) + tondo[p->n];
}
// Casa (2026-12-28): the flat middle of a glass alone, in canvas px (left, top, right, bottom; y down): every px of it
// is further from the edge than the dome (uQ.y) and the widest rim effect (C_FAIXA, 22 u) reach. In a corner of radius r
// a box inset by m is only r - sqrt(2) * (r - m) from the arc, which gives m there. 0 = not wide enough to be worth it:
// four bands and a second program for a button would cost more than they save.
#define LG_CR_MEIO_PX 60000.0
static int lgCrMeio(const LgCrU *U, int *m) {
  const float lim = fmaxf(U->Q[1], 22.0f * U->Q[0]) + 1.0f, r = U->Sr[0], in = r > lim ? r - (r - lim) * 0.70710678f : lim;
  m[0] = (int)ceilf(fmaxf(U->Sc[0] - U->Sc[2] + in, 0.0f)); m[1] = (int)ceilf(fmaxf(U->Sc[1] - U->Sc[3] + in, 0.0f));
  m[2] = (int)floorf(fminf(U->Sc[0] + U->Sc[2] - in, U->S[0])); m[3] = (int)floorf(fminf(U->Sc[1] + U->Sc[3] - in, U->S[1]));
  return m[2] - m[0] >= 64 && m[3] - m[1] >= 64 && (m[2] - m[0]) * (double)(m[3] - m[1]) >= LG_CR_MEIO_PX;
}
static void lgCrUniformes(const GLint *loc, const LgCrU *U, int fu) {
  glUniform2fv(loc[LG_CU_S], 1, U->S);
  if (fu) { glUniform1i(loc[LG_CU_N], U->N); glUniform4fv(loc[LG_CU_BC], 4, U->Bc); glUniform4fv(loc[LG_CU_BR], 4, U->Br); }
  glUniform4fv(loc[LG_CU_SC], 1, U->Sc); glUniform4fv(loc[LG_CU_SR], 1, U->Sr); glUniform4fv(loc[LG_CU_Q], 1, U->Q);
  glUniform4fv(loc[LG_CU_P], 1, U->P); glUniform4fv(loc[LG_CU_W], 1, U->W); glUniform4fv(loc[LG_CU_A], 1, U->A);
  glUniform3fv(loc[LG_CU_TIN], 1, U->Tin); glUniform4fv(loc[LG_CU_O], 1, U->O);
  glUniform4fv(loc[LG_CU_RA], 1, U->Ra); glUniform4fv(loc[LG_CU_RB], 1, U->Rb); glUniform4fv(loc[LG_CU_RP], 1, U->Rp); glUniform4fv(loc[LG_CU_EM], 1, U->Em);
  glUniform4fv(loc[LG_CU_V], 6, U->V); glUniform4fv(loc[LG_CU_CL], 1, U->Cl); glUniform4fv(loc[LG_CU_CF], 1, U->Cf);
}
// 1 = drawn (or nothing of it on the screen), -1 = it could not.
static int lgCrDesenha(const LgCrPed *p, float bomba) {
  const float dpx = (float)telaW / NV_TELA_W, dpy = (float)telaH / NV_TELA_H, u = telaH / 1080.0f * p->esc, om = p->ombra * u;
  const int st = lgCr(), fu = p->n > 0;
  float bx0 = p->s.x, by0 = p->s.y, bx1 = p->s.x + p->s.w, by1 = p->s.y + p->s.h, mL, mT, mB;
  int x0, y0, x1, y1, devW, devH, i;
  const GLint *loc;
  GLuint nitida = 0;
  LgCrU U;
  if (!st || !lgCrPronto(st, fu)) return -1;
  if (fmaxf(p->opac, p->opacS) <= 0.001f || p->s.w <= 1.0f || p->s.h <= 1.0f || u <= 0.0f) return 1;
  for (i = 0; i < p->n; i++) {
    bx0 = fminf(bx0, p->c[i].x); by0 = fminf(by0, p->c[i].y);
    bx1 = fmaxf(bx1, p->c[i].x + p->c[i].w); by1 = fmaxf(by1, p->c[i].y + p->c[i].h);
  }
  // The shadow is 0 from 0.75 of its radius on, and lies 0.45 of it lower; past the shape itself one px of antialias
  // (and, joined, what the union swells to: a quarter of its radius at most).
  mL = 2.0f + (p->sombra > 0.004f ? 0.75f * om : 0.0f); mT = 2.0f + (p->sombra > 0.004f ? 0.30f * om : 0.0f); mB = 2.0f + (p->sombra > 0.004f ? 1.20f * om : 0.0f);
  if (fu) { const float q = 0.25f * p->R * dpx; mL += q; mT += q; mB += q; }
  x0 = (int)floorf(bx0 * dpx - mL); x1 = (int)ceilf(bx1 * dpx + mL);
  y0 = (int)floorf(by0 * dpy - mT); y1 = (int)ceilf(by1 * dpy + mB);
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > telaW) x1 = telaW;
  if (y1 > telaH) y1 = telaH;
  devW = x1 - x0; devH = y1 - y0;
  if (devW < 1 || devH < 1) return 1;
  memset(&U, 0, sizeof U);
  U.st = st; U.fu = fu; U.N = p->n;
  U.S[0] = (float)devW; U.S[1] = (float)devH;
  U.Sc[0] = (p->s.x + p->s.w * 0.5f) * dpx - x0; U.Sc[1] = (p->s.y + p->s.h * 0.5f) * dpy - y0;
  U.Sc[2] = p->s.w * 0.5f * dpx; U.Sc[3] = p->s.h * 0.5f * dpy;
  U.Sr[0] = fminf(fmaxf(p->raio, 0.0f) * dpx, fminf(U.Sc[2], U.Sc[3])); U.Sr[1] = U.Sr[2] = p->R * dpx;
  for (i = 0; i < p->n; i++) {
    float *bc = &U.Bc[4 * i], *br = &U.Br[4 * i];
    bc[0] = (p->c[i].x + p->c[i].w * 0.5f) * dpx - x0; bc[1] = (p->c[i].y + p->c[i].h * 0.5f) * dpy - y0;
    bc[2] = p->c[i].w * 0.5f * dpx; bc[3] = p->c[i].h * 0.5f * dpy;
    br[0] = fminf(fmaxf(p->cr[i], 0.0f) * dpx, fminf(bc[2], bc[3])); br[2] = p->g[i];
  }
  if (p->rastro) { U.Sr[2] = 1e5f; U.Sr[3] = 1.0f; }   // a tail is of the selection's own glass, as lit as it is
  U.Q[0] = u; U.Q[1] = fmaxf((bomba > 0.0f ? bomba : lgCrBomba(p->rRep)) * u, 1.0f); U.Q[2] = fmaxf(om, 1.0f); U.Q[3] = p->sombra > 0.004f && om > 0.0f ? p->sombra : 0.0f;
  U.P[0] = p->luz; U.P[1] = p->video ? 1.0f : 0.0f; U.P[2] = p->opVideo; U.P[3] = p->tecla;
  U.W[0] = p->fr; U.W[1] = p->ganho; U.W[2] = (float)p->corpo; U.W[3] = lgFio() ? 1.0f : 0.0f;
  U.A[0] = p->opac; U.A[1] = p->opacS; U.A[2] = p->sel; U.A[3] = p->cobre;
  U.O[0] = (float)x0; U.O[1] = (float)y0; U.O[2] = 1.0f / telaW; U.O[3] = 1.0f / telaH;
  U.Em[3] = p->ganhoS;
  if (st != 2 && !p->video) {
    // The page's picture, exactly as lgBolhaDesenha takes it (two copies while one gives way to the next).
    float ma = 0.0f, mb = 0.0f, fundo[3];
    lgBolhaAmbQuadro();
    lgBolhaAmbUv(&lgBA.de, U.Ra); lgBolhaAmbUv(&lgBA.para, U.Rb);
    if (lgBA.quadro == gfx_quadro_n) {
      const float t = lgBA.andando ? lgClamp(lgBA.t, 0.0f, 1.0f) : 1.0f, s = t * t * (3.0f - 2.0f * t);
      if (lgBA.tPara) { mb = s; U.Em[1] = s; if (lgBA.andando && lgBA.tDe) { ma = 1.0f - s; U.Em[0] = 1.0f; } }
      else if (lgBA.andando && lgBA.tDe) { ma = 1.0f - s; U.Em[0] = 1.0f; }
      if (U.Em[0] > 0.0f) { U.amb[0] = lgBA.tDe; U.amb[1] = lgBA.de.ver; }
      if (U.Em[1] > 0.0f) { U.amb[2] = lgBA.tPara; U.amb[3] = lgBA.para.ver; }
      if (st == 1 && p->fr > 0.1f) {
        // One sharp picture at a time: while one gives way to the next the old one leaves in the first half and the new
        // one comes in the second. And it follows the frame's share, so no rim turns sharp from one frame to the next.
        const int velha = U.Em[0] > 0.0f && s < 0.5f;
        const LgBolhaFonte *f = velha ? &lgBA.de : &lgBA.para;
        const float forca = (U.Em[0] > 0.0f ? fabsf(1.0f - 2.0f * s) : U.Em[1] > 0.0f ? s : 0.0f) * lgSmooth(0.1f, 0.3f, p->fr) * p->nit;
        if (forca > 0.0f && f->tex && lgTexVer[f->tex & 1023u] == f->ver && (velha || U.Em[1] > 0.0f)) {
          nitida = f->tex; U.Em[2] = forca; U.amb[4] = nitida; U.amb[5] = f->ver;
          memcpy(U.Rp, velha ? U.Ra : U.Rb, sizeof U.Rp);
        }
      }
    }
    for (i = 0; i < 6; i++) {
      const float sx = (x0 + devW * 0.5f * (i % 3)) / telaW, sy = (y0 + (float)devH * (i / 3)) / telaH;
      const float luz[4] = { 1.0f - sx, sx, 1.0f - sy, sy };
      float k = 0.0f, va = lgBA.veuQuadro == gfx_quadro_n ? lgBA.veu[3] : 0.0f, kf;
      int c, r;
      for (c = 0; c < 3; c++) {   // under the picture: the page's colour, with the immersive theme the title's lights
        float l = 0.0f;
        for (r = 0; r < 4; r++) l += 0.5f * luz[r] * nv_ambiente_viva[r][c];
        fundo[c] = lgMix(nv_cor_fundo_viva[c], l, lgClamp(nv_ambiente_forca, 0.0f, 1.0f) * 0.72f);
      }
      if (ma > 0.0f) k += ma * lgCrVeu(&lgBA.de, sx, sy);
      if (mb > 0.0f) k += mb * lgCrVeu(&lgBA.para, sx, sy);
      kf = k * (1.0f - va);       // and a veil laid over the whole page since (lgBA.veu)
      for (c = 0; c < 3; c++) U.V[4 * i + c] = kf < 0.999f ? (fundo[c] * (1.0f - k) * (1.0f - va) + lgBA.veu[c] * va) / (1.0f - kf) : 0.0f;
      U.V[4 * i + 3] = kf;
    }
  }
  if (st == 3 || p->video) lgCrTinta(p->video, U.Tin);
  lgBolhaCorte(p->s, mL / dpx, mT / dpy, mB / dpy, x0, y0, U.Cl, U.Cf);
  gfx_lg_vidros++;
  lgCausa[LG_C_DIRETO]++;
  gfx_lg_mpx += devW * (double)devH / 1e6;
  GFX_OUTRO_INI();
  {
    // The same care as lgBolhaDesenha: the app's quad buffer, blend, viewport, units and program are put back.
    GLint vp[4], vboAnt = 0;
    int meio[4];
    loc = lgCrProg[st][fu].loc;
    glGetIntegerv(GL_VIEWPORT, vp);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vboAnt);
    glViewport(x0, telaH - y1, devW, devH);
    glEnable(GL_BLEND);
    lgMisturaTela();
    glUseProgram(lgCrProg[st][fu].prog);
    lgCrUniformes(loc, &U, fu);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, nitida ? nitida : lgBlank);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, U.Em[1] > 0.0f ? lgBA.tPara : lgBlank);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, U.Em[0] > 0.0f ? lgBA.tDe : lgBlank);
    glBindBuffer(GL_ARRAY_BUFFER, lgVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    if (lgModo() & 2) {
    } else if (!fu && !(lgModo() & 4096) && lgCrMeio(&U, meio) && lgCrPronto(st, 2)) {
      // Casa (2026-12-28): a wide glass in five pieces, cut on whole px and none over another: the edge program on the
      // four bands round it, the short one in its flat middle. The same canvas for all, so the cut of the page's own
      // scissor (a list, a window) is kept by meeting it with each piece.
      const int W = devW, H = devH, base = telaH - y1;
      const int peca[5][4] = { { 0, 0, W, meio[1] }, { 0, meio[3], W, H }, { 0, meio[1], meio[0], meio[3] },
                               { meio[2], meio[1], W, meio[3] }, { meio[0], meio[1], meio[2], meio[3] } };
      const GLboolean cortado = glIsEnabled(GL_SCISSOR_TEST);
      GLint sc[4];
      int k;
      glGetIntegerv(GL_SCISSOR_BOX, sc);
      glEnable(GL_SCISSOR_TEST);
      for (k = 0; k < 5; k++) {
        int a0 = x0 + peca[k][0], a1 = x0 + peca[k][2], b0 = base + H - peca[k][3], b1 = base + H - peca[k][1];
        if (cortado) {
          if (a0 < sc[0]) a0 = sc[0];
          if (b0 < sc[1]) b0 = sc[1];
          if (a1 > sc[0] + sc[2]) a1 = sc[0] + sc[2];
          if (b1 > sc[1] + sc[3]) b1 = sc[1] + sc[3];
        }
        if (k == 4) { glUseProgram(lgCrProg[st][2].prog); lgCrUniformes(lgCrProg[st][2].loc, &U, 0); }
        if (a1 <= a0 || b1 <= b0) continue;
        glScissor(a0, b0, a1 - a0, b1 - b0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
      }
      glScissor(sc[0], sc[1], sc[2], sc[3]);
      if (!cortado) glDisable(GL_SCISSOR_TEST);
    } else glDrawArrays(GL_TRIANGLES, 0, 3);
    lgSujarLayout(x0 * (float)NV_TELA_W / telaW, y0 * (float)NV_TELA_H / telaH, devW * (float)NV_TELA_W / telaW, devH * (float)NV_TELA_H / telaH);
    lgAnotaVidro(x0, y0, devW, devH, lgJuntaV(2166136261u, &U, sizeof U), fmaxf(p->opac, p->opacS));
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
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
// px of a 1080 line screen for one layout px of something drawn at `esc`: the boards' measures are of its size at rest.
static float lgCr1080(float v, float esc) { return v * 1080.0f / NV_TELA_H / fmaxf(esc, 0.05f); }
// How far the shadow goes, from the corner at rest: a pill 22 (the selection alone 16), a row of a list 14, the player's disc 26.
static float lgCrOmbra(float r, int pill, int lente) { return !pill ? 14.0f : lente ? 16.0f : r > 50.0f ? 26.0f : 22.0f; }
// A button's body on its own. rRep, pill: its corner at rest (px of 1080), and whether that is half its height.
static int lgCrCorpo(GfxRect c, float raioPx, float rRep, int pill, float esc, int video, float opac, int alto) {
  LgCrPed p;
  lgCrPed(&p, c, raioPx, rRep, esc, opac, video);
  p.ombra = alto ? 14.0f : lgCrOmbra(rRep, pill, 0);
  lgCrSobreSup(&p);
  if (alto) p.luz = 0.55f;   // a card drawn as a button: the boards' panel
  return lgCrDesenha(&p, alto ? 20.0f : 0.0f);
}
// The lens on its own: a row of a list, the bar's section, a button of a row that is not one liquid shape.
static int lgCrLente(GfxRect c, float raioPx, float rRep, int pill, float esc, int video, float opac, float fraco, float tecla, float cobre, float sobre, int alto) {
  LgCrPed p;
  lgCrPed(&p, c, raioPx, rRep, esc, opac, video);
  p.corpo = 0; p.sel = lgMix(1.0f, 0.42f, fraco); p.luz = lgMix(alto ? 0.55f : 1.0f, 0.55f, fraco);
  p.ombra = lgMix(alto ? 14.0f : lgCrOmbra(rRep, pill, !lgFusao.aberto), 4.0f, fraco);   // loose in a row of bodies: the shadow they were joined with
  p.sombra = 1.0f - lgClamp(sobre, 0.0f, 1.0f);   // the body it lies on casts its own
  p.tecla = tecla;
  p.fr = 0.45f * (1.0f - lgClamp(cobre, 0.0f, 1.0f));   // on a body, that body is not the page: only the copy is read
  lgCrSobreSup(&p);
  lgCrRastro(&p);   // Casa (2026-12-27)
  return lgCrDesenha(&p, alto ? 20.0f : 0.0f);
}
// The selection with the bodies of its row, ALWAYS in one drawing, moving or still: there is no moment at which one
// way of drawing gives way to another. As lgFusaoDesenha otherwise (which bodies, how far each is joined).
// 1 = drawn, with every body of the row; 0 = nothing to join: nothing was drawn.
static int lgCrFusao(GfxRect s, float raioPx, float rRep, int pill, float esc, int video, float opac, float fraco, float tecla) {
  const float R = lgFusaoRaio() * NV_TELA_H / 1080.0f * esc;
  const int st = lgCr();
  float opb = 0.0f, kb = 0.0f;
  int i, j, vb = 0;
  LgCrPed p;
  if (!st || R < 1.0f || opac <= 0.001f || s.w <= 1.0f || s.h <= 1.0f || !lgCrPronto(st, 1)) return 0;
  lgCrPed(&p, s, raioPx, rRep, esc, 0.0f, video);
  for (i = 0; i < lgFusao.n && p.n < LG_FUSAO_N; i++) {
    float perto = 1e9f, G = R, g;
    if (lgFusao.corpo[i].feito) continue;
    for (j = 0; j < lgFusao.n; j++)
      if (j != i) perto = fminf(perto, lgFusaoDist(lgFusao.corpo[i].c, lgFusao.corpo[j].c));
    if (perto >= 2.0f && perto < R) G = perto;
    g = 1.0f - lgSmooth(0.5f * G, G, lgFusaoDist(s, lgFusao.corpo[i].c));
    if (g <= 0.002f) continue;
    if (p.n && (fabsf(lgFusao.corpo[i].k - kb) > 0.02f * kb || fabsf(lgFusao.corpo[i].opac - opb) > 0.004f || lgFusao.corpo[i].video != vb)) continue;
    if (!p.n) { kb = lgFusao.corpo[i].k; opb = lgFusao.corpo[i].opac; vb = lgFusao.corpo[i].video; }
    p.c[p.n] = lgFusao.corpo[i].c; p.cr[p.n] = lgFusao.corpo[i].raioPx; p.g[p.n++] = g;
    lgFusao.corpo[i].feito = 1;
  }
  if (!p.n) return 0;
  lgFusaoSolta();   // the bodies that are not joined, under it
  p.opac = opb; p.opacS = opac; p.video = vb || video; p.R = R;   // the selection over a video hole never covers it
  p.sel = lgMix(1.0f, 0.42f, fraco); p.tecla = tecla; p.ombra = lgCrOmbra(rRep, pill, 0);
  lgCrSobreSup(&p);
  return lgCrDesenha(&p, 0.0f) > 0;
}
