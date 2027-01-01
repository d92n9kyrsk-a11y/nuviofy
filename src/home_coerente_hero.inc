// Casa (2026-12-27): THE HIGHLIGHT OF THE COHERENT HOME (home_coerente.inc). Included by home.c right before desenhaHero.
// One card in three states that blend into each other (hcVal): the cover (cv 1), the low highlight that tells the title (cv 0)
// and the low one with logo and picture only (nu 1). The picture always hangs on the right edge, the text on the left one; what
// lies between them is the picture's own dark colour. Numbers are real px of 1920x1080, ANC() turns them into layout px.

typedef struct {
  const CatItem *ci;         // NULL = a folder or the friends' row
  const char *logo, *titulo, *dados, *trama;
  GLuint tlogo;
  int nome;                  // the title is written instead of the logo
  int pct, pctEspera;        // the green thumb: its value, or room kept for it
  const char *selo;
  float copia;               // light of facts and plot
  float luzTrama;            // of the plot alone, while it comes in (heroTrama)
} HcCopia;

// What is remembered of each picture: its dark colour, eased so it never flips, and how far it has come in.
typedef struct { unsigned long h; float rgb[3]; Uint32 em; int temCor; RevelaArte rv; } HcArteEst;
static HcArteEst *hcArteEst(const char *arte) {
  static HcArteEst tab[16];
  static int prox;
  const unsigned long h = arte && arte[0] ? tex_hash_public(arte) : 1ul;
  HcArteEst *e = NULL;
  const Uint32 agora = SDL_GetTicks();
  CorvivaPaleta p;
  float alvo[3] = { 0.105f, 0.105f, 0.115f };
  int tem = 0;
  for (int i = 0; i < 16; i++) if (tab[i].h == h) { e = &tab[i]; break; }
  if (!e) { e = &tab[prox]; prox = (prox + 1) % 16; memset(e, 0, sizeof *e); e->h = h; memcpy(e->rgb, alvo, sizeof alvo); }
  if (arte && arte[0]) {
    if (corviva_paleta(arte, &p) && p.ok) { memcpy(alvo, p.base, sizeof alvo); tem = 1; }
    else tem = cartazcor_obter(arte, alvo);
    if (!tem) memcpy(alvo, e->rgb, sizeof alvo);
  }
  { // 250 ms towards the new colour; at once if the card was not on screen a moment ago
    const float dt = e->em && agora - e->em < 200u ? (agora - e->em) / 1000.0f : 1.0f;
    const float k = tem && anim_politica_reduzida ? 1.0f : 1.0f - expf(-dt * 12.0f);
    for (int i = 0; i < 3; i++) e->rgb[i] += (alvo[i] - e->rgb[i]) * k; }
  e->temCor = tem; e->em = agora;
  return e;
}

// Where the picture sits in the card `v` (layout px).
static GfxRect hcRetImg(GfxRect v) {
  const float w = hcMix(fminf(ANC(hcMix(1010.0f, 1130.0f, hcVal.nu)), v.w), v.w, hcVal.cv);
  // RTL: the picture hangs on the left edge, the words on the right.
  return (GfxRect){ rtl_ativo() ? v.x : v.x + v.w - w, v.y, w, v.h };
}
static float hcRaio(void) { return ANC(HC_RAIO) * (hcTela() ? 1.0f - hcVal.cv : 1.0f); }

// The veil that joins picture and colour, on the left 44% of the picture: 65% of the colour at 16% of its width, none past 44%.
static void hcVeu(GfxRect v, GfxRect im, const float rgb[3], float a) {
  const int rtl = rtl_ativo();
  const float folga = rtl ? (v.x + v.w) - (im.x + im.w) : im.x - v.x;
  const float op = (1.0f - powf(hcVal.cv, 25.0f)) * anim_clamp(folga / ANC(36.0f), 0.0f, 1.0f) * a;
  if (op > 0.004f)   // borda 2 = full at the left, 3 = full at the right (gfx.h)
    gfx_rect(rtl ? (GfxRect){ im.x + im.w * 0.56f, v.y, im.w * 0.44f + 1.0f, v.h }
                 : (GfxRect){ im.x - 1.0f, v.y, im.w * 0.44f + 1.0f, v.h },
             0, GFX_VEU_CSS, 0.0f, rtl ? 3.0f : 2.0f, 1.0f, 0.0f, rgb[0], rgb[1], rgb[2], op);
}

