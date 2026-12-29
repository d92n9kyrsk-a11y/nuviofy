#include "androidcache.h"
#if defined(NV_ANDROID) || defined(NV_CACHE_TEST)
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>

/* Casa (2026-12-28): the art index must hear about every file deleted here. It kept 580 names with 271 files left, and
 * the Home asked the disk for art that was gone. */
#ifdef NV_ANDROID
#include "cachearte.h"
#define ESQUECER(p) cachearte_nativo_indice_remover(p)
#else
#define ESQUECER(p) ((void)0)
#endif

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
typedef struct { char path[1200]; uint64_t bytes; time_t used; } Entry;
const char *nv_android_cache_dir(void) {
  const char *p = getenv("NUVIO_CACHE");
  return p ? p : "";
}
int nv_android_cache_name(const char *n) {
  /* Only regenerated file formats belong here; unknown names stay durable. */
  static const char *files[]={"epg-*.xml","epg-*.xml.gz","epg-*.ts","epg-x-*-p[0-9]*.bin",
    "ltv-indice.txt","ltv-indice-p[0-9]*.txt",
    "ltv-xt.bin","ltv-xt-p[0-9]*.bin","ltv-st.bin","ltv-st-p[0-9]*.bin",
    "ltv-[max][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f].bin",
    "ltv-[max][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]-p[0-9]*.bin",
    "m3u-cache-p[0-9]*.txt","plugins-c-*.txt","mkvass-*.ass",
    "noticias-*.txt","noticias2-*.txt","extras-*.txt","meta-*.txt",
    "ficha-*.json","serieaud-*.txt","catalogo-*.bin",
    "anime-fribb.idx","anime-fribb.retry","explorar-mapa.txt","explorar-viz.txt",
    "explorar-climas.txt","frases-*.txt","recomendacoes-feed.json","recomendacoes-amigo.json"};
  if (!n || strstr(n,"..") || n[0]=='/') return 0;
  if (!strcmp(n,"cache") || !strcmp(n,"atualizacao") || !strcmp(n,"trailer") || !strcmp(n,"extras") ||
      !strcmp(n,"fontes") || !strcmp(n,"legendas") || !strcmp(n,"tendencia") ||
      !strcmp(n,"negcache.txt") || !strcmp(n,"corviva.txt") ||
      !strcmp(n,"cartazcor.txt") ||   /* Casa (2026-12-18): poster colours, rebuilt by every decode */
      !strcmp(n,"loc-texto.txt") || !strcmp(n,"queda.txt") ||
      !strcmp(n,"queda-nativa.txt")) return 1;
  const char *subdirs[]={"atualizacao/","trailer/","extras/","fontes/","legendas/","tendencia/"};
  for (unsigned i=0;i<sizeof subdirs/sizeof *subdirs;i++)
    if (!strncmp(n,subdirs[i],strlen(subdirs[i]))) return 1;
  for (unsigned i=0;i<sizeof files/sizeof *files;i++)
    if (!fnmatch(files[i],n,FNM_PATHNAME)) return 1;
  return 0;
}
/* Walk only the dedicated cache tree, never symlinks. Temporary cache
 * writes can be evicted too: a failed rename is a recoverable cache miss. */
