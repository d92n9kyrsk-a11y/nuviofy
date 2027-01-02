#include "audiomemoria.h"
#include "legmemoria.h"
#include "fontepref.h"
#include "salvosorg.h"
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif

// Account-private device backup. Only the fixed allowlist can become a local
// filename; neither JSON property names nor a remote path reach filesystem APIs.
static int ajusteAparelho(int op) {
  switch (op) {
    case AJ_DV7: return 0;
    // nuvioX: UI language/font are this TV's explicit choice; an old device
    // backup in the account blob must never restore Portuguese over Arabic.
    case AJ_IDIOMA: case AJ_FONTE_UI: return 0;
    case AJ_VIDRO: case AJ_VIDRO_CONTORNO: case AJ_FUNDO:
    case AJ_VIDRO_OPAC: case AJ_VIDRO_FOSCO: case AJ_RAIL_BLUR:
    case AJ_VIDRO_ESTILO: case AJ_VIDRO_BOLHA:   // Casa (2026-12-24)
    case AJ_PROVEDORES_ESCOPO: case AJ_AUDIO_OFFSET:
      return 1;
    default: return !ajustePortavel(op) && CHAVE[op] && CHAVE[op][0] != '-' &&
      (OPCOES[op].tipo == OP_ESCOLHA || OPCOES[op].tipo == OP_NUMERO);
  }
}

// JSON member iterator scoped to one object (unlike the recursive web reader).
static const char *ajJsonSpace(const char *p, const char *end) {
  while (p < end && (unsigned char)*p <= ' ') p++;
  return p;
}
static const char *ajJsonEnd(const char *p, const char *end) {
  if (p >= end) return NULL;
  if (*p == '{' || *p == '[') {
    const char *q = js_fim(p);
    return q > p && q <= end && q[-1] == (*p == '{' ? '}' : ']') ? q : NULL;
  }
  if (*p == '"') {
    for (const char *q = p + 1; q < end; q++) {
      if (*q == '"') return q + 1;
      if (*q == '\\') q++;
    }
    return NULL;
  }
  const char *q = p;
  while (q < end && !strchr(",}] \r\n\t", *q)) q++;
  return q > p ? q : NULL;
}
static int ajJsonNext(const char **cursor, const char *end, char *key, size_t cap,
                      const char **v, const char **f) {
  const char *p = ajJsonSpace(*cursor, end);
  if (p < end && (*p == '{' || *p == ',')) p = ajJsonSpace(p + 1, end);
  if (p >= end || *p != '"') return 0;
  const char *ke = ajJsonEnd(p, end);
  if (!ke) return 0;
  // Decode only this key: js_cadeia also strlen-scans the remaining document.
  char *quoted = strndup(p, (size_t)(ke - p));
  if (!quoted) return 0;
  int ok = js_cadeia(quoted, key, cap); free(quoted);
  if (!ok) return 0;
  p = ke;
  if (!p || (p = ajJsonSpace(p, end)) >= end || *p != ':') return 0;
  *v = ajJsonSpace(p + 1, end); *f = ajJsonEnd(*v, end);
  if (!*f) return 0;
  *cursor = *f; return 1;
}
static int ajJsonGet(const char *obj, const char *end, const char *key,
                     const char **v, const char **f) {
  if (!obj || *obj != '{') return 0;
  const char *p = obj; size_t cap = (size_t)(end - obj) + 1;
  char *k = malloc(cap); if (!k) return 0;
  while (ajJsonNext(&p, end, k, cap, v, f)) if (!strcmp(k, key)) { free(k); return 1; }
  free(k); return 0;
}

// Web options never live in C snapshots. Keep those potentially huge hex
// strings out of the repeated recursive web-key lookups on the main thread.
static char *ajustesWebBlob(const char *json) {
  const char *end = json + strlen(json), *p = json, *v, *f;
  char *key = malloc((size_t)(end - json) + 1);
  if (!key) return NULL;
  Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
  while (ajJsonNext(&p, end, key, (size_t)(end - json) + 1, &v, &f)) {
    if (!strcmp(key, "c_settings_v1") || !strcmp(key, "c_devices_v1")) continue;
    jsw_chave(&w, key);
    char *raw = strndup(v, (size_t)(f - v));
    if (!raw) { free(key); jsw_livre(&w); return NULL; }
    jsw_bruto(&w, raw); free(raw);
  }
  free(key); jsw_obj_fim(&w);
  const char *s = jsw_texto_final(&w);
  char *out = s ? strdup(s) : NULL; jsw_livre(&w); return out;
}