// Colour, picture and veil. `dentro` = the caller has opened the card's rounded frame, so the corners are not drawn here.
static void hcArte(GfxRect v, const CatItem *item, const char *arte, int poster, int dentro, int grande, float a) {
  const float raio = dentro ? 0.0f : hcRaio(), cv = hcVal.cv;
  HcArteEst *e = hcArteEst(arte);
  GfxRect im = hcRetImg(v);
  GLuint t = 0;
  float aT;
  if (arte && arte[0]) {
    if (grande) t = poster ? tex_obter_larg(arte, 640.0f) : tex_obter_hero(arte);
    if (!t) t = tex_obter_larg(arte, NV_NUV2_PEQ_W);
    if (grande && !t && !tex_falhou(arte)) heroEsperaQuadro = 1;
  }
  aT = arte && arte[0] ? revela_arte(&e->rv, t != 0, SDL_GetTicks()) : 0.0f;
  if (a <= 0.004f) return;
  gfx_cor(v, raio / v.h, e->rgb[0], e->rgb[1], e->rgb[2], a);
  if (!t || aT <= 0.004f) return;
  if (home_proximo_desfocar(item, arte)) t = gfx_desfocado(t, arte);
  if (!t) return;
  if (poster) {
    // No landscape picture: the poster whole, as tall as the card, on its right edge. Never stretched to a banner.
    float ap = tex_aspecto(arte), h = v.h, w;
    if (ap <= 0.05f) ap = 2.0f / 3.0f;
    w = fminf(h * ap, im.w);
    gfx_tex_aspect_atual = ap;
    gfx_rect((GfxRect){ rtl_ativo() ? v.x : v.x + v.w - w, v.y, w, h }, t, GFX_VITRINE, 0.0f, 0.5f, 0.0f, raio / h, 0.0f, 0, 0, a * aT);
    gfx_tex_aspect_atual = 0.0f;
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(arte);
  // The low card shows 61% of a 16:9 picture: from its very top, or the ones with the subject up there lose the head.
  gfx_rect(im, t, GFX_VITRINE, 0.94f * cv, hcMix(0.0f, 0.30f, cv), 0.0f, raio / im.h, 0.0f, 0, 0, a * aT);
  gfx_tex_aspect_atual = 0.0f;
  hcVeu(v, im, e->rgb, a);
}

#define HC_PE_ESS     162.0f
// y of a line, from its place in the low card and on the cover (which is measured from the cover's foot, so Essential's taller
// one keeps the same block).
static float hcY(GfxRect v, float baixa, float capa) {
  return v.y + ANC(hcMix(baixa, capa + (hcTela() ? HC_PE_ESS : 0.0f), hcVal.cv));
}
static float hcBotoesY(void) { return hcTela() ? 654.0f : 644.0f; }
// The words' start edge: left in LTR, right in RTL.
static float hcX(GfxRect v) {
  const float pad = ANC(hcTela() ? hcMix(HC_PAD, 96.0f, hcVal.cv) : HC_PAD);
  return rtl_ativo() ? v.x + v.w - pad : v.x + pad;
}

// The facts: [thumb 68%] · [when, or S1 E5 and its name] · year · genre · length. Whole parts leave from the end when they do not fit.
static void hcDadosPartes(const CatItem *ci, char *dst, size_t n) {
  char ano[28] = "", dur[64] = "", quando[48] = "", ep[160] = "", data[32], gen[80] = "";
  const int segue = ci->progresso == 0 && (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) ||
                                           floppy_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb));
  const int cont = ci->progresso > 0 && ci->restanteMin > 0;
  const char *p[5];
  int np = 0;
  size_t o = 0;
  if (segue && cwo_e_futuro(ci->imdb) &&
      cwo_data_curta(cwo_estreia(ci->imdb), (long long)time(NULL) * 1000LL, ajustes_idioma(), 1, data, sizeof data))
    snprintf(quando, sizeof quando, i18n("ESTREIA %s"), data);
  else if (!cont && !segue && desc_em_breve_data(ci->imdb, 1, data, sizeof data))
    snprintf(quando, sizeof quando, i18n("LANÇAMENTO %s"), data);
  if (ci->temporada > 0 && (cont || segue || (ci->episodio > 0 && (ci->progresso > 0 || ci->nomeEpisodio[0]))))
    snprintf(ep, sizeof ep, "S%dE%d%s%s", ci->temporada, ci->episodio, ci->nomeEpisodio[0] ? NV_R_SEP : "", ci->nomeEpisodio);
  if (ci->meta[0]) {
    partirMeta(ci->meta, ano, sizeof ano, dur, sizeof dur);
    if (ano[0] && !dur[0])
      for (const char *c = ano; *c; c++) if (*c < '0' || *c > '9') { snprintf(dur, sizeof dur, "%s", ano); ano[0] = 0; break; }
  }
  if (ajustes_hero_genero() && ci->genero[0]) {   // "Filme · Terror": the type is already plain from the row and from the length
    const char *s = strstr(ci->genero, "\xc2\xb7");
    if (s) { s += 2; while (*s == ' ') s++; }
    snprintf(gen, sizeof gen, "%s", i18n(s && *s ? s : ci->genero));
  }
  if (quando[0]) p[np++] = quando;
  if (ep[0]) p[np++] = ep;
  if (ajustes_hero_ano() && ano[0]) p[np++] = ano;
  if (gen[0]) p[np++] = gen;
  if (ajustes_hero_duracao() && dur[0]) p[np++] = dur;
  dst[0] = 0;
  for (int i = 0; i < np; i++) {
    int k = snprintf(dst + o, n - o, "%s%s", o ? NV_R_SEP : "", p[i]);
    if (k < 0 || (size_t)k >= n - o) break;
    o += (size_t)k;
  }
}
// x is the start edge (left in LTR, right in RTL): the sequence
// [thumb pct] . facts [age badge] runs in the reading direction.
static void hcDadosDesenha(const HcCopia *c, float x, float y, float larg, float a) {
  char lin[420];
  float x0 = x, sW = 0.0f;
  const float dir = (float)rtl_sinal();
  if (a <= 0.004f) return;
  snprintf(lin, sizeof lin, "%s", c->dados ? c->dados : "");
  if (c->pct > 0 || c->pctEspera) {
    // The slot is as wide as two digits whether the value is there or not: when it lands nothing beside it moves.
    char pct[16];
    const float ic = ANC(32.0f), vao = ANC(10.0f);
    TxtLinha l;
    snprintf(pct, sizeof pct, "%d%%", c->pct > 0 ? c->pct : 88);
    sW = ic + vao + (float)txt_largura(TXT_R_CORPO_B, c->pct >= 100 ? "100%" : "88%");
    if (c->pct > 0) {
      l = txt_linha(TXT_R_CORPO_B, pct, 46, 208, 122, 255);
      gfx_icone((GfxRect){ dir > 0 ? x : x - ic, y + ((float)l.h - ic) * 0.5f, ic, ic }, "pl_thumbs-up", NV_R_VERDE, a);
      txt_desenhar_alpha(l, dir > 0 ? x + ic + vao : x - ic - vao - (float)l.w, y, a);
    }
    x += dir * sW;
    if (lin[0]) {
      // A line drops the spaces at its ends, so the gap around the dot is given here.
      l = txt_linha(TXT_R_CORPO, "\xc2\xb7", 235, 235, 238, 255);
      txt_desenhar_alpha(l, dir > 0 ? x + ANC(14.0f) : x - ANC(14.0f) - (float)l.w, y, a);
      x += dir * ((float)l.w + ANC(28.0f));
    }
  }
  if (c->selo) larg -= badge_largura(c->selo) + ANC(16.0f);
  if (lin[0]) {
    const float cabe = larg - fabsf(x - x0);
    char *u;
    while ((float)txt_largura(TXT_R_CORPO, lin) > cabe) {
      char *f = NULL;
      for (u = lin; (u = strstr(u, NV_R_SEP)) != NULL; u += strlen(NV_R_SEP)) f = u;
      if (!f) break;
      *f = 0;
    }
    { TxtLinha l = txt_linha_corta(TXT_R_CORPO, lin, 235, 235, 238, 255, cabe);
      txt_desenhar_alpha(l, dir > 0 ? x : x - (float)l.w, y, a);
      x += dir * (float)l.w;
      if (c->selo) (void)badge_desenhar(dir > 0 ? x + ANC(16.0f) : x - ANC(16.0f) - badge_largura(c->selo),
                                        y + ((float)l.h - BADGE_H) * 0.5f, c->selo, BADGE_NEUTRO, a); }
  } else if (c->selo) (void)badge_desenhar(x + dir * (fabsf(x - x0) > 0.0f ? ANC(16.0f) : 0.0f)
                                            - (dir < 0 ? badge_largura(c->selo) : 0.0f), y + ANC(4.0f), c->selo, BADGE_NEUTRO, a);
}

