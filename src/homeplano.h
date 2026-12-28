// Casa (2026-12-27): the rows the Home of each profile had when it last settled, on disk, so that the next start gives every one its
// place from the first frame (owner, 27/12). The logic of the places is in home_plano.inc.
#ifndef NV_HOMEPLANO_H
#define NV_HOMEPLANO_H
#include <SDL.h>
void homeplano_passo(Uint32 agora);   // once per frame, before home_atualizar
#endif