// Overlay known fields recursively. Unknown fields, including other devices and
// future fields inside values/stores, remain byte-for-byte JSON values.
// Credenciais/tokens ficam fora de c_devices_v1 enviado ao cloud;
// pulls antigos ainda restauram estes slots se existirem no blob.
static int ajusteDeviceSegredo(int k) {
  switch (k) {
    case 2: case 3: case 4: case 7:
    // Casa (05/12/2026): 10 = ltv-urls, M3U/XMLTV links often carry user and
    // password in the URL.
    case 10:
    case 11: case 12: case 13: case 14: case 15: case 16:
    case 21:
      return 1;
    default:
      return 0;
  }
}
static int ajJsonDeviceSecretFile(const char *key) {
  if (strncmp(key, "file", 4) || key[4] < '0' || key[4] > '9') return 0;
  char *end;
  long k = strtol(key + 4, &end, 10);
  return !*end && k >= 0 && k <= INT_MAX && ajusteDeviceSegredo((int)k);
}
static char *ajJsonMergeScoped(const char *base, const char *be, const char *patch, const char *pe,
                               const char *stripId, int level) {
  Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
  const char *p = base, *v, *f, *a, *b;
  size_t cap = (size_t)((be - base > pe - patch) ? be - base : pe - patch) + 1;
  char *key = malloc(cap); if (!key) { jsw_livre(&w); return NULL; }
  while (ajJsonNext(&p, be, key, cap, &v, &f)) {
    if (level == 3 && ajJsonDeviceSecretFile(key) && !ajJsonGet(patch, pe, key, &a, &b)) continue;
    jsw_chave(&w, key);
    if (ajJsonGet(patch, pe, key, &a, &b)) {
      if (*v == '{' && *a == '{') {
        int nextLevel = (level == 0 && !strcmp(key, "c_devices_v1")) ? 1 :
                        (level == 1 && stripId && !strcmp(key, stripId)) ? 2 :
                        (level == 2 && !strcmp(key, "files")) ? 3 : 0;
        char *merged = ajJsonMergeScoped(v, f, a, b, nextLevel ? stripId : NULL, nextLevel);
        if (!merged) { free(key); jsw_livre(&w); return NULL; }
        jsw_bruto(&w, merged); free(merged);
      } else {
        char *raw = strndup(a, (size_t)(b - a));
        if (!raw) { free(key); jsw_livre(&w); return NULL; }
        jsw_bruto(&w, raw); free(raw);
      }
    } else {
      char *raw = strndup(v, (size_t)(f - v));
      if (!raw) { free(key); jsw_livre(&w); return NULL; }
      jsw_bruto(&w, raw); free(raw);
    }
  }
  p = patch;
  while (ajJsonNext(&p, pe, key, cap, &v, &f)) {
    if (ajJsonGet(base, be, key, &a, &b)) continue;
    jsw_chave(&w, key);
    char *raw = strndup(v, (size_t)(f - v));
    if (!raw) { free(key); jsw_livre(&w); return NULL; }
    jsw_bruto(&w, raw); free(raw);
  }
  jsw_obj_fim(&w); free(key);
  const char *s = jsw_texto_final(&w); char *out = s ? strdup(s) : NULL;
  jsw_livre(&w); return out;
}
static char *ajJsonMerge(const char *base, const char *be, const char *patch, const char *pe) {
  return ajJsonMergeScoped(base, be, patch, pe, NULL, 0);
}