// Everything written on the card `v`. aTit is the light of the logo, aCopia of the rest; cin 1 = cinema, the trailer alone with the logo.
static void hcTexto(GfxRect v, const HcCopia *c, float aTit, float aCopia, float cin) {
  const float cv = hcVal.cv, nu = hcVal.nu, x = hcX(v);
  const float padX = rtl_ativo() ? (v.x + v.w) - x : x - v.x;
  const float larg = fminf(ANC(790.0f), v.w - 2.0f * padX);
  // With the plot switched off the lines come down to the middle; a text that is there all the same (a director's "known for",
  // the friends line) keeps its place.
  const int temTrama = ajustes_hero_sinopse() || (c->trama && c->trama[0]);
  const float e = ajustes_hero_escala_logo(), semTrama = temTrama ? 0.0f : ANC(hcMix(48.0f, 88.0f, cv));
  // An enlarged logo grows upwards on the cover; in the low card its height is the card's, only a wide one gets wider.
  const float altC = 170.0f * e;
  GfxRect b = { x, hcY(v, hcMix(34.0f, 78.0f, nu), 304.0f + 170.0f - altC) + semTrama * (1.0f - nu),
                ANC(hcMix(hcMix(480.0f, 720.0f, nu), 460.0f, cv) * e), ANC(hcMix(hcMix(120.0f, 190.0f, nu), altC, cv)) };
  b.w = fminf(b.w, hcMix(larg, v.w - 2.0f * padX, cv));   // in the low card never past the text's column: the faces start there
  if (rtl_ativo()) b.x = x - b.w;
  b.y += cin * ANC(hcMix(120.0f, 242.0f, cv));
  if (aTit > 0.004f) {
    const float ap = c->tlogo ? tex_aspecto(c->logo) : 0.0f;
    float pNome = 1.0f, pLogo = 1.0f;
    // Casa (2026-12-27): one wait for the logo, the app's (logoattesa.h). The name used to be written at once when the
    // logo's address was still unknown, then swapped for the drawing in one frame; now the two cross-fade.
    if (c->ci) logotitulo_passo(c->ci, c->logo, heroLogoMaxW(layoutHome(), 1), c->tlogo && ap > 0.05f, &pNome, &pLogo);
    if (c->titulo && c->titulo[0] && pNome > 0.004f && (c->ci || (c->nome && !(c->tlogo && ap > 0.05f)))) {
      const float ld = ANC(62.0f), h = txt_bloco_corta_crua(TXT_R_PAGINA, c->titulo, 255, 255, 255, -1, 0, larg, ld, 0.0f, 2);
      txt_bloco_corta_crua(TXT_R_PAGINA, c->titulo, 255, 255, 255, rtl_ativo() ? x - larg : x, b.y + (b.h - h) * hcMix(0.5f, 1.0f, cv), larg, ld,
                      aTit * pNome * (ajustes_esconder_logo_trailer() ? 1.0f - cin : 1.0f), 2);
    }
    if (c->tlogo && ap > 0.05f) {
      float h = b.h, w = h * ap;
      if (w > b.w) { w = b.w; h = w / ap; }
      gfx_tex_aspect_atual = 0.0f;
      // On the cover a wide logo rests on the facts; in the low card it stands in the middle of its box, as drawn.
      gfx_rect((GfxRect){ rtl_ativo() ? b.x + b.w - w : b.x, b.y + (b.h - h) * hcMix(0.5f, 1.0f, cv), w, h }, c->tlogo, tex_marca_escura(c->logo) ? GFX_MARCA : GFX_TEXTO,
               0, 0, 0, 0.0f, 1, 1, 1, aTit * pLogo * (ajustes_esconder_logo_trailer() ? 1.0f - cin : 1.0f));
    }
  }
  aCopia *= c->copia * (1.0f - nu) * (1.0f - cin);
  if (aCopia <= 0.004f) return;
  hcDadosDesenha(c, x, hcY(v, 176.0f, 500.0f) + semTrama, larg, aCopia);
  if (c->trama && c->trama[0])
    txt_bloco_corta(TXT_R_CORPO, c->trama, 255, 255, 255, rtl_ativo() ? x - larg : x, hcY(v, 224.0f, 548.0f), larg, ANC(40.0f), 0.88f * aCopia * (c->ci ? c->luzTrama : 1.0f), 2);
}

