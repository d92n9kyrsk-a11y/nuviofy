// Casa (2026-12-24): THE PEARL ("Perla"), the glass the owner chose on the third board ("Bolla in movimento", direction
// 1). He turned the Bubble's second round down with "non devi inventarti niente devi solo adattare", so nothing here is
// ours: the shader is the board's own FS_B (engine.js), the three materials are its B_DARK, B_CLEAR and B_FOCUS, the
// shadows its shadow() calls, every number as written there. The board is 1920 px wide with K = 1.5, so a length of
// `n * K` there is n * 1.5 px at 1080p here (lgPerlaK), whatever the height of the control: the app's controls keep
// their own heights (a button is about 83 px where the board's is 66) and the lights keep the board's widths.
//
// What differs from the board, and why:
//  - the board blurs its whole frame once (sigma 4.5 K) and every glass reads that picture. Here a glass reads the
//    shared copy of the frame (lgTela), which has mipmaps: nine readings in a 3 x 3 binomial at the level whose texel
//    is 1.18 sigma wide, 1.14 sigma apart, add up to the same sigma (w * w / 4 + d * d / 2). No second picture, no pass.
//  - the board's shadow is a quad of its own under the glass; here it is in the same pass (same erfc, same numbers),
//    so a glass and its shadow are one canvas and one drawing.
//  - uVis and uShrink are always 1 and 0 in direction 1, so they are gone; the split of the colours at the rim is
//    skipped on the pixels where it moves a reading by less than an eighth of a pixel.
//  - a glass is drawn through the kept canvases of the glass of before (lgDesenha): at rest it costs one textured quad,
//    and while its page scrolls it is carried or held like that glass, with no copy of the frame. A lens on its way is
//    drawn straight on the frame instead (lgDesenha), as nothing of it can be kept.
//  - over the live video there is no picture to read: the same body without the reading (its emission alone), laid
//    with the video through it (uV), with its line, contour and shadow, as the board's notes ask.
static const char LG_PERLA_FS[] =
  "#version 300 es\n"
  "precision highp float;\n"
  "uniform vec2 uRes;uniform vec2 uPos;uniform vec2 uSize;uniform vec2 uOrg;uniform float uScl;\n"
  "uniform vec2 uC;uniform vec2 uHf;uniform float uR;\n"
  "uniform highp sampler2D uTex;uniform float uTexOn;uniform float uBlur;uniform float uSig;uniform float uK;\n"
  "uniform float uRefH;uniform float uRefA;uniform float uFits;uniform float uDisp;\n"
  "uniform vec4 uFace;uniform vec3 uEm;uniform vec3 uGlint;uniform float uHigh;uniform float uCont;uniform float uContDir;\n"
  "uniform float uBevel;uniform float uPress;uniform float uAlpha;uniform vec3 uSh;\n"
  "out vec4 o;\n"
  "const vec3 LW=vec3(.2126,.7152,.0722);\n"
  "float sdRR(vec2 p,vec2 hs,float r){vec2 q=abs(p)-(hs-vec2(r));return length(max(q,0.))-r+min(max(q.x,q.y),0.);}\n"
  "vec2 gradRR(vec2 p,vec2 hs,float r){vec2 q=abs(p)-(hs-vec2(r));vec2 s=vec2(p.x<0.?-1.:1.,p.y<0.?-1.:1.);\n"
  " if(q.x>=0.||q.y>=0.){vec2 m=max(q,0.);return s*m/max(length(m),1e-5);}\n"
  " float gx=step(q.y,q.x);return s*vec2(gx,1.-gx);}\n"
  "float cInt(float t,float w){float u=clamp(t,0.,w);return u-u*u/(2.*w);}\n"
  // Their FS_SHADOW's erfc2.
  "float erfc2(float x){float s=x<0.?-1.:1.;x=abs(x);float t=1./(1.+.3275911*x);\n"
  " float y=1.-(((((1.061405429*t-1.453152027)*t)+1.421413741)*t-.284496736)*t+.254829592)*t*exp(-x*x);return .5*(1.-s*y);}\n"
  // q: a point of the canvas (px from its top left). Their mix(sharp, blurred, uBlur), out of the one copy of the frame.
  "vec3 smp(vec2 q){\n"
  " vec2 uv=(uPos+vec2(q.x,uSize.y-q.y))/uRes;vec3 s=vec3(0.);\n"
  " if(uBlur<.999)s=textureLod(uTex,uv,0.).rgb;\n"
  " if(uBlur>.001){float l=log2(max(1.18*uSig,1.));vec2 d=1.14*uSig/uRes;\n"
  "  vec3 b=4.*textureLod(uTex,uv,l).rgb\n"
  "   +2.*(textureLod(uTex,uv+vec2(d.x,0.),l).rgb+textureLod(uTex,uv-vec2(d.x,0.),l).rgb\n"
  "       +textureLod(uTex,uv+vec2(0.,d.y),l).rgb+textureLod(uTex,uv-vec2(0.,d.y),l).rgb)\n"
  "   +textureLod(uTex,uv+d,l).rgb+textureLod(uTex,uv-d,l).rgb\n"
  "   +textureLod(uTex,uv+vec2(d.x,-d.y),l).rgb+textureLod(uTex,uv+vec2(-d.x,d.y),l).rgb;\n"
  "  s=mix(s,b*.0625,uBlur);}\n"
  " return s;}\n"
  "void main(){\n"
  // The canvas is a rectangle of the screen or a kept texture, at full size or smaller (uOrg, uScl: lgDesenhaCache).
  " vec2 l=(gl_FragCoord.xy-uOrg)*uScl;vec2 co=vec2(l.x,uSize.y-l.y);vec2 p=co-uC;\n"
  " float sd=sdRR(p,uHf,uR);float inw=max(-sd,0.);float cov=clamp(.5-sd/uScl,0.,1.);\n"
  " vec2 n=gradRR(p,uHf,uR);float tang=abs(n.x);float facing=-n.y;\n"
  " float cw=.75*uK;float ext=(cInt(max(sd+.5,0.),cw)-cInt(max(sd-.5,0.),cw))*uCont*mix(1.,tang,uContDir);\n"
  // Their shadow(rect, sigma, oy, alpha), under the glass and never under its body.
  " float as=0.;if(uSh.z>0.)as=erfc2(sdRR(p-vec2(0.,uSh.y),uHf,uR)/(uSh.x*1.41421356))*uSh.z*(1.-cov);\n"
  " if(cov<=0.&&ext<=0.003){o=vec4(0.,0.,0.,as*uAlpha);return;}\n"
  " float hm=min(uHf.x,uHf.y);float bev,am;\n"
  " if(uFits>.5){bev=min(uRefH,.5*hm);am=min(uRefA,hm);}else{float ls=min(1.,hm/max(uRefH,.001));bev=uRefH*ls;am=uRefA*ls;}\n"
  " float bx=1.-clamp(inw/max(bev,.001),0.,1.);float mag=bev>.001?am*(1.-sqrt(max(1.-bx*bx,0.))):0.;\n"
  " vec2 disp=n*(-mag);\n"
  " vec3 rf=vec3(0.);\n"
  " if(uTexOn>.5){if(abs(uDisp)*mag>.25){float ds=uDisp*.5;"
  "rf=vec3(smp(co+disp*(1.+ds)).r,smp(co+disp).g,smp(co+disp*(1.-ds)).b);}else rf=smp(co+disp);}\n"
  " float Y=dot(rf,LW);float tl=clamp(Y*(1.+uFace.z*(1.-Y)),0.,1.);vec3 tr=vec3(tl*uFace.y)+(rf-vec3(Y))*uFace.w;"
  "vec3 face=clamp(uEm*uFace.x+tr,0.,1.);\n"
  " float bd=16.*uK;float shf=6.*uK*facing;float pen=2.*shf;float lead=pen>.001?smoothstep(0.,pen,inw):1.;"
  "float fall=1.-smoothstep(0.,bd,inw-shf);float wf=smoothstep(0.,1.,facing*.5+.5);"
  "float bs=clamp(lead*fall*mix(1.,wf,.5)*uBevel,0.,1.);\n"
  " vec3 res=max(face-tr*bs,vec3(0.));\n"
  " float gw=1.2*uK;float gp=clamp(1.-inw/gw,0.,1.)+.21*clamp(1.-inw/(gw*4.),0.,1.);float glint=clamp(uHigh*.252*(1.-tang)*gp,0.,1.);\n"
  " float rl=dot(res,LW);vec3 gt=vec3(uGlint.x)+res*uGlint.y+(res-vec3(rl))*uGlint.z;res=max(mix(res,gt,glint),vec3(0.));\n"
  " if(uPress>0.){float rad=max(uHf.x,uHf.y);res+=vec3(.24*uPress*(1.-smoothstep(0.,rad,length(p))));}\n"
  " vec3 fin=clamp(res,0.,1.);\n"
  " float a=cov*uAlpha;float ga=a+ext*uAlpha*(1.-cov);o=vec4(fin*a,ga+(1.-ga)*as*uAlpha);}\n";

