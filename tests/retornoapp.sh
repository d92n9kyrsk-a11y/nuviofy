#!/bin/bash
# Casa (2026-12-22): return from another app (src/retornoapp.c) and where app.c and main.c call it.
#   bash tests/retornoapp.sh
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nv-retornoapp-tests"
cc ${SANITIZE:+-fsanitize=address,undefined} src/retornoapp.c tests/retornoapp.c -Isrc -o "$out" -O1 -g -Wall -Wextra
"$out"
python3 - <<'PY'
from pathlib import Path
app = Path('src/app.c').read_text()
i = app.index('  { DeepLink rl;')
bloco = app[i:app.index('deeplinkAbrir(&rl); }', i)]
# Never before the account, the profile choice or its PIN.
for guarda in ('tela != TELA_LOGIN', 'tela != TELA_ESCOLHA_PERFIL', 'login_concluido()',
               'perfilsel_concluido()', 'retorno_pegar(perfis_ativo(), &rl)'):
    assert guarda in bloco, guarda
assert 'retorno_registrar(tituloEmCena);' in app
# Android may close the activity behind Netflix (SDL_QUIT): the exit must not erase the mark.
enc = app[app.index('void app_encerrar(void) {'):]
assert 'retorno_voltou' not in enc[:enc.index('\n}')]
main = Path('src/main.c').read_text()
assert main.index('retorno_arranque();') > main.index('dados_iniciar(dirArte);')
assert 'if (e.type == SDL_APP_DIDENTERFOREGROUND) retorno_voltou();' in main
ov = Path('src/ondever.c').read_text()
assert ov.count('retorno_marcar(nome, imdb);') == 2 and ov.count('retorno_voltou();') == 3
print('retornoapp ganci: ok')
PY