static int scan(const char *dir, Entry **list, size_t *n, uint64_t *bytes, int clear, int depth) {
  struct stat st;
  if (depth>24 || lstat(dir,&st) || !S_ISDIR(st.st_mode)) return 0;
  DIR *d=opendir(dir); struct dirent *e; int ok=1;
  if (!d) return 0;
  while ((e=readdir(d))) {
    char p[1200];
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
    if (snprintf(p,sizeof p,"%s/%s",dir,e->d_name)>=(int)sizeof p || lstat(p,&st)) { ok=0; continue; }
    if (S_ISDIR(st.st_mode)) {
      /* Update staging must survive every automatic trim until the installer
       * consumes it. Size reporting and explicit clear still include it. */
      if (list && depth==0 && !strcmp(e->d_name,"atualizacao")) continue;
      if (!scan(p,list,n,bytes,clear,depth+1)) ok=0;
      /* Retain empty cache directories: live writers reuse these paths. */
    } else if (clear) {
      if (unlink(p)) ok=0; else ESQUECER(p);
    } else if (S_ISREG(st.st_mode)) {
      *bytes+=(uint64_t)st.st_size;
      if (list) {
        Entry *next=realloc(*list,(*n+1)*sizeof **list);
        if (!next) { ok=0; break; }
        *list=next;
        snprintf(next[*n].path,sizeof next[*n].path,"%s",p);
        next[*n].bytes=(uint64_t)st.st_size;
        next[*n].used=st.st_mtime; (*n)++;
      }
    }
  }
  closedir(d); return ok;
}
static int oldest(const void *a,const void *b) {
  const Entry *x=a,*y=b;
  if (x->used!=y->used) return x->used<y->used ? -1:1;
  return strcmp(x->path,y->path);
}
uint64_t nv_android_cache_size(void) {
  uint64_t bytes=0; size_t n=0;
  pthread_mutex_lock(&lock);
  scan(nv_android_cache_dir(),NULL,&n,&bytes,0,0);
  pthread_mutex_unlock(&lock); return bytes;
}
uint64_t nv_android_cache_size_all(void) {
  const char *root=getenv("NUVIO_CACHE_ROOT");
  uint64_t bytes=0; size_t n=0;
  if (!root || !*root) return nv_android_cache_size();
  pthread_mutex_lock(&lock);
  scan(root,NULL,&n,&bytes,0,0);
  pthread_mutex_unlock(&lock); return bytes;
}
/* Casa (2026-12-28): the art has its own ceiling since 22/12 (up to 256 MB, 15% of the free space, #26), but this shared
 * trim still cut everything to 80 MB, so the art never got it. The 80 MB are now for the rest, plus the room of the art.
 * Little free space, or no answer: 80 MB as before. */
uint64_t nv_android_cache_cap_for(uint64_t avail) {
  uint64_t art;
  if (avail < (300ULL << 20)) return NV_ANDROID_CACHE_BYTES;
  art = avail / 100 * 15;
  if (art > (256ULL << 20)) art = 256ULL << 20;
  return NV_ANDROID_CACHE_BYTES + art;
}
uint64_t nv_android_cache_cap(void) {
  struct statvfs fs;
  if (statvfs(nv_android_cache_dir(), &fs)) return NV_ANDROID_CACHE_BYTES;
  return nv_android_cache_cap_for((uint64_t)fs.f_bavail * fs.f_frsize);
}
void nv_android_cache_trim(uint64_t cap) {
  Entry *list=NULL; size_t n=0; uint64_t bytes=0;
  pthread_mutex_lock(&lock);
  scan(nv_android_cache_dir(),&list,&n,&bytes,0,0);
  if (n>1) qsort(list,n,sizeof *list,oldest);
  for (size_t i=0;i<n && bytes>cap;i++)
    if (!unlink(list[i].path)) { bytes-=list[i].bytes; ESQUECER(list[i].path); }
  free(list); pthread_mutex_unlock(&lock);
}
int nv_android_cache_clear(void) {
  size_t n=0; uint64_t b=0;
  pthread_mutex_lock(&lock);
  int ok=scan(nv_android_cache_dir(),NULL,&n,&b,1,0);
  pthread_mutex_unlock(&lock); return ok;
}
void nv_android_cache_touch(const char *p) { utime(p,NULL); }
void nv_android_cache_migrate(const char *data) {
  /* Discard only known regenerated legacy files, including old subtrees. */
  DIR *d=opendir(data); struct dirent *e;
  if (!d) return;
  while ((e=readdir(d))) if (nv_android_cache_name(e->d_name)) {
    char p[1200]; struct stat st; size_t n=0; uint64_t b=0;
    snprintf(p,sizeof p,"%s/%s",data,e->d_name);
    if (lstat(p,&st)) continue;
    if (S_ISDIR(st.st_mode)) { scan(p,NULL,&n,&b,1,0); rmdir(p); }
    else unlink(p);
  }
  closedir(d);
}
#ifdef NV_ANDROID
/* Native cache writers include direct stdio (EPG/trailers) and atomic
 * rename (images/catalogues). Enforce the same budget at both boundaries. */