enum { LG_PE_RES, LG_PE_POS, LG_PE_SIZE, LG_PE_ORG, LG_PE_SCL, LG_PE_C, LG_PE_HF, LG_PE_R, LG_PE_TEXON, LG_PE_BLUR, LG_PE_SIG,
       LG_PE_K, LG_PE_REFH, LG_PE_REFA, LG_PE_FITS, LG_PE_DISP, LG_PE_FACE, LG_PE_EM, LG_PE_GLINT, LG_PE_HIGH, LG_PE_CONT,
       LG_PE_CONTDIR, LG_PE_BEVEL, LG_PE_PRESS, LG_PE_ALPHA, LG_PE_SH, LG_PE_N };
static const char *const LG_PERLA_NOMES[LG_PE_N] = {
  "uRes", "uPos", "uSize", "uOrg", "uScl", "uC", "uHf", "uR", "uTexOn", "uBlur", "uSig", "uK", "uRefH", "uRefA", "uFits",
  "uDisp", "uFace", "uEm", "uGlint", "uHigh", "uCont", "uContDir", "uBevel", "uPress", "uAlpha", "uSh" };
static GLuint lgPerlaProg;
static GLint lgPerlaLoc[LG_PE_N];
static int lgPerlaFalhou;

// The board's materials (engine.js): face = emission, transmission, lift, chroma. Floats only: mixed and hashed as such.
typedef struct { float face[4], em[3], glint[3], cont, cdir, refH, refA, fits, blur, bevel, disp; } LgPerlaMat;
#define LG_PERLA_MAT_N ((int)(sizeof(LgPerlaMat) / sizeof(float)))
static const LgPerlaMat LG_PERLA_DARK = {   // B_DARK: the bar, a menu, a window
  { 1.0f, 0.52625f, 0.583f, 1.005f }, { 32 / 255.0f, 32 / 255.0f, 32 / 255.0f }, { 1.6f, 0.0f, 2.85f },
  0.88f, 1.0f, 20.0f, 60.0f, 1.0f, 1.0f, 0.036f, 0.0f };
