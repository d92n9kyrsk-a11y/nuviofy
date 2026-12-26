#include "m3u.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>

static char pasta[512];
static int perfil=1, pedidos, fluxos, limitar, http=200, trocar, bloquear, bloqueado, soVlc;
static uint64_t sessao=1;
static pthread_mutex_t redeTrava=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t redeSinal=PTHREAD_COND_INITIALIZER;
static const char *resposta="#EXTM3U url-tvg=\"https://epg.invalid/auto.xml\"\n"
  "#EXTINF:-1 tvg-id=\"one\" group-title=\"News\",One\n"
  "#EXTVLCOPT:http-referrer=https://required.invalid/\nhttps://cdn.invalid/one.ts\n"
  "#EXTINF:-1 tvg-id=\"two\" group-title=\"Films\",Two\nhttps://cdn.invalid/two.m3u8\n";
int perfis_ativo(void){return perfil;}
uint64_t perfis_sessao_geracao(void){return sessao;}
int perfis_sessao_atual(uint64_t s){return s==sessao;}
int perfis_sessao_travar(uint64_t s){return s==sessao;}
void perfis_sessao_destravar(void){}
char *dados_caminho(char *out,unsigned n,const char *nome){int k=snprintf(out,n,"%s/%s",pasta,nome);return k>=0&&(size_t)k<n?out:NULL;}
char *dados_ler(const char *nome){char cam[1024];assert(dados_caminho(cam,sizeof cam,nome));FILE *f=fopen(cam,"rb");if(!f)return NULL;
  assert(!fseek(f,0,SEEK_END));long n=ftell(f);rewind(f);assert(n>=0);char *b=malloc((size_t)n+1);assert(b);assert(fread(b,1,(size_t)n,f)==(size_t)n);b[n]=0;fclose(f);return b;}