// While the next episode of a finished one is unknown the facts wait, then come in: "S1 E5" never flips to "S1 E6". `quem`: 0 the
// highlight, 1 the card, each with its own wait.
static float hcEspera(const CatItem *ci, int quem) {
  static struct { char de[sizeof ci->imdb]; Uint32 pronto; int esperou; } est[2];
  const Uint32 agora = SDL_GetTicks();
  if (ci->episodio <= 0) return 1.0f;
  if (strcmp(est[quem].de, ci->imdb)) { snprintf(est[quem].de, sizeof est[quem].de, "%s", ci->imdb); est[quem].pronto = 0; est[quem].esperou = 0; }
  if (continuar_pendente(ci)) { est[quem].esperou = 1; est[quem].pronto = 0; return 0.0f; }
  if (est[quem].esperou) { est[quem].pronto = agora ? agora : 1u; est[quem].esperou = 0; }
  if (est[quem].pronto && agora - est[quem].pronto < 160u) return (agora - est[quem].pronto) / 160.0f;
  est[quem].pronto = 0;
  return 1.0f;
}
// The copy of a title. `principal` = the one that stays on screen: it alone records the session's logo and the live colour.
static void hcCopiaTitulo(HcCopia *c, int idx, int principal, float aTexto) {
  static CatItem ep[2];
  static char dados[2][420];
  const CatItem *ci = cat_item_exato(idx);
  const char *lg;
  memset(c, 0, sizeof *c);
  c->copia = c->luzTrama = 1.0f;
  if (!ci) return;
  if (principal) c->copia = hcEspera(ci, 0);
  if (ci->episodio > 0) ci = continuar_efetivo(ci, &ep[principal]);
  if (!ci) return;
  c->ci = ci;
  lg = !principal || detail_aberto() || player_aberto() ? artehero_logo_sessao(ci) : artehero_logo_sessao_observar(ci);
  c->logo = lg;
  c->tlogo = lg && lg[0] ? tex_obter_logo_larg_qualquer(lg, heroLogoMaxW(layoutHome(), 1)) : 0;
  if (principal) {
    if (lg && lg[0] && !c->tlogo && !tex_falhou(lg)) heroEsperaQuadro = 1;
    if (!heroTempo.id[0]) heroTempoInicio(heroAtual);
    if (!strcmp(heroTempo.id, ci->imdb)) {
      titulo_tempo_logo(&heroTempo, "hero", lg, c->tlogo, aTexto * heroEntra > 0.05f);
      if (aTexto * c->copia > 0.05f) titulo_tempo_info(&heroTempo, "hero", ci, 0);
    }
    if (lg) corviva_definir_logo(lg, CORVIVA_HOME);
  }
  c->titulo = ci->titulo;
  hcDadosPartes(ci, dados[principal], sizeof dados[principal]);
  c->nome = heroNomeLogo(ci, lg && tex_falhou(lg) ? NULL : lg, c->tlogo != 0, desc_tmdb_idioma());
  if (c->nome && c->tlogo && ci->titulo[0]) {
    // The logo is in another language: the title the card shows opens the facts.
    char t[420];
    snprintf(t, sizeof t, "%.180s%s%.200s", ci->titulo, dados[principal][0] ? NV_R_SEP : "", dados[principal]);
    snprintf(dados[principal], sizeof dados[principal], "%s", t);
  }
  c->dados = dados[principal];
  if (ajustes_hero_notas()) { c->pct = heroPolegar(ci); c->pctEspera = c->pct <= 0 && heroPolegarEspera(ci); }
  if (ci->classificacao[0] && ajustes_selo_idade() && ci->episodio <= 0) c->selo = ci->classificacao;
  if (ajustes_hero_sinopse()) c->trama = heroTrama(ci, &c->luzTrama);
}