static const LgPerlaMat LG_PERLA_CLEAR = {   // B_CLEAR: the buttons and the clock
  { 0.126f, 0.954f, 0.0f, 1.057f }, { 1.0f, 1.0f, 1.0f }, { 2.34f, 3.58f, 0.78f },
  0.36f, 1.0f, 20.0f, 50.0f, 0.0f, 0.0f, 0.0f, -0.3f };
static const LgPerlaMat LG_PERLA_FOCUS = {   // B_FOCUS: the selection
  { 0.5647f, 0.4368f, 0.243f, 0.962f }, { 253 / 255.0f, 252 / 255.0f, 253 / 255.0f }, { 1.6f, 0.0f, 2.85f },
  0.43f, 0.77f, 20.0f, 60.0f, 1.0f, 1.0f, 0.036f, -0.3f };
// One glass as it is drawn. k: the board's K in device px. sh: its shadow (sigma and offset down in device px, alpha;
// sigma 0 = none). tex: 1 where it reads the page.
struct LgPerlaDes { LgPerlaMat m; float k, press, sh[3], tex; };
typedef struct LgPerlaDes LgPerlaDes;

// The board's mixMat: every number by t, `fits` at the half.
static LgPerlaMat lgPerlaMix(const LgPerlaMat *a, const LgPerlaMat *b, float t) {
  LgPerlaMat r;
  const float *pa = (const float *)a, *pb = (const float *)b;
  float *pr = (float *)&r;
  int i;
  for (i = 0; i < LG_PERLA_MAT_N; i++) pr[i] = lgMix(pa[i], pb[i], t);
  r.fits = t < 0.5f ? a->fits : b->fits;
  return r;
}
// The glass in use: 0 Classico (the glass of before), 1 Perla, 2 Bolla. The owner's choice in the settings ("Stile del
// vetro", ajustes_vidro_estilo), read every time, so it is followed at once; gfx_vidro_estilo fixes it from the code
// (-1 gives it back to the settings) and lg-vidro.txt in files/dados (NUVIO_LG_VIDRO on the desktop) for a test.
extern int ajustes_vidro_estilo(void) __attribute__((weak));   // weak: a test that links gfx.c with its own stubs has none
static int lgVidroAjuste = -1;   // -1 = what the settings say
int gfx_vidro_estilo(int e) { const int era = lgVidroAjuste; if (e >= -1 && e <= 2) lgVidroAjuste = e; return era; }
static int lgVidroEstilo(void) {
  static int arq = -2;
  if (arq == -2) {
    arq = lgArqInt("lg-vidro.txt", "NUVIO_LG_VIDRO", 0, 2, -1);
    if (arq >= 0) printf("[lg] vidro %d (arquivo)\n", arq);
  }
  return arq >= 0 ? arq : lgVidroAjuste >= 0 ? lgVidroAjuste : ajustes_vidro_estilo ? ajustes_vidro_estilo() : 1;
}
static int lgPerla(void) { return !lgPerlaFalhou && lgVidroEstilo() == 1; }
// Built at the first glass. If the driver refuses it, the glass of before draws everything from then on.
static int lgPerlaPronto(void) {
  int i;
  if (lgPerlaProg) return 1;
  if (lgPerlaFalhou || !lgPronto()) return 0;
  lgPerlaProg = lgPrograma("perla", LG_COMP_VS, LG_PERLA_FS);
  if (!lgPerlaProg) { printf("[lg] perla: programa nao montou, vidro de antes\n"); fflush(stdout); lgPerlaFalhou = 1; return 0; }
  for (i = 0; i < LG_PE_N; i++) lgPerlaLoc[i] = glGetUniformLocation(lgPerlaProg, LG_PERLA_NOMES[i]);
  glUseProgram(lgPerlaProg);
  glUniform1i(glGetUniformLocation(lgPerlaProg, "uTex"), 0);
  progAtual = -1;
  return 1;
}
static float lgPerlaK(void) { return 1.5f * (float)telaH / 1080.0f; }

