// THE START OF THE STREAM: DEADLINES AND EXPLANATION (#202, "tempo de inicio").
//
// Measured on D1 (07/10, 367 starts): from Play to the first frame the median is
// 5 to 10 s and the p90 15 to 27 s. Part of it comes from dead waiting (a source that does not open
// held for 20 to 30 s, a silent add-on). OWNER'S RULE: never lower the
// quality the person configured to gain time. Here only the waiting gets cut, and what is happening is EXPLAINED so the person can change the setting if they want.
//
// Pure (no SDL), for the Mac test (tests/inicio_rapido.sh).
#ifndef NV_INICIO_H
#define NV_INICIO_H
#include <string.h>

// --- OPENING WATCHDOG (movie/series, automatic source) -----------------------
// With no sign of life at all the deadline is SHORT (15 s: a 10 GB 4K MKV took
// 10.7-12.5 s to be ready on a TCL, see fontevolta.h); with data arriving (buffer rising) the long one as always. The short one only counts when the next candidate is NOT WORSE than the
// current one (same resolution and Dolby Vision, or better): switching source for
// delay to land on a 1080p would be lowering quality out of haste, and only the
// person decides that. With no next one, there is nowhere to go: the long one.
#define INICIO_ABRE_SEM_SINAL_MS 15000u
#define INICIO_ABRE_COM_DADO_MS  30000u
// 4K / Dolby Vision with no frame yet: TCL 12/10, Silo 2160p DV via the debrid
// took 12 s to the tracks and 24 s to the first frame; the 30 s deadline
// discarded the good source. A frame already drawn never loses (owner, 12/10).
#define INICIO_ABRE_PESADO_MS    60000u
// Casa (2026-12-23): STUCK OPENING. Inception 4K on the Mi Box: 60 s at 98-118 Mbit/s into the socket while the
// player's sample queue stayed at 0 bytes, then the long 4K deadline gave up. Once this many bytes have been read
// and none reached the player, the source is not slow, it is stuck: past INICIO_ABRE_PRESO_MS it loses even when
// heavy. 128 MB leaves room for big MKV attachments (fonts) read before the first sample; a slow network takes
// longer to read them, so it keeps its time (Interstellar read 3 MB in its first 10 s and must not lose).
#define INICIO_ABRE_PRESO_BYTES  (128ll * 1024 * 1024)
#define INICIO_ABRE_PRESO_MS     8000u
// Casa (2026-12-26): B55, SOURCES THAT PREPARE THE VIDEO. An add-on that remuxes on the fly holds the request for its
// playlist until the first segments exist, up to 29 s (MeuStreamMux), and the player then still has to load them. All
// that time there is no sign of life, so 15 s dropped a source that was about to start, and the next one made the
// add-on prepare another film. Only for playlists (inicio_url_prepara): a file answers at once or is dead.
#define INICIO_ABRE_PREPARA_MS   45000u
#define INICIO_SONDA_PREPARA_S   35      // the check of the link before opening; a server that is off still fails in 10 s
// Casa (2026-12-28): B55, the OPENING of such a source gets more than the 45 s above, which stay for a stall while
// playing. After 29 s MeuStreamMux does not fail: it answers 503 "still pending" with Retry-After: 2 and expects the
// same request again, and Media3 does repeat it. Finding the links, reading the dub and cutting the first segments can
// add up to more than one of those waits, and 45 s gave up in the middle of the second. Two waits, plus the segments.
#define INICIO_ABRE_PREPARA_LONGO_MS 75000u
// The check of the link meets the same 503. One that comes this late is a server still at work, not a refusal (a full
// or broken server says so at once): the check asks again instead of dropping the source, within the same 75 s.
#define INICIO_SONDA_PENDENTE_MS 20000u
static inline int inicio_ainda_prepara(int http, unsigned ms) {
  return http == 503 && ms >= INICIO_SONDA_PENDENTE_MS;
}
static inline int inicio_url_prepara(const char *url) {
  const char *f = url ? strstr(url, ".m3u8") : NULL;
  // The path, not a file name quoted inside the query of another address.
  return f && !memchr(url, '?', (size_t)(f - url));
}

typedef struct {
  int tocou;             // the source has already played in this session (never loses)
  int proximaSemPerda;   // there is a next candidate not worse than the current one
  int dadoChegando;      // buffer subindo / pipeline pronto
  int quadro;            // the player has already drawn a frame of this source (never loses)
  int pesado;            // fonte 4K ou Dolby Vision
  unsigned desdeMs;      // since the source was handed to the player
  int prepara;           // Casa (2026-12-26): inicio_url_prepara() of the address
  long long bytesLidos;  // Casa (2026-12-23): socket bytes since the open; -1 = unknown
  long long amostrasBytes; // Casa (2026-12-23): bytes in the player's sample queue; -1 = unknown
} InicioAbertura;

unsigned inicio_abre_prazo_ms(const InicioAbertura *g);
int      inicio_abre_vencida(const InicioAbertura *g);
int      inicio_abre_presa(const InicioAbertura *g);

// --- THE EXPLANATION ON THE ISLAND --------------------------------------------------------
// Past INICIO_EXPLICA_MS without an image, or there was a source switch: the island says in words what it is waiting for. Transient and never blocking.
#define INICIO_EXPLICA_MS 4000u

enum {
  INI_NADA = 0,
  INI_ESPERA_UM,       // "Esperando PenguPlay (lento)"
  INI_ESPERA_MUDO,     // "WebStreamr nao respondeu da ultima vez"
  INI_ESPERA_VARIOS,   // "Esperando N add-ons"
  INI_NAO_RESPONDEU,   // "WebStreamr nao respondeu"
  INI_VERIFICANDO,     // "Verificando a fonte..."
  INI_FALLBACK,        // "Fonte falhou, tentando a proxima"
  INI_ABRINDO_DEBRID   // "Abrindo 4K pelo debrid..."
};
enum { INI_FASE_BUSCA = 1, INI_FASE_VERIFICA = 2, INI_FASE_ABRE = 3 };

typedef struct {
  unsigned desdeMs;   // desde o Play
  int fase;           // INI_FASE_*
  int pendentes;      // add-ons that the automatic decision is still waiting for
  int pendenteMudo;   // the only one missing has already gone without answering in the previous search
  int fontesChegaram; // outros add-ons ja trouxeram fontes nesta busca
  int semResposta;    // add-ons que desistiram nesta busca
  int tentativa;      // 1 = primeira fonte; 2+ = troca depois de falha
  int viaDebrid;      // a fonte aberta vem de debrid
} InicioSinais;

int inicio_motivo(const InicioSinais *s);

#endif
