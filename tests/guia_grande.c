// Large source-keyed guide retains packed strings, category ownership and caches.
#include "perfis.h"
#define NV_PERFIL_SESSAO_FORTE
#include "../src/guia.c"
#include <assert.h>
#include <time.h>
#include <unistd.h>
static const char *pasta;
int ajustes_livetv_sugerir(void){return 0;}
const char *livecat_secao(const char *n,int *r){(void)n;*r=0;return NULL;}
int xtream_e_id(const char *id){(void)id;return 0;}
uint64_t perfis_sessao_geracao(void){return 1;}
int perfis_sessao_atual(uint64_t s){return s==1;}
int perfis_sessao_travar(uint64_t s){return s==1;}
void perfis_sessao_destravar(void){}
int perfis_ativo(void){return 1;}
int addons_n(void){return 1;}
const char *addons_base(int i){(void)i;return "https://addon.invalid";}
int addons_ativo(int i){(void)i;return 1;}
const char *addons_nome(int i){(void)i;return "Addon";}
const char *i18n(const char *s){return s;}
int ajustes_guia_ordem(void){return 0;}
int ajustes_guia_fonte(void){return 0;}
int iptv_contas(IptvConta *out,int n){(void)out;(void)n;return 0;}
char *dados_ler(const char *n){(void)n;return NULL;}
int dados_gravar(const char *n,const char *s){(void)n;(void)s;return 1;}
char *dados_caminho(char *out,unsigned n,const char *nome){snprintf(out,n,"%s/%s",pasta,nome);return out;}
void marco(const char *s){(void)s;}
static void seed(int total,int ng) {
 stagingZerar();sTeto=30000;sFonteUnica=1;
 int f=sFonte(LTV_ADDON,"https://addon.invalid","Addon","https://addon.invalid");assert(f>=0);
 for(int i=0;i<total;i++) {
  char id[80],nome[80],grupo[80];snprintf(id,sizeof id,"channel:%d",i);snprintf(nome,sizeof nome,"Channel %d",i);snprintf(grupo,sizeof grupo,"Group %05d",i%ng);
  GCru c={.id=id,.nome=nome,.grupo=grupo,.logo="",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo="channel"};
  sGrupoInfo(f,grupo,1);sCanalAdd(f,&c);
 }
 adotarStaging();
 assert(nCanais==total && nCats==ng && nLinhas()==nCats && !guiacorte_cortou(&corte));
 assert(ltvF[0].ngi==ng && nInventario<=G_INVENTARIO_MAX);
}
// A provider sends its channels category by category; all the categories must stay, whatever the ceiling.
static void provider(int ng,int perCat,int teto,int single,int expectCats) {
 clock_t t0=clock();
 stagingZerar();sTeto=teto;sFonteUnica=single;
 int f=sFonteChave("x00000001",LTV_XTREAM,"Provider","");assert(f>=0);
 for(int c=0;c<ng;c++) {char g[80];snprintf(g,sizeof g,"Cat %05d",c);sGrupoInfo(f,g,perCat);sLtvF[f].total+=perCat;}
 for(int c=0;c<ng;c++)for(int k=0;k<perCat;k++) {
  char id[80],nome[80],grupo[80];snprintf(id,sizeof id,"xtream:%d",c*perCat+k);snprintf(nome,sizeof nome,"Channel %d-%d",c,k);snprintf(grupo,sizeof grupo,"Cat %05d",c);
  GCru r={.id=id,.nome=nome,.grupo=grupo,.logo="http://logo.example/a/long/enough/path.png",.desc="",.epgId="epg.id",.tvgNome="",.url="",.ua="",.ref="",.tipo=""};
  sCanalAdd(f,&r);
 }
 clock_t t1=clock();adotarStaging();clock_t t2=clock();
 printf("%d categories x %d channels, ceiling %d: %d channels in %d categories, %d left out, scan %ld ms, adopt %ld ms, %lu KB\n",
  ng,perCat,teto,nCanais,nCats,corte.porCanais,(long)((t1-t0)*1000/CLOCKS_PER_SEC),(long)((t2-t1)*1000/CLOCKS_PER_SEC),
  (unsigned long)((ltv_arena_bytes(&arena)+sizeof(GCanal)*(size_t)capCanais)/1024));
 assert(nCats==expectCats && nLinhas()==expectCats && nCanais<=teto);
 assert(guiacorte_total(&corte,nCanais)==ng*perCat && guiacorte_cortou(&corte)==(nCanais<ng*perCat));
 for(int c=0;c<nCats;c++)assert(catN[c]>0);
 // The saved list keeps every category and what was missing.
 int kept=nCanais,lost=corte.porCanais;
 cacheGravar();while(__atomic_load_n(&gravaCacheOcupada,__ATOMIC_ACQUIRE))usleep(1000);
 stagingZerar();sTeto=teto;assert(cacheFonteLer("x00000001")==kept);adotarStaging();
 assert(nCanais==kept && nCats==expectCats && corte.porCanais==lost);
}
// Categories chosen by hand: exactly those, and nothing counted as missing for the others.
static void provider2(int ng,int perCat,int chosen) {
 stagingZerar();sTeto=30000;sFonteUnica=1;
 int f=sFonteChave("x00000001",LTV_XTREAM,"Provider","");
 for(int c=0;c<ng;c++)for(int k=0;k<perCat/2;k++) {
  char id[80],grupo[80];snprintf(id,sizeof id,"xtream:%d",c*perCat+k);snprintf(grupo,sizeof grupo,"Cat %05d",c);
  GCru r={.id=id,.nome=id,.grupo=grupo,.logo="",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo=""};
  sGrupoInfo(f,grupo,1);sCanalAdd(f,&r);
 }
 adotarStaging();assert(nCats==chosen && nCanais==chosen*perCat/2 && !guiacorte_cortou(&corte));
}
int main(int argc,char **argv) {
 assert(argc==2);pasta=argv[1];seed(12000,600);
 for(int c=0;c<nCats;c++)for(int k=0;k<catN[c];k++) {
  char id[80];snprintf(id,sizeof id,"channel:%d",c+k*600);assert(!strcmp(canais[catIni[c]+k].id,id));
 }
 int retained=nCanais;
 assert(sizeof(GCanal)<240);cacheGravar();while(__atomic_load_n(&gravaCacheOcupada,__ATOMIC_ACQUIRE))usleep(1000);
 stagingZerar();sTeto=30000;sFonteUnica=1;
 char key[24];ltv_chave_fonte(LTV_ADDON,"https://addon.invalid",key,sizeof key);
 assert(cacheFonteLer(key)==retained);adotarStaging();assert(nCanais==retained && nCats==600);
 seed(30000,3000);assert(guia_categorias(NULL,0)==3000);
 // Full-capacity overrides must save in bounded work, including unchanged saves.
 GuiaCategoria *draft=calloc(G_MAX_OCULTAS,sizeof *draft);assert(draft);
 for(int i=0;i<G_MAX_OCULTAS;i++)draft[i]=(GuiaCategoria){.chave=(uint64_t)i+1,.sessao=1,.oculta=1};
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));assert(nCategoriasOcultas==G_MAX_OCULTAS);
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));
 for(int i=0;i<G_MAX_OCULTAS;i++)draft[i].oculta=0;
 assert(guia_categorias_definir(draft,G_MAX_OCULTAS));assert(!nCategoriasOcultas && nCategoriasVisiveis==G_MAX_OCULTAS);
 free(draft);nCategoriasVisiveis=0;
 // Source capacity covers32 native accounts plus add-ons/URL sources (>14).
 stagingZerar();sTeto=30000;sFonteUnica=1;
 for(int i=0;i<40;i++) {char ch[24];snprintf(ch,sizeof ch,"a%08x",i);assert(sFonteChave(ch,LTV_ADDON,"Source","")==i);}
 assert(sNLtvF==40);
 // Platform budget remains upstream's cross-platform measured budget.
 assert(ltv_teto_canais(3,4096)>=30000);assert(ltv_teto_canais(0,900)<=5000);
 provider(231,40,30000,1,231);      // the Reddit case
 provider(231,200,30000,1,231);     // 46200 channels
 provider(231,200,30000,0,231);     // with other sources configured
 provider(231,200,5000,1,231);      // box with little memory
 provider(1000,40,30000,1,1000);
 provider(1000,40,5000,1,1000);
 // One hidden category and one hand-picked list: only those rules decide.
 {
  LtvPref *p=ltv_pref("x00000001",1);const char *v[300];static char nm[300][80];
  for(int i=0;i<300;i++) {snprintf(nm[i],sizeof nm[i],"Cat %05d with a quite long provider name",i);v[i]=nm[i];}
  ltv_pref_definir_grupos(p,v,300);const char *sel[LTV_GRUPOS_SEL];assert(ltv_pref_grupos(p,sel,LTV_GRUPOS_SEL)==300 && !strcmp(sel[299],nm[299]));
  for(int i=0;i<200;i++) {snprintf(nm[i],sizeof nm[i],"Cat %05d",i+31);}
  ltv_pref_definir_grupos(p,v,200);provider2(231,200,200);
  ltv_pref_definir_grupos(p,v,0);
 }
 puts("PASS: 12000/30000-channel scans, packed cache, 3000-group inventory, 30000-key bulk saves, 40 sources, every category kept over the ceiling");
}