#define AJ_DEVICE_FILES 33
static void ajusteDeviceFile(int k, char *name, size_t cap) {
  static const char *const fixed[] = {
    "player.txt", "player-externo.txt", "fanart.txt", "seekr.txt", "posteres.txt",
    "p2p.txt", "curadoria.txt", "debrid.txt"
  };
  static const char *const profile[] = {
    "fileirasui-p%d.txt", "ltv-fontes-p%d.txt", "ltv-urls-p%d.txt",
    "stalker-p%d.txt", "xtream-p%d.txt", "jellyfin-p%d.txt", "emby-p%d.txt",
    "plex-p%d.txt", "discord-p%d.txt", "selos-p%d.txt",
    "selos-p%d-0.json", "selos-p%d-1.json", "selos-p%d-2.json"
  };
  // Shared rules/filters are restored only from c_settings_v1, including when
  // an older client left whole-file copies in these device slots.
  if (k == 22 || k == 24 || k == 25) { name[0] = 0; return; }
  if (k < 8) snprintf(name, cap, "%s", fixed[k]);
  else if (k < 21) snprintf(name, cap, profile[k - 8], perfis_ativo());
  else if (k == 21) ajustes_provedores_arquivo(name, (unsigned)cap, "debrid");
  else if (k == 23) {
    unsigned long long h = 1469598103934665603ULL;
    for (const char *p = sessao_usuario(); *p; p++) { h ^= (unsigned char)*p; h *= 1099511628211ULL; }
    snprintf(name, cap, "plugins-%08llx-p%d.txt", h & 0xffffffffULL, perfis_ativo_addons());
  } else if (k == 26) debNomePerfil(name, (unsigned)cap, "provider-scope");
  else {
    static const char *const memory[] = {
      "audiomemoria-p%d.txt", "legmemoria-p%d.txt", "fontepref-p%d.txt",
      "fontepref-auto-p%d.txt", "listas-p%d.txt", "salvos-org-p%d.txt"
    };
    snprintf(name, cap, memory[k - 27], perfis_ativo());
  }
}
// Split the mixed row file on both save and restore, including legacy snapshots.
static void ajusteFileirasCampos(char *text, int device) {
  if (!text) return;
  char *out = text;
  for (char *p = text; *p;) {
    char *end = strchr(p, '\n');
    size_t n = end ? (size_t)(end + 1 - p) : strlen(p);
    int local = !strncmp(p, "limite ", 7) || !strncmp(p, "conta_auto ", 11);
    if (local == device) { memmove(out, p, n); out += n; }
    p += n;
  }
  *out = 0;
}
static char *ajusteFileirasMesclar(char *shared, char *device) {
  ajusteFileirasCampos(shared, 0); ajusteFileirasCampos(device, 1);
  size_t n = shared ? strlen(shared) : 0;
  size_t cap = n + (device ? strlen(device) : 0) + 2;
  char *out = malloc(cap);
  if (out) snprintf(out, cap, "%s%s%s", shared ? shared : "",
                    n && shared[n - 1] != '\n' ? "\n" : "", device ? device : "");
  return out;
}
static void ajusteHex(Jsw *w, const char *key, const char *text) {
  if (!text) { jsw_chave(w, key); jsw_bruto(w, "null"); return; }
  size_t n = strlen(text); char *hex = malloc(n * 2 + 1);
  if (!hex) { w->erro = 1; return; }
  static const char digits[] = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) {
    unsigned byte = (unsigned char)text[i];
    hex[i * 2] = digits[byte >> 4]; hex[i * 2 + 1] = digits[byte & 15];
  }
  hex[n * 2] = 0; jsw_cs(w, key, hex); free(hex);
}
static char *ajusteUnhex(const char *v, const char *f) {
  if (f - v < 2 || *v != '"' || f[-1] != '"') return NULL;
  size_t n = (size_t)(f - v - 2);
  if (n % 2) return NULL;
  char *text = malloc(n / 2 + 1); if (!text) return NULL;
  for (size_t i = 0; i < n; i += 2) {
    if (!strchr("0123456789abcdef", v[1 + i]) || !strchr("0123456789abcdef", v[2 + i])) { free(text); return NULL; }
    // sscanf can scan the entire remaining string even with a field width.
    // Decode exactly two digits: linear time on TV libc as well as the host.
    unsigned hi = v[1 + i] <= '9' ? v[1 + i] - '0' : v[1 + i] - 'a' + 10;
    unsigned lo = v[2 + i] <= '9' ? v[2 + i] - '0' : v[2 + i] - 'a' + 10;
    unsigned byte = hi * 16 + lo;
    if (!byte) { free(text); return NULL; }
    text[i / 2] = (char)byte;
  }
  text[n / 2] = 0; return text;
}
// Casa (21/12/2026): R44. A readable name for this TV inside its account backup, so another TV can offer "copy from
// <name>". It is fixed for the device, so it changes the backup only once (the first push after the update).
static void ajDeviceNome(char *d, size_t n) {
  d[0] = 0;
#ifdef __ANDROID__
  char marca[PROP_VALUE_MAX] = "", modelo[PROP_VALUE_MAX] = "";
  if (__system_property_get("ro.product.manufacturer", marca) <= 0) marca[0] = 0;
  if (__system_property_get("ro.product.model", modelo) <= 0) modelo[0] = 0;
  if (*marca && *modelo && strncasecmp(modelo, marca, strlen(marca))) snprintf(d, n, "%s %s", marca, modelo);
  else snprintf(d, n, "%s", *modelo ? modelo : marca);
#endif
  if (!d[0]) snprintf(d, n, "TV");
}

