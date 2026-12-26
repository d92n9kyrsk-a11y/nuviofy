// Fontes VOD que nao abriram: identidade estavel, memoria por seis horas.
#ifndef NV_FONTESMORTAS_H
#define NV_FONTESMORTAS_H
#include "streams.h"
// Pode ser chamada de novo para reler o arquivo (ex.: inicio do app).
void fontesmortas_iniciar(void);
// O arquivo pertence a conta e ao perfil; abrir outro nunca apaga o anterior.
void fontesmortas_definir_escopo(const char *conta, int perfil);
// -1 se viva; caso contrario, segundos desde a falha.
long fontesmortas_idade(const Stream *s);
void fontesmortas_marcar(const Stream *s);
// Casa (2026-12-18): Debrid Stream also remembers, for the same six hours, a torrent the debrid
// service answered "not in cache" for (or is still downloading): the automatic pick skips it like
// a dead link. The kind only changes the words on the sheet.
enum { FM_FALHOU = 0, FM_FORA_CACHE = 1 };
void fontesmortas_marcar_tipo(const Stream *s, int tipo);
// FM_* of the remembered entry, -1 if there is none.
int fontesmortas_tipo(const Stream *s);
void fontesmortas_limpar(const Stream *s);
// Changes on mutations, profile changes, and expiry; independent of source count.
unsigned fontesmortas_versao(void);

// Casa (2026-12-22): B42 (Reddit samflynnstone): sources announced as 5.1 or 7.1 whose file only has stereo tracks.
// It is a fact about the file, so it is kept without expiry and by FILE NAME (the same release found by another
// addon is the same file), one list for the whole device.
// The announced layout ("5.1", "7.1", "6.1"), NULL when the source announces no surround.
const char *fontecanais_anuncia(const Stream *s);
// The file is playing and its best audio track has `canaisMax` channels (0 = unknown, nothing changes). 1 when the
// source has just been marked as misleading.
int fontecanais_conferir(const Stream *s, int canaisMax);
int fontecanais_enganosa(const Stream *s);
#endif