// What lgUniformes does for the library's program, for this one: the canvas (L, in the units lgPerlaDesenha sets: one
// unit is one layout px) and the glass being drawn (lgPerlaAtual). At full size on the canvas's own corner, opaque: the
// callers move those three (lgOrigemPoe, lgEscalaPoe, lgPerlaAlfa).
static void lgPerlaUniformes(float (*L)[4]) {
  const LgPerlaDes *d = lgPerlaAtual;
  const LgPerlaMat *m = &d->m;
  const float u = L[LG_uUnit][0];
  glUseProgram(lgPerlaProg);
  glUniform2f(lgPerlaLoc[LG_PE_RES], (float)telaW, (float)telaH);
  glUniform2f(lgPerlaLoc[LG_PE_POS], floorf(L[LG_uBackBox][0] * telaW + 0.5f), floorf(L[LG_uBackBox][1] * telaH + 0.5f));
  glUniform2f(lgPerlaLoc[LG_PE_SIZE], L[LG_uSize][0], L[LG_uSize][1]);
  glUniform2f(lgPerlaLoc[LG_PE_ORG], 0.0f, 0.0f);
  glUniform1f(lgPerlaLoc[LG_PE_SCL], 1.0f);
  glUniform2f(lgPerlaLoc[LG_PE_C], L[LG_uCenter][0] * u, L[LG_uCenter][1] * u);
  glUniform2f(lgPerlaLoc[LG_PE_HF], L[LG_uHalf][0] * u, L[LG_uHalf][1] * u);
  glUniform1f(lgPerlaLoc[LG_PE_R], L[LG_uCorners][0] * u);
  glUniform1f(lgPerlaLoc[LG_PE_TEXON], d->tex);
  glUniform1f(lgPerlaLoc[LG_PE_BLUR], m->blur);
  glUniform1f(lgPerlaLoc[LG_PE_SIG], 4.5f * d->k);   // their blur of the frame, sigma 4.5 K
  glUniform1f(lgPerlaLoc[LG_PE_K], d->k);
  glUniform1f(lgPerlaLoc[LG_PE_REFH], m->refH * d->k); glUniform1f(lgPerlaLoc[LG_PE_REFA], m->refA * d->k);
  glUniform1f(lgPerlaLoc[LG_PE_FITS], m->fits); glUniform1f(lgPerlaLoc[LG_PE_DISP], m->disp);
  glUniform4fv(lgPerlaLoc[LG_PE_FACE], 1, m->face); glUniform3fv(lgPerlaLoc[LG_PE_EM], 1, m->em);
  glUniform3fv(lgPerlaLoc[LG_PE_GLINT], 1, m->glint); glUniform1f(lgPerlaLoc[LG_PE_HIGH], lgFio() ? 0.6f : 0.0f);   // their uHigh
  glUniform1f(lgPerlaLoc[LG_PE_CONT], lgFio() ? m->cont : 0.0f);   // Casa (2026-12-26): no outline (lgFio), neither its line nor its contour
  glUniform1f(lgPerlaLoc[LG_PE_CONTDIR], m->cdir);
  glUniform1f(lgPerlaLoc[LG_PE_BEVEL], m->bevel); glUniform1f(lgPerlaLoc[LG_PE_PRESS], d->press);
  glUniform1f(lgPerlaLoc[LG_PE_ALPHA], 1.0f);
  glUniform3f(lgPerlaLoc[LG_PE_SH], d->sh[0], d->sh[1], d->sh[0] > 0.0f ? d->sh[2] : 0.0f);
}
// After lgUniformes, on whichever of the two programs it bound: where the canvas starts on the target and how many
// canvas px one px of the target is. (A uniform of the library's program must never be set while this one is bound.)
static void lgOrigemPoe(float x, float y) { glUniform2f(lgPerlaAtual ? lgPerlaLoc[LG_PE_ORG] : lgLocOrigem, x, y); }
static void lgEscalaPoe(float v) { glUniform1f(lgPerlaAtual ? lgPerlaLoc[LG_PE_SCL] : lgLocEscala, v); }
// Drawn straight on the frame, the fade is the shader's own (no target to fade through).
static void lgPerlaAlfa(float a) { glUniform1f(lgPerlaLoc[LG_PE_ALPHA], a); }
// The small inside of a large glass is drawn without its line and its contour: they are the band's (lgFaixa), drawn
// over it at full size, and stretched they would smear into the body.
static void lgPerlaSemFio(void) { glUniform1f(lgPerlaLoc[LG_PE_HIGH], 0.0f); glUniform1f(lgPerlaLoc[LG_PE_CONT], 0.0f); }
// How far past its canvas it reads the shared copy (lgMargemLeitura): the blur's level is 3 at 1080p, two levels around
// it and the filter's neighbour; the sharp reading stays inside.
static int lgPerlaMargem(void) { return lgPerlaAtual->m.blur > 0.0f ? 32 : 2; }
// The key of its kept canvas (lgChave): the material, the press and the shadow, which L does not hold.
// Casa (2026-12-26): and whether its line is drawn (lgFio): unticking the outline must not leave the canvas of before.
static Uint32 lgPerlaChave(Uint32 h) { return lgJunta(lgJuntaV(h, lgPerlaAtual, sizeof *lgPerlaAtual), (Uint32)lgFio()); }
// The resolution a canvas is drawn at (lgCabe). What costs is the glass itself, nine readings a pixel; the shadow
// around it is one erfc, counted a quarter. Twice the library's budget (its frost reads far more). Only the inside of
// a large glass is drawn smaller, and only where it shows the page blurred: a glass that shows it sharp (the buttons,
// a menu still growing out of one) would show the pixels.
static float lgPerlaCabe(float (*L)[4], int devW, int devH, int orc, float *borda, int *nBorda, float *bordaPx) {
  const float u = L[LG_uUnit][0], tela = (float)devW * devH;
  const float vidro = fminf(tela, (2.0f * L[LG_uHalf][0] * u + 6.0f) * (2.0f * L[LG_uHalf][1] * u + 6.0f));
  const float custo = vidro + 0.25f * (tela - vidro), o = 2.0f * (float)orc;
  float k;
  *nBorda = 0; *bordaPx = 0.0f;
  if (lgPerlaAtual->m.blur < 0.999f || custo <= o) return 1.0f;
  *nBorda = lgFaixa(L, devW, devH, 0.0f, borda, bordaPx);
  if (!*nBorda) return 1.0f;
  k = fmaxf(0.35f, sqrtf(fmaxf(o - *bordaPx, o / 3.0f) / custo));
  if (L[LG_uShadow][0] > 1e-3f) *nBorda = lgFaixa(L, devW, devH, 1.0f / k, borda, bordaPx);
  // No band (too thin for it): at full size, as its line and contour cannot be stretched.
  if (!*nBorda || k >= 1.0f) { *nBorda = 0; return 1.0f; }
  return k;
}

