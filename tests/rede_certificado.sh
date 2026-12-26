#!/bin/bash
# Casa (2026-12-22): certificate check of the known services (S1), with and without the Android fallback, plus a real
# TLS server with a certificate of its own.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-rede-cert.XXXXXX")
srv=""
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -f "$tmp"/*; rmdir "$tmp"' EXIT
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Isrc -pthread)
if [ "$(uname -s)" != Darwin ]; then flags+=(-ldl); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc -DNV_ANDROID -Wno-unused-function tests/rede_certificado.c src/redeurl.c "${flags[@]}" -o "$tmp/android"
"$tmp/android"
cc tests/rede_certificado.c src/redeurl.c "${flags[@]}" -o "$tmp/nativo"
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
  -addext subjectAltName=DNS:localhost -keyout "$tmp/key.pem" -out "$tmp/cert.pem" > "$tmp/openssl.log" 2>&1
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=outra \
  -keyout "$tmp/key2.pem" -out "$tmp/outra.pem" >> "$tmp/openssl.log" 2>&1
python3 tests/rede_pedido_server.py "$tmp/ports" "$tmp/cert.pem" "$tmp/key.pem" &
srv=$!
for _ in $(seq 50); do [ -s "$tmp/ports" ] && break; sleep 0.1; done
test -s "$tmp/ports"
"$tmp/nativo" "$(sed -n '2p' "$tmp/ports")" "$tmp/cert.pem" "$tmp/outra.pem"