// Casa (21/12/2026): R44. Values that describe the hardware of a TV (GPU, memory, panel, audio chain, disk, consent to send
// logs). Copying them from another TV could make this one slow or wrong, so a copy from another TV keeps this TV's own.
static int ajusteDoHardware(int op) {
  switch (op) {
    case AJ_AMPLIAR_UI: case AJ_AMPLIACAO_ALGO: case AJ_AMPLIACAO_NITIDEZ: case AJ_RESOLUCAO:
    case AJ_TEX_MB: case AJ_QUALIDADE_IMG: case AJ_GPU_EFEITOS: case AJ_ITENS_FILEIRA:
    case AJ_VIDRO_QUALIDADE: case AJ_RAIL_BLUR: case AJ_HDR_UI: case AJ_HDR_INTERFACE: case AJ_TUNNELING:
    case AJ_TAXA_FILME:   // Casa (2026-12-22): the refresh rates on offer are the panel's, as Settings already says
    case AJ_AUDIO_OFFSET: case AJ_MANTER_VIDEO: case AJ_RETOMADA_MORNA: case AJ_MANTER_PRAZO:
    case AJ_ESMAECER: case AJ_BRILHO_PLAYER: case AJ_PROPORCAO_PADRAO:
    case AJ_P2P_LIMITE: case AJ_P2P_DESTINO: case AJ_ENVIO_AUTO: case AJ_LOG_REDE:
    // Review: what the panel or the receiver can decode, the player's memory, the screen size and distance, the
    // remote's microphone, the keyboard and the apps installed on this TV.
    case AJ_DV: case AJ_DV_MKV: case AJ_ATMOS: case AJ_DTS_AC3: case AJ_DOWNMIX: case AJ_AUDIO_NOITE: case AJ_AUDIO_FALAS: case AJ_MPV:
    case AJ_BUFFER: case AJ_CACHE_SEEK: case AJ_LEG_SYNC_AUDIO:
    case AJ_TAMANHO_UI: case AJ_TAMANHO_AJUSTES: case AJ_ESCALA_TEXTO:
    case AJ_MIC_BUSCA: case AJ_TECLADO_ANDROID: case AJ_PLAYER_EXTERNO: case AJ_PLAYER_ANIME: case AJ_TRAILER_ZOOM_TPK:
      return 1;
    default: return 0;
  }
}