// THE LIGHT OF OK. The board: `okT = 0.12` at the key, the spring cupertino(0.5, 0) goes to 1 for as long as okT lasts
// and back to 0, and the selection takes `press = max(0, okS.x)`, a white glow of 0.24 from its middle. Held down, the
// same light stays for as long as the key does (the board has no long press; agreed with the owner's coordinator).
// In real time: the glass of before is slowed by lg-ritmo.txt, the Pearl's springs are the board's as they are.
static struct { float x, v, t; Uint32 ult; int era; } lgPerlaOk;
static void lgPerlaOkPasso(int tecla) {
  const Uint32 agora = SDL_GetTicks();
  float dt = (float)(Uint32)(agora - lgPerlaOk.ult) / 1000.0f, alvo;
  if (lgPerlaOk.ult == agora) return;
  lgPerlaOk.ult = agora;
  if (dt > 1.0f / 30.0f) dt = 1.0f / 30.0f;
  if (tecla && !lgPerlaOk.era) lgPerlaOk.t = 0.12f;
  lgPerlaOk.era = tecla;
  alvo = tecla || lgPerlaOk.t > 0.0f ? 1.0f : 0.0f;
  if (lgPerlaOk.t > 0.0f) lgPerlaOk.t -= dt;
  if (anim_politica_reduzida) { lgPerlaOk.x = alvo; lgPerlaOk.v = 0.0f; return; }
  lgMola(&lgPerlaOk.x, &lgPerlaOk.v, alvo, 2.0f * 3.14159265f / 0.5f, 1.0f, dt);
  // At rest within 1/500 (a glow of 0.24: under half a step of 255), so the lens is not drawn again for nothing.
  if (fabsf(lgPerlaOk.x - alvo) < 0.002f && fabsf(lgPerlaOk.v) < 0.02f) { lgPerlaOk.x = alvo; lgPerlaOk.v = 0.0f; }
}