// ---------------------------------------------------------------- folders and the friends' row: the same card, other words
static void hcCopiaPasta(HcCopia *c, const ColFolder *f) {
  static char leg[160], con[300];
  const int dir = !strcasecmp(f->group, "Directors"), det = ajustes_hero_pasta_detalhes();
  memset(c, 0, sizeof *c);
  c->copia = 1.0f; c->titulo = f->title; c->nome = 1;
  if (dir) {
    const char *m = diretor_meta(f->title), *k = diretor_conhecido(f->title);
    diretor_pedir(f->title);
    if (det) {
      c->dados = m;
      if (k && k[0]) { snprintf(con, sizeof con, i18n("Conhecido por  %s"), k); c->trama = con; }
    }
    return;
  }
  if (f->logo[0]) {
    c->logo = artehero_url_logo_larg(f->logo, NV_COLLECTION_HERO_LOGO_MAX_W + 40.0f);
    c->tlogo = c->logo ? tex_obter_logo_larg(c->logo, NV_COLLECTION_HERO_LOGO_MAX_W + 40.0f) : 0;
    c->nome = !c->logo || tex_falhou(c->logo);
  }
  if (det) {
    snprintf(leg, sizeof leg, i18n("%d %s · OK para explorar"), f->nSources, i18n(f->nSources == 1 ? "lista" : "listas"));
    c->dados = leg;
  }
}
static const char *hcPastaArte(const ColFolder *f) { return f->editorial ? f->hero : colecaoArteUrl(f); }
static void hcPasta(GfxRect v, const ColFolder *f, int dentro, float a, float aTexto) {
  HcCopia c;
  if (!f) return;
  hcArte(v, NULL, hcPastaArte(f), 0, dentro, 1, a);
  hcCopiaPasta(&c, f);
  hcTexto(v, &c, aTexto, aTexto, 0.0f);
}
static void hcSocial(GfxRect v, const CatItem *p, float a, float aTexto) {
  HcCopia c;
  char autoria[240];
  memset(&c, 0, sizeof c);
  c.copia = 1.0f; c.nome = 1;
  if (p) {
    const char *arte = arte_hero_do_item(p), *acao = p->socialAcao[0] ? i18n(p->socialAcao) : "";
    const char *nome = p->socialNome[0] && strcmp(p->socialNome, "Amigo") ? p->socialNome : NULL;
    if (arte) corviva_definir(arte, CORVIVA_HOME);
    hcArte(v, p, arte, arte && p->poster[0] && !strcmp(arte, p->poster), 0, 1, a);
    snprintf(autoria, sizeof autoria, "%s%s%s", nome ? nome : "", nome && acao[0] ? NV_R_SEP : "", acao);
    c.dados = autoria; c.titulo = p->titulo;
    c.logo = p->logo[0] ? artehero_url_logo_larg(p->logo, 520) : NULL;
    c.tlogo = c.logo ? tex_obter_larg(c.logo, 520) : 0;
    c.nome = !c.logo || tex_falhou(c.logo);
    if (ajustes_hero_sinopse()) c.trama = p->sinopse;
  } else {
    hcArte(v, NULL, NULL, 0, 0, 1, a);
    c.titulo = i18n("Boas histórias conectam.");
    c.dados = i18n("SUA COMUNIDADE");
    c.trama = i18n("Descubra o que seus amigos estão vendo.\nUma nova recomendação pode começar aqui.");
  }
  hcTexto(v, &c, aTexto, aTexto, 0.0f);
}

