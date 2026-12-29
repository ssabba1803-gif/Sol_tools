#!/usr/bin/env bash
# Extract the portable tarball into a clean temp dir and smoke-test it.
set -euo pipefail

TARBALL="$1"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
tar -xzf "$TARBALL" -C "$TMP"
DIR="$TMP/sol-editor-linux-x64"
test -x "$DIR/sol-editor" || { echo "binary missing" >&2; exit 1; }

echo "== --version =="
VER="$("$DIR/sol-editor" --version)"
echo "$VER"
[[ "$VER" == *"Sol Editor"* ]] || { echo "version mismatch" >&2; exit 1; }

echo "== --help =="
"$DIR/sol-editor" --help | head -n 6

echo "== offscreen self-test via run.sh =="
QT_QPA_PLATFORM=offscreen timeout 30 "$DIR/run.sh" --self-test
echo "portable self-test: OK"

test -f "$DIR/icons/sol_editor_256.png" || { echo "icon missing" >&2; exit 1; }
test -f "$DIR/icons/sol_editor.ico" || { echo "ico missing" >&2; exit 1; }

echo "== bundled libs =="
ls "$DIR/lib" | wc -l
ls "$DIR/plugins/platforms"
