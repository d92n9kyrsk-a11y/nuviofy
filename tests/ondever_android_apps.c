// Production worker with a gated slow JNI double; no Android device/network.
#define __ANDROID__ 1
#define NV_ANDROID 1
#include <pthread.h>
#include <errno.h>
static int failCreate;
static int createTest(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *u) {
  if (failCreate) { failCreate=0;return EAGAIN; }
  return pthread_create(t,a,fn,u);
}
#define pthread_create createTest
#include "../src/ondever.c"
#undef main
#include <assert.h>
#include <unistd.h>
static pthread_mutex_t gate=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond=PTHREAD_COND_INITIALIZER;
static int calls, entered, releaseQuery, fail;
static const char *response="installed.netflix\tNetflix\ninstalled.disney\tDisney+\n";
char *android_listar_apps(void) {
  pthread_mutex_lock(&gate);calls++;entered=1;pthread_cond_broadcast(&cond);
  while(!releaseQuery)pthread_cond_wait(&cond,&gate);
  char *r=fail?NULL:strdup(response);pthread_mutex_unlock(&gate);return r;
}
int android_abrir_app(const char *id) { (void)id;return 1; }
int android_abrir_loja(const char *id,const char *name) { (void)id;(void)name;return 1; }
// Casa (2026-12-22): R35, opening on the title.
static int titleCalls, titleOk=1;static char titlePkg[96],titleUrl[160];
int android_abrir_titulo(const char *id,const char *url) { titleCalls++;snprintf(titlePkg,sizeof titlePkg,"%s",id);snprintf(titleUrl,sizeof titleUrl,"%s",url);return titleOk; }
static int waitTitle(const char *imdb,const char *name) { for(int i=0;i<2000;i++) { if(ondever_titulo(imdb,name))return 1;usleep(1000); } return 0; }
const char *desc_chave_tmdb_reserva(void) { return "test-only"; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
static const char *chosenCountry = "";
const char *ajustes_onde_pais(void) { return chosenCountry; }
void retorno_marcar(const char *s, const char *i) { (void)s; (void)i; }   // Casa (2026-12-27): retornoapp.c came after this test
void retorno_voltou(void) { }
char *dados_ler(const char *name) { (void)name;return NULL; }
int dados_gravar_leve(const char *name,const char *body) { (void)name;(void)body;return 1; }
char *rede_baixar(const char *url,int timeout) {
  (void)timeout;
  if(strstr(url,"/tv/7/external_ids"))return strdup("{\"wikidata_id\":\"Q7\"}");
  if(strstr(url,"entity=Q7&property=P1874"))return strdup("{\"claims\":{\"P1874\":[{\"mainsnak\":{\"snaktype\":\"value\",\"datavalue\":{\"value\":\"777\"}},\"rank\":\"normal\"}]}}");
  return NULL;
}
static void start(void) {
  pthread_mutex_lock(&gate);entered=releaseQuery=0;pthread_mutex_unlock(&gate);
  // Must return even though the callback cannot complete until finish().
  ondever_apps_atualizar();
  pthread_mutex_lock(&gate);while(!entered)pthread_cond_wait(&cond,&gate);pthread_mutex_unlock(&gate);
}
static void finish(void) {
  pthread_mutex_lock(&gate);releaseQuery=1;pthread_cond_broadcast(&cond);pthread_mutex_unlock(&gate);
  for(int i=0;i<2000;i++) {
    pthread_mutex_lock(&appsTrava);int busy=appsAndroidBuscando;pthread_mutex_unlock(&appsTrava);
    if(!busy)return;usleep(1000);
  }
  assert(!"worker completion timeout");
}
int main(void) {
  failCreate=1;ondever_apps_atualizar();
  assert(!appsAndroidBuscando && !appsAndroidPronto && calls==0);
  start();assert(ondever_estado("Netflix")==ONDE_INFO);
  for(int i=0;i<1000;i++)ondever_apps_atualizar();
  assert(calls==1);finish();
  assert(ondever_estado("Netflix")==ONDE_ABRIR);assert(ondever_estado("Disney+")==ONDE_ABRIR);
  char id[96];assert(appDo("Netflix",id,sizeof id)&&!strcmp(id,"installed.netflix"));
  // R35: the title of the published list, inside the installed package; refused = the app as before.
  snprintf(publicado,sizeof publicado,"tt77");publicadoTmdb=7;publicadoSerie=1;
  assert(waitTitle("tt77:1:2","Netflix"));
  assert(ondever_abrir_titulo("tt77:1:2","Netflix")==ONDE_ABRIR && titleCalls==1);
  assert(!strcmp(titlePkg,"installed.netflix") && !strcmp(titleUrl,"https://www.netflix.com/title/777"));
  titleOk=0;assert(ondever_abrir_titulo("tt77","Netflix")==ONDE_ABRIR && titleCalls==2);
  assert(!ondever_titulo("tt78","Netflix") && !ondever_titulo("tt77","Mubi"));
  assert(ondever_abrir_titulo("tt78","Netflix")==ONDE_ABRIR && titleCalls==2);
  fail=1;start();assert(ondever_estado("Netflix")==ONDE_ABRIR);finish();
  assert(ondever_estado("Netflix")==ONDE_ABRIR);assert(calls==2);
  fail=0;response="new.prime\tPrime Video\n";start();
  // Entire previous snapshot is preserved throughout refresh.
  assert(ondever_estado("Disney+")==ONDE_ABRIR);assert(ondever_estado("Prime Video")==ONDE_LOJA);
  finish();assert(ondever_estado("Netflix")==ONDE_LOJA);assert(ondever_estado("Prime Video")==ONDE_ABRIR);
  response="";start();finish();assert(ondever_estado("Prime Video")==ONDE_LOJA);
  puts("Android apps: nonblocking, coalescing, pending, snapshots, failure/retry and empty success ok");
}