static GfxRect hcRetLayout(void) {
  const GfxRect q = hcRet();
  return (GfxRect){ ANC(q.x), ANC(q.y), ANC(q.w), ANC(q.h) };
}
static void hcPublicaRet(GfxRect r) { heroArteRect = hcRetImg(r); }

// The highlight speaks of something that is not a title: 1 = drawn. A folder is drawn here only once it has come in whole
// (colA); while it comes in or leaves, hcDesenhaHero moves it together with the title.
static int hcOutro(float saida) {
  const Fileira *f = !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras ? &fileiras[foco.fileira] : NULL;
  const GfxRect r = hcRetLayout();
  static int dono = -1;
  static Uint32 desde, visto;
  const Uint32 agora = SDL_GetTicks();
  const float a = hcVal.ha;
  float aT = (1.0f - saida) * a;
  int chave;
  if (!f || (f->tipo != FILEIRA_SOCIAL && f->tipo != FILEIRA_CATALOGOS)) return 0;
  if (f->tipo == FILEIRA_CATALOGOS) {
    const ColFolder *p = foco.coluna >= 0 && foco.coluna < f->n ? col_folder(f->folders[foco.coluna]) : NULL;
    if (!p) return 0;
    if (!p->editorial) {
      const float d = (r.w + ANC(HC_GAP)) * colOff;
      if (colA < 1.0f || colSel < 0) return 0;
      hcPublicaRet(r);
      if (a <= 0.004f) return 1;
      if (hcPastaArte(p)[0]) corviva_definir(hcPastaArte(p), CORVIVA_HOME);
      if (colOff == 0.0f) { hcPasta(r, col_folder(colSel), 0, a, aT); return 1; }
      gfx_moldura_abrir(r, hcRaio());
      if (colAnt >= 0) { GfxRect v = r; v.x += homeDir() * (d - (float)colPasso * (r.w + ANC(HC_GAP))); hcPasta(v, col_folder(colAnt), 1, a, aT); }
      { GfxRect v = r; v.x += homeDir() * d; hcPasta(v, col_folder(colSel), 1, a, aT); }
      gfx_moldura_fechar();
      return 1;
    }
  }
  // Editorial folders and friends have no slide of their own: the words come in over the card in a moment.
  chave = foco.fileira * 4096 + foco.coluna;
  if (dono != chave || agora - visto > 200u) { dono = chave; desde = agora; }
  visto = agora;
  if (!anim_politica_reduzida) aT *= anim_suave(anim_clamp((agora - desde) / 220.0f, 0.0f, 1.0f));
  hcPublicaRet(r);
  if (a <= 0.004f) return 1;
  if (f->tipo == FILEIRA_CATALOGOS) hcPasta(r, col_folder(f->folders[foco.coluna]), 0, a, aT);
  else {
    const int i = fileiraItemIndice(f, foco.coluna);
    hcSocial(r, i >= 0 ? cat_item_exato(i) : NULL, a, aT);
  }
  return 1;
}

// The trailer in the highlight: the still picture darkens, the hole opens, and the veil that keeps the words readable returns on
// top. In the low card the video takes the picture's place, on the cover the whole card.
static void hcTrailer(GfxRect r, const float rgb[3], float aTrailer) {
  GfxRect f = hcRetImg(r);
  const float cv = hcVal.cv, cobre = aTrailer < 0.5f ? aTrailer * 2.0f : (1.0f - aTrailer) * 2.0f;
  if (f.y < 0.0f) { f.h += f.y; f.y = 0.0f; }
  if (f.y + f.h > NV_TELA_H) f.h = NV_TELA_H - f.y;
  if (f.h <= 1.0f) return;
  if (aTrailer >= 0.5f) gfx_furo_raio(f, hcRaio() / f.h);
  if (cobre > 0.004f) gfx_cor(f, hcRaio() / f.h, HC_NERO, cobre);
  hcVeu(r, f, rgb, 1.0f);
  if (cv > 0.004f) {
    // Italian trailers carry the AGCOM pictograms on their lower left, right under the words: that side stays nearly opaque.
    const float a = 0.97f * aTrailer * cv, w = r.w * 0.30f;
    gfx_moldura_abrir(r, hcRaio());
    if (rtl_ativo()) {
      gfx_cor((GfxRect){ r.x + r.w - w, r.y, w, r.h }, 0.0f, rgb[0], rgb[1], rgb[2], a);
      gfx_rect((GfxRect){ r.x + r.w - w - r.w * 0.32f, r.y, r.w * 0.32f, r.h }, 0, GFX_VEU_CSS, 0.0f, 3.0f, 1.0f, 0.0f, rgb[0], rgb[1], rgb[2], a);
    } else {
      gfx_cor((GfxRect){ r.x, r.y, w, r.h }, 0.0f, rgb[0], rgb[1], rgb[2], a);
      gfx_rect((GfxRect){ r.x + w, r.y, r.w * 0.32f, r.h }, 0, GFX_VEU_CSS, 0.0f, 2.0f, 1.0f, 0.0f, rgb[0], rgb[1], rgb[2], a);
    }
    gfx_moldura_fechar();
  }
}

