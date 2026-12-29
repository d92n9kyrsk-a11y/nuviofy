// Casa (2026-12-27): the clock of the coherent home (home_coerente.inc). Included by home.c once the rows can be measured.
static float hcSoma(int r) {   // from the first row's title to row r's
  float s = 0.0f;
  for (int i = 0; i < r && i < nFileiras; i++) s += NV_LEGACY_ROW_HEAD_H + alturaTotalFil(i) + fileiraGap();
  return s;
}
// The card in focus tells the title itself, so the highlight keeps only logo and picture: the open poster of AJ_FOCO_CONTA, and the
// Opera shape of "Continue watching" (resume line and plot under it) under any choice.
static int hcCartaoConta(int r) {
  if (r < 0 || r >= nFileiras || foco.coluna >= fileiras[r].n) return 0;   // "See all" has no title to tell
  if (operaCw(fileiras[r].tipo)) return 1;
  return hcFoco() == AJ_FOCO_CONTA && podeExpandir(r);
}
// hcPrima past the first row: only rows on screen, no highlight.
static int hcSoRighe(void) { return hcAtiva() && hcPrima() && !focoHero && foco.fileira > 0; }
// Light of what leaves (p = linear time of the movement) and of what comes in.
static float hcSaiA(float de, float p) { return de * anim_clamp((0.75f - p) / 0.30f, 0.0f, 1.0f); }
static float hcEntraA(float de, float p) { return de + (1.0f - de) * fminf(1.0f, p * 5.0f); }
static Passaggio movRighe;   // Casa (2026-12-28): one trace line per row change
static void hcPasso(float dt, Uint32 agora, int reduzido) {
  const int prima = hcPrima();
  int r = focoHero || foco.fileira < 0 ? 0 : foco.fileira, i, id;
  if (r >= nFileiras) r = nFileiras > 0 ? nFileiras - 1 : 0;
  const int so = hcSoRighe();
  const float soma = hcSoma(r);
  HcEst al = { focoHero ? 1.0f : 0.0f,
               ANC((focoHero ? HC_LINHA_CAPA : so ? HC_LINHA_SO : HC_LINHA) - hcSobeFila(focoHero ? 1.0f : 0.0f)),
               so ? 0.0f : 1.0f, !focoHero && hcCartaoConta(r) ? 1.0f : 0.0f };
  id = (focoHero ? 1 : 0) | (al.nu > 0.5f ? 2 : 0) | (hcSobe() > 0.0f ? 4 : 0) | prima << 3 | hcFoco() << 4 | r << 6;
  if (!hcPronto || reduzido) { hcDe = hcVal = al; hcT = 1.0f; hcPronto = 1; }
  else if (id != hcId) {
    const int mesma = homeMonta == hcMonta;
    hcDe = hcVal;
    // A key moved the focus: the new row starts from where it is on screen. Rows arrived or left: the focused one stays put.
    // Their lights are kept by number, so after an arrival they start from the ones of the new order.
    if (mesma) hcDe.yF = hcY0 + soma;
    for (i = 0; i < MAX_FIL; i++) hcFilDe[i] = mesma ? hcFil[i] : !focoHero && i < r ? 0.0f : 1.0f;
    if (hcT >= 1.0f && heroDesliza >= 1.0f) { homePassi = 1; homePasso = anim_passo(dt, 0); }   // Casa (2026-12-28): from rest
    hcT = 0.0f;
    passaggio_comeca(&movRighe, "home-righe", HC_MS, agora);
  }
  hcId = id; hcMonta = homeMonta;
  if (hcT < 1.0f) {
    // The first long frame stretches the movement, it never makes it jump; the later ones follow the real time.
    hcT = fminf(1.0f, hcT + homePasso * 1000.0f / HC_MS);
  }
  passaggio_quadro(&movRighe, agora, hcT >= 1.0f);
  { const float e = hcCurva(hcT);
    hcVal.cv = hcMix(hcDe.cv, al.cv, e);
    hcVal.yF = hcMix(hcDe.yF, al.yF, e);
    hcVal.nu = hcMix(hcDe.nu, al.nu, e);
    hcVal.ha = hcT >= 1.0f ? al.ha : al.ha > 0.5f ? hcEntraA(hcDe.ha, hcT) : hcSaiA(hcDe.ha, hcT);
    hcY0 = hcVal.yF - soma; }
  for (i = 0; i < nFileiras && i < MAX_FIL; i++) {
    const int sai = !focoHero && i < r;
    if (hcT >= 1.0f) hcFil[i] = sai ? 0.0f : 1.0f;
    // Behind the highlight (corteFileiras) the row that leaves keeps its light: the card covers it.
    else if (sai) hcFil[i] = prima ? hcSaiA(hcFilDe[i], hcT) : hcFilDe[i];
    else hcFil[i] = hcEntraA(hcFilDe[i], hcT);
  }
  scrollY = shelfTop() - hcY0; velY = 0.0f;
  nuvAltaDe = nuvAltaPara = nuvAltaVal = hcVal.cv; nuvAltaT = 1.0f;   // read by nuvCardH, nuvDesce and Opera's rim
}
