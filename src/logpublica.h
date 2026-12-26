// Casa (2026-12-19): "Report a problem" > "Publish on GitHub" (owner's choice, after the black-screen report
// from Reddit user Confident_Area, whose TV log never reached us: the in-app "Send log" has no server in the
// Nuviofy build and the LAN download needs a phone, a computer and an e-mail).
//
// The report (logrede_segnala_texto, already cleaned) is cleaned once more for a public place (hosts that are
// not well-known services, IP addresses and e-mail addresses removed) and uploaded, anonymously, to
// dpaste.com (unlisted, expires after LOGPUB_DIAS days, no account, no token in the APK). The result is the
// address of a NEW GitHub issue on jyan1992/nuviofy with the title and the paste link already filled in,
// short enough for the QR (qr.h: at most 134 bytes); the person opens it on the phone and only has to say
// what happened. The upload runs on its own thread: the drawing thread only reads the state.
#ifndef NV_LOGPUBLICA_H
#define NV_LOGPUBLICA_H

#include <stddef.h>

#define LOGPUB_DIAS 30   // dpaste.com accepts 1..365; a month covers the time an issue stays open

enum { LOGPUB_PARADO = 0, LOGPUB_ENVIANDO, LOGPUB_PRONTO, LOGPUB_ERRO };

// Starts the upload (no-op while one is running). Called from the drawing thread.
void logpublica_iniciar(void);
// Current state; with LOGPUB_PRONTO, `issue` gets the GitHub address for the QR and `paste` the log's
// address (either may be NULL).
int logpublica_estado(char *issue, size_t ni, char *paste, size_t np);
// Back to LOGPUB_PARADO; an upload still running is forgotten when it ends.
void logpublica_zerar(void);

// Exposed for the test: the extra public cleaning of a whole text (new malloc'd string) and the issue address.
char *logpublica_limpar(const char *txt);
int logpublica_issue_url(char *dst, size_t n, const char *paste, const char *versao, const char *modelo,
                         const char *android);

#endif
