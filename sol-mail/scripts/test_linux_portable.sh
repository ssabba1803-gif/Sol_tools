#!/usr/bin/env bash
# Extract the portable tarball into a clean temp dir and smoke-test it.
set -euo pipefail

TARBALL="$1"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
tar -xzf "$TARBALL" -C "$TMP"
DIR="$TMP/${2:-sol-mail-linux-x64}"
test -x "$DIR/sol-mail" || { echo "binary missing" >&2; exit 1; }

echo "== --version =="
VER="$("$DIR/sol-mail" --version)"
echo "$VER"
[[ "$VER" == *"Sol Mail"* ]] || { echo "version mismatch" >&2; exit 1; }

echo "== --help =="
"$DIR/sol-mail" --help | head -n 6

echo "== offscreen self-test via run.sh =="
QT_QPA_PLATFORM=offscreen timeout 30 "$DIR/run.sh" --self-test
echo "portable self-test: OK"

echo "== bundled libs =="
ls "$DIR/lib" | wc -l
ls "$DIR/plugins/platforms"
