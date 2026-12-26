// "TYPE FROM THE PHONE" (celular.h): the real server, spoken to by a real HTTP client
// (curl), on 127.0.0.1 and on the LAN IP that the QR shows.
// It proves the security rules one by one: wrong token, Host/Origin from outside,
// method, large body, single use, expiry, lockout after attempts.
// The test text is NOT anyone's key.
#include "celular.h"
#include "posterprov.h"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// Doubles: only what celular.c uses from outside.
const char *i18n(const char *s) { return s; }
int ajustes_idioma(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.96f; *g = 0.55f; *b = 0.2f; }
int ajustes_tinta_foco(void) { return 18; }

static char saida[16384];
// Casa (2026-12-26): a file of n bytes that contains line breaks, dashes and things that look like a boundary.
static void criar(const char *cam, long n) {
  FILE *f = fopen(cam, "wb");
  long i;
  assert(f);
  for (i = 0; i < n; i++) fputc("#EXTINF:-1,A\r\n--------------------------ab\r\n--"[i % 45], f);
  fclose(f);
}
static int iguais(const char *a, const char *b) {
  char cmd[2300];
  snprintf(cmd, sizeof cmd, "cmp -s '%s' '%s'", a, b);
  return system(cmd) == 0;
}
static int existe(const char *cam) { struct stat st; return !stat(cam, &st); }
static int curl(const char *args) {
  char cmd[2048];
  FILE *f;
  size_t n;
  int cod = 0;
  snprintf(cmd, sizeof cmd, "curl -s -m 5 -o '%s/nv-celular-corpo.txt' -w '%%{http_code}' %s", nvt_dir(), args);
  f = popen(cmd, "r");
  if (!f) return -1;
  if (fscanf(f, "%d", &cod) != 1) cod = 0;
  pclose(f);
  f = fopen(nvt("/nv-celular-corpo.txt"), "r");
  saida[0] = 0;
  if (f) { n = fread(saida, 1, sizeof saida - 1, f); saida[n] = 0; fclose(f); }
  return cod;
}