static char *ajustesDeviceSnapshot(void) {
  Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_chave(&w, "values"); jsw_obj_ini(&w);
  for (int i = 0; i < AJ_N; i++) if (ajusteAparelho(i)) {
    char key[96]; snprintf(key, sizeof key, "c_%s", CHAVE[i]); jsw_ci(&w, key, valor[i]);
  }
  jsw_ci(&w, "c_provider_scope", valor[AJ_PROVEDORES_ESCOPO]);
  jsw_ci(&w, "c_memory_chosen", memoriaEscolhida);
  jsw_ci(&w, "c_library_chosen", bibliotecaFonteEscolhida);
  jsw_ci(&w, "c_language_source", idiomaFonteGravada);
  jsw_ci(&w, "c_fonteIdiomaAudioLocal", !idiomaReserva);   // Casa (2026-12-27): the key and the numbers of ajustes.txt
  jsw_obj_fim(&w);
  char order[EX_NFONTES * 8] = ""; size_t n = 0;
  for (int i = 0; i < EX_NFONTES; i++) n += (size_t)snprintf(order + n, sizeof order - n, "%d ", ajustes_nota_fonte(i));
  jsw_cs(&w, "rating_order", order);
  { char b[PLRB_N * 4 + 16]; plrBotEscrever(b, sizeof b); jsw_cs(&w, "player_buttons", b); }   // Casa (2026-12-24): R76
  { char nome[96]; ajDeviceNome(nome, sizeof nome); jsw_cs(&w, "name", nome); }   // Casa (21/12/2026): R44
  jsw_chave(&w, "files"); jsw_obj_ini(&w);
  for (int i = 0; i < AJ_DEVICE_FILES; i++) {
    if (ajusteDeviceSegredo(i)) continue;
    char name[128] = "", key[24]; ajusteDeviceFile(i, name, sizeof name);
    char *s = i == 26 ? strdup(valor[AJ_PROVEDORES_ESCOPO] ? "1\n" : "0\n") :
              (*name ? dados_ler(name) : NULL);
    if (i == 8) ajusteFileirasCampos(s, 1);
    snprintf(key, sizeof key, "file%d", i); ajusteHex(&w, key, s); free(s);
  }
  jsw_obj_fim(&w); jsw_obj_fim(&w);
  const char *s = jsw_texto_final(&w); char *out = s ? strdup(s) : NULL;
  jsw_livre(&w); return out;
}

static void ajustesSnapshotAtual(void) {
  // These values already use today's schema. A fresh install has not passed
  // through the legacy-file migrations; do not run those over restored choices.
  static const char *const markers[] = {
    RES_ARQ_MIGRADA, "envio-151.txt", "trailer-1310.txt",
    "ajustesescala-203.txt", "ajustesescala-205.txt", "perfilfundo-20.txt",
    "aparencia-20.txt", "profundidade-205.txt", "idiomas-206.txt",
    "memoriaimagens-205.txt", "efeitos720-205.txt", "ampliarUi-206.txt",
    "pausaelenco-1211.txt"   // Casa (2026-12-13): was missing, the second launch after a reinstall undid the restored choice
  };
  for (size_t i = 0; i < sizeof markers / sizeof *markers; i++) {
    char *old = dados_ler(markers[i]);
    if (!old || strcmp(old, "1\n")) dados_gravar(markers[i], "1\n");
    free(old);
  }
}

