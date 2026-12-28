// Casa (2026-12-18): the green thumb's average and freeze (src/polegar.h).
#include "polegar.h"
#include <assert.h>
#include <stdio.h>
static int fxFontes=1,fxInfantil=0;
int ajustes_mdblist_fonte(int f){(void)f;return fxFontes;}
int ajustes_nota_titulo(int f){(void)f;return 0;}
int perfil_infantil(int i){(void)i;return fxInfantil;}
int perfis_ativo(void){return 1;}
int main(void){
  int cru[EX_NFONTES]={0};
  cru[EX_IMDB]=62; cru[EX_TRAKT]=860;
  assert(polegar_media(cru)==74);
  cru[EX_METAUSER]=80; assert(polegar_media(cru)==74);
  int d[3]={72,0,80}; assert(polegar_media_decimos(d,3)==76);
  assert(polegar_valor("tt1",62,0,1000)==0);
  assert(polegar_valor("tt1",74,0,2000)==0);
  assert(polegar_valor("tt1",74,0,2900)==0); assert(polegar_valor("tt1",74,0,3600)==74);
  assert(polegar_valor("tt1",90,1,3700)==74);
  assert(polegar_valor("tt2",50,0,10000)==0);
  assert(polegar_valor("tt2",50,0,20000)==0); /* wait restarts after a gap */
  assert(polegar_valor("tt2",55,1,20100)==55);
  /* polegar_espera: open while it may land, closed once frozen, complete, or past POLEGAR_SLOT_MS */
  assert(polegar_espera("tt9",0,0)==1);
  assert(polegar_valor("tt9",0,0,30000)==0);
  assert(polegar_espera("tt9",0,30500)==1);
  assert(polegar_espera("tt9",1,30500)==0);
  for (unsigned t=30500;t<=38100;t+=500) polegar_valor("tt9",0,0,t);
  assert(polegar_espera("tt9",0,38100)==0);
  assert(polegar_espera("tt1",0,40000)==0);
  /* 2026-12-28: every source off, no place for a title nobody will rate; an episode has its own sources */
  fxFontes=0;
  assert(polegar_espera("tt77",0,50000)==0);
  assert(polegar_espera("tt77:1:2",0,50000)==1);
  fxInfantil=1;
  assert(polegar_espera("tt77:1:2",0,50000)==0);
  fxInfantil=0; fxFontes=1;
  assert(polegar_espera("tt77",0,50000)==1);
  /* polegar_alfa: ready at the first call = there with the rest; landed after a wait = fades in on its slot */
  assert(polegar_alfa("ep0",50000,200,0)==0.0f);
  assert(polegar_valor("ep1",80,1,50000)==80); assert(polegar_alfa("ep1",50000,200,0)==1.0f);
  assert(polegar_valor("ep2",0,0,50000)==0); assert(polegar_alfa("ep2",50000,200,0)==0.0f);
  assert(polegar_valor("ep2",70,1,50500)==70); assert(polegar_alfa("ep2",50500,200,0)==0.0f);
  assert(polegar_alfa("ep2",50600,200,0)==0.5f); assert(polegar_alfa("ep2",50700,200,0)==1.0f);
  assert(polegar_alfa("ep2",50500,200,1)==1.0f);
  assert(polegar_valor("ep3",0,0,50000)==0);   /* off screen while it landed: nobody saw it wait */
  assert(polegar_valor("ep3",70,1,60000)==70); assert(polegar_alfa("ep3",60000,200,0)==1.0f);
  puts("polegar OK"); return 0; }