int main(void) {
  char a[512], txt[8192], local[160], tok[16];
  const char *u, *barra;
  int p, i;

  assert(celular_disponivel());
  assert(celular_abrir("Chave do Seekr"));
  u = celular_url();
  p = celular_porta();
  assert(!strncmp(u, "http://", 7) && p > 0);
  barra = strrchr(u, '/');
  snprintf(tok, sizeof tok, "%s", barra + 1);
  assert(strlen(tok) == 8);
  snprintf(local, sizeof local, "http://127.0.0.1:%d/%s", p, tok);
  printf("url no QR: http://<ip-lan>:%d/<token> (%zu caracteres)\n", p, strlen(u));

  // Page by the LAN IP (the phone's path) and by 127.0.0.1.
  snprintf(a, sizeof a, "'%s'", u);
  assert(curl(a) == 200 && strstr(saida, "<textarea") && strstr(saida, "Chave do Seekr"));
  assert(strstr(saida, "lang='pt-BR'") || strstr(saida, "lang='pt"));
  // The textarea's maxlength follows the URL model ceiling (PP_MODELO_MAX): long models
  // pasted from the phone must not be cut off by the browser.
  { char ml[40]; snprintf(ml, sizeof ml, "maxlength=%d", PP_MODELO_MAX - 1);
    assert(strstr(saida, ml)); }
  snprintf(a, sizeof a, "-I '%s'", local);
  assert(curl(a) == 200);
  // No CORS: no Access-Control in the response.
  snprintf(a, sizeof a, "-D - '%s'", local);
  { char cmd[600]; FILE *f; char l[512]; int cors = 0;
    snprintf(cmd, sizeof cmd, "curl -s -D - -o /dev/null '%s'", local);
    f = popen(cmd, "r");
    while (f && fgets(l, sizeof l, f)) if (strcasestr(l, "access-control")) cors = 1;
    if (f) pclose(f);
    assert(!cors); }

  // Token errado: 404. Host de fora (rebinding): 403. Origin de fora: 403.
  snprintf(a, sizeof a, "'http://127.0.0.1:%d/aaaaaaaa'", p);
  assert(curl(a) == 404);
  snprintf(a, sizeof a, "-H 'Host: evil.example:%d' '%s'", p, local);
  assert(curl(a) == 403);
  snprintf(a, sizeof a, "-H 'Origin: http://evil.example' --data-urlencode 't=x' '%s'", local);
  assert(curl(a) == 403);
  // The page has to ask the browser for the real Origin on the POST: with
  // Referrer-Policy no-referrer Chrome sends "Origin: null" (refused below) and
  // the form submission failed.
  { char cmd[600]; FILE *f; char l[512]; int ok = 0;
    snprintf(cmd, sizeof cmd, "curl -s -D - -o /dev/null '%s'", local);
    f = popen(cmd, "r");
    while (f && fgets(l, sizeof l, f)) if (strcasestr(l, "referrer-policy: same-origin")) ok = 1;
    if (f) pclose(f);
    assert(ok); }
  snprintf(a, sizeof a, "-H 'Origin: null' --data-urlencode 't=x' '%s'", local);
  assert(curl(a) == 403);
  // Metodo: so GET/HEAD/POST.
  snprintf(a, sizeof a, "-X PUT '%s'", local);
  assert(curl(a) == 405);
  // Corpo acima do teto: 413, e o token continua valido.
  snprintf(a, sizeof a, "-H 'Content-Type: application/x-www-form-urlencoded' --data-binary @'%s/nv-celular-grande.txt' '%s'", nvt_dir(), local);
  { FILE *g = fopen(nvt("/nv-celular-grande.txt"), "w"); fputs("t=", g);
    for (i = 0; i < CEL_CORPO_MAX * 3 + 10; i++) fputc('a', g); fclose(g); }
  assert(curl(a) == 413);
  assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt));

  // THE SUBMISSION: test text with spaces at the ends and a line break.
  snprintf(a, sizeof a, "-H 'Origin: http://127.0.0.1:%d' --data-urlencode 't=  TEXTO_de-TESTE_123 nao-e-chave  \n' '%s'", p, u);
  assert(curl(a) == 200 && strstr(saida, "Enviado"));
  assert(celular_pegar(txt, sizeof txt));
  assert(!strcmp(txt, "TEXTO_de-TESTE_123 nao-e-chave"));
  assert(!celular_pegar(txt, sizeof txt));   // consumido na leitura
  assert(celular_estado() == CEL_RECEBIDO && !celular_url()[0]);
  // USO UNICO: o servidor ja fechou.
  usleep(100 * 1000);
  snprintf(a, sizeof a, "--data-urlencode 't=segundo' '%s'", local);
  assert(curl(a) == 0);
  celular_fechar();
  assert(celular_estado() == CEL_PARADO);

  // New token on each opening; closing brings the server down at once.
  assert(celular_abrir("Busca"));
  assert(strcmp(strrchr(celular_url(), '/') + 1, tok));
  p = celular_porta();
  celular_fechar();
  snprintf(a, sizeof a, "'http://127.0.0.1:%d/'", p);
  assert(curl(a) == 0);

  // BLOQUEIO: CEL_ERROS_MAX caminhos errados fecham o servidor.
  assert(celular_abrir("Busca"));
  p = celular_porta();
  for (i = 0; i < CEL_ERROS_MAX; i++) {
    snprintf(a, sizeof a, "'http://127.0.0.1:%d/chute%03d'", p, i);
    assert(curl(a) == 404);
  }
  usleep(100 * 1000);
  assert(celular_estado() == CEL_FALHOU);
  celular_fechar();

  // Envio vazio nao conta: o token continua valendo.
  assert(celular_abrir("Busca"));
  snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
  snprintf(a, sizeof a, "--data-urlencode 't=   ' '%s'", local);
  assert(curl(a) == 200 && strstr(saida, "<textarea"));
  assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt));
  // Full UTF-8 (does the guide search accept accents in the field's alphabet? the filter
  // is in teclado.c; here the server delivers what came).
  snprintf(a, sizeof a, "--data-urlencode 't=ação' '%s'", local);
  assert(curl(a) == 200);
  assert(celular_pegar(txt, sizeof txt) && !strcmp(txt, "ação"));
  celular_fechar();

  // Casa (2026-12-14): several fields in one page (Xtream account from the phone).
  { static const char *const rot[4] = { "Nome da conta", "Servidor", "Usuário", "Senha" };
    celular_campos(rot, 4);
    assert(celular_abrir("Adicionar conta Xtream"));
    snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
    snprintf(a, sizeof a, "'%s'", local);
    assert(curl(a) == 200 && strstr(saida, "name=f0") && strstr(saida, "name=f3") && !strstr(saida, "name=f4"));
    assert(!strstr(saida, "<textarea") && !strstr(saida, "<script"));
    // all empty: does not count, the token still holds
    snprintf(a, sizeof a, "--data-urlencode 'f0= ' --data-urlencode 'f1=' '%s'", local);
    assert(curl(a) == 200 && strstr(saida, "name=f0"));
    assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt));
    // out of order, one missing, spaces at the ends, a line break inside, a stray `t`
    snprintf(a, sizeof a, "--data-urlencode 't=x' --data-urlencode 'f3= p&ss=1 ' --data-urlencode 'f1=http://a.b:80' "
             "--data-urlencode 'f2=u\nv' '%s'", local);
    assert(curl(a) == 200);
    assert(celular_pegar(txt, sizeof txt));
    assert(!strcmp(txt, "\nhttp://a.b:80\nu v\np&ss=1"));
    celular_fechar();
    // back to the single field
    celular_campos(NULL, 0);
    assert(celular_abrir("Busca"));
    snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
    snprintf(a, sizeof a, "'%s'", local);
    assert(curl(a) == 200 && strstr(saida, "<textarea") && !strstr(saida, "name=f0"));
    celular_fechar(); }

  // Casa (2026-12-26): a file (M3U list from the phone, issue 30).
  { char orig[600], dest[600], parte[620], grande[600];
    static const long tam[] = { 1, 299, 300, 301, 24575, 24576, 24577, 3000000 };
    snprintf(orig, sizeof orig, "%s/lista di prova.m3u", nvt_dir());
    snprintf(grande, sizeof grande, "%s/nv-celular-grande.txt", nvt_dir());
    snprintf(dest, sizeof dest, "%s/nv-celular-dest.tmp", nvt_dir());
    snprintf(parte, sizeof parte, "%s.parte", dest);
    unlink(dest);
    for (i = 0; i < (int)(sizeof tam / sizeof *tam); i++) {
      criar(orig, tam[i]);
      celular_arquivo(dest, 4000000);
      assert(celular_abrir("Enviar arquivo M3U"));
      snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
      snprintf(a, sizeof a, "'%s'", local);
      assert(curl(a) == 200 && strstr(saida, "type=file") && strstr(saida, "multipart/form-data") && strstr(saida, "</html>"));
      assert(celular_progresso() == -1);
      snprintf(a, sizeof a, "-F 'f=@%s' '%s'", orig, local);
      assert(curl(a) == 200 && strstr(saida, "Enviado"));
      assert(celular_pegar(txt, sizeof txt) && !strcmp(txt, "lista di prova.m3u"));
      assert(iguais(orig, dest) && !existe(parte) && celular_progresso() == -1);
      celular_fechar();
      assert(existe(dest));   // picked up: it belongs to the caller
      unlink(dest);
    }
    // Refused, and the token still holds: over the limit, a plain form, nothing chosen, an empty file.
    celular_arquivo(dest, 1000);
    assert(celular_abrir("Enviar arquivo M3U"));
    snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
    criar(orig, 3000);
    snprintf(a, sizeof a, "-H 'Expect: 100-continue' -F 'f=@%s' '%s'", orig, local);
    assert(curl(a) == 413 && strstr(saida, "100 MB"));
    snprintf(a, sizeof a, "--data-urlencode 'f=x' '%s'", local);
    assert(curl(a) == 400);
    snprintf(a, sizeof a, "-F 'f=x;filename=' '%s'", local);
    assert(curl(a) == 200 && strstr(saida, "type=file"));
    criar(orig, 0);
    snprintf(a, sizeof a, "-F 'f=@%s' '%s'", orig, local);
    assert(curl(a) == 200 && strstr(saida, "type=file"));
    snprintf(a, sizeof a, "-H 'Content-Type: multipart/form-data; boundary=x' --data-binary 'lixo' '%s'", local);
    assert(curl(a) == 400);
    assert(celular_estado() == CEL_ESPERANDO && !celular_pegar(txt, sizeof txt) && !existe(dest) && !existe(parte));
    // The name loses its folders. Closed without being picked up: the file goes away.
    criar(orig, 500);
    snprintf(a, sizeof a, "-F 'f=@%s;filename=../../etc/x.m3u' '%s'", orig, local);
    assert(curl(a) == 200 && strstr(saida, "Enviado") && existe(dest));
    celular_fechar();
    assert(!existe(dest));
    // Closed on the TV while it is arriving: at once, and nothing is left behind.
    { char cmd[1400]; FILE *f; int v = 0;
      celular_arquivo(dest, 4000000);
      assert(celular_abrir("Enviar arquivo M3U"));
      snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
      criar(orig, 3000000);
      snprintf(cmd, sizeof cmd, "curl -s -m 20 --limit-rate 200k -o /dev/null -F 'f=@%s' '%s'", orig, local);
      f = popen(cmd, "r");
      assert(f);
      for (i = 0; i < 300 && celular_progresso() < 1; i++) usleep(20 * 1000);
      v = celular_progresso();
      assert(v >= 1 && v < 100 && existe(parte));
      celular_fechar();
      assert(!existe(dest) && !existe(parte) && celular_progresso() == -1);
      pclose(f); }
    // No room / no folder: said on the page.
    celular_arquivo("/nao/existe/x.tmp", 4000000);
    assert(celular_abrir("Enviar arquivo M3U"));
    snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
    snprintf(a, sizeof a, "-F 'f=@%s' '%s'", orig, local);
    assert(curl(a) == 507);
    celular_fechar();
    celular_arquivo(NULL, 0);
    unlink(orig);
    assert(celular_abrir("Busca"));
    snprintf(local, sizeof local, "http://127.0.0.1:%d%s", celular_porta(), strrchr(celular_url(), '/'));
    snprintf(a, sizeof a, "'%s'", local);
    assert(curl(a) == 200 && strstr(saida, "<textarea") && !strstr(saida, "type=file"));
    celular_fechar(); }

  puts("PASS: celular (servidor, token, Host/Origin, metodo, teto, uso unico, bloqueio)");
  return 0;
}