// Casa (2026-12-27): the value a backup holds under an old key, when it does not have the new one. 1 when it was found.
static int ajDeviceVelho(const char *values, const char *ve, const char *nova, const char *velha, int *out) {
  char key[96], *tail; const char *v, *f;
  snprintf(key, sizeof key, "c_%s", nova);
  if (ajJsonGet(values, ve, key, &v, &f)) return 0;
  snprintf(key, sizeof key, "c_%s", velha);
  if (!ajJsonGet(values, ve, key, &v, &f)) return 0;
  long num = strtol(v, &tail, 10);
  if (tail != f || num < 0 || num > INT_MAX) return 0;
  *out = (int)num; return 1;
}
// AJ_HERO_SCORRI from a backup that only has AJ_OPERA_FAIXA, and AJ_CARTAZ_FOCO from one that does not have it. On their own because
// the answer depends on the Home and on AJ_EXPANDIR, which belong to the account and not to the TV: with this TV's own backup it
// goes after the account's values (ajustesExtrasAplicar).
static int ajDeviceCartazFoco(const char *values, const char *ve, int alheio) {
  char key[96]; const char *v, *f; int next;
  snprintf(key, sizeof key, "c_%s", CHAVE[AJ_CARTAZ_FOCO]);
  if ((!alheio && ajTocado[AJ_CARTAZ_FOCO]) || ajJsonGet(values, ve, key, &v, &f)) return 0;
  next = cartazFocoMigrar(valor[AJ_HOME_LAYOUT], valor[AJ_EXPANDIR]);
  if (next == valor[AJ_CARTAZ_FOCO]) return 0;
  valor[AJ_CARTAZ_FOCO] = next; return 1;
}
static int ajDeviceHeroScorri(const char *json, const char *id, int alheio) {
  const char *devices, *de, *dev, *end, *values, *ve;
  int faixa, next, mudou;
  if (!id || !*id ||
      !ajJsonGet(json, json + strlen(json), "c_devices_v1", &devices, &de) || !ajJsonGet(devices, de, id, &dev, &end) ||
      *dev != '{' || !ajJsonGet(dev, end, "values", &values, &ve)) return 0;
  mudou = ajDeviceCartazFoco(values, ve, alheio);
  if ((!alheio && ajTocado[AJ_HERO_SCORRI]) || !ajDeviceVelho(values, ve, CHAVE[AJ_HERO_SCORRI], CHAVE[AJ_OPERA_FAIXA], &faixa)) return mudou;
  next = heroScorriMigrar(valor[AJ_HOME_LAYOUT], faixa);
  if (next == valor[AJ_HERO_SCORRI]) return mudou;
  valor[AJ_HERO_SCORRI] = next; return mudou + 1;
}