int __real_fclose(FILE *f);
int __real_rename(const char *a,const char *b);
static int cachePath(const char *p) {
  const char *root=nv_android_cache_dir(); size_t n=strlen(root);
  return n && !strncmp(p,root,n) && p[n]=='/';
}
/* Casa (2026-12-22): every cache write used to run a full trim, that is a walk of the whole cache tree (about 1000
 * files on the Mi Box, one lstat each) under the global lock. A burst of small writes (the trend files: up to 120 on a
 * new day) meant 120 full walks, and every other writer queued behind them; on the Mi Box that step took 57 s. After a
 * write the trim now runs at most once every 2 s, and a writer never waits for another thread's walk (trylock). The
 * cache may go a few writes over the cap until the next trim; the explicit nv_android_cache_trim calls are unchanged. */
/* Casa (2026-12-23): Reddit "stops working after a day, clearing the cache fixes it". The walk itself (about half a
 * second on the Mi Box) still ran on whoever wrote, the main thread included. It now has its own short-lived thread at
 * low priority; one at a time, and if the thread cannot start the next write tries again. */
static pthread_mutex_t trimGate = PTHREAD_MUTEX_INITIALIZER;
static struct timespec trimLast;
static int trimRunning;
static void *trimWorker(void *u) {
  (void)u;
  setpriority(PRIO_PROCESS, (id_t)gettid(), 10);
  nv_android_cache_trim(nv_android_cache_cap());
  pthread_mutex_lock(&trimGate);
  clock_gettime(CLOCK_MONOTONIC, &trimLast);
  trimRunning = 0;
  pthread_mutex_unlock(&trimGate);
  return NULL;
}
static void trimAfterWrite(void) {
  struct timespec now;
  pthread_t t;
  pthread_mutex_lock(&trimGate);   /* never held during the walk */
  clock_gettime(CLOCK_MONOTONIC, &now);
  if (!trimRunning && (!trimLast.tv_sec ||
      (now.tv_sec - trimLast.tv_sec) * 1000L + (now.tv_nsec - trimLast.tv_nsec) / 1000000L >= 2000) &&
      !pthread_create(&t, NULL, trimWorker, NULL)) {
    trimRunning = 1;
    pthread_detach(t);
  }
  pthread_mutex_unlock(&trimGate);
}
int __wrap_fclose(FILE *f) {
  char fd[64],p[1200];
  snprintf(fd,sizeof fd,"/proc/self/fd/%d",fileno(f));
  ssize_t n=readlink(fd,p,sizeof p-1); if(n>=0) p[n]=0;
  int cached=n>=0 && cachePath(p);
  int writing=(fcntl(fileno(f),F_GETFL)&O_ACCMODE)!=O_RDONLY;
  int rc=__real_fclose(f);
  if (cached && !rc) {
    nv_android_cache_touch(p);
    if (writing) trimAfterWrite();
  }
  return rc;
}
int __wrap_rename(const char *a,const char *b) {
  int rc=__real_rename(a,b);
  if (!rc && cachePath(b)) trimAfterWrite();
  return rc;
}
#endif
#else
const char *nv_android_cache_dir(void) { return ""; }
int nv_android_cache_name(const char *n) { (void)n; return 0; }
uint64_t nv_android_cache_size(void) { return 0; }
uint64_t nv_android_cache_size_all(void) { return 0; }
uint64_t nv_android_cache_cap_for(uint64_t avail) { (void)avail; return NV_ANDROID_CACHE_BYTES; }
uint64_t nv_android_cache_cap(void) { return NV_ANDROID_CACHE_BYTES; }
void nv_android_cache_trim(uint64_t cap) { (void)cap; }
int nv_android_cache_clear(void) { return 0; }
void nv_android_cache_touch(const char *p) { (void)p; }
void nv_android_cache_migrate(const char *p) { (void)p; }
#endif