int dados_gravar(const char *nome,const char *body){char cam[1024];assert(dados_caminho(cam,sizeof cam,nome));FILE *f=fopen(cam,"wb");if(!f)return 0;size_t n=strlen(body);int ok=fwrite(body,1,n,f)==n;return fclose(f)==0&&ok;}
int dados_gravar_leve(const char *nome,const char *body){return dados_gravar(nome,body);}
int dados_apagar(const char *nome){char cam[1024];assert(dados_caminho(cam,sizeof cam,nome));return unlink(cam)==0;}
const char *rede_ultimo_erro(void){return "";}
int rede_saude_offline(void){return 0;}   // Casa (2026-12-15): stub for the M3U warning
char *rede_baixar_bin_medido_controle(const char *url,int prazo,const char *const *cab,const RedeControle *ctl,long *bytes,RedeMedida *med){
  (void)url;(void)prazo;(void)cab;assert(ctl->max_bytes>0);pedidos++;
  // Casa (2026-12-15): a panel that refuses anything but a player.
  if(soVlc&&!(cab&&cab[0]&&strstr(cab[0],"VLC"))){med->status=403;med->limitado=0;*bytes=9;return strdup("forbidden");}
  pthread_mutex_lock(&redeTrava);bloqueado=1;pthread_cond_broadcast(&redeSinal);
  while(bloquear)pthread_cond_wait(&redeSinal,&redeTrava);
  pthread_mutex_unlock(&redeTrava);
  if(trocar){perfil=2;sessao++;trocar=0;}
  med->status=http;med->limitado=limitar;*bytes=(long)strlen(resposta);if(limitar){*bytes=0;return NULL;}return strdup(resposta);
}
// Casa (2026-12-14): the stream, in pieces of 7 bytes so every line is cut somewhere.
int rede_baixar_fluxo(const char *url,int prazo,const char *const *cab,int (*cb)(const char *,size_t,void *),void *u,
                      long long max,int *st,long long *bytes){
  (void)url;(void)prazo;(void)max;fluxos++;*st=http;*bytes=0;if(http!=200)return 0;
  if(soVlc&&!(cab&&cab[0]&&strstr(cab[0],"VLC"))){*st=403;return 0;}
  for(size_t i=0,n=strlen(resposta);i<n;i+=7){size_t k=n-i<7?n-i:7;*bytes+=(long long)k;if(!cb(resposta+i,k,u))break;}
  return 1;
}
static M3uCanal canais[8];
static M3uCanal muitos[3600];
// A list longer than the map, and one over the in-memory ceiling: the channel is found in the stream.
static void listaGrande(void){
  char *l=malloc(3600*160),*q=l,epg[64],url[4096],h[512];int total=0;assert(l);
  q+=sprintf(q,"\xef\xbb\xbf#EXTM3U\r\n");
  for(int i=0;i<3500;i++)q+=sprintf(q,"#EXTINF:-1 tvg-id=\"c%d\" group-title=\"G\",C %d\r\n#EXTVLCOPT:http-referrer=https://r%d.invalid/\r\nhttps://cdn.invalid/%d.ts\r\n",i,i,i,i);
  // Same tvg-id, name and group as the one before, another link; and the last line has no line break.
  q+=sprintf(q,"#EXTINF:-1 tvg-id=\"c3499\" group-title=\"G\",C 3499\nhttps://cdn.invalid/outro.ts");
  assert(m3u_definir_lista("https://big.invalid/l.m3u"));
  char *copia=strdup(l);assert(copia);assert(m3u_processar(copia,"https://big.invalid/l.m3u",muitos,3600,epg,sizeof epg,&total)==3501);free(copia);
  resposta=l;fluxos=0;
  assert(m3u_resolver_sessao(muitos[10].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/10.ts")&&!fluxos);
  assert(m3u_resolver_sessao(muitos[3400].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/3400.ts")&&fluxos==1);
  assert(m3u_cabecalhos(muitos[3400].id,h,sizeof h)&&!strcmp(h,"Referer: https://r3400.invalid/\n"));
  assert(m3u_resolver_sessao(muitos[3400].id,url,sizeof url,sessao,0)&&fluxos==1);   // kept
  assert(m3u_resolver_sessao(muitos[3500].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/outro.ts"));
  assert(!m3u_resolver_sessao("nvm3u:0000000000000001",url,sizeof url,sessao,0));
  assert(m3u_definir_lista(""));assert(m3u_definir_lista("https://big.invalid/l.m3u"));
  limitar=1;fluxos=pedidos=0;
  assert(m3u_resolver_sessao(muitos[5].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/5.ts")&&pedidos==1&&fluxos==1);
  assert(m3u_resolver_sessao(muitos[5].id,url,sizeof url,sessao,1)&&pedidos==1&&fluxos==2);   // renewal goes straight to the stream
  http=503;assert(!m3u_resolver_sessao(muitos[6].id,url,sizeof url,sessao,0));http=200;limitar=0;
  m3u_esquecer();free(l);
}
// Casa (2026-12-26): the list sent as a file (issue 30).
static void escrever(const char *cam,const char *s,size_t n){FILE *f=fopen(cam,"wb");assert(f&&fwrite(s,1,n,f)==n&&!fclose(f));}
static int arquivosNoDisco(void){DIR *d=opendir(pasta);struct dirent *e;int n=0;assert(d);while((e=readdir(d)))if(!strncmp(e->d_name,"m3u-arq-",8))n++;closedir(d);return n;}
static int contar(const char *b,size_t n,void *u){(void)b;*(size_t *)u+=n;return 1;}
static void listaArquivo(void){
  char novo[1024],url[4096],interno[1100],epg[1100];size_t visto=0;long long bytes=0;
  assert(dados_caminho(novo,sizeof novo,M3U_ARQUIVO_NOVO));
  assert(!m3u_arquivo_parece(novo));                       // missing
  escrever(novo,"<html>#EXTINF</html>",20);assert(!m3u_arquivo_parece(novo));
  escrever(novo,"PK\3\4\0\0zip",9);assert(!m3u_arquivo_parece(novo));
  assert(m3u_definir_lista("https://before.invalid/l.m3u")&&m3u_definir_epg("https://before.invalid/e.xml"));
  escrever(novo,resposta,strlen(resposta));assert(m3u_arquivo_parece(novo));
  pedidos=fluxos=0;http=500;                               // no network at all from here on
  assert(m3u_arquivo_adotar(novo,NULL)&&access(novo,F_OK)&&arquivosNoDisco()==1);
  snprintf(interno,sizeof interno,"%s",m3u_lista());
  assert(m3u_configurado()&&m3u_arquivo_local(interno)&&!m3u_url_valida(interno));
  assert(!strcmp(m3u_epg(),"https://before.invalid/e.xml"));   // kept
  assert(!m3u_arquivo_local("arquivo:m3u-arq-p1/../x")&&!m3u_arquivo_local("arquivo:avatar.txt")&&!m3u_arquivo_local("https://a.invalid/"));
  assert(!m3u_definir_lista(interno));                     // never typed as an address
  assert(m3u_canais_sessao(canais,8,sessao)==2);
  assert(m3u_resolver_sessao(canais[0].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/one.ts"));
  assert(m3u_arquivo_fluxo(interno,contar,&visto,&bytes)&&visto==strlen(resposta)&&bytes==(long long)visto);
  m3u_esquecer();assert(!m3u_configurado()&&!arquivosNoDisco());
  // Read again after a restart of the module (another session of the same profile), then replaced by another file.
  escrever(novo,resposta,strlen(resposta));assert(m3u_arquivo_adotar(novo,"https://new.invalid/e.xml"));
  sessao++;assert(!strcmp(m3u_lista(),interno)&&!strcmp(m3u_epg(),"https://new.invalid/e.xml"));
  assert(m3u_canais_sessao(canais,8,sessao)==2);
  { const char *outra="#EXTM3U\n#EXTINF:-1,Three\nhttps://cdn.invalid/three.ts\n";
    escrever(novo,outra,strlen(outra));assert(m3u_arquivo_adotar(novo,NULL)&&arquivosNoDisco()==1);
    assert(m3u_canais_sessao(canais,8,sessao)==1&&!strcmp(canais[0].nome,"Three")); }
  // Over the in-memory ceiling: found by reading the file as a stream.
  { size_t alvo=17u<<20,n=0;char *l=malloc(alvo+400);M3uCanal v[4];char *copia=strdup(resposta);int t2=0;assert(l&&copia);
    n+=(size_t)sprintf(l,"#EXTM3U\n");while(n<alvo)n+=(size_t)sprintf(l+n,"#EXTINF:-1,Filler\nhttps://cdn.invalid/%zu.ts\n",n);
    assert(m3u_processar(copia,interno,v,4,epg,sizeof epg,&t2)==2);free(copia);
    // Not in this file; the "not found" must not outlive it when a second file (same address) has the channel.
    escrever(novo,l,n);assert(m3u_arquivo_adotar(novo,NULL)&&!m3u_resolver_sessao(v[1].id,url,sizeof url,sessao,0));
    n+=(size_t)sprintf(l+n,"%s",resposta+strcspn(resposta,"\n")+1);
    escrever(novo,l,n);free(l);assert(m3u_arquivo_adotar(novo,NULL));
    assert(m3u_resolver_sessao(v[1].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/two.m3u8")); }
  assert(!pedidos&&!fluxos);http=200;
  // A failed move changes nothing; a URL in its place takes the file away.
  assert(!m3u_arquivo_adotar(novo,NULL)&&!strcmp(m3u_lista(),interno)&&arquivosNoDisco()==1);
  assert(m3u_definir_lista("https://after.invalid/l.m3u")&&!arquivosNoDisco());
  escrever(novo,resposta,strlen(resposta));assert(m3u_arquivo_adotar(novo,"")&&m3u_definir_lista("")&&!arquivosNoDisco()&&!m3u_configurado());
}
static void *refresh(void *unused){(void)unused;assert(m3u_canais_sessao(canais,8,sessao)==2);return NULL;}
int main(int argc,char **argv){
  assert(argc==2 && strlen(argv[1])<sizeof pasta);snprintf(pasta,sizeof pasta,"%s",argv[1]);assert(!mkdir(pasta,0700));
  assert(!m3u_configurado());
  assert(!m3u_definir_lista("javascript:bad"));assert(!m3u_definir_lista("https://invalid/\nsecret"));
  assert(m3u_definir_lista("https://provider.invalid/list.m3u?token=private"));
  assert(m3u_definir_epg("https://epg.invalid/manual.xml"));
  assert(m3u_canais_sessao(canais,8,sessao)==2&&pedidos==1);
  char id[80],url[4096],headers[512];strcpy(id,canais[0].id);
  assert(m3u_e_id(id)&&!m3u_e_id("m3u:bad"));
  assert(m3u_resolver_sessao(id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/one.ts")&&pedidos==1);
  assert(m3u_cabecalhos(id,headers,sizeof headers)&&strstr(headers,"Referer: https://required.invalid/"));
  assert(m3u_url_epg(url,sizeof url)&&!strcmp(url,"https://epg.invalid/manual.xml"));
  // Resolution uses the working map while a background refresh is blocked.
  pthread_t t;m3u_recarregar();bloquear=1;bloqueado=0;assert(!pthread_create(&t,NULL,refresh,NULL));
  pthread_mutex_lock(&redeTrava);while(!bloqueado)pthread_cond_wait(&redeSinal,&redeTrava);pthread_mutex_unlock(&redeTrava);
  assert(m3u_resolver_sessao(id,url,sizeof url,sessao,0));
  pthread_mutex_lock(&redeTrava);bloquear=0;pthread_cond_broadcast(&redeSinal);pthread_mutex_unlock(&redeTrava);pthread_join(t,NULL);
  // Failed refresh retains the valid cached list.
  http=503;m3u_recarregar();assert(m3u_canais_sessao(canais,8,sessao)==2);http=200;
  assert(m3u_definir_epg(""));assert(m3u_canais_sessao(canais,8,sessao)==2);
  assert(m3u_url_epg(url,sizeof url)&&!strcmp(url,"https://epg.invalid/auto.xml"));
  { const char *antes=resposta;listaGrande();resposta=antes; }
  listaArquivo();
  // Casa (2026-12-15): a panel that only serves players gets one more request as VLC, and the stream search asks the same way.
  assert(m3u_definir_lista("https://vlc-only.invalid/get.php?u=x"));soVlc=1;pedidos=0;fluxos=0;
  assert(m3u_canais_sessao(canais,8,sessao)==2&&pedidos==2);
  { // over the in-memory ceiling: the channel is looked for in the stream, asked as VLC too
    M3uCanal v[4];char e2[64],*copia=strdup(resposta);int t2=0;assert(copia);
    assert(m3u_definir_lista("https://vlc-big.invalid/l.m3u"));
    assert(m3u_processar(copia,"https://vlc-big.invalid/l.m3u",v,4,e2,sizeof e2,&t2)==2);free(copia);
    limitar=1;fluxos=0;
    assert(m3u_resolver_sessao(v[1].id,url,sizeof url,sessao,0)&&!strcmp(url,"https://cdn.invalid/two.m3u8")&&fluxos==1);
    limitar=0;
  }
  soVlc=0;
  assert(m3u_definir_lista("https://provider.invalid/list.m3u?token=private"));
  // A response from a closed profile cannot publish into the new profile.
  m3u_recarregar();trocar=1;uint64_t antiga=sessao;assert(!m3u_canais_sessao(canais,8,antiga));
  assert(perfil==2&&!m3u_configurado());assert(!m3u_resolver_sessao(id,url,sizeof url,sessao,0));
  assert(m3u_definir_lista("https://second.invalid/list"));
  resposta="<html>Login required</html>";assert(!m3u_canais_sessao(canais,8,sessao));
  { char novo[1024];assert(dados_caminho(novo,sizeof novo,M3U_ARQUIVO_NOVO));escrever(novo,"#EXTINF:-1,A\nhttps://a.invalid/a\n",34);
    assert(m3u_arquivo_adotar(novo,NULL)&&arquivosNoDisco()==1); }
  m3u_esquecer_todos();assert(!arquivosNoDisco());assert(!m3u_configurado());perfil=1;sessao++;assert(!m3u_configurado());
  DIR *d=opendir(pasta);assert(d);struct dirent *e;int restantes=0;while((e=readdir(d)))if(e->d_name[0]!='.')restantes++;closedir(d);assert(restantes==0);assert(!rmdir(pasta));
  puts("m3u backend: cached playback, headers, refresh failure, profile cancellation and logout cleanup PASS");
}