// Casa (21/12/2026): R44. `id` is whose backup to apply: this TV's own (the restore after a reinstall, alheio = 0) or
// another TV of the same account ("Copy settings from another TV", alheio = 1). A copy from another TV skips the hardware
// values (ajusteDoHardware), never writes secret files even if an old blob still holds them, and never deletes a file
// of this TV just because the other TV does not have it.
static int ajustesDeviceAplicarDe(const char *json, const char *id, int alheio) {
  const char *devices, *de, *dev, *end, *values, *ve, *v, *f;
  if (!id || !*id || !ajJsonGet(json, json + strlen(json), "c_devices_v1", &devices, &de) ||
      !ajJsonGet(devices, de, id, &dev, &end) || *dev != '{') return alheio ? -1 : 0;   // R44: -1 = that TV's backup is gone
  int changed = 0;
  ajustesSnapshotAtual();
  if (ajJsonGet(dev, end, "values", &values, &ve)) {
    for (int i = 0; i < AJ_N; i++) if (ajusteAparelho(i)) {
      if (alheio && ajusteDoHardware(i)) continue;
      if (!alheio && ajTocado[i]) continue;   // Casa (2026-12-26): changed here while the account was on the way
      char key[96]; snprintf(key, sizeof key, "c_%s", CHAVE[i]);
      if (!ajJsonGet(values, ve, key, &v, &f)) continue;
      char *tail; long num = strtol(v, &tail, 10);
      if (tail != f || num < INT_MIN || num > INT_MAX) continue;
      if (i == AJ_REACAO_CREDITOS) num = reacaoMigrar((int)num);   // Casa (2026-12-27)
      int next = limita(i, (int)num);
      if (next != valor[i]) { valor[i] = next; changed++; }
    }
    // Casa (2026-12-27): a backup written before the 2.1.8 names those choices by the old keys (see AJ_VELHAS); the new
    // key, when it is there, was applied above and wins.
    for (int k = 0; k < AJ_N_VELHAS; k++) {
      const int op = AJ_VELHAS[k].op;
      int velho;
      if ((!alheio && ajTocado[op]) || !ajDeviceVelho(values, ve, CHAVE[op], AJ_VELHAS[k].velha, &velho)) continue;
      int next = AJ_VELHAS[k].migrar(velho);
      if (next != valor[op]) { valor[op] = next; changed++; }
    }
    if (alheio) changed += ajDeviceHeroScorri(json, id, 1);
    struct { const char *key; int *value; int min, max; } extra[] = {
      {"c_provider_scope", &valor[AJ_PROVEDORES_ESCOPO], 0, 1},
      {"c_memory_chosen", &memoriaEscolhida, 0, 1},
      {"c_library_chosen", &bibliotecaFonteEscolhida, 0, 1},
      {"c_language_source", &idiomaFonteGravada, IDA_TMDB, IDA_PADRAO}
    };
    for (size_t i = 0; i < sizeof extra / sizeof *extra; i++) {
      if (alheio && extra[i].value == &memoriaEscolhida) continue;   // the memory choice follows this TV's RAM
      if (!ajJsonGet(values, ve, extra[i].key, &v, &f)) continue;
      char *tail; long n = strtol(v, &tail, 10);
      if (tail == f && n >= extra[i].min && n <= extra[i].max && *extra[i].value != (int)n) {
        *extra[i].value = (int)n; changed++;
      }
    }
  }
  { char novo[PLRB_N * 4 + 16], antes[PLRB_N * 4 + 16], depois[PLRB_N * 4 + 16];   // Casa (2026-12-24): R76
    plrBotEscrever(antes, sizeof antes);
    if (js_texto(dev, end, "player_buttons", novo, sizeof novo) && plrBotLer(novo)) {
      plrBotEscrever(depois, sizeof depois);
      if (strcmp(antes, depois)) changed++;
    } }
  char order[EX_NFONTES * 8];
  if (js_texto(dev, end, "rating_order", order, sizeof order)) {
    int seen[EX_NFONTES] = {0}, next[EX_NFONTES], i; char *p = order;
    for (i = 0; i < EX_NFONTES; i++) {
      char *tail; long n = strtol(p, &tail, 10);
      if (tail == p || n < 0 || n >= EX_NFONTES || seen[n]) break;
      seen[n] = 1; next[i] = (int)n; p = tail;
    }
    if (i == EX_NFONTES && memcmp(notaFontes, next, sizeof next)) {
      memcpy(notaFontes, next, sizeof next); changed++;
    }
  }
  if (ajJsonGet(dev, end, "files", &values, &ve)) {
    for (int i = 0; i < AJ_DEVICE_FILES; i++) {
      char key[24], name[128] = "";
      snprintf(key, sizeof key, "file%d", i);
      if (!ajJsonGet(values, ve, key, &v, &f)) continue;
      ajusteDeviceFile(i, name, sizeof name); if (!*name) continue;
      // Casa (21/12/2026): R44, keys and tokens never come from another TV; nor do the external player package (file1),
      // the P2P server of that TV's house (file5) or the plugin repositories, whose manifest URLs can carry a key (file23).
      if (alheio && (ajusteDeviceSegredo(i) || i == 1 || i == 5 || i == 23)) continue;
      // Casa (21/12/2026): Reddit B4. Badge packs changed on this TV and not yet pushed win over the snapshot
      // (selospacote.c writes the mark, sync.c clears it after a successful push).
      if (i >= 17 && i <= 20) {
        char marca[48]; snprintf(marca, sizeof marca, "selos-local-p%d.txt", perfis_ativo());
        char *m = dados_ler(marca);
        if (m) { free(m); printf("[selos] copia da conta ignorada para %s: mudanca local ainda nao enviada\n", name); continue; }
      }
      if (f - v == 4 && !strncmp(v, "null", 4)) {
        if (alheio) continue;   // Casa (21/12/2026): R44, the other TV lacking a file is no reason to delete ours
        char *old = dados_ler(name);
        if (i != 8 && !ajusteDeviceSegredo(i) && old) { dados_apagar(name); changed++; }
        free(old); continue;
      }
      char *text = ajusteUnhex(v, f); if (!text) continue;
      if (i == 8) {
        char *shared = dados_ler(name), *merged = ajusteFileirasMesclar(shared, text);
        free(shared); free(text); text = merged;
        if (!text) continue;
      }
      char *old = dados_ler(name);
      if ((!old || strcmp(old, text)) && debGravarArquivo(name, text)) changed++;
      free(old);
      free(text);
    }
  }
  // Reload only when something changed; unchanged snapshots need no side effects.
  if (!changed) return 0;
  player_dir(dados_dir()); player_leg_estilo_carregar();
  ppCarregar(); fanartCarregar(); seekrCarregar(); p2pCarregar(); pstCarregar();
  // Casa (2026-12-26): the "Test" rows still showed the answer of the key and the server this TV had before.
  atomic_store_explicit(&skTeste, 0, memory_order_release); p2pTesteEsquecer();
  ajustes_provedores_abrir_sessao();
  fil_recarregar(); fonteregra_carregar(); fontefalha_config_ler();
  ltv_pref_carregar(perfis_ativo()); ltv_urls_carregar(perfis_ativo());
  stalker_carregar(); xtream_carregar(); jellyfin_carregar(); emby_carregar(); plex_carregar();
  plugins_iniciar(); selospacote_recarregar();
  // These readers cache even an empty profile. Invalidate before loading the
  // files just restored for the active profile.
  audiomem_definir_perfil(0); audiomem_definir_perfil(perfis_ativo());
  legmem_definir_perfil(0); legmem_definir_perfil(perfis_ativo());
  fontepref_definir_perfil(0); fontepref_definir_perfil(perfis_ativo());
  lst_iniciar(); sorg_recarregar(); discord_recarregar();
  char *curated = dados_ler("curadoria.txt");
  if (curated) { curadoria_definir_url(curated); free(curated); }
  gfx_escala_ui_definir(ajustes_tamanho_ui()); gfx_escala_txt_definir(ajustes_escala_texto());
  interfaceAplicar();
  if (changed) gravar();
  return changed;
}
// Casa (2026-12-27): idiomaReserva from the backup (0 = it was On), or a reinstall lost it. It only turns it on, and only for who has
// no audio language: the backup is one per profile and this is one per TV, so the others have nothing to say about it.
// Called after the account's languages are in force. 1 = it changed, and it is saved.
static int ajDeviceIdiomaReserva(const char *json, const char *id, int alheio) {
  const char *devices, *de, *dev, *end, *values, *ve, *v, *f;
  if (idiomaReserva || ling_audio()[0] || !id || !*id || (!alheio && ajTocado[AJ_FONTE_IDIOMA_AUDIO]) ||
      !ajJsonGet(json, json + strlen(json), "c_devices_v1", &devices, &de) || !ajJsonGet(devices, de, id, &dev, &end) ||
      *dev != '{' || !ajJsonGet(dev, end, "values", &values, &ve) ||
      !ajJsonGet(values, ve, "c_fonteIdiomaAudioLocal", &v, &f) || f - v != 1 || *v != '0') return 0;
  idiomaReserva = 1; gravar();
  return 1;
}
static int ajustesDeviceAplicar(const char *json) { return ajustesDeviceAplicarDe(json, dados_aparelho_id(), 0); }

// Casa (21/12/2026): R44. The other TVs that left a backup in this profile's account blob (c_devices_v1), with the
// name they wrote (older versions wrote none: "TV" and the start of the id then tell them apart).
typedef struct { char id[64]; char nome[112]; } AjOutraTv;
static int ajustesOutrasTvs(const char *json, AjOutraTv *out, int max) {
  const char *devices, *de, *p, *v, *f;
  const char *meu = dados_aparelho_id();
  int n = 0;
  if (!json || !ajJsonGet(json, json + strlen(json), "c_devices_v1", &devices, &de)) return 0;
  p = devices;
  char key[64];
  while (n < max && ajJsonNext(&p, de, key, sizeof key, &v, &f)) {
    if (*v != '{' || !*key || !strcmp(key, meu)) continue;
    char nome[96] = "";
    if (!js_texto(v, f, "name", nome, sizeof nome) || !*nome) snprintf(nome, sizeof nome, "TV");
    snprintf(out[n].id, sizeof out[n].id, "%s", key);
    // The last four characters of the id keep two TVs of the same model apart.
    size_t k = strlen(key);
    snprintf(out[n].nome, sizeof out[n].nome, "%s · %s", nome, k > 4 ? key + k - 4 : key);
    n++;
  }
  return n;
}
