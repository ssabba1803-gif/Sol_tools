#!/usr/bin/env bash
# Build a self-contained Linux x64 tarball: sol-editor-linux-x64.tar.gz
# Usage: make_linux_portable.sh <bin_dir> <out_dir> <name>
set -euo pipefail

BIN_DIR="$1"
OUT_DIR="$2"
NAME="$3"
BIN="$BIN_DIR/sol-editor"
[ -x "$BIN" ] || BIN="$BIN_DIR/rtl-editor"
[ -x "$BIN" ] || { echo "missing binary: $BIN" >&2; exit 1; }

STAGE="$OUT_DIR/$NAME"
rm -rf "$STAGE"
mkdir -p "$STAGE/lib" "$STAGE/plugins/platforms"

resolve() { readlink -f "$1"; }

# Locate the Qt library directory from ldd of the binary.
QT_CORE="$(ldd "$BIN" | awk '/libQt6Core\.so/ {print $3; exit}')"
[ -n "$QT_CORE" ] || { echo "libQt6Core not found in ldd" >&2; exit 1; }
QT_LIB_DIR="$(dirname "$(resolve "$QT_CORE")")"
QT_PLUGIN_DIR="$QT_LIB_DIR/qt6/plugins"
if [ ! -d "$QT_PLUGIN_DIR/platforms" ]; then
  QMAKE_BIN="$(dirname "$QT_LIB_DIR")/bin/qmake6"
  if [ -x "$QMAKE_BIN" ]; then
    QT_PLUGIN_DIR="$("$QMAKE_BIN" -query QT_INSTALL_PLUGINS)"
  fi
fi
[ -d "$QT_PLUGIN_DIR/platforms" ] || {
  echo "Qt plugin dir not found: $QT_PLUGIN_DIR" >&2; exit 1; }
echo "Qt lib dir: $QT_LIB_DIR"
echo "Qt plugin dir: $QT_PLUGIN_DIR"

# Decide which shared libraries to bundle.
is_system_dir() {
  case "$1" in
    /lib/x86_64-linux-gnu | /usr/lib/x86_64-linux-gnu | \
    /lib64 | /usr/lib64 | /lib | /usr/lib) return 0 ;;
  esac
  return 1
}
should_bundle() {
  local name="$1" path="$2"
  # Never bundle glibc / loader core.
  case "$name" in
    libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|libresolv.so*|\
    ld-linux*) return 1 ;;
  esac
  # Non-system Qt prefix (e.g. conda/SDK): bundle everything from it.
  if ! is_system_dir "$QT_LIB_DIR"; then
    if [[ "$(resolve "$path")" == "$QT_LIB_DIR/"* ]]; then
      return 0
    fi
    return 1
  fi
  # System Qt (Ubuntu apt): curated list, skip GPU/display driver libs.
  case "$name" in
    libGL.so*|libGLX.so*|libEGL.so*|libGLdispatch.so*|\
    libdrm.so*|libgbm.so*|libOpenGL.so*|libvulkan.so*|libX11.so*|\
    libxcb.so.1*|libwayland*|libasound*|libpulse*) return 1 ;;
  esac
  case "$name" in
    libQt6*|libicu*|libdouble-conversion*|libmd4c*|libb2*|libpcre2-16*|\
    libxkbcommon*|libxcb-cursor*|libxcb-icccm*|libxcb-image*|\
    libxcb-keysyms*|libxcb-render-util*|libxcb-xkb*|libxcb-xinerama*|\
    libxcb-xinput*|libxcb-randr*|libxcb-shm*|libxcb-sync*|libxcb-xfixes*|\
    libxcb-shape*|libxcb-util*|libxcb-render*|libglib-2.0*|libpcre2-8*|\
    libxcb-present*|libxcb-composite*|libxcb-damage*|libxcb-dpms*|\
    libxcb-dri2*|libxcb-dri3*|libxcb-glx*|libxcb-record*|libxcb-res*|\
    libxcb-screensaver*|libxcb-xevie*|libxcb-xprint*|libxcb-xtest*|\
    libxcb-xv*|libxkbcommon-x11*) return 0 ;;
  esac
  return 1
}

copy_deps_of() {
  # $1 = ELF file; copies matching shared libraries into $STAGE/lib.
  ldd "$1" 2>/dev/null | while read -r line; do
    local name path
    name="$(awk '{print $1}' <<<"$line")"
    path="$(awk '{print $3}' <<<"$line")"
    [ -n "$path" ] && [ -f "$path" ] || continue
    should_bundle "$name" "$path" || continue
    if [ ! -f "$STAGE/lib/$name" ]; then
      cp "$(resolve "$path")" "$STAGE/lib/$name"
      chmod u+w "$STAGE/lib/$name"
    fi
  done
}

cp "$BIN" "$STAGE/sol-editor"
chmod +x "$STAGE/sol-editor"
copy_deps_of "$BIN"

# Platform plugins: X11 (xcb) + offscreen + minimal.
for plugin in libqxcb.so libqoffscreen.so libqminimal.so; do
  if [ -f "$QT_PLUGIN_DIR/platforms/$plugin" ]; then
    cp "$QT_PLUGIN_DIR/platforms/$plugin" "$STAGE/plugins/platforms/"
    copy_deps_of "$QT_PLUGIN_DIR/platforms/$plugin"
  fi
done

# Bundle additional plugin dependencies (e.g. libxkbcommon-x11).
for i in 1 2; do
  for so in "$STAGE/lib/"*.so*; do
    [ -f "$so" ] || continue
    copy_deps_of "$so"
  done
done

cat > "$STAGE/qt.conf" <<'EOF'
[Paths]
Prefix = .
Plugins = plugins
Libraries = lib
EOF

cat > "$STAGE/run.sh" <<'EOF'
#!/usr/bin/env bash
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/plugins/platforms"
exec "$HERE/sol-editor" "$@"
EOF
chmod +x "$STAGE/run.sh"

mkdir -p "$STAGE/icons"
SRC_ICONS="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/resources/icons"
cp "$SRC_ICONS/sol_editor_256.png" "$SRC_ICONS/sol_editor.ico" "$STAGE/icons/"

cat > "$STAGE/README.txt" <<'EOF'
Sol Editor 1.2.0 (Linux x64 portable)
- Extract this archive anywhere.
- Run: ./run.sh [file or folder ...]   (or ./sol-editor if Qt6 plugin dir works)
- No install needed; Qt6 libraries and plugins are bundled.
- App icon: icons/sol_editor_256.png, icons/sol_editor.ico
EOF

# Optional: strip debug symbols from bundled ELF files.
if command -v strip >/dev/null 2>&1; then
  strip --strip-unneeded "$STAGE/lib/"*.so* 2>/dev/null || true
  strip --strip-unneeded "$STAGE/sol-editor" 2>/dev/null || true
fi

tar -C "$OUT_DIR" -czf "$OUT_DIR/$NAME.tar.gz" "$NAME"
echo "portable archive: $OUT_DIR/$NAME.tar.gz"
ls -lh "$OUT_DIR/$NAME.tar.gz"