static float lgFosco, lgMenuAlvo[2], lgJanelaCresce;   // (defined where lgSuperficie is, below)
static int lgDeBarra;
// One glass. c: its body on the screen (layout px, after the transforms), raioPx its corner. alvo: the size it is
// growing to (layout px), or NULL. barra: the bar over the hero, asked about and held as the bar of before.
// 1 = drawn (or nothing of it on the screen), -1 = not drawn, the glass of before does.
static int lgPerlaDesenha(const LgPerlaDes *d, GfxRect c, float raioPx, int video, float opac, const float *alvo, int barra) {
  const float dpx = (float)telaW / NV_TELA_W, dpy = (float)telaH / NV_TELA_H;
  const float hx = c.w * 0.5f, hy = c.h * 0.5f, r = fminf(fmaxf(raioPx, 0.0f), fminf(hx, hy));
  // Their shape(e, 3): the box and 3 px around it; with a shadow, as far as it goes (their sigma * 3 + |oy| + 2).
  const float mg = d->sh[0] > 0.0f ? d->sh[0] * 3.0f + fabsf(d->sh[1]) + 2.0f : 3.0f;
  float L[LG_N][4], reach;
  int x0, y0, x1, y1, devW, devH, i;
  LgPerlaDes dv = *d;
  if (!lgPerlaPronto()) return -1;
  if (opac <= 0.001f || c.w <= 1.0f || c.h <= 1.0f) return 1;
  // As wide and as tall wherever it sits (see lgBotao): a glass that scrolls with its page is carried, not drawn again.
  x0 = (int)floorf(c.x * dpx - mg); x1 = x0 + (int)ceilf(c.w * dpx + 2.0f * mg) + 1;
  y0 = (int)floorf(c.y * dpy - mg); y1 = y0 + (int)ceilf(c.h * dpy + 2.0f * mg) + 1;
  if (alvo && alvo[0] > 0.0f) {
    lgAlvoW = (int)ceilf(alvo[0] * dpx + 2.0f * mg) + 1; lgAlvoH = (int)ceilf(alvo[1] * dpy + 2.0f * mg) + 1;
    if (lgAlvoW > telaW) lgAlvoW = telaW;
    if (lgAlvoH > telaH) lgAlvoH = telaH;
  }
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > telaW) x1 = telaW;
  if (y1 > telaH) y1 = telaH;
  devW = x1 - x0; devH = y1 - y0;
  if (devW < 2 || devH < 2) { lgAlvoW = lgAlvoH = 0; return 1; }
  // L in layout px (one unit = dpx device px). The Pearl's program takes the canvas, the centre, the half sides and the
  // corner from it (lgPerlaUniformes); the rest is what the kept canvases go by: uBorderWidth, how far in the edge
  // drawn at full size reaches (the line ends 4.8 K in: 5 K); uShadow, that the small picture is laid outside the
  // edge too; uFrostBlur, that there is nothing fine behind it, so a large one rests at LG_REPOUSO.
  memset(L, 0, sizeof L);
  L[LG_uSize][0] = (float)devW; L[LG_uSize][1] = (float)devH;
  L[LG_uUnit][0] = dpx; L[LG_uDevicePx][0] = 1.0f / dpx; L[LG_uCssPx][0] = 1.0f;
  L[LG_uCenter][0] = ((c.x + hx) * dpx - x0) / dpx; L[LG_uCenter][1] = ((c.y + hy) * dpy - y0) / dpx;
  L[LG_uHalf][0] = hx; L[LG_uHalf][1] = hy * dpy / dpx;
  L[LG_uRadius][0] = r;
  for (i = 0; i < 4; i++) L[LG_uCorners][i] = r;
  L[LG_uBorderWidth][0] = 5.0f * dv.k / dpx;
  L[LG_uShadow][0] = dv.sh[0] > 0.0f && dv.sh[2] > 1e-3f ? 1.0f : 0.0f;
  L[LG_uFrostBlur][0] = dv.m.blur >= 0.999f ? 1.0f : 0.0f;
  dv.tex = video ? 0.0f : 1.0f;
  // What the blur reads past the canvas (a window has only 3 px around it): the copy is fresh that far.
  reach = !video && dv.m.blur > 0.0f ? ceilf(1.14f * 4.5f * dv.k) / dpx : 0.0f;
  if (barra) { lgPergunta = lgCadaBarra(); lgSeguraOk = 1; }
  lgPerlaAtual = &dv;
  i = lgDesenha(L, x0, y0, devW, devH, !video, reach, dpx, dpx, dpy, opac, 0);
  lgPerlaAtual = NULL;
  lgPergunta = 4u; lgSeguraOk = 0;
  lgAlvoW = lgAlvoH = 0;
  return i;
}
// A button's body or the selection, from lgBotao: rep and cor are its box at rest and its body, already on the screen
// (layout px), esc the scale they were drawn at.
static int lgPerlaBotao(const LgBotao *b, GfxRect rep, GfxRect cor, float esc, int video) {
  const float opac = lgClamp(b->a * gfx_opacidade_grupo, 0.0f, 1.0f), k = lgPerlaK(), raioPx = b->raio * cor.h;
  LgPerlaDes d;
  int r;
  // A body far taller than a control (a card drawn as a button): the board shows no such glass, so nothing is made up
  // for it and the glass of before draws it.
  if (rep.h > 1.9f * LG_GLISSE_H * esc) return -1;
  memset(&d, 0, sizeof d);
  d.k = k;
  if (!b->lente) {
    d.m = LG_PERLA_CLEAR;   // no shadow: the board's buttons have none
    if (video) lgCobre = lgCobreVideo();
    r = lgPerlaDesenha(&d, cor, raioPx, video, opac, NULL, 0);
    lgCobre = 1.0f;
    return r;
  }
  {
    // The selection: B_FOCUS over what is already there, with shadow(15 K, 0, 0.1). `fraco`: the focus is elsewhere
    // and the lens only marked the chosen item (the Home's bar); the board marks that item with a white fill of 0.08
    // and no glass (menu.c draws it), so the lens goes by that much.
    const float a = opac * (1.0f - lgClamp(b->fraco, 0.0f, 1.0f));
    if (!lgPerlaPronto()) return -1;   // before the ink below: no dark letters under a glass that is not the Pearl's
    if (a <= 0.001f) return 1;
    d.m = LG_PERLA_FOCUS;
    d.sh[0] = 15.0f * k; d.sh[2] = 0.1f;
    d.press = b->luz ? fmaxf(0.0f, lgPerlaOk.x) : 0.0f;
    gfx_tinta_lente(cor.x, cor.y, cor.w, cor.h, raioPx, a);
    if (video) lgCobre = lgCobreVideo();
    r = lgPerlaDesenha(&d, cor, raioPx, video, a, NULL, 0);
    lgCobre = 1.0f;
    return r;
  }
}
// A menu, a window or the bar, from lgSuperficie: t is it on the screen (layout px), escala the scale it is drawn at.
static int lgPerlaSuperficie(GfxRect t, float escala, float raio, int tipo, float a, int video) {
  const float k = lgPerlaK(), opac = lgClamp(a * gfx_opacidade_grupo, 0.0f, 1.0f);
  const int barra = tipo == 3;
  float alvo[2] = { 0.0f, 0.0f };
  LgPerlaDes d;
  int r;
  // A card: the board shows none. The glass of before draws it.
  if (tipo == 0) return -1;
  memset(&d, 0, sizeof d);
  d.k = k;
  d.m = LG_PERLA_DARK;
  if (barra) { d.sh[0] = 12.0f * k; d.sh[1] = 8.0f * k; d.sh[2] = 0.122f; }   // their shadow(bar, 12 K, 8 K, 0.122)
  else if (tipo == 2) {
    // The menu grows out of its button and covers it: mixMat(B_CLEAR, B_DARK, mv), its shadow 0.122 * mv. Out of the
    // clock the same: the Pearl's clock is a clear button too (ilha.c).
    const float mv = lgClamp(lgFosco, 0.0f, 1.0f);
    d.m = lgPerlaMix(&LG_PERLA_CLEAR, &LG_PERLA_DARK, mv);
    d.sh[0] = 12.0f * k; d.sh[1] = 8.0f * k; d.sh[2] = 0.122f * mv;
    if (lgMenuAlvo[0] > 0.0f) { alvo[0] = lgMenuAlvo[0] * 1.03f * escala; alvo[1] = lgMenuAlvo[1] * 1.03f * escala; }
  } else if (lgJanelaCresce > 1.0f) { alvo[0] = t.w * lgJanelaCresce; alvo[1] = t.h * lgJanelaCresce; }
  // (A window is not on the board: it takes the menu's material, and keeps the shadow its caller draws.)
  // What is written on it is not under a selection drawn before it.
  gfx_tinta_cobrir(t.x, t.y, t.w, t.h, 0);
  // Over the video a panel keeps the density it always had (there is text to read on it), the bar a control's.
  // Casa (2026-12-26): smoked by the setting on a page, a menu and a window cover what they hide (lgFumePiso).
  if (video) {
    const float tela[4] = { t.x, t.y, t.x + t.w, t.y + t.h };
    lgCobre = barra ? lgCobreVideo() : lgClamp(vidroVideoAlfa(), lgFumePiso(tipo, tela, 0.2f), 1.0f);
  }
  r = lgPerlaDesenha(&d, t, raio * t.h, video, opac, alvo, barra);
  lgCobre = 1.0f;
  return r;
}