static void hcDesenhaHero(float saida) {
  const GfxRect r = hcRetLayout();
  const float cv = hcVal.cv, a = hcVal.ha, pX = r.w + ANC(HC_GAP), cin = trailercinema_t(&heroCinema);
  const CatItem *ci = cat_item_exato(heroAtual);
  const char *arteA = arte_por_identidade(heroAtual, 2), *arteB = arte_por_identidade(heroAnterior, 2);
  const CatItem *cAnt = cat_item_exato(heroAnterior);
  const int posA = ci && arteA && ci->poster[0] && !strcmp(arteA, ci->poster);
  const int posB = cAnt && arteB && cAnt->poster[0] && !strcmp(arteB, cAnt->poster);
  const int comPasta = colA > 0.0f && colSel >= 0;
  const int anda = heroDesliza < 1.0f && (heroDeslizaDir || heroVertDir) && heroAnterior != heroAtual && !comPasta;
  const int troca = !anda && heroSai > 0.004f && heroAnterior != heroAtual;
  // Nuviofy's cover shows the next cards at its sides, so there the cards themselves travel.
  const int cartas = anda && heroDeslizaDir && cv > 0.98f && !hcEssencial() && !ajustes_home_opera();
  const float e = anda ? hcCurva(heroDesliza) : 1.0f, kP = comPasta ? anim_suave(colA) : 0.0f;
  float aTexto = (1.0f - saida) * a, xT = 0.0f, yT = 0.0f, xP = 0.0f, yP = 0.0f, aTrailer;
  GfxRect vAtu = r, vAnt = r, vP = r;
  HcCopia cp, ca;
  const int dentro = (anda && !cartas) || (comPasta && kP > 0.0f);
  if (arteA && colQuer < 0) corviva_definir(arteA, CORVIVA_HOME);
  if (heroTardeItem >= 0 && (heroTardeItem != heroAtual || !arteA || tex_obter_hero(arteA))) heroTardeItem = -1;
  hcPublicaRet(r);
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras && fileiras[foco.fileira].tipo == FILEIRA_HEROI_DIVIDIDO) aTexto = 0.0f;
  hcCopiaTitulo(&cp, heroAtual, 1, aTexto);
  if (a <= 0.004f) return;
  if (anda && heroVertDir) { vAtu.y += (float)heroVertDir * r.h * (1.0f - e); vAnt.y -= (float)heroVertDir * r.h * e; }
  else if (anda) { vAtu.x += homeDir() * (float)heroDeslizaDir * pX * (1.0f - e); vAnt.x -= homeDir() * (float)heroDeslizaDir * pX * e; }
  if (comPasta) {   // the folder arrives as the next card and pushes the title out, and the other way round
    if (colVert) { yP = (float)colVert * r.h * (1.0f - kP); yT = -(float)colVert * r.h * kP; }
    else { xP = homeDir() * (float)colDir * pX * (1.0f - kP); xT = -homeDir() * (float)colDir * pX * kP; }
    vAtu.x += xT; vAtu.y += yT; vP.x += xP; vP.y += yP;
  }

  // Pictures.
  if (cartas) {
    const float d = (float)heroDeslizaDir * (1.0f - e);
    desenhaCartaNuv(r, heroAnterior, d - (float)heroDeslizaDir, a, 1);
    desenhaCartaNuv(r, heroAtual, d, a, 1);
    desenhaVizinhasNuv(r, d, heroDeslizaDir, a * (1.0f - saida));
  } else {
    if (dentro) gfx_moldura_abrir(r, hcRaio());
    if (anda || troca) hcArte(vAnt, cAnt, arteB, posB, dentro, 1, a);
    hcArte(vAtu, ci, arteA, posA, dentro, 1, a * (troca ? anim_suave(heroEntra) : 1.0f));
    if (comPasta) hcPasta(vP, col_folder(colSel), 1, a, aTexto);
    if (dentro) gfx_moldura_fechar();
    // At the sides on Nuviofy's cover; elsewhere they are only asked for in advance, so the next key finds its picture ready.
    if (!comPasta) desenhaVizinhasNuv(r, 0.0f, 0, hcEssencial() || ajustes_home_opera() ? 0.0f
                                      : a * (1.0f - saida) * anim_clamp(cv * 3.0f - 2.0f, 0.0f, 1.0f));
  }
  gfx_tex_aspect_atual = 0.0f;
  aTrailer = heroTrailerFade > 0.005f && heroTrailerItem == heroAtual && !heroTrailerNoCartao && !anda && !comPasta ? heroTrailerFade : 0.0f;
  if (aTrailer > 0.0f) hcTrailer(r, hcArteEst(arteA)->rgb, aTrailer * a);
  if (ajustes_home_opera() && !hcTela() && cv * operaAro.val > 0.004f)
    gfx_anel(r, hcRaio() / r.h, ANC(NV_OPERA_ARO), 1.0f, 1.0f, 1.0f, 0.90f * cv * operaAro.val * a);

  // Words. They ride their own card; on the spot they give way one after the other.
  { const float yB = bordaPag.x, aBt = anim_clamp((cv - 0.6f) / 0.4f, 0.0f, 1.0f);
    float aA = aTexto, aB = 0.0f;
    if (anda) aB = aTexto;
    else if (troca) {
      aA *= anim_suave(anim_clamp((heroEntra - 0.40f) / 0.60f, 0.0f, 1.0f));
      aB = aTexto * anim_suave(anim_clamp(1.0f - heroEntra / 0.40f, 0.0f, 1.0f));
    }
    if (cartas) {   // gone before a card shows its small logo at the side
      aA *= anim_suave(anim_clamp((0.70f - (1.0f - e)) / 0.40f, 0.0f, 1.0f));
      aB *= anim_suave(anim_clamp((0.70f - e) / 0.40f, 0.0f, 1.0f));
    }
    vAtu.y += yB; vAnt.y += yB;
    if (dentro) gfx_moldura_abrir(r, hcRaio());
    if (aB > 0.004f && cAnt) {
      hcCopiaTitulo(&ca, heroAnterior, 0, aB);
      hcTexto(vAnt, &ca, aB, aB, cin);
      if (aBt > 0.004f) desenhaBotoesNuviofy(cAnt, hcX(vAnt), hcY(vAnt, 330.0f, hcBotoesY()), ANC(NV_R_ALT_COMANDO), aB * aBt * (1.0f - cin), 0);
    }
    if (aA > 0.004f && !(comPasta && kP >= 1.0f)) {
      hcTexto(vAtu, &cp, aA, aA, cin);
      if (aBt > 0.004f && ci) desenhaBotoesNuviofy(ci, hcX(vAtu), hcY(vAtu, 330.0f, hcBotoesY()), ANC(NV_R_ALT_COMANDO), aA * aBt * (1.0f - cin), 1);
    }
    if (dentro) gfx_moldura_fechar();
  }
  { const int n = heroNLista();
    const float ab = aTexto * (1.0f - cin) * fmaxf(0.0f, 1.0f - (1.0f - cv) * 4.0f);
    if (n > 0 && ab > 0.004f) desenhaBarrasHero(r.x + r.w * 0.5f, hcY(r, HC_H + 20.0f, hcTela() ? 746.0f : HC_H_CAPA + 20.0f), n, ab);
    if (n > 0 && focoHero && ci) {
      itemFoco.indice = heroAtual;
      itemFoco.rect = heroArteRect;
      itemFoco.arte = arteDoItem(ci, NULL);
      itemFoco.titulo = ci->titulo;
      itemFoco.genero = ci->genero;
      itemFoco.meta = ci->meta;
      publicarItemFoco();
    } }
}

// hcPrima past the first row: the highlight is not drawn, and the swap of its title lives in its drawing. Here it happens at
// once, as soon as the small picture the blurred page needs is there, so the page, the accent and the next key follow the focus.
static void hcTrocaOculta(void) {
  if (heroDesejado >= 0 && heroDesejado != heroAtual) {
    const char *arte = arte_por_identidade(heroDesejado, 2);
    if (arte && arte[0] && !tex_obter_larg(arte, NV_NUV2_PEQ_W) && SDL_GetTicks() - heroDesejadoEm < NV_HERO_ESPERA_MS) return;
    heroAnterior = heroAtual;
    heroAtual = heroDesejado;
    nuvCtxFil = nuvDesFil; nuvCtxCol = nuvDesCol;
  }
  heroDesejado = -1;
  heroDirDesejado = heroDirVDesejado = heroDeslizaDir = heroVertDir = heroEstourou = 0;
  heroSai = 0.0f; heroEntra = heroDesliza = 1.0f;
  nuvOff = nuvVel = 0.0f;
  { const char *arte = arte_por_identidade(heroAtual, 2);
    if (arte && colQuer < 0) corviva_definir(arte, CORVIVA_HOME); }
}
